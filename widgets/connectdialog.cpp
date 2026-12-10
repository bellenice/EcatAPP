#include "widgets/connectdialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QVBoxLayout>

ConnectDialog::ConnectDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("连接网关"));
    setModal(true);
    resize(560, 300);

    m_host = new QLineEdit(QStringLiteral("127.0.0.1"), this);
    m_port = new QSpinBox(this);
    m_port->setRange(1, 65535);
    m_port->setValue(5555);

    m_mode = new QComboBox(this);
    m_mode->addItem(tr("仿真 MOCK"),
                    static_cast<int>(etcapp::RobotSession::OpenMode::Mock));
    m_mode->addItem(tr("网关默认机型 DEFAULT"),
                    static_cast<int>(etcapp::RobotSession::OpenMode::Default));
    m_mode->addItem(tr("上传机型文件 .JSON"),
                    static_cast<int>(etcapp::RobotSession::OpenMode::MachineFile));

    m_machinePath = new QLineEdit(this);
    m_machinePath->setPlaceholderText(tr("浏览选择机型 JSON"));
    auto *browse = new QPushButton(tr("浏览…"), this);
    auto *pathRow = new QWidget(this);
    auto *pathLayout = new QHBoxLayout(pathRow);
    pathLayout->setContentsMargins(0, 0, 0, 0);
    pathLayout->addWidget(m_machinePath, 1);
    pathLayout->addWidget(browse);

    QSettings s;
    const QString lastFile = s.value(QStringLiteral("connect/lastMachineFile")).toString();
    if (!lastFile.isEmpty())
        m_machinePath->setText(lastFile);
    const int lastMode = s.value(QStringLiteral("connect/mode"), 0).toInt();
    if (lastMode >= 0 && lastMode < m_mode->count())
        m_mode->setCurrentIndex(lastMode);

    m_hint = new QLabel(this);
    m_hint->setWordWrap(true);
    m_hint->setObjectName(QStringLiteral("propHint"));

    auto *form = new QFormLayout;
    form->addRow(tr("主机"), m_host);
    form->addRow(tr("端口"), m_port);
    form->addRow(tr("机型"), m_mode);
    form->addRow(tr("机型文件"), pathRow);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QObject::connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        QSettings s;
        s.setValue(QStringLiteral("connect/mode"), m_mode->currentIndex());
        if (!m_machinePath->text().trimmed().isEmpty())
            s.setValue(QStringLiteral("connect/lastMachineFile"), m_machinePath->text().trimmed());
        accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    QObject::connect(browse, &QPushButton::clicked, this, &ConnectDialog::browseMachine);
    QObject::connect(m_mode, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     [this](int) { syncModeUi(); });

    auto *root = new QVBoxLayout(this);
    root->addLayout(form);
    root->addWidget(m_hint);
    root->addWidget(buttons);
    syncModeUi();
}

QString ConnectDialog::host() const
{
    return m_host->text().trimmed();
}

quint16 ConnectDialog::port() const
{
    return static_cast<quint16>(m_port->value());
}

etcapp::RobotSession::OpenMode ConnectDialog::openMode() const
{
    return static_cast<etcapp::RobotSession::OpenMode>(m_mode->currentData().toInt());
}

QString ConnectDialog::machinePath() const
{
    return m_machinePath->text().trimmed();
}

void ConnectDialog::browseMachine()
{
    QString start = m_machinePath->text().trimmed();
    if (start.isEmpty() || !QFileInfo::exists(start))
        start = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    else
        start = QFileInfo(start).absolutePath();

    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择机型 JSON"), start, tr("JSON (*.json);;All (*)"));
    if (!path.isEmpty()) {
        m_machinePath->setText(path);
        m_mode->setCurrentIndex(2);
        syncModeUi();
    }
}

void ConnectDialog::syncModeUi()
{
    const auto mode = openMode();
    const bool needFile = mode == etcapp::RobotSession::OpenMode::MachineFile;
    m_machinePath->setEnabled(needFile);
    if (mode == etcapp::RobotSession::OpenMode::Mock) {
        m_hint->setText(tr(
            "OPEN MOCK。不上传机型、不访问 EtherCAT。测界面请用这一项。连接后会自动启动 RT。"));
    } else if (mode == etcapp::RobotSession::OpenMode::Default) {
        m_hint->setText(tr(
            "OPEN DEFAULT。机型由网关启动参数决定\n"
            "controller_ecs_gateway --machine <现场机型.json>\n"
            "连接只 OPEN，不自动 START。确认 ethercat slaves 后再点「启动RT」。"));
    } else {
        m_hint->setText(tr(
            "把本次浏览到的 JSON 内容发给网关。\n"
            "连接只 OPEN，不自动 START。确认 ethercat slaves 后再点「启动RT」。"));
    }
}
