#ifndef ETCAPP_GATEWAY_TYPES_H
#define ETCAPP_GATEWAY_TYPES_H

#include <QMetaType>
#include <QString>
#include <QVector>
#include <QtGlobal>

namespace etcapp {

enum {
    FlagEnabled = 1u,
    FlagFault = 2u,
    FlagCommOk = 4u,
    FlagRtRunning = 8u,
    FlagBusy = 16u
};

enum class SessionPhase {
    Disconnected = 0,
    TcpConnected, /**< TCP 已通，尚未 OPEN */
    Opened,       /**< 已 OPEN，尚未 START */
    Running       /**< 已 START；使能看 snapshot.flags */
};

struct Snapshot {
    int abi = 0;
    int axes = 0;
    quint32 flags = 0;
    quint32 wc = 0;
    quint64 overrun = 0;
    QVector<double> joints;
    QVector<double> target;
    double xyz[3] = {0, 0, 0};
    double abc[3] = {0, 0, 0}; /**< 姿态，度 */
    QVector<quint16> sw;
    QVector<QString> units;
    int state = 0;
    quint64 seq = 0;

    /** 所有轴都是平移轴(mm)，且不超过 3 根：XYZ 直角平台，TCP 就是关节本身。 */
    bool isCartesianStage() const
    {
        if (units.isEmpty() || units.size() > 3)
            return false;
        for (const QString &u : units)
            if (u != QLatin1String("mm"))
                return false;
        return true;
    }

    /**
     * 当前笛卡尔位置 (mm)，用作直线/圆弧的起点。
     *
     * 不能直接用 xyz：SDK 的 cart_xyz 取自笛卡尔控制器的内部指令位姿，
     * 单轴/关节运动不会更新它，关节动过之后会是过期值。
     * XYZ 直角平台用关节指令值（没有指令时用反馈）；其它构型只能退回 xyz。
     */
    void cartesianPose(double out[3]) const
    {
        out[0] = xyz[0];
        out[1] = xyz[1];
        out[2] = xyz[2];
        if (!isCartesianStage())
            return;
        const QVector<double> &src = target.size() >= units.size() ? target : joints;
        for (int i = 0; i < 3; ++i)
            out[i] = i < src.size() ? src[i] : 0.0;
    }

    bool enabled() const { return flags & FlagEnabled; }
    bool fault() const { return flags & FlagFault; }
    bool commOk() const { return flags & FlagCommOk; }
    bool rtRunning() const { return flags & FlagRtRunning; }
    bool busy() const { return flags & FlagBusy; }
};

struct CommandResult {
    bool ok = false;
    int code = 0;       /**< ERR 码；OK 时为 0 */
    QString raw;        /**< 整行回复 */
    QString payload;    /**< OK 后正文，或 ERR 说明 */
};

} // namespace etcapp

Q_DECLARE_METATYPE(etcapp::Snapshot)
Q_DECLARE_METATYPE(etcapp::SessionPhase)

#endif
