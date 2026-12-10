#include "editor/codeeditor.h"

#include <QMouseEvent>
#include <QPainter>
#include <QTextBlock>
#include <QWidget>

namespace {

constexpr int kGutterW = 44;

class Gutter : public QWidget
{
public:
    explicit Gutter(CodeEditor *ed)
        : QWidget(ed)
        , m_ed(ed)
    {
        setCursor(Qt::PointingHandCursor);
    }

protected:
    void paintEvent(QPaintEvent *e) override { m_ed->paintGutter(e); }

    void mousePressEvent(QMouseEvent *e) override
    {
        QTextCursor c = m_ed->cursorForPosition(QPoint(kGutterW + 2, e->y()));
        m_ed->toggleBreakpoint(c.blockNumber() + 1);
        e->accept();
    }

private:
    CodeEditor *m_ed = nullptr;
};

} // namespace

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent)
{
    m_gutter = new Gutter(this);
    m_gutter->setFixedWidth(kGutterW);
    QObject::connect(this, &QPlainTextEdit::blockCountChanged, this,
                     &CodeEditor::updateGutterWidth);
    QObject::connect(this, &QPlainTextEdit::updateRequest, this,
                     &CodeEditor::updateGutter);
    updateGutterWidth();
}

void CodeEditor::setBreakpoints(const QSet<int> &b)
{
    m_breaks = b;
    m_gutter->update();
}

void CodeEditor::toggleBreakpoint(int line)
{
    if (line < 1)
        return;
    if (m_breaks.contains(line))
        m_breaks.remove(line);
    else
        m_breaks.insert(line);
    m_gutter->update();
    Q_EMIT breakpointsChanged();
}

void CodeEditor::setCurrentLine(int line)
{
    m_curLine = line;
    m_gutter->update();
    if (line > 0) {
        QTextCursor c(document()->findBlockByNumber(line - 1));
        setTextCursor(c);
        centerCursor();
    }
}

void CodeEditor::resizeEvent(QResizeEvent *e)
{
    QPlainTextEdit::resizeEvent(e);
    const QRect r = contentsRect();
    m_gutter->setGeometry(QRect(r.left(), r.top(), kGutterW, r.height()));
}

void CodeEditor::updateGutterWidth()
{
    setViewportMargins(kGutterW, 0, 0, 0);
}

void CodeEditor::updateGutter(const QRect &r, int dy)
{
    if (dy)
        m_gutter->scroll(0, dy);
    else
        m_gutter->update(0, r.y(), m_gutter->width(), r.height());
}

void CodeEditor::paintGutter(QPaintEvent *e)
{
    QPainter p(m_gutter);
    p.fillRect(e->rect(), QColor(QStringLiteral("#e8ecf1")));
    QTextBlock b = firstVisibleBlock();
    int top = static_cast<int>(blockBoundingGeometry(b).translated(contentOffset()).top());
    int bottom = top + static_cast<int>(blockBoundingRect(b).height());
    p.setFont(font());
    while (b.isValid() && top <= e->rect().bottom()) {
        if (b.isVisible() && bottom >= e->rect().top()) {
            const int ln = b.blockNumber() + 1;
            if (ln == m_curLine)
                p.fillRect(0, top, kGutterW, fontMetrics().height() + 4,
                           QColor(QStringLiteral("#f6c945")));
            if (m_breaks.contains(ln)) {
                p.setBrush(QColor(QStringLiteral("#cf3b3b")));
                p.setPen(Qt::NoPen);
                const int cy = top + (fontMetrics().height() + 4) / 2;
                p.drawEllipse(6, cy - 6, 12, 12);
            }
            p.setPen(QColor(QStringLiteral("#5b6770")));
            p.drawText(20, top + fontMetrics().ascent() + 2, QString::number(ln));
        }
        b = b.next();
        top = bottom;
        bottom = top + static_cast<int>(blockBoundingRect(b).height());
    }
}
