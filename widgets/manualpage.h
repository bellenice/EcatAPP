#ifndef MANUALPAGE_H
#define MANUALPAGE_H

#include "core/gateway_types.h"

#include <QWidget>
#include <QVector>

class QButtonGroup;
class QCheckBox;
class QDoubleSpinBox;
class QFrame;
class QGridLayout;
class QLabel;
class QPushButton;
class QRadioButton;
class QToolButton;
class QVBoxLayout;

namespace etcapp {
class RobotSession;
}

/**
 * 手动调试页。从上到下：
 *   就绪条      连接 → 启动 RT → 使能，告诉用户"下一步该做什么"
 *   单轴控制    每轴一行：反馈位置 / 点动 −＋ / 点动速度 / 目标位置 / 移动
 *   笛卡尔点动  X Y Z（可展开姿态 ABC）
 *   直线插补    起点默认取当前位置；起点与当前位置不一致时弹窗确认
 *   运动参数    每轴速度/加速度/加加速度限制；一键「调试限速」
 *
 * 速度从哪里来（调试中最容易混淆的点）：
 *   单轴定位 / 联动       → 运动参数表里的轴限幅（SET_LIMITS）
 *   点动                  → 该轴「点动速度」；加速度取该轴限幅的加速度
 *   直线 / 圆弧插补       → 直线插补卡片里的速度 / 加速度（XYZ 机型不受轴限幅约束）
 */
class ManualPage : public QWidget
{
    Q_OBJECT

public:
    explicit ManualPage(etcapp::RobotSession *session, QWidget *parent = nullptr);

    /** 兼容旧接口：轴数现在由快照自动识别。 */
    void setAxisCount(int axes) { Q_UNUSED(axes); }

public Q_SLOTS:
    void setRecordChecked(bool on);

Q_SIGNALS:
    void motionRecorded(const QString &line);
    void recordToggled(bool on);

protected:
    void hideEvent(QHideEvent *e) override;
    void changeEvent(QEvent *e) override;
    bool eventFilter(QObject *obj, QEvent *ev) override;

private Q_SLOTS:
    void onPhase(etcapp::SessionPhase phase);
    void onSnapshot(const etcapp::Snapshot &snap);
    void onLimits(const QVector<double> &vmax, const QVector<double> &amax, const QVector<double> &jerk);

private:
    struct AxisRow {
        QLabel *name = nullptr;
        QLabel *feedback = nullptr;
        QToolButton *minus = nullptr;
        QToolButton *plus = nullptr;
        QDoubleSpinBox *jogSpeed = nullptr;
        QDoubleSpinBox *target = nullptr;
        QPushButton *go = nullptr;
    };
    struct LimitRow {
        QLabel *name = nullptr;
        QDoubleSpinBox *vmax = nullptr;
        QDoubleSpinBox *amax = nullptr;
        QDoubleSpinBox *jerk = nullptr;
        double ref[3] = {0, 0, 0}; // 首次从控制器读到的值（机型文件里的原值）
    };

    // ---- 构建
    void buildUi();
    QFrame *makeCard(const QString &title, QVBoxLayout **body, QWidget **titleExtra = nullptr);
    void rebuildAxes(const etcapp::Snapshot &snap);

    // ---- 状态
    void refreshReadiness();
    void setMotionEnabled(bool ready, bool running);
    QString axisName(int i) const;
    QString axisUnit(int i) const;
    bool poseNow(double out[3]);

    // ---- 动作
    void jogAxisPress(int axis, int sign);
    void jogCartPress(int axis, int sign, bool rotation);
    void jogRelease();
    void stopAllJogs();
    void moveAbsAxis(int axis);
    void moveAllToTargets();
    void fillTargetsFromFeedback();
    void doHome();
    void doMoveLine();
    bool ensureCartSync();
    void doPathEnd();
    void onLookaheadToggled(bool on);
    void updateLinePreview();
    void syncLineFields();

    bool readLimits(bool quiet);
    void applyLimits();
    void applyDebugLimits();
    void restoreMachineLimits();
    void refreshLimitWarning();
    bool limitsLookLarge() const;

    // ---- 成员
    etcapp::RobotSession *m_session = nullptr;
    etcapp::Snapshot m_snap;
    etcapp::SessionPhase m_phase = etcapp::SessionPhase::Disconnected;
    bool m_haveSnap = false;
    bool m_ready = false;
    bool m_limitsLoaded = false;
    bool m_limitsBusy = false;
    bool m_autoLimits = true;
    int m_axes = 0;
    QString m_unitSig;

    // 就绪条
    QLabel *m_stepLink = nullptr;
    QLabel *m_stepRt = nullptr;
    QLabel *m_stepEn = nullptr;
    QLabel *m_hint = nullptr;
    QCheckBox *m_record = nullptr;

    // 卡片
    QFrame *m_axisCard = nullptr;
    QFrame *m_cartCard = nullptr;
    QFrame *m_lineCard = nullptr;
    QFrame *m_limitCard = nullptr;

    // 单轴
    QGridLayout *m_axisGrid = nullptr;
    QVector<AxisRow> m_rows;
    QButtonGroup *m_stepGroup = nullptr;
    QVector<QToolButton *> m_stepBtns;
    double m_steps[4] = {0.01, 0.1, 1.0, 10.0};
    QPushButton *m_btnMoveAll = nullptr;
    QPushButton *m_btnFill = nullptr;
    QPushButton *m_btnHome = nullptr;

    // 笛卡尔点动
    QDoubleSpinBox *m_cartSpeed = nullptr;
    QCheckBox *m_showRot = nullptr;
    QDoubleSpinBox *m_rotSpeed = nullptr;
    QWidget *m_rotRow = nullptr;
    QWidget *m_zRow = nullptr;
    QVector<QToolButton *> m_cartBtns;

    // 直线插补
    QRadioButton *m_startCurrent = nullptr;
    QRadioButton *m_startManual = nullptr;
    QDoubleSpinBox *m_start[3] = {nullptr, nullptr, nullptr};
    QRadioButton *m_endAbs = nullptr;
    QRadioButton *m_endRel = nullptr;
    QDoubleSpinBox *m_end[3] = {nullptr, nullptr, nullptr};
    QPushButton *m_btnEndFromCur = nullptr;
    QDoubleSpinBox *m_lvmax = nullptr;
    QDoubleSpinBox *m_lamax = nullptr;
    QLabel *m_linePreview = nullptr;
    QPushButton *m_btnRunLine = nullptr;
    QCheckBox *m_look = nullptr;
    QDoubleSpinBox *m_blend = nullptr;
    QPushButton *m_btnPathEnd = nullptr;
    QLabel *m_queueLabel = nullptr;
    int m_queued = 0;
    // 轴级运动（点动/定位）之后，笛卡尔控制器内部位姿过期；下一条直线前需重同步
    bool m_cartStale = true;
    double m_queueEnd[3] = {0, 0, 0};

    // 运动参数
    QGridLayout *m_limitGrid = nullptr;
    QVector<LimitRow> m_limRows;
    QLabel *m_limitWarn = nullptr;
    QPushButton *m_btnReadLim = nullptr;
    QPushButton *m_btnApplyLim = nullptr;
    QPushButton *m_btnDebugLim = nullptr;
    QPushButton *m_btnRestoreLim = nullptr;

    // 点动状态：-1 无；>=0 单轴；-2 笛卡尔
    int m_jogAxis = -1;
    bool m_jogCart = false;
};

#endif
