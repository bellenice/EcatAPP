#ifndef ETCAPP_CODEEDITOR_H
#define ETCAPP_CODEEDITOR_H

// 带行号 + 断点槽的代码编辑器（脚本调试用）。

#include <QPlainTextEdit>
#include <QSet>

class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit CodeEditor(QWidget *parent = nullptr);

    QSet<int> breakpoints() const { return m_breaks; }
    void setBreakpoints(const QSet<int> &b);
    void toggleBreakpoint(int line);
    void setCurrentLine(int line); // -1 清除

    void paintGutter(QPaintEvent *e);

Q_SIGNALS:
    void breakpointsChanged();

protected:
    void resizeEvent(QResizeEvent *e) override;

private Q_SLOTS:
    void updateGutterWidth();
    void updateGutter(const QRect &r, int dy);

private:
    friend class Gutter;

    QWidget *m_gutter = nullptr;
    QSet<int> m_breaks;
    int m_curLine = -1;
};

#endif
