// 图形化编程页 UI 自动化（offscreen）：驱动真实控件，对着 Mock 网关验证。
// 用法：先启动 controller_ecs_gateway --port 5599，再运行本程序。
//   ETC_MACHINE=<xyz_mock_3axis.json> ETC_PORT=5599 QT_QPA_PLATFORM=offscreen ./flow_test
#include "core/robot_session.h"
#include "core/script_runner.h"
#include "mainwindow.h"
#include "widgets/flowcanvas.h"
#include "widgets/flowmodel.h"
#include "widgets/flowprops.h"
#include "widgets/visualpage.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QLineEdit>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPushButton>
#include <QTabWidget>
#include <QTest>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <cstdio>

using flow::Node;
using namespace etcapp;

static int fails = 0, passes = 0;
static void check(bool ok, const QString &what)
{
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what.toUtf8().constData());
    ok ? ++passes : ++fails;
}
static void section(const char *s) { std::printf("---- %s\n", s); }

static MainWindow *W;
static VisualPage *V;
static FlowCanvas *C;
static RobotSession *S;
static ScriptRunner *R;
static QStringList logs, entered;
static QString machine;
static int port = 5599;

template <class F> static bool waitFor(F f, int ms = 20000)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        if (f())
            return true;
        QTest::qWait(40);
    }
    return f();
}

static void mouse(QEvent::Type type, const QPoint &p, Qt::MouseButton b, Qt::MouseButtons held)
{
    QMouseEvent e(type, p, C->mapToGlobal(p), b, held, Qt::NoModifier);
    QApplication::sendEvent(C, &e);
}

// 自动关掉模态提示框（运行前校验失败会弹窗）
static QString lastDialog;
static void autoDismiss()
{
    auto *t = new QTimer;
    t->setInterval(60);
    QObject::connect(t, &QTimer::timeout, [t] {
        if (auto *mb = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            lastDialog = mb->text();
            mb->accept();
        }
    });
    t->start();
    QTimer::singleShot(30000, t, [t] { t->stop(); t->deleteLater(); });
}

static bool setupSession(bool startRt)
{
    S->disconnectGateway();
    QElapsedTimer t;
    t.start();
    bool ok = false;
    while (t.elapsed() < 8000 && !ok) {
        QTest::qWait(150);
        ok = S->connectGateway(QStringLiteral("127.0.0.1"), quint16(port));
    }
    if (!ok)
        return false;
    ok = S->openMachine(RobotSession::OpenMode::MachineFile, machine, false);
    if (ok && startRt) {
        S->startRt();
        S->enable();
    }
    QTest::qWait(500);
    return ok;
}

static bool runAndWait(int timeoutMs = 60000)
{
    logs.clear();
    entered.clear();
    lastDialog.clear();
    V->runFlow();
    if (!waitFor([] { return V->runState() != 0 || !logs.isEmpty(); }, 8000)) {
        std::printf("   [diag] 没有启动：dialog='%s' runner=%d state=%d nodes=%d\n", lastDialog.toUtf8().constData(),
                    int(R->isRunning()), V->runState(), V->program()->nodeCount());
        return false;
    }
    const bool done = waitFor([] { return V->runState() == 0; }, timeoutMs);
    QTest::qWait(300);
    return done;
}

static bool logHas(const QString &s)
{
    for (const QString &l : logs)
        if (l.contains(s))
            return true;
    return false;
}

static bool part(char c)
{
    const QByteArray p = qgetenv("ETC_PART");
    return p.isEmpty() || p.contains(c);
}

static Node *nth(int i) { return V->program()->flatten().value(i); }

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    QApplication a(argc, argv);
    QFile f(QStringLiteral(":/styles/app.qss"));
    if (f.open(QFile::ReadOnly | QFile::Text))
        a.setStyleSheet(QTextStream(&f).readAll());
    machine = qEnvironmentVariable("ETC_MACHINE", QStringLiteral("xyz_mock_3axis.json"));
    if (qEnvironmentVariableIsSet("ETC_PORT"))
        port = qEnvironmentVariableIntValue("ETC_PORT");

    MainWindow w;
    W = &w;
    w.resize(1560, 940);
    w.show();
    QTest::qWait(300);
    S = w.findChild<RobotSession *>();
    if (S)
        S->setCallsBlocking(true);
    R = w.findChild<ScriptRunner *>();
    V = w.findChild<VisualPage *>();
    C = V->canvas();
    QObject::connect(R, &ScriptRunner::logMessage, [](const QString &l) { logs << l; });
    QObject::connect(R, &ScriptRunner::nodeEntered, [](const QString &l) { entered << l; });
    auto *tabs = w.findChild<QTabWidget *>(QStringLiteral("centerTabs"));
    tabs->setCurrentWidget(V);
    QTest::qWait(300);
    autoDismiss();
    flow::Program *P = V->program();
    auto add = [&](const char *kind, std::initializer_list<std::pair<const char *, const char *>> ps) {
        Node *n = C->insertKind(P->root(), 0, P->root()->body[0].size(), QLatin1String(kind));
        for (auto &kv : ps)
            n->set(QLatin1String(kv.first), QLatin1String(kv.second));
        return n;
    };

    // ======================================================== 编辑
    if (part('a')) {
    section("1 编辑：插入 / 撤销 / 重做 / 拖动排序 / 调色板拖入");
    w.grab().save(QStringLiteral("shot_01_empty.png"));
    check(P->nodeCount() == 0 && V->statusText().contains(QStringLiteral("0 个积木")), "初始为空流程");
    C->insertKind(P->root(), 0, 0, QStringLiteral("Enable"));
    C->insertKind(P->root(), 0, 1, QStringLiteral("Delay"));
    C->insertKind(P->root(), 0, 2, QStringLiteral("Comment"));
    check(P->nodeCount() == 3 && nth(0)->kind == QLatin1String("Enable"), "插入 3 个积木");
    V->undo();
    check(P->nodeCount() == 2, "撤销：剩 2 个");
    V->undo();
    V->redo();
    check(P->nodeCount() == 2, "撤销两次 + 重做一次：剩 2 个");
    V->redo();
    V->redo();
    check(P->nodeCount() == 3, "重做到底：3 个");

    // 鼠标拖动：把「注释」拖到最前面
    Node *cm = P->root()->body[0][2];
    const QPoint from = C->blockCenter(cm), to = C->slotPoint(P->root(), 0, 0);
    mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    for (int i = 1; i <= 8; ++i)
        mouse(QEvent::MouseMove, from + (to - from) * i / 8, Qt::NoButton, Qt::LeftButton);
    mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    check(P->root()->body[0][0]->kind == QLatin1String("Comment") && P->root()->body[0].size() == 3, "鼠标拖动：注释移到最前");
    V->undo();
    check(P->root()->body[0][2]->kind == QLatin1String("Comment"), "拖动可撤销");

    // 调色板拖入：模拟拖放事件，放到第一个 + 位置
    {
        auto *mime = new QMimeData;
        mime->setData(FlowCanvas::blockMime(), "MoveAbs");
        const QPoint at = C->slotPoint(P->root(), 0, 1);
        QDragEnterEvent de(at, Qt::CopyAction, mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(C, &de);
        QDragMoveEvent dm(at, Qt::CopyAction, mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(C, &dm);
        QDropEvent dr(QPointF(at), Qt::CopyAction, mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(C, &dr);
        delete mime;
    }
    check(P->root()->body[0].size() == 4 && P->root()->body[0][1]->kind == QLatin1String("MoveAbs"), "调色板拖入：插到指定位置");

    // 属性面板：选中 → 改参数（模拟键盘输入）
    C->setSelected(P->root()->body[0][1]);
    QTest::qWait(100);
    auto *props = V->findChild<FlowProps *>();
    QLineEdit *edit = nullptr;
    for (auto *le : props->findChildren<QLineEdit *>())
        if (le->isVisibleTo(props) && le->placeholderText() == QLatin1String("0"))
            edit = le;
    check(edit != nullptr, "属性面板出现「目标位置」输入框");
    if (edit) {
        edit->setFocus();
        edit->selectAll();
        QTest::keyClicks(edit, QStringLiteral("12.5"));
        QTest::keyClick(edit, Qt::Key_Return);
        check(P->root()->body[0][1]->get(QStringLiteral("pos")) == QLatin1String("12.5"), "输入框改动写入积木参数");
        V->undo();
        check(P->root()->body[0][1]->get(QStringLiteral("pos")) == QLatin1String("0"), "参数修改可撤销");
    }

    // 复制 / 粘贴 / 禁用 / 删除
    C->setSelected(P->root()->body[0][0]);
    C->copySelected();
    C->pasteAfterSelection();
    check(P->root()->body[0].size() == 5 && P->root()->body[0][1]->kind == QLatin1String("Enable"), "复制粘贴");
    C->toggleDisabled();
    check(P->root()->body[0][1]->disabled && V->program()->generate().code.contains(QStringLiteral("[已禁用]")), "禁用后不生成代码，仅留注释");
    C->deleteSelected();
    check(P->root()->body[0].size() == 4, "删除");

    // ======================================================== 校验与示例
    section("2 校验、示例、旧版格式");
    V->resetGraph();
    C->insertKind(P->root(), 0, 0, QStringLiteral("Break"));
    QTest::qWait(300);
    w.grab().save(QStringLiteral("shot_02_issue.png"));
    lastDialog.clear();
    V->runFlow();
    QTest::qWait(400);
    check(lastDialog.contains(QStringLiteral("跳出循环")) && V->runState() == 0, "有错误时拒绝运行并说明原因");
    V->resetGraph();
    for (int i = 0; i < flow::examples().size(); ++i) {
        V->loadExample(i);
        bool noErr = true;
        for (auto &is : P->generate().issues)
            noErr = noErr && is.level != flow::Issue::Error;
        check(noErr && P->nodeCount() > 3, QStringLiteral("示例「%1」可载入且无错误").arg(flow::examples()[i].title));
    }
    {
        const char *legacy = R"({"nodes":[{"id":"n1","kind":"Start","params":{}},{"id":"n2","kind":"Enable","params":{}},
           {"id":"n3","kind":"MoveAbs","params":{"axis":0,"pos":10}},{"id":"n4","kind":"End","params":{}}],
           "edges":[{"from":"n1","to":"n2","fromPort":"out"},{"from":"n2","to":"n3","fromPort":"out"},{"from":"n3","to":"n4","fromPort":"out"}]})";
        QString err;
        check(V->setGraphJson(QByteArray(legacy), &err) && P->nodeCount() == 2, "旧版连线格式自动转换");
    }

    }

    // ======================================================== 运行
    section("3 运行（对着 Mock 网关）");
    if (!part('b') && !part('c') && !part('d') && !part('e'))
        goto finish;
    check(setupSession(true), "连接 Mock 网关，打开机型，启动 RT 并使能");

    if (part('b')) {
    // 3.1 往返运动示例
    V->resetGraph();
    V->loadExample(0);
    C->setSelected(nullptr);
    check(runAndWait(), "示例「往返运动」运行结束");
    check(logHas(QStringLiteral("第 3 次往返完成")) && !logHas(QStringLiteral("[错误]")), "循环执行了 3 次，没有错误");
    int moveEntered = 0;
    for (const QString &id : entered)
        if (P->find(id) && P->find(id)->kind == QLatin1String("MoveAbs"))
            ++moveEntered;
    check(moveEntered == 6, QStringLiteral("节点追踪：6 次单轴运动 (实际 %1)").arg(moveEntered));
    check(entered.size() >= 8, QStringLiteral("节点追踪事件共 %1 个").arg(entered.size()));

    }
    if (part('c')) {
    // 3.2 点阵扫描：嵌套循环 + 直线 + 延时
    check(setupSession(true), "重新连接");
    V->resetGraph();
    V->loadExample(2);
    check(runAndWait(120000), "示例「点阵扫描」运行结束");
    int delays = 0;
    for (const QString &id : entered)
        if (P->find(id) && P->find(id)->kind == QLatin1String("Delay"))
            ++delays;
    check(delays == 12 && !logHas(QStringLiteral("[错误]")), QStringLiteral("嵌套循环 4×3：延时执行 %1 次").arg(delays));

    // 3.3 连续轨迹 + 位置回读：用 Print 把最终位置带回来
    check(setupSession(true), "重新连接");
    V->resetGraph();
    V->loadExample(1);
    C->insertKind(P->root(), 0, P->root()->body[0].size(), QStringLiteral("Print"));
    P->root()->body[0].last()->set(QStringLiteral("text"), QStringLiteral("POS {r.pos(0):.2f} {r.pos(1):.2f}"));
    check(runAndWait(120000), "示例「矩形轨迹」运行结束");
    check(logHas(QStringLiteral("POS 0.00 0.00")) && !logHas(QStringLiteral("[错误]")), "连续轨迹走完回到 (0,0)");

    }
    if (part('d')) {
    // 3.4 关键回归：RT 没启动时流程也能跑（这是「用不了」的根因之一）
    section("4 回归：GUI 只打开机型、没启动 RT");
    check(setupSession(false), "连接并打开机型，但不启动 RT");
    V->resetGraph();
    for (const char *k : {"Enable", "DebugLimits", "MoveAbs", "Print"})
        C->insertKind(P->root(), 0, P->root()->body[0].size(), QLatin1String(k));
    P->root()->body[0][2]->set(QStringLiteral("pos"), QStringLiteral("30"));
    P->root()->body[0][3]->set(QStringLiteral("text"), QStringLiteral("POS {r.pos(0):.1f}"));
    check(runAndWait(), "运行结束");
    check(logHas(QStringLiteral("POS 30.0")), "RT 未启动时流程自动启动 RT 并真的走到了 30");

    // 3.5 关键回归：绝对运动之后紧跟直线（SDK 缺陷规避）
    section("5 回归：直线 → 单轴 → 直线 → 点动 → 相对直线");
    check(setupSession(true), "重新连接");
    V->resetGraph();
    add("Enable", {});
    add("DebugLimits", {});
    add("Line", {{"ex", "10"}, {"ey", "0"}, {"ez", "0"}});
    add("MoveAbs", {{"axis", "0"}, {"pos", "30"}});
    add("Line", {{"ex", "60"}, {"ey", "20"}, {"ez", "0"}});
    add("Jog", {{"axis", "1"}, {"vel", "10"}, {"seconds", "0.4"}});
    add("Line", {{"endMode", "1"}, {"ex", "-20"}, {"ey", "0"}, {"ez", "0"}});
    add("Print", {{"text", "POS {r.pos(0):.1f}"}});
    check(runAndWait(), "运行结束");
    check(logHas(QStringLiteral("POS 40.0")) && !logHas(QStringLiteral("[错误]")), "每一段都落在预期位置，没有进入故障");


    // 3.6 示教：把机器当前位置填进积木参数
    section("5b 示教取点");
    check(setupSession(true), "重新连接");
    S->moveAbs(0, 12.5);
    S->moveAbs(1, 7.0);
    QTest::qWait(2500);
    V->resetGraph();
    Node *tAbs = add("MoveAbs", {{"axis", "0"}});
    Node *tLine = add("Line", {});
    auto clickTeach = [&](const QString &text) {
        for (auto *b : V->findChild<FlowProps *>()->findChildren<QPushButton *>())
            if (b->text().contains(text) && b->isVisibleTo(V)) {
                b->click();
                return true;
            }
        return false;
    };
    C->setSelected(tAbs);
    QTest::qWait(150);
    check(clickTeach(QStringLiteral("该轴当前位置")), "MoveAbs 属性里有示教按钮");
    check(qAbs(tAbs->get(QStringLiteral("pos")).toDouble() - 12.5) < 0.01, "示教：单轴目标 = 当前 X (" + tAbs->get(QStringLiteral("pos")) + ")");
    C->setSelected(tLine);
    QTest::qWait(150);
    check(clickTeach(QStringLiteral("终点")), "Line 属性里有「终点 ← 当前位置」");
    check(qAbs(tLine->get(QStringLiteral("ex")).toDouble() - 12.5) < 0.01 && qAbs(tLine->get(QStringLiteral("ey")).toDouble() - 7.0) < 0.01,
          "示教：直线终点 = 当前 TCP (" + tLine->get(QStringLiteral("ex")) + ", " + tLine->get(QStringLiteral("ey")) + ")");
    }
    if (part('e')) {
    // ======================================================== 调试
    section("6 调试：断点 / 单步 / 继续 / 停止 / 出错高亮");
    check(setupSession(true), "重新连接");
    V->resetGraph();
    add("Enable", {});
    add("DebugLimits", {});
    Node *m1 = add("MoveAbs", {{"axis", "0"}, {"pos", "20"}});
    Node *m2 = add("MoveAbs", {{"axis", "0"}, {"pos", "0"}});
    add("Print", {{"text", "DONE"}});
    C->setSelected(m1);
    C->toggleBreakpoint();
    check(m1->breakpoint, "在第 3 个积木上设断点（F9）");
    logs.clear();
    entered.clear();
    V->runFlow();
    check(waitFor([] { return V->runState() == 2; }, 30000), "运行到断点后暂停");
    check(C->currentId() == m1->id, "高亮的是设了断点的积木");
    w.grab().save(QStringLiteral("shot_03_paused.png"));
    auto *btnStep = V->findChildren<QToolButton *>().at(2);
    Q_UNUSED(btnStep);
    QMetaObject::invokeMethod(V, "stepRequested");
    // 页面「单步」按钮的真实行为：直接按按钮
    for (auto *tb : V->findChildren<QToolButton *>())
        if (tb->toolTip().contains(QStringLiteral("单步")))
            tb->click();
    check(waitFor([&] { return V->runState() == 2 && C->currentId() == m2->id; }, 30000), "单步：执行完一个积木，停在下一个积木");
    check(C->currentId() == m2->id, "高亮前进到下一个积木（自动跳过积木内部语句行）");
    for (auto *tb : V->findChildren<QToolButton *>())
        if (tb->objectName() == QLatin1String("flowRunBtn"))
            tb->click(); // 继续
    check(waitFor([] { return V->runState() == 0; }, 30000), "继续运行到结束");
    check(logHas(QStringLiteral("DONE")), "后续积木继续执行");

    // 停止
    check(setupSession(true), "重新连接");
    V->resetGraph();
    add("Delay", {{"seconds", "30"}});
    logs.clear();
    V->runFlow();
    check(waitFor([] { return V->runState() == 1; }, 15000), "长延时流程开始运行");
    for (auto *tb : V->findChildren<QToolButton *>())
        if (tb->toolTip() == QStringLiteral("停止运行"))
            tb->click();
    check(waitFor([] { return V->runState() == 0; }, 10000), "点停止后回到空闲");
    check(V->statusText().contains(QStringLiteral("停止")), "状态栏提示：" + V->statusText());

    // 出错高亮
    check(setupSession(true), "重新连接");
    V->resetGraph();
    add("Print", {{"text", "before"}});
    Node *bad = add("Raw", {{"code", "raise RuntimeError('boom')"}});
    add("Print", {{"text", "after"}});
    check(runAndWait(), "出错流程结束");
    check(logHas(QStringLiteral("boom")) && !logHas(QStringLiteral("after")), "报错信息进入输出，后面的积木没有执行");
    check(C->currentId() == bad->id && V->statusText().contains(QStringLiteral("出错")), "出错的积木被标红：" + V->statusText());
    check(waitFor([] { return S->phase() != SessionPhase::Disconnected; }, 10000), "出错结束后，界面自动重新接回网关");
    w.grab().save(QStringLiteral("shot_04_error.png"));

    // 运行时锁定编辑
    check(setupSession(true), "重新连接");
    V->resetGraph();
    add("Delay", {{"seconds", "5"}});
    V->runFlow();
    waitFor([] { return V->runState() == 1; }, 15000);
    const int before = P->nodeCount();
    C->insertKind(P->root(), 0, 0, QStringLiteral("Enable"));
    check(P->nodeCount() == before, "运行中不能修改流程结构");
    R->stop();
    waitFor([] { return V->runState() == 0; }, 10000);

    // 截图：示例 + 代码预览
    V->resetGraph();
    V->loadExample(2);
    C->setSelected(nth(4));
    QTest::qWait(200);
    for (auto *tb : V->findChildren<QToolButton *>())
        if (tb->toolTip().contains(QStringLiteral("代码预览")))
            tb->click();
    QTest::qWait(400);
    w.grab().save(QStringLiteral("shot_05_example_code.png"));

    }
finish:
    std::printf("\n%d PASS, %d FAIL\n", passes, fails);
    S->disconnectGateway();
    return fails ? 1 : 0;
}
