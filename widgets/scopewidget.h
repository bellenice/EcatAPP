#ifndef ETCAPP_SCOPEWIDGET_H
#define ETCAPP_SCOPEWIDGET_H

// 关节位置示波器：最多 8 轴。

#include <QPainter>
#include <QWidget>

#include <array>
#include <cmath>
#include <deque>
#include <vector>

class ScopeWidget : public QWidget
{
public:
    explicit ScopeWidget(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumHeight(140);
    }

    void push(const std::vector<double> &v)
    {
        std::array<double, 8> a{};
        for (size_t i = 0; i < a.size() && i < v.size(); ++i)
            a[i] = v[i];
        m_buf.push_back(a);
        if (m_buf.size() > 600)
            m_buf.pop_front();
        update();
    }

    void setCount(int n)
    {
        m_n = n;
        update();
    }

    void clear()
    {
        m_buf.clear();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter pt(this);
        pt.fillRect(rect(), QColor(QStringLiteral("#101418")));
        const int W = width();
        const int H = height();
        pt.setPen(QPen(QColor(QStringLiteral("#2a3340"))));
        for (int i = 1; i < 4; ++i)
            pt.drawLine(0, H * i / 4, W, H * i / 4);
        if (m_buf.size() < 2) {
            pt.setPen(QColor(QStringLiteral("#5b6770")));
            pt.drawText(rect(), Qt::AlignCenter,
                        QStringLiteral("示波：连接后绘制各轴反馈位置随时间曲线（非速度/报警专用仪）"));
            return;
        }
        double mn = 1e99, mx = -1e99;
        const int n = m_n < 1 ? 1 : (m_n > 8 ? 8 : m_n);
        for (const auto &a : m_buf) {
            for (int i = 0; i < n; ++i) {
                mn = std::min(mn, a[static_cast<size_t>(i)]);
                mx = std::max(mx, a[static_cast<size_t>(i)]);
            }
        }
        if (mx - mn < 1e-9) {
            mn -= 0.5;
            mx += 0.5;
        }
        static const QColor kCols[] = {
            QColor(QStringLiteral("#4cc38a")), QColor(QStringLiteral("#f5a524")),
            QColor(QStringLiteral("#ff70a6")), QColor(QStringLiteral("#7cc7ff")),
            QColor(QStringLiteral("#e5484d")), QColor(QStringLiteral("#8e4ec6")),
            QColor(QStringLiteral("#12a594")), QColor(QStringLiteral("#b8b8b8"))};
        const int nb = static_cast<int>(m_buf.size());
        for (int c = 0; c < n; ++c) {
            pt.setPen(QPen(kCols[c], 1.5));
            for (int i = 1; i < nb; ++i) {
                const int x0 = (i - 1) * W / 600;
                const int x1 = i * W / 600;
                const int y0 =
                    H - static_cast<int>((m_buf[static_cast<size_t>(i - 1)][static_cast<size_t>(c)] - mn) /
                                         (mx - mn) * (H - 16)) -
                    8;
                const int y1 =
                    H - static_cast<int>((m_buf[static_cast<size_t>(i)][static_cast<size_t>(c)] - mn) /
                                         (mx - mn) * (H - 16)) -
                    8;
                pt.drawLine(x0, y0, x1, y1);
            }
        }
        pt.setPen(QColor(QStringLiteral("#8a94a0")));
        pt.drawText(6, 14,
                    QStringLiteral("关节反馈位置  max=%1 min=%2")
                        .arg(mx, 0, 'f', 3)
                        .arg(mn, 0, 'f', 3));
    }

private:
    std::deque<std::array<double, 8>> m_buf;
    int m_n = 1;
};

#endif
