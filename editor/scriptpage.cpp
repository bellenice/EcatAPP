#include "editor/scriptpage.h"

#include "editor/codeeditor.h"
#include "editor/highlighter.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QFont>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTableWidget>
#include <QTextCursor>
#include <QVBoxLayout>

ScriptPage::ScriptPage(QWidget *parent)
    : QWidget(parent)
{
    m_editor = new CodeEditor(this);
    QFont mono(QStringLiteral("monospace"));
    mono.setStyleHint(QFont::TypeWriter);
    mono.setPointSize(11);
    m_editor->setFont(mono);
    new PythonHighlighter(m_editor->document());

    m_vars = new QTableWidget(0, 2, this);
    m_vars->setHorizontalHeaderLabels({tr("变量"), tr("值")});
    m_vars->horizontalHeader()->setStretchLastSection(true);
    m_vars->verticalHeader()->setVisible(false);
    m_vars->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_vars->setSelectionBehavior(QAbstractItemView::SelectRows);

    m_record = new QCheckBox(tr("录制运动"), this);
    m_recordLog = new QPlainTextEdit(this);
    m_recordLog->setReadOnly(true);
    m_recordLog->setMaximumBlockCount(500);
    m_recordLog->setPlaceholderText(tr("录制到的运动行会出现在这里"));

    auto *right = new QWidget(this);
    auto *rightLay = new QVBoxLayout(right);
    rightLay->setContentsMargins(0, 0, 0, 0);
    rightLay->addWidget(new QLabel(tr("变量"), right));
    rightLay->addWidget(m_vars, 2);
    rightLay->addWidget(m_record);
    rightLay->addWidget(new QLabel(tr("录制缓冲"), right));
    rightLay->addWidget(m_recordLog, 1);

    auto *split = new QSplitter(Qt::Horizontal, this);
    split->addWidget(m_editor);
    split->addWidget(right);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 1);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(split);

    QObject::connect(m_editor, &CodeEditor::breakpointsChanged, this,
                     &ScriptPage::breakpointsChanged);
    QObject::connect(m_record, &QCheckBox::toggled, this, &ScriptPage::recordingChanged);
}

void ScriptPage::setRecording(bool on)
{
    if (!m_record || m_record->isChecked() == on)
        return;
    m_record->setChecked(on);
}

void ScriptPage::setVariables(const QVariantMap &vars)
{
    m_vars->setRowCount(0);
    int r = 0;
    for (auto it = vars.begin(); it != vars.end(); ++it, ++r) {
        m_vars->insertRow(r);
        m_vars->setItem(r, 0, new QTableWidgetItem(it.key()));
        m_vars->setItem(r, 1, new QTableWidgetItem(it.value().toString()));
    }
}

void ScriptPage::appendRecordLine(const QString &line)
{
    if (line.isEmpty())
        return;
    m_recordLog->appendPlainText(line);
    if (isRecording()) {
        QTextCursor c = m_editor->textCursor();
        c.movePosition(QTextCursor::End);
        if (!m_editor->toPlainText().isEmpty() &&
            !m_editor->toPlainText().endsWith(QLatin1Char('\n')))
            c.insertText(QStringLiteral("\n"));
        c.insertText(line);
        if (!line.endsWith(QLatin1Char('\n')))
            c.insertText(QStringLiteral("\n"));
        m_editor->setTextCursor(c);
    }
}

bool ScriptPage::isRecording() const
{
    return m_record && m_record->isChecked();
}

QString ScriptPage::sourceText() const
{
    return m_editor->toPlainText();
}

void ScriptPage::setSourceText(const QString &text)
{
    m_editor->setPlainText(text);
}

QSet<int> ScriptPage::breakpoints() const
{
    return m_editor->breakpoints();
}
