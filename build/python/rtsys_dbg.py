#!/usr/bin/env python3
"""RTSys 脚本调试器：在被调试脚本进程内运行，用 sys.settrace 实现断点/单步。

协议（全部走 stdio，行分隔）：
  下行（RTSys → 本进程，stdin）：{"cmd": "breaks", "lines": [3, 7]}
      {"cmd": "go"} / {"cmd": "pause"} / {"cmd": "step"} / {"cmd": "stack"}
  上行（本进程 → RTSys，stdout @@RTSYS: 前缀）：
      {"ev": "stopped", "file": path, "line": n, "why": "break|step|pause"}
      {"ev": "vars", "vars": {"name": repr, ...}}
      {"ev": "stdout", "text": "..."}   # 用户 print 透传
      {"ev": "done", "code": 0} / {"ev": "error", "text": "..."}

用法：python3 -u rtsys_dbg.py <用户脚本> [脚本参数...]
注入的 controller_py 猴补由 RTSys 在用户脚本头部完成（见主窗口 bootstrap）。
"""
import json
import os
import runpy
import sys
import threading
import traceback

USER_FILE = sys.argv[1] if len(sys.argv) > 1 else None
USER_ARGV = sys.argv[1:]

_REAL_OUT = sys.stdout          # 协议专用，不能被 _Tee 包
_state_lock = threading.Lock()
_breaks = set()          # 用户脚本行号（1-based）
_mode = "go"             # go | step | pause
_stop_event = threading.Event()
_frame = None


def _emit(obj):
    _REAL_OUT.write("@@RTSYS:" + json.dumps(obj, ensure_ascii=False) + "\n")
    _REAL_OUT.flush()


def _safe_repr(v, limit=120):
    try:
        r = repr(v)
    except Exception as e:
        r = f"<repr-error {e}>"
    return r if len(r) <= limit else r[:limit] + "..."


def _send_vars(frame):
    try:
        names = [k for k in frame.f_locals.keys() if not k.startswith("__")]
        # Robot 等大对象只给类型，避免刷屏
        d = {}
        for k in names[:64]:
            v = frame.f_locals[k]
            r = _safe_repr(v)
            if len(r) > 60 and not isinstance(v, (int, float, str, bool, list, tuple, dict)):
                r = f"<{type(v).__name__}>"
            d[k] = r
        _emit({"ev": "vars", "vars": d})
    except Exception:
        pass


def _tracer(frame, event, arg):
    global _mode, _frame
    if frame.f_code.co_filename != USER_FILE:
        return None
    if event == "call":
        return _tracer
    if event != "line":
        return _tracer
    with _state_lock:
        mode = _mode
    hit = frame.f_lineno in _breaks
    if mode == "go" and not hit:
        return _tracer
    _frame = frame
    _emit({"ev": "stopped", "file": USER_FILE,
           "line": frame.f_lineno,
           "why": "break" if hit else mode})
    _send_vars(frame)
    _stop_event.clear()
    while True:
        _stop_event.wait(0.05)
        with _state_lock:
            mode = _mode
        if mode in ("go", "step"):
            if mode == "step":
                with _state_lock:
                    _mode = "pause"
            return _tracer


def _cmd_loop():
    global _mode
    for raw in sys.stdin:
        try:
            msg = json.loads(raw.strip())
        except Exception:
            continue
        c = msg.get("cmd")
        with _state_lock:
            if c == "breaks":
                _breaks.clear()
                _breaks.update(int(x) for x in msg.get("lines", []))
            elif c == "go":
                _mode = "go"
            elif c == "pause":
                _mode = "pause"
            elif c == "step":
                _mode = "step"
        _stop_event.set()


class _Tee:
    """用户 print 透传为事件，同时保留原 stdout（调试器行混入会污染协议）。"""

    def __init__(self, real):
        self._real = real
        self._buf = ""

    def write(self, s):
        self._buf += s
        while "\n" in self._buf:
            line, self._buf = self._buf.split("\n", 1)
            _emit({"ev": "stdout", "text": line})

    def flush(self):
        if self._buf:
            _emit({"ev": "stdout", "text": self._buf})
            self._buf = ""

    def __getattr__(self, n):
        return getattr(self._real, n)


def main():
    if not USER_FILE or not os.path.exists(USER_FILE):
        _emit({"ev": "error", "text": "脚本文件不存在"})
        return 2
    threading.Thread(target=_cmd_loop, daemon=True).start()
    sys.argv = USER_ARGV
    sys.stdout = _Tee(sys.stdout)
    sys.settrace(_tracer)
    try:
        runpy.run_path(USER_FILE, run_name="__main__")
        code = 0
    except SystemExit as e:
        code = e.code if isinstance(e.code, int) else 0
    except BaseException:
        _emit({"ev": "error", "text": traceback.format_exc(limit=8)[-2000:]})
        code = 1
    finally:
        sys.settrace(None)
    _emit({"ev": "done", "code": code})
    return code


if __name__ == "__main__":
    sys.exit(main())
