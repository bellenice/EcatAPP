#!/usr/bin/env python3
"""TCP gateway Robot client for EtCapp scripts (controller_py subset).

    from robot_gateway import Robot

    with Robot("127.0.0.1", 5555) as r:
        r.open()                 # MOCK：OPEN 后自动 START
        # r.open("DEFAULT")      # 网关 --machine；真机需再 r.start()
        # r.open("/path/m.json") # 只 OPEN，再 r.start()
        r.enable()
        r.move_abs(0, 1.2)
        r.move_joints([0, 0, 0])
        r.move_line([0, 0, 0, 0, 0, 0], [10, 0, 0, 0, 0, 0], 50, 200)
        r.wait_idle()
"""
import json
import os
import socket
import time

FLAG_ENABLED = 1
FLAG_FAULT = 2
FLAG_COMM_OK = 4
FLAG_RT_RUNNING = 8
FLAG_BUSY = 16


class EcsError(RuntimeError):
    """网关返回 ERR 时抛出。args[0] 为原文，code 为整数错误码（解析不到则为 None）。"""

    def __init__(self, message):
        super().__init__(message)
        self.code = None
        parts = str(message).split()
        if len(parts) >= 2 and parts[0] == "ERR":
            try:
                self.code = int(parts[1])
            except ValueError:
                self.code = None


def _num(x):
    return format(float(x), ".10g")


def _pose6(vals, what):
    vals = list(vals)
    if len(vals) != 6:
        raise EcsError("ERR -1 INVALID %s_need_6" % what)
    return " ".join(_num(v) for v in vals)


class Robot:
    def __init__(self, host="127.0.0.1", port=5555, timeout=10.0):
        self.host = host
        self.port = int(port)
        self.timeout = timeout
        self._s = None
        self._f = None
        self._hid = None
        # 笛卡尔控制器内部位姿是否过期（见 _sync_cart）
        self._cart_stale = True
        self._lookahead = False
        self._path_pos = None
        # 最近一条笛卡尔直线的终点 [x,y,z]。wait_idle 用它判断"真的走到了"
        self._expect_end = None

    def connect(self, busy_retry_s=6.0):
        """连接网关。网关同一时刻只允许一个客户端：界面刚释放连接时网关可能还没清理完，
        会回 BUSY——这里短暂重试，而不是让脚本一启动就失败。"""
        t0 = time.time()
        while True:
            self._s = socket.create_connection((self.host, self.port), timeout=self.timeout)
            self._f = self._s.makefile("rw", encoding="utf-8")
            rep = self.cmd("PING")
            if rep == "OK PONG":
                return self
            try:
                self._f.close()
                self._s.close()
            except Exception:
                pass
            self._s = self._f = None
            if "BUSY" in (rep or "") and time.time() - t0 < busy_retry_s:
                time.sleep(0.15)
                continue
            raise EcsError(rep)

    def close(self):
        try:
            if self._hid is not None and self._f is not None:
                try:
                    self.cmd(f"CLOSE {self._hid}")
                except Exception:
                    pass
                self._hid = None
        finally:
            try:
                if self._f:
                    self._f.close()
            finally:
                if self._s:
                    self._s.close()
            self._f = self._s = None

    def __enter__(self):
        return self.connect()

    def __exit__(self, *a):
        self.close()

    def cmd(self, line):
        self._f.write(line + "\n")
        self._f.flush()
        rep = self._f.readline().strip()
        if not rep:
            raise EcsError("ERR empty_reply")
        return rep

    def _ok(self, line):
        rep = self.cmd(line)
        if not rep.startswith("OK"):
            raise EcsError(rep)
        return rep[2:].strip()

    def _need(self):
        if self._hid is None:
            raise EcsError("ERR no_handle(call open first)")

    def open(self, machine=""):
        """空字符串 → OPEN MOCK 并 START；DEFAULT/FILE 或 JSON 路径只 OPEN（对应 ecs_open）。"""
        if not machine:
            rep = self._ok("OPEN MOCK")
        elif str(machine).upper() in ("DEFAULT", "FILE"):
            rep = self._ok("OPEN DEFAULT")
        else:
            with open(machine, "rb") as f:
                data = f.read()
            self._f.write("OPEN\n")
            self._f.flush()
            self._s.sendall(data)
            rep = self._f.readline().strip()
            if not rep.startswith("OK"):
                raise EcsError(rep or "ERR empty_reply")
            rep = rep[2:].strip()
        self._hid = int(rep)
        if not machine:
            self.start()
        return self._hid

    def start(self):
        """ecs_start：真机可能等从站进 OP 数十秒。"""
        self._need()
        old_to = self._s.gettimeout()
        try:
            self._s.settimeout(50.0)
            self._ok(f"START {self._hid}")
        finally:
            self._s.settimeout(old_to)

    def stop(self):
        """STOP 实时任务，TCP 和句柄还在。"""
        self._need()
        self._ok(f"STOP {self._hid}")

    def enable(self):
        """使能，并等到驱动器真正进入使能、再留一小段稳定时间。

        ENABLE 刚返回就发 MOVE_LINE，这条直线会被 enable 内部的位姿同步吞掉
        （Mock 实测 6~8/10 次不动，留 ≥5 ms 即全部正常）；真机驱动器从合闸到运行使能也需要时间。
        """
        self._need()
        self._ok(f"ENABLE {self._hid}")
        self._cart_stale = False
        self._settle_enabled()

    def _settle_enabled(self, timeout_s=3.0):
        t0 = time.time()
        while time.time() - t0 < timeout_s:
            try:
                if int(self.snapshot().get("flags", 0)) & 1:
                    break
            except Exception:
                break
            time.sleep(0.02)
        time.sleep(0.1)

    def disable(self):
        self._need()
        self._ok(f"DISABLE {self._hid}")

    def estop(self):
        """急停：下发网关 ESTOP，立即停住所有运动（含插补），驱动器禁能、进入故障。
        恢复：clear_fault() 后再 enable()。

        旧实现发 JOG/MOVE 序列来"模拟"急停，插补进行中会被 SDK 拒绝或忽略，停不下来。
        """
        self._need()
        self._ok(f"ESTOP {self._hid}")
        self._cart_stale = True
        self._lookahead = False
        self._expect_end = None

    def clear_fault(self):
        self._need()
        self._ok(f"CLEAR_FAULT {self._hid}")

    def home(self):
        self._need()
        self._cart_stale = True
        self._expect_end = None
        self._ok(f"HOME {self._hid}")

    def axis_info(self, axis):
        """返回 (unit, lead)。unit 为 'rad' 或 'mm'。"""
        self._need()
        parts = self._ok(f"AXIS_INFO {self._hid} {int(axis)}").split()
        if len(parts) < 2:
            raise EcsError("ERR bad_axis_info " + " ".join(parts))
        return parts[0], float(parts[1])

    def set_limits(self, axis, vmax, amax, jerk):
        self._need()
        self._ok(
            f"SET_LIMITS {self._hid} {int(axis)} {_num(vmax)} {_num(amax)} {_num(jerk)}"
        )

    def get_limits(self, axis):
        """返回 (vmax, amax, jerk)。"""
        self._need()
        parts = self._ok(f"GET_LIMITS {self._hid} {int(axis)}").split()
        if len(parts) < 3:
            raise EcsError("ERR bad_limits " + " ".join(parts))
        return tuple(float(x) for x in parts[:3])

    def move_abs(self, axis, position):
        self._need()
        self._cart_stale = True
        self._expect_end = None
        self._ok(f"MOVE_ABS {self._hid} {int(axis)} {_num(position)}")

    def move_rel(self, axis, delta):
        self._need()
        self._cart_stale = True
        self._expect_end = None
        self._ok(f"MOVE_REL {self._hid} {int(axis)} {_num(delta)}")

    def move_joints(self, positions):
        self._need()
        self._cart_stale = True
        self._expect_end = None
        nums = " ".join(_num(p) for p in positions)
        self._ok(f"MOVE_JOINTS {self._hid} {nums}")

    def move_line(self, start, end, vmax=50.0, amax=200.0):
        """start 和 end 各 6 个数：x y z 毫米，a b c 度。

        注意：SDK 不读当前位置，start 必须自己给对；起点与当前位置不一致时，
        指令会一拍跳到起点，驱动器以最大能力追赶。想"从当前位置出发"请用 line_to / line_by。
        """
        self._need()
        self._sync_cart()
        self._ok(
            f"MOVE_LINE {self._hid} {_pose6(start, 'move_line')} "
            f"{_pose6(end, 'move_line')} {_num(vmax)} {_num(amax)}"
        )
        self._expect_end = [float(v) for v in list(end)[:3]]

    def move_cart(self, start, end, vmax=50.0, amax=200.0):
        """与 move_line 相同的直线指令，走 MOVE_CART。"""
        self._need()
        self._sync_cart()
        self._ok(
            f"MOVE_CART {self._hid} {_pose6(start, 'move_cart')} "
            f"{_pose6(end, 'move_cart')} {_num(vmax)} {_num(amax)}"
        )
        self._expect_end = [float(v) for v in list(end)[:3]]

    def wait_idle(self, timeout_ms=5000, tol_rad=None):
        """等运动结束（在网关 WAIT_IDLE 之上多做两件事）。

        网关 WAIT_IDLE 本身没有问题（直线、单轴各测过上百次，没有提前返回）。这里额外保证：
          · 运动中控制器进入故障时，立刻抛 EcsError，而不是干等到超时（流程默认超时 60 s）；
          · 最近一条是直线时，再确认指令位置确实到达了它的终点，且连续两次空闲才算到位。
        """
        self._need()
        deadline = time.time() + max(timeout_ms, 1) / 1000.0
        self._wait_idle_raw(timeout_ms, tol_rad)
        expect = self._expect_end
        stable = 0
        while True:
            s = self.snapshot()
            fl = int(s.get("flags", 0))
            if (fl & 2) or int(s.get("state", 0)) == 5:
                self._expect_end = None
                raise EcsError("ERR FAULT 运动中控制器进入故障（先 clear_fault 再 enable）")
            idle = int(s.get("state", 0)) == 0 and not (fl & 16)
            arrived = True
            if expect is not None:
                p = self._cart_from(s)
                arrived = max(abs(p[i] - expect[i]) for i in range(3)) < 0.01
            if idle and arrived:
                stable += 1
                if stable >= 2:  # 连续两次都到位，避开"刚好空闲一拍"
                    break
            else:
                stable = 0
            if time.time() > deadline:
                raise EcsError("ERR -1 TIMEOUT wait_idle")
            time.sleep(0.01)
        self._expect_end = None

    def _wait_idle_raw(self, timeout_ms=5000, tol_rad=None):
        """网关 WAIT_IDLE 原样调用。注意：MOVE_LINE 刚入队时它会立刻返回，见 wait_idle。"""
        self._need()
        old_to = self._s.gettimeout()
        try:
            self._s.settimeout(max(timeout_ms / 1000.0 + 5.0, 5.0))
            if tol_rad is None:
                self._ok(f"WAIT_IDLE {self._hid} {int(timeout_ms)}")
            else:
                self._ok(f"WAIT_IDLE {self._hid} {int(timeout_ms)} {_num(tol_rad)}")
        finally:
            self._s.settimeout(old_to)

    def jog_axis(self, axis, velocity):
        self._need()
        self._cart_stale = True
        self._expect_end = None
        self._ok(f"JOG_AXIS {self._hid} {int(axis)} {_num(velocity)}")

    def jog_cart(self, vx, vy, vz, va=0.0, vb=0.0, vc=0.0):
        """线速度 mm/s，角速度 deg/s。全 0 停下。"""
        self._need()
        self._ok(
            f"JOG_CART {self._hid} {_num(vx)} {_num(vy)} {_num(vz)} "
            f"{_num(va)} {_num(vb)} {_num(vc)}"
        )

    def set_lookahead(self, enable, blend_mm=0.0):
        self._need()
        self._lookahead = bool(enable)
        self._ok(f"SET_LOOKAHEAD {self._hid} {1 if enable else 0} {_num(blend_mm)}")

    def path_end(self):
        self._need()
        self._ok(f"PATH_END {self._hid}")

    def snapshot(self):
        self._need()
        return json.loads(self._ok(f"SNAPSHOT {self._hid}"))

    def positions(self):
        return self.snapshot()["joints"]

    # ------------------------------------------------------------------
    # 以下是 EtCATapp 在 SDK 之上加的便利方法（流程图生成的代码用到它们）
    # ------------------------------------------------------------------
    def ensure_started(self):
        """保证实时任务已启动。

        open(机型文件) 只做 OPEN，不 START（只有 Mock 才自动启动）。GUI 运行脚本前会
        释放网关，脚本里新 open 出的句柄没有 RT：此时命令会返回 OK 但机器不动，
        wait_idle 超时。所以脚本开头应调用一次。
        """
        self._need()
        if not (int(self.snapshot().get("flags", 0)) & 8):
            self.start()

    def trace(self, node_id):
        """流程图运行时的节点追踪（界面据此高亮当前节点）。"""
        print("@@NODE:%s" % node_id, flush=True)

    def pos(self, axis):
        """某轴反馈位置（轴单位）。"""
        return float(self.snapshot()["joints"][int(axis)])

    def enabled(self):
        return bool(int(self.snapshot().get("flags", 0)) & 1)

    def cart_pos(self):
        """当前笛卡尔位置 [x, y, z]（mm）。

        不直接用 snapshot.xyz：它取自笛卡尔控制器的内部位姿，单轴/关节运动后会过期。
        XYZ 直角平台（全是 mm 轴、不超过 3 根）TCP 就是关节本身，用关节指令值。
        """
        return self._cart_from(self.snapshot())

    @staticmethod
    def _cart_from(s):
        units = s.get("units") or []
        j = list(s.get("target") or s.get("joints") or [])
        if units and len(units) <= 3 and all(u == "mm" for u in units):
            j = (j + [0.0, 0.0, 0.0])[:3]
            return [float(v) for v in j]
        return [float(v) for v in (list(s.get("xyz") or [0.0, 0.0, 0.0]) + [0.0, 0.0, 0.0])[:3]]

    def _sync_cart(self):
        """规避 SDK 缺陷（SDK 未改动）：笛卡尔直线跑过之后，若又做了轴级运动
        （jog_axis / move_abs / move_rel / move_joints / home），控制器内部位姿过期，
        下一条 MOVE_LINE 会被判"跟随误差超限"而无提示进入故障。
        已使能时重发 ENABLE 会让它重新同步，且不改变使能状态（Mock 上验证过；
        真机请在安全条件下确认）。SDK 修复后可删除。设环境变量 ETCAPP_NO_RESYNC=1 可关闭。
        """
        if self._lookahead or not self._cart_stale:
            return
        self._cart_stale = False
        if os.environ.get("ETCAPP_NO_RESYNC"):
            return
        try:
            self.wait_idle(10000)  # 先等在途的轴级运动结束，避免打断它
        except EcsError:
            pass
        self._ok(f"ENABLE {self._hid}")
        self._settle_enabled()  # 重同步后必须等稳定再发直线，否则这条直线会被吞

    def line_to(self, end_xyz, vmax=50.0, amax=200.0):
        """从当前位置直线走到 end_xyz（[x, y, z] mm）。起点自动取当前位置，没有起点跳变。"""
        self._need()
        self._sync_cart()
        e = [float(v) for v in end_xyz][:3]
        self.move_line(self.cart_pos() + [0.0, 0.0, 0.0], e + [0.0, 0.0, 0.0], vmax, amax)

    def line_by(self, delta_xyz, vmax=50.0, amax=200.0):
        """从当前位置沿增量 [dx, dy, dz]（mm）走直线。"""
        self._need()
        self._sync_cart()
        s = self.cart_pos()
        d = [float(v) for v in delta_xyz][:3]
        self.move_line(s + [0.0, 0.0, 0.0], [s[i] + d[i] for i in range(3)] + [0.0, 0.0, 0.0], vmax, amax)

    def path_begin(self, blend_mm=2.0):
        """开始连续轨迹：后面的 path_line 先排队，path_run() 时才开始走，拐角按 blend_mm 平滑。"""
        self._need()
        self._sync_cart()
        self._path_pos = self.cart_pos()
        self.set_lookahead(True, blend_mm)

    def path_line(self, end_xyz, vmax=50.0, amax=200.0, relative=False):
        """连续轨迹里的一段直线：起点自动接上一段的终点。"""
        if self._path_pos is None:
            raise EcsError("ERR path_line 必须在 path_begin() 之后")
        e = [float(v) for v in end_xyz][:3]
        if relative:
            e = [self._path_pos[i] + e[i] for i in range(3)]
        self.move_line(self._path_pos + [0.0, 0.0, 0.0], e + [0.0, 0.0, 0.0], vmax, amax)
        self._path_pos = e

    def path_run(self, timeout_ms=60000):
        """结束连续轨迹：开始走并等待走完，然后关闭前瞻。"""
        self.path_end()
        try:
            self.wait_idle(timeout_ms)
        finally:
            self.set_lookahead(False, 0.0)
            self._path_pos = None

    def wait_until(self, cond, timeout_s=30.0, poll_s=0.05):
        """轮询等待 cond() 为真；超时抛 EcsError。cond 里可以用 r.pos(0) 等。"""
        t0 = time.time()
        while True:
            if cond():
                return
            if time.time() - t0 > timeout_s:
                raise EcsError("ERR TIMEOUT wait_until(%.1fs)" % timeout_s)
            time.sleep(poll_s)

    def debug_limits(self):
        """所有轴降到安全的调试限幅（只降不升）：平移轴 100 mm/s、500 mm/s²、5000 mm/s³；
        旋转轴 1 rad/s、5 rad/s²、50 rad/s³。"""
        self._need()
        n = len(self.snapshot().get("joints") or [])
        for i in range(n):
            unit, _ = self.axis_info(i)
            dv, da, dj = (1.0, 5.0, 50.0) if unit == "rad" else (100.0, 500.0, 5000.0)
            v, a, j = self.get_limits(i)
            self.set_limits(i, min(v, dv) if v > 0 else dv,
                            min(a, da) if a > 0 else da,
                            min(j, dj) if j > 0 else dj)
