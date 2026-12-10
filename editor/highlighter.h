#ifndef ETCAPP_HIGHLIGHTER_H
#define ETCAPP_HIGHLIGHTER_H

// Python 语法高亮（正则轻量版）：关键字/字符串/注释/数字。

#include <QColor>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

class PythonHighlighter : public QSyntaxHighlighter
{
public:
    explicit PythonHighlighter(QTextDocument *doc)
        : QSyntaxHighlighter(doc)
    {
        m_kw.setPattern(
            QStringLiteral("\\b(import|from|as|def|class|return|if|elif|else|for|while|"
                           "with|try|except|finally|raise|assert|pass|break|continue|"
                           "in|is|not|and|or|None|True|False|lambda|yield|global|"
                           "nonlocal|print)\\b"));
        m_str.setPattern(QStringLiteral("(\"[^\"]*\"|'[^']*')"));
        m_com.setPattern(QStringLiteral("#[^\n]*"));
        m_num.setPattern(QStringLiteral("\\b\\d+(\\.\\d+)?\\b"));
        m_kwF.setForeground(QColor(QStringLiteral("#7c3aed")));
        m_strF.setForeground(QColor(QStringLiteral("#047857")));
        m_comF.setForeground(QColor(QStringLiteral("#9ca3af")));
        m_numF.setForeground(QColor(QStringLiteral("#b45309")));
    }

protected:
    void highlightBlock(const QString &text) override
    {
        auto apply = [&](const QRegularExpression &re, const QTextCharFormat &f) {
            auto it = re.globalMatch(text);
            while (it.hasNext()) {
                const auto m = it.next();
                setFormat(m.capturedStart(), m.capturedLength(), f);
            }
        };
        apply(m_kw, m_kwF);
        apply(m_str, m_strF);
        apply(m_num, m_numF);
        apply(m_com, m_comF);
    }

private:
    QRegularExpression m_kw, m_str, m_com, m_num;
    QTextCharFormat m_kwF, m_strF, m_comF, m_numF;
};

#endif
