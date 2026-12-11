#ifndef ETCAPP_FLOWPROPS_H
#define ETCAPP_FLOWPROPS_H

#include "widgets/flowmodel.h"

#include <QWidget>

class QGridLayout;
class QLabel;
class QPlainTextEdit;
class QTimer;
class QVBoxLayout;

namespace etcapp {
class RobotSession;
}

/**
 * 右侧属性面板：按选中积木的类型动态生成表单。
 *   · 轴下拉列出真实机型的轴（X / Y / Z …），不用记轴号
 *   · 数值框可以写表达式（如 i*10），非法时变红
 *   · 示教：一键把机器当前位置填进目标
 *   · 底部实时显示这个积木会生成的 Python，边做边学
 */
class FlowProps : public QWidget
{
    Q_OBJECT

public:
    explicit FlowProps(flow::Program *prog, QWidget *parent = nullptr);

    void setSession(etcapp::RobotSession *s) { m_session = s; }
    void showNode(flow::Node *n); // nullptr → 程序设置 + 快速上手
    void setReadOnly(bool ro);
    void focusFirstField();
    void refreshAxes() { if (m_node) rebuild(); }

Q_SIGNALS:
    void edited(const QString &nodeId, bool commit); // commit=false：输入过程中；true：输入完成
    void settingsEdited();
    void status(const QString &message);

private:
    struct Row {
        flow::Field f;
        QWidget *label = nullptr;
        QWidget *editor = nullptr;
    };

    void rebuild();
    void buildSettings();
    void updateVisibility();
    void refreshPreview();
    void addTeach();
    int axisCount() const;
    QString axisLabel(int i) const;
    void setValue(const QString &key, const QString &value, bool commit);
    bool exprLooksBad(const QString &s) const;
    bool readSnapshot(QVector<double> *joints, double cart[3], QVector<QString> *units, double abc[3] = nullptr) const;

    flow::Program *m_prog;
    etcapp::RobotSession *m_session = nullptr;
    flow::Node *m_node = nullptr;
    bool m_readOnly = false;

    QVBoxLayout *m_root = nullptr;
    QWidget *m_body = nullptr;
    QWidget *m_form = nullptr;
    QGridLayout *m_grid = nullptr;
    QPlainTextEdit *m_preview = nullptr;
    QLabel *m_previewTitle = nullptr;
    QTimer *m_codeTimer = nullptr;
    QList<Row> m_rows;
};

#endif
