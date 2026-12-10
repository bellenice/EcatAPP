#include "toolpage.h"
#include "ui_ToolPage.h"

#include <QPushButton>

ToolPage::ToolPage(const QString &title, const QString &description, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ToolPage)
{
    ui->setupUi(this);
    ui->documentTitle->setText(title);
    ui->documentHint->setText(description);

    connect(ui->runButton, &QPushButton::clicked, this, [this] {
        ui->documentState->setText(tr("已发送请求，等待控制器返回数据..."));
    });
}

ToolPage::~ToolPage()
{
    delete ui;
}
