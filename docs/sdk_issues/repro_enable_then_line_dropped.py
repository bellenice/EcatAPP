"""复现：ENABLE 之后立刻发 MOVE_LINE，这条直线会被吞掉（本脚本只读使用 SDK，不修改它）。

需要网关在跑：controller_ecs_gateway --port 5599   （环境变量 ECS_PORT 可改端口）

现象：ENABLE 刚返回就发 MOVE_LINE，命令返回 OK，但机器不动、也没有故障（Mock 实测 6~8/10 次）。
      ENABLE 后留 ≥5 ms 再发，就全部正常。
推测原因：ENABLE 内部会做位姿同步（syncPoseFromFeedback）并重置规划器，把刚入队的直线冲掉。
应用侧规避：python/robot_gateway.py 的 enable() 与 _sync_cart() 在 ENABLE 之后等待稳定。
"""
import os
import sys
import time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "python"))
from robot_gateway import Robot  # noqa: E402

MACHINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests", "ui_harness", "xyz_mock_3axis.json")
PORT = int(os.environ.get("ECS_PORT", "5599"))

r = Robot("127.0.0.1", PORT)
r.connect()
r.open(MACHINE)
r.ensure_started()
r.enable()
r.debug_limits()
h = r._hid

print("ENABLE 之后等 d 秒再发 MOVE_LINE（4 mm），每档 10 次，统计「直线没走」的次数：")
for d in (0.0, 0.005, 0.02, 0.1):
    miss = 0
    for k in range(10):
        p = r.cart_pos()
        r._ok(f"ENABLE {h}")
        if d:
            time.sleep(d)
        r._ok(f"MOVE_LINE {h} {p[0]} {p[1]} {p[2]} 0 0 0 {p[0] + 4 * (-1) ** k} {p[1]} {p[2]} 0 0 0 50 200")
        time.sleep(0.45)
        if abs(float(r.snapshot()["joints"][0]) - p[0]) < 1.0:
            miss += 1
        time.sleep(0.1)
    print("  d=%5.0f ms : 没走 %d/10" % (d * 1000, miss))
r.close()
