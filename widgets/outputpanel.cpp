#include "outputpanel.h"
#include "ui_OutputPanel.h"

#include <QColor>
#include <QScrollBar>
#include <QTextCharFormat>
#include <QTextCursor>

OutputPanel::OutputPanel(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::OutputPanel)
{
    ui->setupUi(this);
}

OutputPanel::~OutputPanel()
{
    delete ui;
}

void OutputPanel::appendLine(const QString &text)
{
    QString line = text;
    QTextCharFormat fmt;
    if (line.startsWith(QLatin1String("@@OUT:"))) {
        line = line.mid(6);
        fmt.setForeground(QColor(QStringLiteral("#2E9E6B")));
    } else {
        fmt.setForeground(ui->outputEdit->palette().color(QPalette::Text));
    }
    QTextCursor cursor = ui->outputEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(line + QLatin1Char('\n'), fmt);
    ui->outputEdit->setTextCursor(cursor);
    scrollToLatest();
}

void OutputPanel::clear()
{
    ui->outputEdit->clear();
}

void OutputPanel::scrollToLatest()
{
    QTextCursor cursor = ui->outputEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    ui->outputEdit->setTextCursor(cursor);
    ui->outputEdit->ensureCursorVisible();
    if (auto *bar = ui->outputEdit->verticalScrollBar())
        bar->setValue(bar->maximum());
}
