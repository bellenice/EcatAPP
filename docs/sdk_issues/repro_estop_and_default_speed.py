import os
import sys, time, json
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'python'))
from robot_gateway import Robot, EcsError
def snap(r): return json.loads(r.cmd(f"SNAPSHOT {r._hid}")[3:])
def pos(r): s=snap(r); return [round(v,2) for v in s['joints']], s['state'], s['flags']

with Robot('127.0.0.1',int(os.environ.get('ECS_PORT','5599'))) as r:
    r.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tests', 'ui_harness', 'xyz_mock_3axis.json')); r.start(); r.enable(); time.sleep(0.3)
    h=r._hid
    # ---------- C: line from *current target* -> no jump
    s=snap(r); st=s['target'][:]
    print('C) start = current target', st[:2])
    r._ok(f"MOVE_LINE {h} {st[0]} {st[1]} {st[2]} 0 0 0 {st[0]+10} {st[1]} {st[2]} 0 0 0 50 200")
    prev=None; mx=0; t0=time.time()
    while time.time()-t0<1.0:
        s=snap(r); t=time.time()
        if prev: mx=max(mx,abs(s['target'][0]-prev[1])/(t-prev[0]))
        prev=(t,s['target'][0]); time.sleep(0.01)
    print('   peak target speed = %.1f mm/s (requested 50)'%mx)
    time.sleep(0.5)

    # ---------- D: app-style "急停" during a long line
    s=snap(r); st=s['target'][:]
    r._ok(f"MOVE_LINE {h} {st[0]} {st[1]} {st[2]} 0 0 0 {st[0]+200} {st[1]} {st[2]} 0 0 0 50 200")
    time.sleep(0.8)
    print('D) running line; state/flags before:', pos(r))
    print('   app-estop sequence:')
    for line in [f"PATH_END {h}", f"JOG_CART {h} 0 0 0 0 0 0"]+[f"JOG_AXIS {h} {i} 0" for i in range(3)]:
        print('    ', line.split()[0], '->', r.cmd(line))
    s=snap(r); hold=' '.join(str(v) for v in s['target'])
    print('     MOVE_JOINTS(hold) ->', r.cmd(f"MOVE_JOINTS {h} {hold}"))
    a=snap(r)['joints'][0]; time.sleep(0.6); b=snap(r)['joints'][0]
    print('   X moved %.1f mm in the 0.6 s AFTER app-estop  (still moving = not stopped)'%(b-a), pos(r))
    print('   now real ESTOP ->', r.cmd(f"ESTOP {h}"))
    a=snap(r)['joints'][0]; time.sleep(0.6); b=snap(r)['joints'][0]
    print('   X moved %.2f mm in the 0.6 s after ESTOP'%(b-a), pos(r))
    print('   LASTERR', r.cmd(f"LASTERR {h}"))
    print('   CLEAR_FAULT', r.cmd(f"CLEAR_FAULT {h}")); time.sleep(0.2)
    print('   ENABLE', r.cmd(f"ENABLE {h}")); time.sleep(0.3); print('   after:', pos(r))

    # ---------- F: jog accel
    print('F) JOG_AXIS 0 +100 mm/s : velocity ramp')
    r._ok(f"JOG_AXIS {h} 0 100")
    prev=None; rows=[]
    t0=time.time()
    while time.time()-t0<0.3:
        s=snap(r); t=time.time()
        if prev: rows.append((round(t-t0,3), round((s['target'][0]-prev[1])/(t-prev[0]),1)))
        prev=(t,s['target'][0]); time.sleep(0.02)
    print('   ', rows[:6])
    r._ok(f"JOG_AXIS {h} 0 0")
