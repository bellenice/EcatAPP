#include "flowmodel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

namespace flow {

namespace {

using T = Field::Type;

Field F(T type, const char *key, const QString &label, const QString &def, const QString &unit = QString(),
        const QString &tip = QString(), const QString &showIf = QString(),
        const QStringList &choices = QStringList())
{
    Field f;
    f.type = type;
    f.key = QLatin1String(key);
    f.label = label;
    f.def = def;
    f.unit = unit;
    f.tip = tip;
    f.showIf = showIf;
    f.choices = choices;
    return f;
}

KindDef K(const char *id, const QString &title, const char *group, const char *color, Shape shape,
          const QString &help, const QList<Field> &fields = {})
{
    KindDef d;
    d.id = QLatin1String(id);
    d.title = title;
    d.group = QString::fromUtf8(group);
    d.color = QColor(QLatin1String(color));
    d.shape = shape;
    d.help = help;
    d.fields = fields;
    return d;
}

QString tr8(const char *s) { return QString::fromUtf8(s); }

QList<KindDef> buildKinds()
{
    const QString waitTip = tr8("勾选后，运动指令发出后等到走完再执行下一个积木。不勾选则立即继续（多个运动会叠在一起）。");
    const Field waitF = F(T::Bool, "wait", tr8("完成后等待到位"), QStringLiteral("1"), QString(), waitTip);
    const Field axisF = F(T::Axis, "axis", tr8("轴"), QStringLiteral("0"));
    const QStringList endModes = {tr8("绝对坐标"), tr8("相对增量")};

    QList<KindDef> k;
    // ---------------- 控制
    k << K("Enable", tr8("使能"), "控制", "#2E9E6B", Shape::Leaf, tr8("打开驱动器使能。运动前必须先使能。"));
    k << K("Disable", tr8("禁能"), "控制", "#6B7785", Shape::Leaf, tr8("关闭驱动器使能（无抱闸的垂直轴会下坠，请注意）。"));
    k << K("ClearFault", tr8("清故障"), "控制", "#D98E04", Shape::Leaf, tr8("清除控制器与驱动器故障。清除后需要重新使能。"));
    k << K("EStop", tr8("急停"), "控制", "#D64545", Shape::Leaf, tr8("立即停止所有运动，驱动器禁能。恢复需「清故障」再「使能」。"));
    // ---------------- 运动
    k << K("Home", tr8("回零"), "运动", "#1F5FA8", Shape::Leaf, tr8("控制器回零流程（SDK 回零功能开发中）。"), {waitF});
    k << K("MoveAbs", tr8("单轴绝对运动"), "运动", "#1F5FA8", Shape::Leaf,
           tr8("单轴走到绝对位置。速度/加速度由「轴限幅」决定（积木「轴限幅」或手动页「运动参数」）。"),
           {axisF, F(T::Expr, "pos", tr8("目标位置"), QStringLiteral("0"), tr8("轴单位"), tr8("mm 或 rad，取决于该轴；可以写表达式，如 i*10")), waitF});
    k << K("MoveRel", tr8("单轴相对运动"), "运动", "#1F5FA8", Shape::Leaf, tr8("单轴相对当前位置走一段。"),
           {axisF, F(T::Expr, "delta", tr8("增量"), QStringLiteral("5"), tr8("轴单位"), tr8("可以为负；可以写表达式")), waitF});
    k << K("MoveJoints", tr8("多轴联动"), "运动", "#1F5FA8", Shape::Leaf, tr8("所有轴同时走到各自的目标位置。"),
           {F(T::Joints, "joints", tr8("各轴目标"), QStringLiteral("0, 0, 0"), QString(), tr8("按轴号顺序，用逗号分隔，个数 = 轴数")), waitF});
    k << K("Line", tr8("直线插补"), "运动", "#1F5FA8", Shape::Leaf,
           tr8("末端沿直线走到目标位姿。X Y Z 为毫米，A B C 为度。起点默认取当前位姿。终点为绝对坐标时，姿态填 0 会收到 0 度；选相对增量时，0 表示姿态不变。"),
           {F(T::Choice, "startMode", tr8("起点"), QStringLiteral("0"), QString(),
              tr8("当前位置：从机器当前位姿出发（推荐）。\n指定：手动给起点；若与当前位置不一致，机器会先猛冲到起点。"), QString(),
              {tr8("当前位置"), tr8("指定")}),
            F(T::Expr, "sx", tr8("起点 X"), QStringLiteral("0"), QStringLiteral("mm"), QString(), QStringLiteral("startMode=1")),
            F(T::Expr, "sy", tr8("起点 Y"), QStringLiteral("0"), QStringLiteral("mm"), QString(), QStringLiteral("startMode=1")),
            F(T::Expr, "sz", tr8("起点 Z"), QStringLiteral("0"), QStringLiteral("mm"), QString(), QStringLiteral("startMode=1")),
            F(T::Expr, "sa", tr8("起点 A"), QStringLiteral("0"), tr8("度"), QString(), QStringLiteral("startMode=1")),
            F(T::Expr, "sb", tr8("起点 B"), QStringLiteral("0"), tr8("度"), QString(), QStringLiteral("startMode=1")),
            F(T::Expr, "sc", tr8("起点 C"), QStringLiteral("0"), tr8("度"), QString(), QStringLiteral("startMode=1")),
            F(T::Choice, "endMode", tr8("终点"), QStringLiteral("0"), QString(), QString(), QString(), endModes),
            F(T::Expr, "ex", tr8("X"), QStringLiteral("10"), QStringLiteral("mm")),
            F(T::Expr, "ey", tr8("Y"), QStringLiteral("0"), QStringLiteral("mm")),
            F(T::Expr, "ez", tr8("Z"), QStringLiteral("0"), QStringLiteral("mm")),
            F(T::Expr, "ea", tr8("A"), QStringLiteral("0"), tr8("度")),
            F(T::Expr, "eb", tr8("B"), QStringLiteral("0"), tr8("度")),
            F(T::Expr, "ec", tr8("C"), QStringLiteral("0"), tr8("度")),
            F(T::Expr, "vmax", tr8("速度"), QStringLiteral("20"), QStringLiteral("mm/s")),
            F(T::Expr, "amax", tr8("加速度"), QStringLiteral("200"), QStringLiteral("mm/s²"), tr8("加加速度由控制器固定为 加速度×10")),
            waitF});
    k << K("Jog", tr8("轴点动"), "运动", "#1F5FA8", Shape::Leaf, tr8("让一个轴以给定速度运行一段时间后停止。"),
           {axisF, F(T::Expr, "vel", tr8("速度"), QStringLiteral("5"), tr8("轴单位/s"), tr8("负数为反方向")),
            F(T::Expr, "seconds", tr8("持续时间"), QStringLiteral("1"), QStringLiteral("s"))});
    k << K("Hold", tr8("减速停"), "运动", "#1F5FA8", Shape::Leaf,
           tr8("按当前加速度减速停下，周期和使能保持。和急停不同，停完不用清故障。"),
           {waitF});
    k << K("MoveT", tr8("T 曲线定位"), "运动", "#1F5FA8", Shape::Leaf,
           tr8("单轴按 T 曲线走到绝对位置。速度仍由「轴限幅」决定。"),
           {axisF, F(T::Expr, "pos", tr8("目标位置"), QStringLiteral("0"), tr8("轴单位"), tr8("可以写表达式，如 i*10")), waitF});

    const Field vmaxF = F(T::Expr, "vmax", tr8("速度"), QStringLiteral("20"), QStringLiteral("mm/s"));
    const Field amaxF = F(T::Expr, "amax", tr8("加速度"), QStringLiteral("200"), QStringLiteral("mm/s²"),
                          tr8("加加速度由控制器固定为 加速度×10"));
    const Field startModeF = F(T::Choice, "startMode", tr8("起点"), QStringLiteral("0"), QString(),
                               tr8("当前位置：运行到这一步时读取机器位姿。\n指定：使用下面填写的起点；与当前位置不一致时，机器会先冲到起点。"),
                               QString(), {tr8("当前位置"), tr8("指定")});
    const Field endModeF = F(T::Choice, "endMode", tr8("终点"), QStringLiteral("0"), QString(), QString(), QString(), endModes);
    const Field cwF = F(T::Choice, "cw", tr8("方向"), QStringLiteral("0"), QString(), QString(), QString(),
                        {tr8("顺时针"), tr8("逆时针")});
    auto addPose = [](QList<Field> &dst, const char *pre, const QString &title, const QString &showIf, const char *xdef) {
        struct Item { const char *suf; const char *lab; const char *unit; } items[] = {
            {"x", "X", "mm"}, {"y", "Y", "mm"}, {"z", "Z", "mm"},
            {"a", "A", "度"}, {"b", "B", "度"}, {"c", "C", "度"},
        };
        for (const Item &it : items) {
            const QByteArray key = QByteArray(pre) + it.suf;
            const QString def = it.suf[0] == 'x' ? QString::fromUtf8(xdef) : QStringLiteral("0");
            dst << F(T::Expr, key.constData(), title + QLatin1Char(' ') + tr8(it.lab), def,
                     QString::fromUtf8(it.unit), QString(), showIf);
        }
    };
    QList<Field> arcR;
    arcR << startModeF;
    addPose(arcR, "s", tr8("起点"), QStringLiteral("startMode=1"), "0");
    arcR << endModeF;
    addPose(arcR, "e", tr8("终点"), QString(), "10");
    arcR << F(T::Expr, "radius", tr8("半径"), QStringLiteral("20"), QStringLiteral("mm"),
              tr8("两点距离不能大于直径"))
         << cwF << vmaxF << amaxF << waitF;
    k << K("ArcR", tr8("半径圆弧"), "曲线", "#0E7490", Shape::Leaf,
           tr8("从起点沿圆弧走到终点。姿态 A/B/C 单位是度。"), arcR);

    QList<Field> arcVia;
    arcVia << startModeF;
    addPose(arcVia, "s", tr8("起点"), QStringLiteral("startMode=1"), "0");
    addPose(arcVia, "w", tr8("经过"), QString(), "5");
    arcVia << endModeF;
    addPose(arcVia, "e", tr8("终点"), QString(), "10");
    arcVia << vmaxF << amaxF << waitF;
    k << K("ArcVia", tr8("经过点圆弧"), "曲线", "#0E7490", Shape::Leaf,
           tr8("圆弧同时经过起点、经过点和终点。经过点按绝对坐标填写。"), arcVia);

    QList<Field> arcC;
    arcC << startModeF;
    addPose(arcC, "s", tr8("起点"), QStringLiteral("startMode=1"), "0");
    arcC << endModeF;
    addPose(arcC, "e", tr8("终点"), QString(), "10");
    arcC << F(T::Expr, "ox", tr8("圆心 X"), QStringLiteral("5"), QStringLiteral("mm"))
         << F(T::Expr, "oy", tr8("圆心 Y"), QStringLiteral("0"), QStringLiteral("mm"))
         << F(T::Expr, "oz", tr8("圆心 Z"), QStringLiteral("0"), QStringLiteral("mm"))
         << cwF << vmaxF << amaxF << waitF;
    k << K("ArcCenter", tr8("圆心圆弧"), "曲线", "#0E7490", Shape::Leaf,
           tr8("已知圆心的圆弧。圆心是 x y z，单位毫米。"), arcC);

    QList<Field> helix;
    helix << startModeF;
    addPose(helix, "s", tr8("起点"), QStringLiteral("startMode=1"), "0");
    helix << F(T::Expr, "ox", tr8("圆心 X"), QStringLiteral("0"), QStringLiteral("mm"))
          << F(T::Expr, "oy", tr8("圆心 Y"), QStringLiteral("0"), QStringLiteral("mm"))
          << F(T::Expr, "oz", tr8("圆心 Z"), QStringLiteral("0"), QStringLiteral("mm"))
          << F(T::Expr, "ux", tr8("轴向 X"), QStringLiteral("0"))
          << F(T::Expr, "uy", tr8("轴向 Y"), QStringLiteral("0"))
          << F(T::Expr, "uz", tr8("轴向 Z"), QStringLiteral("1"), QString(), tr8("螺旋前进的方向，不必是单位向量"))
          << F(T::Expr, "radius", tr8("半径"), QStringLiteral("20"), QStringLiteral("mm"))
          << F(T::Expr, "lead", tr8("导程"), QStringLiteral("5"), QStringLiteral("mm"), tr8("每转沿轴向前进的距离，可为负"))
          << F(T::Expr, "turns", tr8("圈数"), QStringLiteral("1"), QString(), tr8("可为小数或负数"))
          << vmaxF << amaxF << waitF;
    k << K("Helix", tr8("螺旋线"), "曲线", "#0E7490", Shape::Leaf, tr8("绕圆心和轴向走螺旋线。"), helix);

    QList<Field> poly;
    poly << startModeF;
    addPose(poly, "s", tr8("起点"), QStringLiteral("startMode=1"), "0");
    poly << endModeF;
    addPose(poly, "e", tr8("终点"), QString(), "10");
    poly << F(T::Choice, "order", tr8("次数"), QStringLiteral("1"), QString(), tr8("阶次越高，起停越平"), QString(),
              {tr8("3 次"), tr8("5 次")})
         << vmaxF << amaxF << waitF;
    k << K("Poly", tr8("多项式过渡"), "曲线", "#0E7490", Shape::Leaf,
           tr8("用多项式从起点过渡到终点，起停速度为零。"), poly);

    k << K("CartSpline", tr8("样条曲线"), "曲线", "#0E7490", Shape::Leaf,
           tr8("按点表走笛卡尔样条。每行一个位姿，至少两行。"),
           {F(T::Code, "points", tr8("点表"), QStringLiteral("0, 0, 0, 0, 0, 0\n10, 0, 0, 0, 0, 0"), QString(),
              tr8("每行：x, y, z, a, b, c。x y z 毫米，a b c 度。可以写表达式。")),
            vmaxF, amaxF, waitF});

    k << K("SplineAxis", tr8("单轴样条"), "单轴曲线", "#1F5FA8", Shape::Leaf,
           tr8("一个轴按样条经过这些位置。每行一个位置，至少两行。"),
           {axisF, F(T::Code, "points", tr8("位置"), QStringLiteral("0\n10"), QString(), tr8("每行一个位置，轴单位。可以写表达式。")), waitF});
    k << K("Pvt", tr8("单轴 PVT"), "单轴曲线", "#1F5FA8", Shape::Leaf,
           tr8("按位置、速度、时间表驱动一个轴。每行一点，至少两行，时间必须递增。"),
           {axisF, F(T::Code, "points", tr8("点表"), QStringLiteral("0, 0, 0\n10, 0, 1"), QString(),
              tr8("每行：位置, 速度, 时间。位置为轴单位，时间为秒。")), waitF});

    k << K("Gear", tr8("电子齿轮"), "同步", "#6D5BD0", Shape::Leaf,
           tr8("从轴按比例跟随主轴。比例填 0 则脱开从轴。笛卡尔运动进行时，不要把机型轴设成从轴。"),
           {F(T::Axis, "slave", tr8("从轴"), QStringLiteral("1")),
            F(T::Axis, "master", tr8("主轴"), QStringLiteral("0")),
            F(T::Expr, "ratio", tr8("比例"), QStringLiteral("1"), QString(), tr8("从轴增量 = 主轴增量 × 比例。0 表示脱开"))});
    k << K("Cam", tr8("电子凸轮"), "同步", "#6D5BD0", Shape::Leaf,
           tr8("从轴按凸轮表跟随主轴。点表留空则脱开。"),
           {F(T::Axis, "slave", tr8("从轴"), QStringLiteral("1")),
            F(T::Axis, "master", tr8("主轴"), QStringLiteral("0")),
            F(T::Code, "points", tr8("凸轮表"), QStringLiteral("0, 0, 0\n1, 1, 0"), QString(),
              tr8("每行：主轴位置, 从轴位置, 从轴速度。留空表示脱开。"))});
    k << K("Gantry", tr8("龙门纠偏"), "同步", "#6D5BD0", Shape::Leaf,
           tr8("两根轴保持同步，偏差超过允许值就限制纠正量。选「脱开」则取消。"),
           {F(T::Axis, "axis", tr8("轴 A"), QStringLiteral("0")),
            F(T::Axis, "axisb", tr8("轴 B"), QStringLiteral("1")),
            F(T::Choice, "on", tr8("状态"), QStringLiteral("0"), QString(), QString(), QString(), {tr8("纠偏"), tr8("脱开")}),
            F(T::Expr, "corr", tr8("最大纠正"), QStringLiteral("1"), tr8("轴单位"), tr8("两轴偏差的纠正上限"), QStringLiteral("on=0"))});

    k << K("CycleStats", tr8("周期统计"), "诊断", "#5B7DB1", Shape::Leaf,
           tr8("读取本段运行的周期统计，并显示在输出里。"));
    k << K("CycleStatsReset", tr8("清周期统计"), "诊断", "#5B7DB1", Shape::Leaf,
           tr8("把周期统计清零，从下一次计数。"));
    // ---------------- 连续轨迹
    k << K("Path", tr8("连续轨迹"), "连续轨迹", "#0F8B8D", Shape::Loop,
           tr8("里面放「轨迹直线」。各段先排队，走完整条轨迹才返回；拐角按过渡半径平滑，不停顿。"),
           {F(T::Expr, "blend", tr8("过渡半径"), QStringLiteral("2"), QStringLiteral("mm"), tr8("拐角处的圆滑半径；0 表示不过渡"))});
    k << K("PathLine", tr8("轨迹直线"), "连续轨迹", "#0F8B8D", Shape::Leaf,
           tr8("连续轨迹中的一段直线，带姿态。起点自动接上一段的终点。必须放在「连续轨迹」里面。"),
           {F(T::Choice, "endMode", tr8("终点"), QStringLiteral("0"), QString(), QString(), QString(), endModes),
            F(T::Expr, "ex", tr8("X"), QStringLiteral("10"), QStringLiteral("mm")),
            F(T::Expr, "ey", tr8("Y"), QStringLiteral("0"), QStringLiteral("mm")),
            F(T::Expr, "ez", tr8("Z"), QStringLiteral("0"), QStringLiteral("mm")),
            F(T::Expr, "ea", tr8("A"), QStringLiteral("0"), tr8("度")),
            F(T::Expr, "eb", tr8("B"), QStringLiteral("0"), tr8("度")),
            F(T::Expr, "ec", tr8("C"), QStringLiteral("0"), tr8("度")),
            F(T::Expr, "vmax", tr8("速度"), QStringLiteral("20"), QStringLiteral("mm/s")),
            F(T::Expr, "amax", tr8("加速度"), QStringLiteral("200"), QStringLiteral("mm/s²"))});
    // ---------------- 参数
    k << K("DebugLimits", tr8("调试限速"), "参数", "#6D5BD0", Shape::Leaf,
           tr8("所有轴降到安全的调试限幅（只降不升）：平移轴 100 mm/s、500 mm/s²；旋转轴 1 rad/s、5 rad/s²。"));
    k << K("Limits", tr8("轴限幅"), "参数", "#6D5BD0", Shape::Leaf,
           tr8("设置单轴的最大速度/加速度/加加速度。决定单轴定位与联动的速度。本次运行有效。"),
           {axisF, F(T::Expr, "vmax", tr8("最大速度"), QStringLiteral("100"), tr8("轴单位/s")),
            F(T::Expr, "amax", tr8("最大加速度"), QStringLiteral("500"), tr8("轴单位/s²")),
            F(T::Expr, "jerk", tr8("最大加加速度"), QStringLiteral("5000"), tr8("轴单位/s³"))});
    // ---------------- 等待
    k << K("WaitIdle", tr8("等待到位"), "等待", "#5B7DB1", Shape::Leaf, tr8("等所有运动走完再继续。"),
           {F(T::Expr, "timeout", tr8("超时"), QStringLiteral("60000"), QStringLiteral("ms"))});
    k << K("Delay", tr8("延时"), "等待", "#5B7DB1", Shape::Leaf, tr8("暂停一段时间。"),
           {F(T::Expr, "seconds", tr8("时间"), QStringLiteral("0.5"), QStringLiteral("s"))});
    k << K("WaitCond", tr8("等待条件"), "等待", "#5B7DB1", Shape::Leaf, tr8("一直等到条件成立；超时报错。"),
           {F(T::Expr, "cond", tr8("条件"), QStringLiteral("r.pos(0) > 10"), QString(), tr8("Python 表达式，如 r.pos(0) > 10")),
            F(T::Expr, "timeoutS", tr8("超时"), QStringLiteral("30"), QStringLiteral("s"))});
    // ---------------- 流程
    k << K("If", tr8("如果 / 否则"), "流程", "#B7791F", Shape::Branch, tr8("条件成立走「是」，否则走「否」。"),
           {F(T::Expr, "cond", tr8("条件"), QStringLiteral("r.pos(0) > 10"), QString(), tr8("Python 表达式，如 r.pos(0) > 10"))});
    k << K("Repeat", tr8("重复"), "流程", "#B7791F", Shape::Loop, tr8("把里面的积木重复执行固定次数。"),
           {F(T::Expr, "count", tr8("次数"), QStringLiteral("3")),
            F(T::Text, "var", tr8("计数变量"), QStringLiteral("i"), QString(), tr8("从 0 开始。里面的数值框可以直接用它，如 i*10"))});
    k << K("While", tr8("当…时重复"), "流程", "#B7791F", Shape::Loop, tr8("条件成立时一直重复；可用「停止」按钮中断。"),
           {F(T::Expr, "cond", tr8("条件"), QStringLiteral("True"), QString(), tr8("Python 表达式；True 表示一直循环"))});
    k << K("Break", tr8("跳出循环"), "流程", "#B7791F", Shape::Leaf, tr8("立即结束所在的重复 / 当循环。"));
    k << K("Stop", tr8("结束程序"), "流程", "#B7791F", Shape::Leaf, tr8("立即结束整个程序。"));
    // ---------------- 变量 / 输出
    k << K("Assign", tr8("设置变量"), "变量", "#A0529E", Shape::Leaf, tr8("给变量赋值，后面的数值框可以引用它。"),
           {F(T::Text, "name", tr8("变量名"), QStringLiteral("n")), F(T::Expr, "expr", tr8("值"), QStringLiteral("0"), QString(), tr8("可以是表达式，如 n + 1"))});
    k << K("Print", tr8("输出信息"), "变量", "#A0529E", Shape::Leaf, tr8("在「输出」面板显示一行文字。{变量名} 会被替换成变量的值。"),
           {F(T::Text, "text", tr8("内容"), tr8("到位 {i}"), QString(), tr8("例如：第 {i} 次完成，X={r.pos(0)}"))});
    k << K("Comment", tr8("注释"), "变量", "#7A8896", Shape::Leaf, tr8("只是说明文字，不执行。"),
           {F(T::Text, "text", tr8("说明"), tr8("在这里写说明"))});
    // ---------------- 高级
    k << K("Raw", tr8("Python 代码"), "高级", "#455A64", Shape::Leaf, tr8("直接写 Python（可调用 r.* 的任何方法）。每行自动按当前层级缩进。"),
           {F(T::Code, "code", tr8("代码"), QStringLiteral("print(r.positions())"))});
    return k;
}

QString trim1(QString s)
{
    s.replace(QLatin1Char('\n'), QLatin1Char(' '));
    s.replace(QLatin1Char('\r'), QLatin1Char(' '));
    return s.trimmed();
}

bool isIdent(const QString &s)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z_][A-Za-z0-9_]*$"));
    return re.match(s).hasMatch();
}

bool balanced(const QString &s)
{
    int depth = 0;
    for (QChar c : s) {
        if (c == QLatin1Char('(') || c == QLatin1Char('[') || c == QLatin1Char('{'))
            ++depth;
        else if (c == QLatin1Char(')') || c == QLatin1Char(']') || c == QLatin1Char('}'))
            if (--depth < 0)
                return false;
    }
    return depth == 0;
}

} // namespace

const QList<KindDef> &kinds()
{
    static const QList<KindDef> k = buildKinds();
    return k;
}

const KindDef *kindDef(const QString &id)
{
    for (const KindDef &d : kinds())
        if (d.id == id)
            return &d;
    return nullptr;
}

QStringList groupNames()
{
    QStringList g;
    for (const KindDef &d : kinds())
        if (!g.contains(d.group))
            g << d.group;
    return g;
}

QString Node::get(const QString &key) const
{
    auto it = p.constFind(key);
    if (it != p.constEnd())
        return it.value();
    if (const KindDef *d = def())
        for (const Field &f : d->fields)
            if (f.key == key)
                return f.def;
    return QString();
}

// ====================================================================== Program

Program::Program() { m_root.kind = QStringLiteral("Root"); m_root.id = QStringLiteral("root"); }
Program::~Program() = default;

Node *Program::create(const QString &kind)
{
    if (!kindDef(kind))
        return nullptr;
    auto *n = new Node;
    n->kind = kind;
    n->id = QStringLiteral("b%1").arg(m_seq++);
    return n;
}

Node *Program::clone(const Node *src)
{
    Node *n = create(src->kind);
    if (!n)
        return nullptr;
    n->p = src->p;
    n->disabled = src->disabled;
    for (int s = 0; s < 2; ++s)
        for (const Node *c : src->body[s]) {
            Node *cc = clone(c);
            cc->parent = n;
            cc->slot = s;
            n->body[s].append(cc);
        }
    return n;
}

static Node *findIn(Node *n, const QString &id)
{
    if (n->id == id)
        return n;
    for (auto &l : n->body)
        for (Node *c : l)
            if (Node *f = findIn(c, id))
                return f;
    return nullptr;
}

Node *Program::find(const QString &id) const
{
    return findIn(const_cast<Node *>(&m_root), id);
}

void Program::insert(Node *parent, int slot, int index, Node *n)
{
    if (!parent)
        parent = &m_root;
    QList<Node *> &list = parent->body[slot];
    index = qBound(0, index, int(list.size()));
    list.insert(index, n);
    n->parent = parent;
    n->slot = slot;
}

Node *Program::detach(Node *n)
{
    if (n && n->parent) {
        n->parent->body[n->slot].removeOne(n);
        n->parent = nullptr;
    }
    return n;
}

bool Program::isAncestorOrSelf(const Node *anc, const Node *n) const
{
    for (const Node *c = n; c; c = c->parent)
        if (c == anc)
            return true;
    return false;
}

int Program::indexOf(const Node *n) const
{
    return n && n->parent ? n->parent->body[n->slot].indexOf(const_cast<Node *>(n)) : -1;
}

int Program::loopDepth(const Node *n) const
{
    int d = 0;
    for (const Node *c = n ? n->parent : nullptr; c; c = c->parent)
        if (c->kind == QLatin1String("Repeat") || c->kind == QLatin1String("While"))
            ++d;
    return d;
}

void Program::clear()
{
    for (auto &l : m_root.body) {
        qDeleteAll(l);
        l.clear();
    }
    m_seq = 1;
}

static void flat(const Node *n, QList<Node *> &out)
{
    for (const auto &l : n->body)
        for (Node *c : l) {
            out << c;
            flat(c, out);
        }
}

QList<Node *> Program::flatten() const
{
    QList<Node *> out;
    flat(&m_root, out);
    return out;
}

int Program::nodeCount() const { return flatten().size(); }

void Program::adoptIds()
{
    int mx = 0;
    for (Node *n : flatten())
        if (n->id.startsWith(QLatin1Char('b'))) {
            bool ok = false;
            const int v = n->id.mid(1).toInt(&ok);
            if (ok)
                mx = qMax(mx, v);
        }
    m_seq = mx + 1;
}

// ------------------------------------------------------------------ JSON

static QJsonObject nodeToJson(const Node *n)
{
    QJsonObject o;
    o.insert(QStringLiteral("id"), n->id);
    o.insert(QStringLiteral("kind"), n->kind);
    QJsonObject p;
    for (auto it = n->p.cbegin(); it != n->p.cend(); ++it)
        p.insert(it.key(), it.value());
    o.insert(QStringLiteral("p"), p);
    if (n->breakpoint)
        o.insert(QStringLiteral("bp"), true);
    if (n->disabled)
        o.insert(QStringLiteral("off"), true);
    for (int s = 0; s < 2; ++s) {
        if (n->body[s].isEmpty())
            continue;
        QJsonArray arr;
        for (const Node *c : n->body[s])
            arr.append(nodeToJson(c));
        o.insert(s == 0 ? QStringLiteral("body") : QStringLiteral("else"), arr);
    }
    return o;
}

QByteArray Program::toJson() const
{
    QJsonObject root;
    root.insert(QStringLiteral("format"), QStringLiteral("etcapp-flow"));
    root.insert(QStringLiteral("version"), 2);
    QJsonObject st;
    st.insert(QStringLiteral("waitTimeoutMs"), settings.waitTimeoutMs);
    root.insert(QStringLiteral("settings"), st);
    QJsonArray arr;
    for (const Node *c : m_root.body[0])
        arr.append(nodeToJson(c));
    root.insert(QStringLiteral("program"), arr);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

static Node *nodeFromJson(Program &prog, const QJsonObject &o, Node *parent, int slot, int depth)
{
    if (depth > 64)
        return nullptr;
    const QString kind = o.value(QStringLiteral("kind")).toString();
    Node *n = prog.create(kind);
    if (!n)
        return nullptr;
    const QString id = o.value(QStringLiteral("id")).toString();
    if (!id.isEmpty())
        n->id = id;
    const QJsonObject p = o.value(QStringLiteral("p")).toObject();
    for (auto it = p.begin(); it != p.end(); ++it)
        n->p.insert(it.key(), it.value().isString() ? it.value().toString() : it.value().toVariant().toString());
    n->breakpoint = o.value(QStringLiteral("bp")).toBool();
    n->disabled = o.value(QStringLiteral("off")).toBool();
    prog.insert(parent, slot, 1 << 20, n);
    for (int s = 0; s < 2; ++s) {
        const QJsonArray arr = o.value(s == 0 ? QStringLiteral("body") : QStringLiteral("else")).toArray();
        for (const QJsonValue &v : arr)
            nodeFromJson(prog, v.toObject(), n, s, depth + 1);
    }
    return n;
}

QByteArray Program::exportNode(const Node *n) const
{
    return QJsonDocument(nodeToJson(n)).toJson(QJsonDocument::Compact);
}

Node *Program::importNode(const QByteArray &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject() || !doc.object().contains(QStringLiteral("kind")))
        return nullptr;
    Program tmp;
    Node *t = nodeFromJson(tmp, doc.object(), tmp.root(), 0, 0);
    if (!t)
        return nullptr;
    Node *copy = clone(t); // 换成本程序的新 id
    copy->breakpoint = false;
    return copy;
}

// ---- 旧版（连线图）格式迁移
namespace {

struct OldNode {
    QString kind;
    QJsonObject params;
};

struct Legacy {
    Program &prog;
    QHash<QString, OldNode> nodes;
    struct Edge { QString from, to, port; };
    QList<Edge> edges;

    QString succ(const QString &id, const QString &port) const
    {
        for (const Edge &e : edges)
            if (e.from == id && e.port == port)
                return e.to;
        return {};
    }
    QSet<QString> reachable(const QString &start) const
    {
        QSet<QString> seen;
        QStringList q;
        if (!start.isEmpty())
            q << start;
        while (!q.isEmpty()) {
            const QString id = q.takeFirst();
            if (id.isEmpty() || seen.contains(id))
                continue;
            seen.insert(id);
            for (const Edge &e : edges)
                if (e.from == id)
                    q << e.to;
        }
        return seen;
    }
    QString findMerge(const QString &l, const QString &r) const
    {
        if (l.isEmpty() || r.isEmpty())
            return {};
        const QSet<QString> fromLeft = reachable(l);
        QSet<QString> seen;
        QStringList q;
        q << r;
        while (!q.isEmpty()) {
            const QString id = q.takeFirst();
            if (id.isEmpty() || seen.contains(id))
                continue;
            if (fromLeft.contains(id))
                return id;
            seen.insert(id);
            for (const Edge &e : edges)
                if (e.from == id)
                    q << e.to;
        }
        return {};
    }

    static QString s(const QJsonObject &o, const char *k)
    {
        const QJsonValue v = o.value(QLatin1String(k));
        if (v.isString())
            return v.toString();
        return QString::number(v.toDouble(), 'g', 10);
    }

    Node *make(const QString &kind, const QJsonObject &p)
    {
        Node *n = nullptr;
        auto mk = [&](const char *k) { n = prog.create(QLatin1String(k)); return n; };
        if (kind == QLatin1String("Enable") || kind == QLatin1String("Disable") || kind == QLatin1String("ClearFault") ||
            kind == QLatin1String("EStop")) {
            mk(kind.toUtf8().constData());
        } else if (kind == QLatin1String("Home")) {
            mk("Home")->set(QStringLiteral("wait"), QStringLiteral("0"));
        } else if (kind == QLatin1String("MoveAbs")) {
            mk("MoveAbs");
            n->set(QStringLiteral("axis"), s(p, "axis")); n->set(QStringLiteral("pos"), s(p, "pos"));
            n->set(QStringLiteral("wait"), QStringLiteral("0"));
        } else if (kind == QLatin1String("MoveRel")) {
            mk("MoveRel");
            n->set(QStringLiteral("axis"), s(p, "axis")); n->set(QStringLiteral("delta"), s(p, "delta"));
            n->set(QStringLiteral("wait"), QStringLiteral("0"));
        } else if (kind == QLatin1String("MoveJoints")) {
            mk("MoveJoints");
            n->set(QStringLiteral("joints"), p.value(QStringLiteral("joints")).toString());
            n->set(QStringLiteral("wait"), QStringLiteral("0"));
        } else if (kind == QLatin1String("MoveLine")) {
            const char *abc[] = {"sa", "sb", "sc", "ea", "eb", "ec"};
            bool hasAbc = false;
            for (const char *k : abc)
                if (p.value(QLatin1String(k)).toDouble() != 0.0)
                    hasAbc = true;
            if (hasAbc) {
                mk("Raw");
                const char *sk[] = {"sx", "sy", "sz", "sa", "sb", "sc"};
                const char *ek[] = {"ex", "ey", "ez", "ea", "eb", "ec"};
                QStringList a, b;
                for (int i = 0; i < 6; ++i) { a << s(p, sk[i]); b << s(p, ek[i]); }
                n->set(QStringLiteral("code"), QStringLiteral("r.move_line([%1], [%2], %3, %4)")
                                                    .arg(a.join(QStringLiteral(", ")), b.join(QStringLiteral(", ")), s(p, "vmax"), s(p, "amax")));
            } else {
                mk("Line");
                n->set(QStringLiteral("startMode"), QStringLiteral("1"));
                n->set(QStringLiteral("endMode"), QStringLiteral("0"));
                for (const char *k : {"sx", "sy", "sz", "ex", "ey", "ez", "vmax", "amax"})
                    n->set(QLatin1String(k), s(p, k));
                n->set(QStringLiteral("wait"), QStringLiteral("0"));
            }
        } else if (kind == QLatin1String("JogAxis")) {
            mk("Raw");
            n->set(QStringLiteral("code"), QStringLiteral("r.jog_axis(%1, %2)").arg(s(p, "axis"), s(p, "vel")));
        } else if (kind == QLatin1String("SetLimits")) {
            mk("Limits");
            for (const char *k : {"axis", "vmax", "amax", "jerk"})
                n->set(QLatin1String(k), s(p, k));
        } else if (kind == QLatin1String("Lookahead")) {
            mk("Raw");
            n->set(QStringLiteral("code"), QStringLiteral("r.set_lookahead(%1, %2)")
                                               .arg(p.value(QStringLiteral("enable")).toBool() ? QStringLiteral("True") : QStringLiteral("False"), s(p, "blend")));
        } else if (kind == QLatin1String("PathEnd")) {
            mk("Raw");
            n->set(QStringLiteral("code"), QStringLiteral("r.path_end()"));
        } else if (kind == QLatin1String("WaitIdle")) {
            mk("WaitIdle");
            n->set(QStringLiteral("timeout"), s(p, "timeout"));
        } else if (kind == QLatin1String("Delay")) {
            mk("Delay");
            n->set(QStringLiteral("seconds"), s(p, "seconds"));
        } else if (kind == QLatin1String("Comment")) {
            mk("Comment");
            n->set(QStringLiteral("text"), p.value(QStringLiteral("text")).toString());
        }
        return n;
    }

    void walk(const QString &startId, const QString &stopId, Node *parent, int slot, QSet<QString> &stack)
    {
        QString id = startId;
        int guard = 0;
        while (!id.isEmpty() && id != stopId && guard++ < 400) {
            if (stack.contains(id)) {
                Node *c = prog.create(QStringLiteral("Comment"));
                c->set(QStringLiteral("text"), QStringLiteral("旧流程图在此处有环路（新版用「重复/当」表示循环），已停止展开"));
                prog.insert(parent, slot, 1 << 20, c);
                return;
            }
            const OldNode on = nodes.value(id);
            if (on.kind.isEmpty() || on.kind == QLatin1String("End"))
                return;
            stack.insert(id);
            if (on.kind == QLatin1String("Branch")) {
                Node *br = prog.create(QStringLiteral("If"));
                br->set(QStringLiteral("cond"), on.params.value(QStringLiteral("cond")).toString(QStringLiteral("True")));
                prog.insert(parent, slot, 1 << 20, br);
                const QString t = succ(id, QStringLiteral("true"));
                const QString f = succ(id, QStringLiteral("false"));
                const QString merge = findMerge(t, f);
                walk(t, merge, br, 0, stack);
                walk(f, merge, br, 1, stack);
                id = merge;
                continue;
            }
            if (on.kind != QLatin1String("Start"))
                if (Node *n = make(on.kind, on.params))
                    prog.insert(parent, slot, 1 << 20, n);
            id = succ(id, QStringLiteral("out"));
        }
    }
};

} // namespace

bool Program::fromJson(const QByteArray &json, QString *error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error)
            *error = QStringLiteral("流程图不是合法 JSON");
        return false;
    }
    const QJsonObject root = doc.object();
    clear();
    if (root.value(QStringLiteral("format")).toString() == QLatin1String("etcapp-flow")) {
        settings.waitTimeoutMs = root.value(QStringLiteral("settings")).toObject().value(QStringLiteral("waitTimeoutMs")).toInt(60000);
        const QJsonArray arr = root.value(QStringLiteral("program")).toArray();
        for (const QJsonValue &v : arr)
            nodeFromJson(*this, v.toObject(), &m_root, 0, 0);
        adoptIds();
        return true;
    }
    if (root.contains(QStringLiteral("nodes"))) { // 旧版：节点 + 连线
        Legacy lg{*this, {}, {}};
        QString startId;
        for (const QJsonValue &v : root.value(QStringLiteral("nodes")).toArray()) {
            const QJsonObject o = v.toObject();
            OldNode on;
            on.kind = o.value(QStringLiteral("kind")).toString();
            on.params = o.value(QStringLiteral("params")).toObject();
            lg.nodes.insert(o.value(QStringLiteral("id")).toString(), on);
        }
        QSet<QString> hasIncoming;
        for (const QJsonValue &v : root.value(QStringLiteral("edges")).toArray()) {
            const QJsonObject o = v.toObject();
            Legacy::Edge e{o.value(QStringLiteral("from")).toString(), o.value(QStringLiteral("to")).toString(),
                           o.value(QStringLiteral("fromPort")).toString(QStringLiteral("out"))};
            lg.edges << e;
            hasIncoming.insert(e.to);
        }
        for (auto it = lg.nodes.cbegin(); it != lg.nodes.cend(); ++it)
            if (it->kind == QLatin1String("Start") && (startId.isEmpty() || !hasIncoming.contains(it.key())))
                startId = it.key();
        QSet<QString> stack;
        lg.walk(startId, QString(), &m_root, 0, stack);
        return true;
    }
    if (error)
        *error = QStringLiteral("无法识别的流程图格式");
    return false;
}

// ------------------------------------------------------------------ summary / codegen

QString Program::summary(const Node *n) const
{
    auto axis = [&](const QString &v) {
        bool ok = false;
        const int i = v.toInt(&ok);
        if (ok)
            return i >= 0 && i < axisNames.size() ? axisNames[i] : QStringLiteral("轴%1").arg(i);
        return QStringLiteral("轴[%1]").arg(v);
    };
    const QString k = n->kind;
    auto g = [&](const char *key) { return trim1(n->get(QLatin1String(key))); };
    if (k == QLatin1String("MoveAbs")) return QStringLiteral("%1 → %2").arg(axis(g("axis")), g("pos"));
    if (k == QLatin1String("MoveRel")) return QStringLiteral("%1  Δ %2").arg(axis(g("axis")), g("delta"));
    if (k == QLatin1String("MoveJoints")) return g("joints");
    if (k == QLatin1String("Line") || k == QLatin1String("PathLine")) {
        const bool rel = g("endMode") == QLatin1String("1");
        const QString end = QStringLiteral("(%1, %2, %3)").arg(g("ex"), g("ey"), g("ez"));
        const QString v = QStringLiteral("  %1 mm/s").arg(g("vmax"));
        if (k == QLatin1String("PathLine"))
            return (rel ? QStringLiteral("Δ") : QStringLiteral("→ ")) + end + v;
        if (g("startMode") == QLatin1String("1"))
            return QStringLiteral("(%1, %2, %3) → %4%5").arg(g("sx"), g("sy"), g("sz"), rel ? QStringLiteral("+") + end : end, v);
        return (rel ? QStringLiteral("当前 Δ") : QStringLiteral("当前 → ")) + end + v;
    }
    if (k == QLatin1String("Jog")) return QStringLiteral("%1  %2 × %3 s").arg(axis(g("axis")), g("vel"), g("seconds"));
    if (k == QLatin1String("MoveT")) return QStringLiteral("%1 → %2").arg(axis(g("axis")), g("pos"));
    if (k == QLatin1String("ArcR"))
        return QStringLiteral("R %1 → (%2, %3, %4)").arg(g("radius"), g("ex"), g("ey"), g("ez"));
    if (k == QLatin1String("ArcVia"))
        return QStringLiteral("经 (%1, %2, %3)").arg(g("wx"), g("wy"), g("wz"));
    if (k == QLatin1String("ArcCenter") || k == QLatin1String("Helix"))
        return QStringLiteral("圆心 (%1, %2, %3)").arg(g("ox"), g("oy"), g("oz"));
    if (k == QLatin1String("Poly"))
        return QStringLiteral("%1 次 → (%2, %3, %4)").arg(g("order") == QLatin1String("0") ? QStringLiteral("3") : QStringLiteral("5"),
                                                         g("ex"), g("ey"), g("ez"));
    if (k == QLatin1String("CartSpline") || k == QLatin1String("Pvt") || k == QLatin1String("Cam")) {
        int nlines = 0;
        for (QString line : n->get(QStringLiteral("points")).split(QLatin1Char('\n'))) {
            line = line.trimmed();
            if (!line.isEmpty() && !line.startsWith(QLatin1Char('#')))
                ++nlines;
        }
        if (k == QLatin1String("CartSpline"))
            return QStringLiteral("%1 个点").arg(nlines);
        if (k == QLatin1String("Pvt"))
            return QStringLiteral("%1  %2 点").arg(axis(g("axis"))).arg(nlines);
        return QStringLiteral("%1←%2  %3 点").arg(axis(g("slave")), axis(g("master"))).arg(nlines);
    }
    if (k == QLatin1String("SplineAxis"))
        return QStringLiteral("%1  样条").arg(axis(g("axis")));
    if (k == QLatin1String("Gear"))
        return QStringLiteral("%1 = %2 × %3").arg(axis(g("slave")), g("ratio"), axis(g("master")));
    if (k == QLatin1String("Gantry"))
        return g("on") == QLatin1String("1") ? QStringLiteral("脱开")
                                             : QStringLiteral("%1 / %2  ±%3").arg(axis(g("axis")), axis(g("axisb")), g("corr"));
    if (k == QLatin1String("Limits")) return QStringLiteral("%1  v=%2 a=%3").arg(axis(g("axis")), g("vmax"), g("amax"));
    if (k == QLatin1String("Delay")) return QStringLiteral("%1 s").arg(g("seconds"));
    if (k == QLatin1String("WaitIdle")) return QStringLiteral("超时 %1 ms").arg(g("timeout"));
    if (k == QLatin1String("WaitCond") || k == QLatin1String("If") || k == QLatin1String("While")) return g("cond");
    if (k == QLatin1String("Repeat")) return QStringLiteral("%1 次  (%2)").arg(g("count"), g("var"));
    if (k == QLatin1String("Path")) return QStringLiteral("过渡 %1 mm").arg(g("blend"));
    if (k == QLatin1String("Assign")) return QStringLiteral("%1 = %2").arg(g("name"), g("expr"));
    if (k == QLatin1String("Print")) return g("text");
    if (k == QLatin1String("Comment")) return g("text");
    if (k == QLatin1String("Raw")) return n->get(QStringLiteral("code")).split(QLatin1Char('\n')).value(0).trimmed();
    return QString();
}

struct Gen {
    const Program &P;
    GenOptions opt;
    GenResult res;
    QStringList lines;

    Gen(const Program &p, const GenOptions &o) : P(p), opt(o) {}

    void issue(const Node *n, int level, const QString &text) { res.issues.append({n ? n->id : QString(), level, text}); }

    void put(const QString &indent, const QString &text, const Node *n)
    {
        lines << indent + text;
        res.lineNode.insert(lines.size(), n ? n->id : QString());
    }

    QString ex(const Node *n, const char *key)
    {
        QString v = trim1(n->get(QLatin1String(key)));
        if (v.isEmpty())
            v = QStringLiteral("0");
        if (v.contains(QLatin1Char('#')))
            issue(n, Issue::Error, QStringLiteral("表达式里不能有 # ：%1").arg(v));
        else if (!balanced(v))
            issue(n, Issue::Error, QStringLiteral("括号不匹配：%1").arg(v));
        return v;
    }

    QString axisKey(const Node *n, const char *key)
    {
        const QString v = trim1(n->get(QLatin1String(key)));
        bool ok = false;
        const int i = v.toInt(&ok);
        if (!ok) {
            issue(n, Issue::Error, QStringLiteral("轴号必须是整数"));
            return QStringLiteral("0");
        }
        if (opt.axisCount > 0 && i >= opt.axisCount)
            issue(n, Issue::Error, QStringLiteral("轴号 %1 超出范围（机型只有 %2 个轴）").arg(i).arg(opt.axisCount));
        return QString::number(i);
    }

    QString axis(const Node *n) { return axisKey(n, "axis"); }

    QString poseExpr(const Node *n, char pre)
    {
        const char suf[] = "xyzabc";
        QStringList p;
        char key[3] = {pre, 0, 0};
        for (int i = 0; i < 6; ++i) {
            key[1] = suf[i];
            p << ex(n, key);
        }
        return QStringLiteral("[") + p.join(QStringLiteral(", ")) + QStringLiteral("]");
    }

    QString relPose(const Node *n)
    {
        const char suf[] = "xyzabc";
        QStringList p;
        char key[3] = {'e', 0, 0};
        for (int i = 0; i < 6; ++i) {
            key[1] = suf[i];
            p << QStringLiteral("_pose[") + QString::number(i) + QStringLiteral("] + (") + ex(n, key) + QStringLiteral(")");
        }
        return QStringLiteral("[") + p.join(QStringLiteral(", ")) + QStringLiteral("]");
    }

    struct PoseCall {
        QStringList pre;
        QString start;
        QString end;
    };

    PoseCall poses(const Node *n)
    {
        PoseCall r;
        const bool specified = n->get(QStringLiteral("startMode")) == QLatin1String("1");
        const bool relative = n->get(QStringLiteral("endMode")) == QLatin1String("1");
        if (specified)
            issue(n, Issue::Info, QStringLiteral("起点是手动指定的；若与机器当前位置不一致，机器会先猛冲到起点"));
        if (relative) {
            r.pre << QStringLiteral("_pose = ") + (specified ? poseExpr(n, 's') : QStringLiteral("r.synced_pose()"));
            r.start = QStringLiteral("_pose");
            r.end = relPose(n);
        } else {
            r.start = specified ? poseExpr(n, 's') : QStringLiteral("r.synced_pose()");
            r.end = poseExpr(n, 'e');
        }
        return r;
    }

    void checkSpeed(const Node *n, const QString &v, const QString &a)
    {
        auto bad = [](const QString &s) {
            bool ok = false;
            const double x = s.toDouble(&ok);
            return ok && !(x > 0.0);
        };
        if (bad(v) || bad(a))
            issue(n, Issue::Error, QStringLiteral("速度、加速度必须大于 0"));
    }

    QStringList splitComma(const QString &line) const
    {
        QStringList out;
        QString cur;
        int depth = 0;
        for (QChar c : line) {
            if (c == QLatin1Char('(') || c == QLatin1Char('['))
                ++depth;
            else if (c == QLatin1Char(')') || c == QLatin1Char(']'))
                --depth;
            if (c == QLatin1Char(',') && depth == 0) {
                out << cur.trimmed();
                cur.clear();
            } else {
                cur += c;
            }
        }
        out << cur.trimmed();
        while (!out.isEmpty() && out.last().isEmpty())
            out.removeLast();
        return out;
    }

    QString tablePy(const Node *n, int width, int minRows, bool flat)
    {
        const QStringList raw = n->get(QStringLiteral("points")).split(QLatin1Char('\n'));
        QStringList rows;
        for (QString line : raw) {
            const int hash = line.indexOf(QLatin1Char('#'));
            if (hash >= 0)
                line = line.left(hash);
            line = line.trimmed();
            if (line.isEmpty())
                continue;
            QStringList cells = splitComma(line);
            if (cells.size() != width) {
                issue(n, Issue::Error, QStringLiteral("点表每一行要有 %1 个数：%2").arg(width).arg(line));
                continue;
            }
            for (QString &cell : cells) {
                if (cell.contains(QLatin1Char('#')))
                    issue(n, Issue::Error, QStringLiteral("表达式里不能有 # ：%1").arg(cell));
                else if (!balanced(cell))
                    issue(n, Issue::Error, QStringLiteral("括号不匹配：%1").arg(cell));
            }
            if (flat)
                rows << cells.join(QStringLiteral(", "));
            else
                rows << QStringLiteral("[") + cells.join(QStringLiteral(", ")) + QStringLiteral("]");
        }
        if (rows.size() < minRows)
            issue(n, Issue::Error, QStringLiteral("至少要 %1 个点").arg(minRows));
        if (flat)
            return QStringLiteral("[") + rows.join(QStringLiteral(", ")) + QStringLiteral("]");
        return QStringLiteral("[") + rows.join(QStringLiteral(", ")) + QStringLiteral("]");
    }

    QString wait(const Node *n) const
    {
        return n->get(QStringLiteral("wait")) == QLatin1String("1")
                   ? QStringLiteral("r.wait_idle(%1)").arg(P.settings.waitTimeoutMs)
                   : QString();
    }

    QString vec3(const Node *n, const char *a, const char *b, const char *c)
    {
        return QStringLiteral("[%1, %2, %3]").arg(ex(n, a), ex(n, b), ex(n, c));
    }

    QString cond(const Node *n)
    {
        if (n->get(QStringLiteral("cond")).trimmed().isEmpty())
            return QStringLiteral("True");
        return ex(n, "cond");
    }

    // 叶子积木生成的代码行
    QStringList leaf(const Node *n, bool inPath)
    {
        QStringList out;
        const QString k = n->kind;
        auto add = [&](const QString &s) { if (!s.isEmpty()) out << s; };
        if (k == QLatin1String("Enable")) add(QStringLiteral("r.enable()"));
        else if (k == QLatin1String("Disable")) add(QStringLiteral("r.disable()"));
        else if (k == QLatin1String("ClearFault")) add(QStringLiteral("r.clear_fault()"));
        else if (k == QLatin1String("EStop")) add(QStringLiteral("r.estop()"));
        else if (k == QLatin1String("Home")) { add(QStringLiteral("r.home()")); add(wait(n)); }
        else if (k == QLatin1String("MoveAbs")) { add(QStringLiteral("r.move_abs(%1, %2)").arg(axis(n), ex(n, "pos"))); add(wait(n)); }
        else if (k == QLatin1String("MoveRel")) { add(QStringLiteral("r.move_rel(%1, %2)").arg(axis(n), ex(n, "delta"))); add(wait(n)); }
        else if (k == QLatin1String("MoveJoints")) {
            QString raw = trim1(n->get(QStringLiteral("joints")));
            QStringList items;
            if (raw.contains(QLatin1Char('(')))
                items << raw;
            else {
                raw.replace(QLatin1Char(';'), QLatin1Char(','));
                raw.replace(QRegularExpression(QStringLiteral("[,\\s]+")), QStringLiteral(","));
                items = raw.split(QLatin1Char(','), Qt::SkipEmptyParts);
            }
            if (items.isEmpty())
                issue(n, Issue::Error, QStringLiteral("没有填各轴目标"));
            else if (opt.axisCount > 0 && items.size() != opt.axisCount && !raw.contains(QLatin1Char('(')))
                issue(n, Issue::Warning, QStringLiteral("填了 %1 个目标，机型有 %2 个轴").arg(items.size()).arg(opt.axisCount));
            add(QStringLiteral("r.move_joints([%1])").arg(items.join(QStringLiteral(", "))));
            add(wait(n));
        } else if (k == QLatin1String("Line")) {
            const QString v = ex(n, "vmax"), a = ex(n, "amax");
            checkSpeed(n, v, a);
            const bool specified = n->get(QStringLiteral("startMode")) == QLatin1String("1");
            const bool relative = n->get(QStringLiteral("endMode")) == QLatin1String("1");
            if (!specified) {
                // line_to / line_by 先同步再读当前位姿。写成 r.move_line(r.cart_pose(), ...)
                // 会在同步之前把起点读走，轴动过之后起点是过期姿态。
                add(QStringLiteral("r.%1(%2, %3, %4)")
                        .arg(relative ? QStringLiteral("line_by") : QStringLiteral("line_to"),
                             poseExpr(n, 'e'), v, a));
            } else {
                const PoseCall pc = poses(n);
                for (const QString &line : pc.pre)
                    add(line);
                add(QStringLiteral("r.move_line(%1, %2, %3, %4)").arg(pc.start, pc.end, v, a));
            }
            add(wait(n));
        } else if (k == QLatin1String("Jog")) {
            const QString a = axis(n);
            add(QStringLiteral("r.jog_axis(%1, %2)").arg(a, ex(n, "vel")));
            add(QStringLiteral("time.sleep(%1)").arg(ex(n, "seconds")));
            add(QStringLiteral("r.jog_axis(%1, 0)").arg(a));
        } else if (k == QLatin1String("Hold")) {
            add(QStringLiteral("r.hold()"));
            add(wait(n));
        } else if (k == QLatin1String("MoveT")) {
            add(QStringLiteral("r.move_t(%1, %2)").arg(axis(n), ex(n, "pos")));
            add(wait(n));
        } else if (k == QLatin1String("ArcR") || k == QLatin1String("ArcVia") || k == QLatin1String("ArcCenter") ||
                   k == QLatin1String("Helix") || k == QLatin1String("Poly")) {
            const QString v = ex(n, "vmax");
            const QString a = ex(n, "amax");
            checkSpeed(n, v, a);
            const bool helix = k == QLatin1String("Helix");
            const bool specified = n->get(QStringLiteral("startMode")) == QLatin1String("1");
            if (specified && helix)
                issue(n, Issue::Info, QStringLiteral("起点是手动指定的；若与机器当前位置不一致，机器会先猛冲到起点"));
            const PoseCall pc = helix ? PoseCall{} : poses(n);
            const QString start = helix ? (specified ? poseExpr(n, 's') : QStringLiteral("r.synced_pose()")) : pc.start;
            auto emitCall = [&](const QString &call) {
                for (const QString &line : pc.pre)
                    add(line);
                add(call);
            };
            if (k == QLatin1String("ArcR")) {
                bool ok = false;
                const double radius = ex(n, "radius").toDouble(&ok);
                if (ok && !(radius > 0.0))
                    issue(n, Issue::Error, QStringLiteral("半径必须大于 0"));
                const QString cw = n->get(QStringLiteral("cw")) == QLatin1String("1") ? QStringLiteral("False") : QStringLiteral("True");
                emitCall(QStringLiteral("r.move_arc_r(%1, %2, %3, %4, %5, %6)")
                             .arg(start, pc.end, ex(n, "radius"), cw, v, a));
            } else if (k == QLatin1String("ArcVia")) {
                emitCall(QStringLiteral("r.move_arc_via(%1, %2, %3, %4, %5)")
                             .arg(start, poseExpr(n, 'w'), pc.end, v, a));
            } else if (k == QLatin1String("ArcCenter")) {
                const QString cw = n->get(QStringLiteral("cw")) == QLatin1String("1") ? QStringLiteral("False") : QStringLiteral("True");
                emitCall(QStringLiteral("r.move_arc_center(%1, %2, %3, %4, %5, %6)")
                             .arg(start, pc.end, vec3(n, "ox", "oy", "oz"), cw, v, a));
            } else if (helix) {
                bool ok = false;
                const double radius = ex(n, "radius").toDouble(&ok);
                if (ok && !(radius > 0.0))
                    issue(n, Issue::Error, QStringLiteral("半径必须大于 0"));
                add(QStringLiteral("r.move_helix(%1, %2, %3, %4, %5, %6, %7, %8)")
                        .arg(start, vec3(n, "ox", "oy", "oz"), vec3(n, "ux", "uy", "uz"),
                             ex(n, "radius"), ex(n, "lead"), ex(n, "turns"), v, a));
            } else {
                const QString ord = n->get(QStringLiteral("order")) == QLatin1String("0") ? QStringLiteral("3") : QStringLiteral("5");
                emitCall(QStringLiteral("r.move_poly(%1, %2, %3, %4, %5)").arg(start, pc.end, ord, v, a));
            }
            add(wait(n));
        } else if (k == QLatin1String("CartSpline")) {
            const QString v = ex(n, "vmax");
            const QString a = ex(n, "amax");
            checkSpeed(n, v, a);
            add(QStringLiteral("r.move_spline(%1, %2, %3)").arg(tablePy(n, 6, 2, false), v, a));
            add(wait(n));
        } else if (k == QLatin1String("SplineAxis")) {
            add(QStringLiteral("r.move_spline_axis(%1, %2)").arg(axis(n), tablePy(n, 1, 2, true)));
            add(wait(n));
        } else if (k == QLatin1String("Pvt")) {
            add(QStringLiteral("r.move_pvt(%1, %2)").arg(axis(n), tablePy(n, 3, 2, false)));
            add(wait(n));
        } else if (k == QLatin1String("Gear")) {
            const QString slave = axisKey(n, "slave");
            const QString master = axisKey(n, "master");
            if (slave == master)
                issue(n, Issue::Warning, QStringLiteral("从轴和主轴是同一根轴"));
            add(QStringLiteral("r.gear(%1, %2, %3)").arg(slave, master, ex(n, "ratio")));
        } else if (k == QLatin1String("Cam")) {
            const QString slave = axisKey(n, "slave");
            const QString master = axisKey(n, "master");
            if (slave == master)
                issue(n, Issue::Warning, QStringLiteral("从轴和主轴是同一根轴"));
            add(QStringLiteral("r.cam(%1, %2, %3)").arg(slave, master, tablePy(n, 3, 0, false)));
        } else if (k == QLatin1String("Gantry")) {
            const QString a = axis(n);
            const QString b = axisKey(n, "axisb");
            if (a == b)
                issue(n, Issue::Warning, QStringLiteral("轴 A 和轴 B 是同一根轴"));
            const QString corr = n->get(QStringLiteral("on")) == QLatin1String("1") ? QStringLiteral("-1") : ex(n, "corr");
            add(QStringLiteral("r.gantry(%1, %2, %3)").arg(a, b, corr));
        } else if (k == QLatin1String("CycleStats")) {
            add(QStringLiteral("print(\"@@OUT:\" + str(r.cycle_stats()), flush=True)"));
        } else if (k == QLatin1String("CycleStatsReset")) {
            add(QStringLiteral("r.cycle_stats_reset()"));
        } else if (k == QLatin1String("PathLine")) {
            if (!inPath)
                issue(n, Issue::Error, QStringLiteral("「轨迹直线」必须放在「连续轨迹」里面"));
            add(QStringLiteral("r.path_line(%1, %2, %3%4)")
                    .arg(poseExpr(n, 'e'), ex(n, "vmax"), ex(n, "amax"),
                         n->get(QStringLiteral("endMode")) == QLatin1String("1") ? QStringLiteral(", relative=True") : QString()));
        } else if (k == QLatin1String("DebugLimits")) add(QStringLiteral("r.debug_limits()"));
        else if (k == QLatin1String("Limits")) {
            add(QStringLiteral("r.set_limits(%1, %2, %3, %4)").arg(axis(n), ex(n, "vmax"), ex(n, "amax"), ex(n, "jerk")));
        } else if (k == QLatin1String("WaitIdle")) add(QStringLiteral("r.wait_idle(%1)").arg(ex(n, "timeout")));
        else if (k == QLatin1String("Delay")) add(QStringLiteral("time.sleep(%1)").arg(ex(n, "seconds")));
        else if (k == QLatin1String("WaitCond"))
            add(QStringLiteral("r.wait_until(lambda: %1, %2)").arg(cond(n), ex(n, "timeoutS")));
        else if (k == QLatin1String("Break")) add(QStringLiteral("break"));
        else if (k == QLatin1String("Stop")) add(QStringLiteral("raise SystemExit"));
        else if (k == QLatin1String("Assign")) {
            const QString name = trim1(n->get(QStringLiteral("name")));
            if (!isIdent(name)) {
                issue(n, Issue::Error, QStringLiteral("变量名「%1」不合法（字母/数字/下划线，不能以数字开头）").arg(name));
                add(QStringLiteral("pass"));
            } else
                add(QStringLiteral("%1 = %2").arg(name, ex(n, "expr")));
        } else if (k == QLatin1String("Print")) {
            QString t = n->get(QStringLiteral("text"));
            t.replace(QLatin1Char('\n'), QLatin1Char(' '));
            t.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
            t.replace(QLatin1Char('"'), QStringLiteral("\\\""));
            add(QStringLiteral("print(f\"@@OUT:%1\", flush=True)").arg(t));
        } else if (k == QLatin1String("Comment")) {
            const QStringList parts = n->get(QStringLiteral("text")).split(QLatin1Char('\n'));
            for (const QString &l : parts)
                add(QStringLiteral("# ") + l);
        } else if (k == QLatin1String("Raw")) {
            const QStringList parts = n->get(QStringLiteral("code")).split(QLatin1Char('\n'));
            for (const QString &l : parts)
                add(l);
            if (out.isEmpty())
                add(QStringLiteral("pass"));
        }
        return out;
    }

    void head(const Node *n) { res.headLine.insert(n->id, lines.size() + 1); }

    void seq(const QList<Node *> &list, const QString &indent, int loops, bool inPath)
    {
        for (const Node *n : list)
            node(n, indent, loops, inPath);
    }

    void body(const Node *owner, int slot, const QString &indent, int loops, bool inPath)
    {
        const int before = lines.size();
        seq(owner->body[slot], indent + QStringLiteral("    "), loops, inPath);
        if (lines.size() == before) {
            put(indent + QStringLiteral("    "), QStringLiteral("pass"), owner);
            if (owner->body[slot].isEmpty() && owner->kind != QLatin1String("If"))
                issue(owner, Issue::Warning, QStringLiteral("里面是空的"));
        }
    }

    void node(const Node *n, const QString &indent, int loops, bool inPath)
    {
        const KindDef *d = n->def();
        if (!d)
            return;
        head(n);
        if (n->disabled) {
            put(indent, QStringLiteral("# [已禁用] ") + d->title, n);
            return;
        }
        if (opt.trace)
            put(indent, QStringLiteral("r.trace(\"%1\")").arg(n->id), n);
        const QString k = n->kind;
        if (k == QLatin1String("If")) {
            put(indent, QStringLiteral("if %1:").arg(cond(n)), n);
            body(n, 0, indent, loops, inPath);
            put(indent, QStringLiteral("else:"), n);
            body(n, 1, indent, loops, inPath);
        } else if (k == QLatin1String("Repeat")) {
            QString var = trim1(n->get(QStringLiteral("var")));
            if (!isIdent(var)) {
                issue(n, Issue::Error, QStringLiteral("计数变量名「%1」不合法").arg(var));
                var = QStringLiteral("i");
            }
            const QString cnt = ex(n, "count");
            static const QRegularExpression plainInt(QStringLiteral("^\\d+$"));
            put(indent, QStringLiteral("for %1 in range(%2):")
                            .arg(var, plainInt.match(cnt).hasMatch() ? cnt : QStringLiteral("int(%1)").arg(cnt)), n);
            body(n, 0, indent, loops + 1, inPath);
        } else if (k == QLatin1String("While")) {
            put(indent, QStringLiteral("while %1:").arg(cond(n)), n);
            body(n, 0, indent, loops + 1, inPath);
        } else if (k == QLatin1String("Path")) {
            put(indent, QStringLiteral("r.path_begin(%1)").arg(ex(n, "blend")), n);
            const int before = lines.size();
            seq(n->body[0], indent, loops, true);
            if (lines.size() == before)
                issue(n, Issue::Warning, QStringLiteral("连续轨迹里没有「轨迹直线」"));
            for (const Node *c : n->body[0])
                if (c->kind != QLatin1String("PathLine") && c->kind != QLatin1String("Comment") && !c->disabled)
                    issue(c, Issue::Warning, QStringLiteral("连续轨迹里只应放「轨迹直线」，其它积木会立即执行而不是排队"));
            put(indent, QStringLiteral("r.path_run(%1)").arg(P.settings.waitTimeoutMs), n);
        } else {
            if (k == QLatin1String("Break") && loops == 0)
                issue(n, Issue::Error, QStringLiteral("「跳出循环」必须放在「重复」或「当」里面"));
            const QStringList code = leaf(n, inPath);
            for (const QString &l : code)
                put(indent, l, n);
            if (code.isEmpty() && !opt.trace)
                put(indent, QStringLiteral("pass"), n);
        }
    }

    GenResult run()
    {
        if (!opt.trace) {
            lines << QStringLiteral("# 由流程图生成（EtCATapp）。运行环境已提供 robot 对象 r。");
            lines << QStringLiteral("import time");
            lines << QStringLiteral("r.ensure_started()  # 确保实时任务已启动（脚本进程里新打开的机型默认没有 RT）");
            lines << QString();
        } else {
            lines << QStringLiteral("import time");
            lines << QStringLiteral("r.ensure_started()");
        }
        seq(P.root()->body[0], QString(), 0, false);
        if (P.root()->body[0].isEmpty())
            issue(nullptr, Issue::Info, QStringLiteral("程序是空的：点画布上的 + 添加积木"));
        res.code = lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
        return res;
    }
};

GenResult Program::generate(const GenOptions &opt) const
{
    Gen g(*this, opt);
    return g.run();
}

QStringList Program::codeOf(const Node *n) const
{
    GenOptions o;
    Gen g(*this, o);
    const QString k = n->kind;
    if (k == QLatin1String("If")) return {QStringLiteral("if %1:").arg(g.cond(n)), QStringLiteral("    ..."), QStringLiteral("else:"), QStringLiteral("    ...")};
    if (k == QLatin1String("Repeat")) return {QStringLiteral("for %1 in range(%2):").arg(trim1(n->get(QStringLiteral("var"))), g.ex(n, "count")), QStringLiteral("    ...")};
    if (k == QLatin1String("While")) return {QStringLiteral("while %1:").arg(g.cond(n)), QStringLiteral("    ...")};
    if (k == QLatin1String("Path")) return {QStringLiteral("r.path_begin(%1)").arg(g.ex(n, "blend")), QStringLiteral("..."), QStringLiteral("r.path_run()")};
    return g.leaf(n, true);
}

// ------------------------------------------------------------------ examples

const QList<Example> &examples()
{
    static const QList<Example> ex = [] {
        QList<Example> list;
        auto add = [](Program &p, Node *parent, int slot, const char *kind,
                      std::initializer_list<std::pair<const char *, QString>> params = {}) {
            Node *n = p.create(QLatin1String(kind));
            for (const auto &kv : params)
                n->set(QLatin1String(kv.first), kv.second);
            p.insert(parent, slot, 1 << 20, n);
            return n;
        };
        list << Example{QStringLiteral("往返运动（循环）"),
                        QStringLiteral("使能后降到调试速度，X 轴在 0 与 50 之间往返 3 次。"),
                        [add](Program &p) {
                            Node *r = p.root();
                            add(p, r, 0, "Enable");
                            add(p, r, 0, "DebugLimits");
                            Node *rep = add(p, r, 0, "Repeat", {{"count", QStringLiteral("3")}, {"var", QStringLiteral("i")}});
                            add(p, rep, 0, "MoveAbs", {{"axis", QStringLiteral("0")}, {"pos", QStringLiteral("50")}});
                            add(p, rep, 0, "MoveAbs", {{"axis", QStringLiteral("0")}, {"pos", QStringLiteral("0")}});
                            add(p, rep, 0, "Print", {{"text", QStringLiteral("第 {i+1} 次往返完成")}});
                        }};
        list << Example{QStringLiteral("矩形轨迹（连续轨迹）"),
                        QStringLiteral("XY 平面画 40×30 的矩形，四个角平滑过渡，不停顿。"),
                        [add](Program &p) {
                            Node *r = p.root();
                            add(p, r, 0, "Enable");
                            add(p, r, 0, "DebugLimits");
                            add(p, r, 0, "Line", {{"ex", QStringLiteral("0")}, {"ey", QStringLiteral("0")}, {"ez", QStringLiteral("0")}});
                            Node *path = add(p, r, 0, "Path", {{"blend", QStringLiteral("2")}});
                            const char *pts[4][2] = {{"40", "0"}, {"40", "30"}, {"0", "30"}, {"0", "0"}};
                            for (auto &pt : pts)
                                add(p, path, 0, "PathLine", {{"ex", QString::fromLatin1(pt[0])}, {"ey", QString::fromLatin1(pt[1])}, {"ez", QStringLiteral("0")}});
                        }};
        list << Example{QStringLiteral("点阵扫描（嵌套循环）"),
                        QStringLiteral("4×3 点阵，每个点停 0.2 秒。里面的数值框直接用循环变量 i、j 算坐标。"),
                        [add](Program &p) {
                            Node *r = p.root();
                            add(p, r, 0, "Enable");
                            add(p, r, 0, "DebugLimits");
                            Node *a = add(p, r, 0, "Repeat", {{"count", QStringLiteral("4")}, {"var", QStringLiteral("i")}});
                            Node *b = add(p, a, 0, "Repeat", {{"count", QStringLiteral("3")}, {"var", QStringLiteral("j")}});
                            add(p, b, 0, "Line", {{"ex", QStringLiteral("i*10")}, {"ey", QStringLiteral("j*10")}, {"ez", QStringLiteral("0")}});
                            add(p, b, 0, "Delay", {{"seconds", QStringLiteral("0.2")}});
                            add(p, r, 0, "Line", {{"ex", QStringLiteral("0")}, {"ey", QStringLiteral("0")}, {"ez", QStringLiteral("0")}});
                        }};
        list << Example{QStringLiteral("条件分支"),
                        QStringLiteral("走到 X=30 后根据位置判断，分别输出不同信息。"),
                        [add](Program &p) {
                            Node *r = p.root();
                            add(p, r, 0, "Enable");
                            add(p, r, 0, "DebugLimits");
                            add(p, r, 0, "MoveAbs", {{"axis", QStringLiteral("0")}, {"pos", QStringLiteral("30")}});
                            Node *iff = add(p, r, 0, "If", {{"cond", QStringLiteral("r.pos(0) > 20")}});
                            add(p, iff, 0, "Print", {{"text", QStringLiteral("X 已超过 20：{r.pos(0):.2f}")}});
                            add(p, iff, 1, "Print", {{"text", QStringLiteral("X 还没到 20")}});
                            add(p, r, 0, "MoveAbs", {{"axis", QStringLiteral("0")}, {"pos", QStringLiteral("0")}});
                        }};
        return list;
    }();
    return ex;
}

} // namespace flow
