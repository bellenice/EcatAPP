#ifndef CONNECTDIALOG_H
#define CONNECTDIALOG_H

#include "core/robot_session.h"

#include <QDialog>
#include <QString>

class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;

class ConnectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConnectDialog(QWidget *parent = nullptr);

    QString host() const;
    quint16 port() const;
    etcapp::RobotSession::OpenMode openMode() const;
    QString machinePath() const;

private:
    void browseMachine();
    void syncModeUi();

    QLineEdit *m_host = nullptr;
    QSpinBox *m_port = nullptr;
    QComboBox *m_mode = nullptr;
    QLineEdit *m_machinePath = nullptr;
    QLabel *m_hint = nullptr;
};

#endif
