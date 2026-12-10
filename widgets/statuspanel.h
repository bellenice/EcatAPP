#ifndef STATUSPANEL_H
#define STATUSPANEL_H

#include "core/gateway_types.h"

#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;
class QFrame;
class StatusChip;

/**
 * 右侧「控制器状态」面板。
 *
 *  ┌ 故障/停滞横幅（仅异常时出现，故障时带「清除故障」）
 *  ├ 通信 / 实时 / 使能 / 运动  四个状态灯
 *  ├ 轴状态：CiA402 状态字解码 + 反馈位置 + 跟随误差(指令-反馈)
 *  ├ TCP 位置 (X Y Z)
 *  └ 诊断：快照序号、周期过载、EtherCAT 工作计数
 */
class StatusPanel : public QWidget
{
    Q_OBJECT

public:
    explicit StatusPanel(QWidget *parent = nullptr);

Q_SIGNALS:
    void clearFaultRequested();

public Q_SLOTS:
    void setPhase(etcapp::SessionPhase phase);
    void setEndpoint(const QString &text);
    void updateSnapshot(const etcapp::Snapshot &snap);
    void clearSnapshot();
    /** 故障原因（控制器 LASTERR），显示在故障横幅里。 */
    void setFaultDetail(const QString &text);

private:
    void resetChips();
    void showBanner(const QString &text, bool isFault);
    void hideBanner();

    etcapp::SessionPhase m_phase = etcapp::SessionPhase::Disconnected;

    QFrame *m_banner = nullptr;
    QLabel *m_bannerText = nullptr;
    QPushButton *m_bannerBtn = nullptr;

    QLabel *m_endpoint = nullptr;
    StatusChip *m_chipLink = nullptr;
    StatusChip *m_chipRt = nullptr;
    StatusChip *m_chipEn = nullptr;
    StatusChip *m_chipMotion = nullptr;

    QTableWidget *m_axisTable = nullptr;
    QLabel *m_tcp[3] = {nullptr, nullptr, nullptr};
    QLabel *m_tcpTitle = nullptr;
    QLabel *m_seq = nullptr;
    QLabel *m_overrun = nullptr;
    QLabel *m_wc = nullptr;

    QString m_faultDetail;
    quint64 m_lastSeq = 0;
    int m_sameSeq = 0;
    quint64 m_lastOverrun = 0;
    bool m_haveOverrun = false;
};

#endif
