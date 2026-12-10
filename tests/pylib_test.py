"""Python 库对 Mock 网关的回归测试。先启动 controller_ecs_gateway --port 5599，再 python3 pylib_test.py"""
import sys, time, os
import os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'python'))
from robot_gateway import Robot, EcsError
MACH=os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ui_harness', 'xyz_mock_3axis.json')
fails=0
def check(ok,msg):
    global fails
    print(('PASS  ' if ok else 'FAIL  ')+msg); fails+= (not ok)
r=Robot('127.0.0.1',int(os.environ.get('ECS_PORT','5599'))); r.connect(); r.open(MACH)   # 与 GUI 运行脚本一致：只 OPEN，不 START
check(not (r.snapshot()['flags']&8), 'open(机型文件)后 RT 未启动（复现问题前提）')
r.ensure_started(); r.enable()
check(bool(r.snapshot()['flags']&8) and r.enabled(), 'ensure_started + enable 后 RT 运行且已使能')
r.debug_limits(); check(r.get_limits(0)==(100.0,500.0,5000.0), 'debug_limits -> 100/500/5000')
def at(x,y,tag):
    ok=abs(r.pos(0)-x)<0.02 and abs(r.pos(1)-y)<0.02 and r.snapshot()['state']==0
    check(ok,'%-38s X=%.2f Y=%.2f state=%d'%(tag,r.pos(0),r.pos(1),r.snapshot()['state']))
r.line_to([10,0,0],50,200); r.wait_idle(20000); at(10,0,'line_to([10,0,0]) + wait_idle')
r.move_abs(0,30); r.wait_idle(20000); at(30,0,'move_abs(0,30)  [轴级]')
r.line_to([60,20,0],50,200); r.wait_idle(20000); at(60,20,'line_to 紧跟轴级运动（旧版会故障）')
r.jog_axis(1,10); time.sleep(0.4); r.jog_axis(1,0); r.wait_idle(5000)
y=r.pos(1); r.line_by([-20,0,0],50,200); r.wait_idle(20000); at(40,y,'jog 之后 line_by([-20,0,0])')
r.move_rel(1,5); r.wait_idle(20000)
r.path_begin(2.0); r.path_line([0,0,0],50,200); r.path_line([30,0,0],50,200); r.path_line([30,30,0],50,200); r.path_run(); at(30,30,'path 3 段 -> (30,30)')
r.move_abs(0,0); r.wait_idle(20000); r.line_to([20,0,0],50,200); r.wait_idle(20000); at(20,0,'abs 之后再 line_to([20,0,0])')
# 可靠 wait_idle：直线 + wait_idle 连发 12 次不丢
bad=0
for k in range(12):
    p=r.cart_pos(); r.line_by([4,0,0],50,200); r.wait_idle(20000)
    if abs(r.cart_pos()[0]-(p[0]+4))>0.02: bad+=1
check(bad==0, 'line_by + wait_idle 连发 12 次，未到位 %d 次（旧版 12/12）'%bad)
# 故障时 wait_idle 报错而不是干等
r.line_to([300,30,0],50,200); time.sleep(0.5); r.estop()
a=r.pos(0); time.sleep(0.4); check(abs(r.pos(0)-a)<0.01, 'estop 立即停住（之后 0.4s 位移 %.3f）'%(r.pos(0)-a))
try: r.wait_idle(3000); check(False,'故障后 wait_idle 应抛异常')
except EcsError as e: check('FAULT' in str(e) or 'TIMEOUT' in str(e), 'estop 后 wait_idle 抛出: '+str(e)[:40])
yk=r.pos(1); r.clear_fault(); r.enable(); r.move_abs(0,0); r.wait_idle(20000); at(0,yk,'clear_fault+enable 后可继续')
check(abs(r.pos(0)-0)<0.02,'恢复后运动正常')
r.close(); print('\n%d FAIL'%fails); sys.exit(1 if fails else 0)
