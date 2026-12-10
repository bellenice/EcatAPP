import os
import sys, time, json
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'python'))
from robot_gateway import Robot
def snap(r): return json.loads(r.cmd(f"SNAPSHOT {r._hid}")[3:])
def tryline(r,label):
    h=r._hid; s=snap(r); x=s['target'][0]
    rep=r.cmd(f"MOVE_LINE {h} {x} 0 0 0 0 0 {x+30} 0 0 0 0 0 50 200")
    time.sleep(0.8); s2=snap(r)
    print('  %-46s -> %s  state=%d moved=%.1f'%(label, rep[:12], s2['state'], s2['target'][0]-x))
def session(fn, prior=True):
    with Robot('127.0.0.1',int(os.environ.get('ECS_PORT','5599'))) as r:
        r.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tests', 'ui_harness', 'xyz_mock_3axis.json')); r.start(); r.enable(); time.sleep(0.3)
        if prior:
            x=snap(r)['target'][0]; r._ok(f"MOVE_LINE {r._hid} {x} 0 0 0 0 0 {x+10} 0 0 0 0 0 50 200"); time.sleep(1.5)
        fn(r, r._hid)
    time.sleep(1.0)
def jog_axis(r,h,wait):
    r._ok(f"JOG_AXIS {h} 0 20"); time.sleep(0.5); r._ok(f"JOG_AXIS {h} 0 0"); time.sleep(wait)
print('--- 以下每个会话都先跑过一条直线 ---');print('V1 JOG_AXIS 后直接 MOVE_LINE');          session(lambda r,h:(jog_axis(r,h,0.4), tryline(r,'jog→line (0.4s)')))
print('V0 对照：没跑过直线，直接 jog→line');session(lambda r,h:(jog_axis(r,h,0.4), tryline(r,'jog→line, 无前序直线')), prior=False)
print('V2 JOG_AXIS 后等 3 s');                  session(lambda r,h:(jog_axis(r,h,3.0), tryline(r,'jog→wait3s→line')))
print('V3 MOVE_REL 后 MOVE_LINE');              session(lambda r,h:(r._ok(f"MOVE_REL {h} 0 5"), time.sleep(1.0), tryline(r,'move_rel→line')))
print('V4 MOVE_ABS 后 MOVE_LINE');              session(lambda r,h:(r._ok(f"MOVE_ABS {h} 0 25"), time.sleep(1.5), tryline(r,'move_abs→line')))
print('V5 JOG_CART 后 MOVE_LINE');              session(lambda r,h:(r._ok(f"JOG_CART {h} 20 0 0 0 0 0"), time.sleep(0.5), r._ok(f"JOG_CART {h} 0 0 0 0 0 0"), time.sleep(0.5), tryline(r,'jog_cart→line')))
def v6(r,h):
    jog_axis(r,h,0.4); r._ok(f"MOVE_ABS {h} 0 {snap(r)['target'][0]}"); time.sleep(0.8); tryline(r,'jog→move_abs(same pos)→line')
print('V6 规避：JOG_AXIS → MOVE_ABS 到当前位置 → MOVE_LINE'); session(v6)
def v7(r,h):
    jog_axis(r,h,0.4); r._ok(f"MOVE_LINE {h} 0 0 0 0 0 0 0 0 0 0 0 0 1 1") if False else None
    tryline(r,'jog→line ①'); r._ok(f"CLEAR_FAULT {h}"); r._ok(f"ENABLE {h}"); time.sleep(0.4); tryline(r,'  …清故障+使能后再 line ②')
print('V7 故障后恢复');                         session(v7)
