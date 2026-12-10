#ifndef ETCAPP_SCRIPTPAGE_H
#define ETCAPP_SCRIPTPAGE_H

#include <QSet>
#include <QVariantMap>
#include <QWidget>

class CodeEditor;
class QCheckBox;
class QPlainTextEdit;
class QTableWidget;

class ScriptPage : public QWidget
{
    Q_OBJECT
public:
    explicit ScriptPage(QWidget *parent = nullptr);

    CodeEditor *editor() const { return m_editor; }
    void setVariables(const QVariantMap &vars);
    void appendRecordLine(const QString &line);
    bool isRecording() const;
    void setRecording(bool on);
    QString sourceText() const;
    void setSourceText(const QString &text);
    QSet<int> breakpoints() const;

Q_SIGNALS:
    void breakpointsChanged();
    void recordingChanged(bool on);

private:
    CodeEditor *m_editor = nullptr;
    QTableWidget *m_vars = nullptr;
    QCheckBox *m_record = nullptr;
    QPlainTextEdit *m_recordLog = nullptr;
};

#endif
