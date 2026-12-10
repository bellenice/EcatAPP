#include "icons.h"

#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QTransform>
#include <QtMath>

namespace icons {
namespace {

using P = QPainterPath;

P poly(std::initializer_list<QPointF> pts, bool close = false)
{
    P p;
    bool first = true;
    for (const QPointF &pt : pts) {
        if (first) { p.moveTo(pt); first = false; }
        else p.lineTo(pt);
    }
    if (close) p.closeSubpath();
    return p;
}

P ring(const QPointF &c, double r)
{
    P p;
    p.addEllipse(c, r, r);
    return p;
}

/** 圆弧：起始角/扫过角（度，逆时针为正，Qt 约定）。 */
P arc(const QPointF &c, double r, double start, double sweep)
{
    P p;
    const QRectF rc(c.x() - r, c.y() - r, 2 * r, 2 * r);
    p.arcMoveTo(rc, start);
    p.arcTo(rc, start, sweep);
    return p;
}

QPointF onCircle(const QPointF &c, double r, double deg)
{
    return QPointF(c.x() + r * qCos(qDegreesToRadians(deg)),
                   c.y() - r * qSin(qDegreesToRadians(deg)));
}

/** 在弧末端画箭头（沿切线方向）。cw=true 表示弧是顺时针走的。 */
P arrowHead(const QPointF &c, double r, double endDeg, bool cw)
{
    const QPointF e = onCircle(c, r, endDeg);
    const double tang = endDeg + (cw ? -90.0 : 90.0);
    const double rad = qDegreesToRadians(tang);
    const QPointF dir(qCos(rad), -qSin(rad));
    const QPointF nrm(-dir.y(), dir.x());
    const double L = 4.2;
    P p;
    p.moveTo(e - dir * L + nrm * L * 0.9);
    p.lineTo(e);
    p.lineTo(e - dir * L - nrm * L * 0.9);
    return p;
}

struct Glyph {
    P stroke;          // 描边路径
    P fill;            // 实心路径（用 color 填充）
    P whiteOnFill;     // 实心图形上的白色细节
};

Glyph glyph(Id id)
{
    Glyph g;
    const QPointF c(12, 12);
    switch (id) {
    case New:
        g.stroke.addPath(poly({{6, 3}, {14, 3}, {19, 8}, {19, 21}, {6, 21}}, true));
        g.stroke.addPath(poly({{14, 3}, {14, 8}, {19, 8}}));
        g.stroke.addPath(poly({{12.5, 12.5}, {12.5, 18}}));
        g.stroke.addPath(poly({{9.75, 15.25}, {15.25, 15.25}}));
        break;
    case File:
        g.stroke.addPath(poly({{6, 3}, {14, 3}, {19, 8}, {19, 21}, {6, 21}}, true));
        g.stroke.addPath(poly({{14, 3}, {14, 8}, {19, 8}}));
        g.stroke.addPath(poly({{9, 13}, {16, 13}}));
        g.stroke.addPath(poly({{9, 17}, {16, 17}}));
        break;
    case Open:
    case Folder:
        g.stroke.addPath(poly({{3, 18.5}, {3, 5.5}, {9, 5.5}, {11, 8}, {18.5, 8}, {18.5, 11}}));
        g.stroke.addPath(poly({{3, 18.5}, {5.6, 11}, {21.5, 11}, {19, 18.5}}, true));
        break;
    case Save:
        g.stroke.addPath(poly({{4, 4}, {17, 4}, {20, 7}, {20, 20}, {4, 20}}, true));
        g.stroke.addPath(poly({{8, 4}, {8, 9}, {15, 9}, {15, 4}}));
        g.stroke.addPath(poly({{7, 20}, {7, 14}, {17, 14}, {17, 20}}));
        break;
    case Plug:
    case Unplug:
        g.stroke.addPath(poly({{9, 3}, {9, 8}}));
        g.stroke.addPath(poly({{15, 3}, {15, 8}}));
        g.stroke.addPath(poly({{6, 8}, {18, 8}, {18, 12}}));
        g.stroke.addPath(poly({{6, 8}, {6, 12}}));
        g.stroke.addPath(arc(QPointF(12, 12), 6, 180, 180));
        g.stroke.addPath(poly({{12, 18}, {12, 21}}));
        if (id == Unplug)
            g.stroke.addPath(poly({{4, 4}, {20, 20}}));
        break;
    case Power:
    case PowerOff:
        g.stroke.addPath(arc(c, 7.5, 120, -300));
        g.stroke.addPath(poly({{12, 3.5}, {12, 12}}));
        if (id == PowerOff)
            g.stroke.addPath(poly({{4, 4}, {20, 20}}));
        break;
    case Reset:
        g.stroke.addPath(arc(c, 7.5, 60, 270));
        g.stroke.addPath(arrowHead(c, 7.5, 330, false));
        break;
    case Refresh:
        g.stroke.addPath(arc(c, 7.5, 40, -280));
        g.stroke.addPath(arrowHead(c, 7.5, 40 - 280 + 360, true));
        break;
    case Estop: {
        P oct;
        for (int i = 0; i < 8; ++i) {
            const QPointF pt = onCircle(c, 10, 22.5 + 45 * i);
            if (i == 0) oct.moveTo(pt); else oct.lineTo(pt);
        }
        oct.closeSubpath();
        g.fill = oct;
        g.whiteOnFill.addPath(poly({{7.5, 12}, {16.5, 12}}));
        break;
    }
    case Play:
        g.fill = poly({{8, 5}, {19, 12}, {8, 19}}, true);
        break;
    case Stop: {
        g.fill.addRoundedRect(QRectF(6, 6, 12, 12), 1.5, 1.5);
        break;
    }
    case Pause:
        g.fill.addRoundedRect(QRectF(6.5, 5, 4, 14), 1, 1);
        g.fill.addRoundedRect(QRectF(13.5, 5, 4, 14), 1, 1);
        break;
    case Step:
        g.fill = poly({{6, 5}, {15, 12}, {6, 19}}, true);
        g.stroke.addPath(poly({{18.5, 5.5}, {18.5, 18.5}}));
        break;
    case Home:
        g.stroke.addPath(poly({{3, 11.5}, {12, 4}, {21, 11.5}}));
        g.stroke.addPath(poly({{5.5, 10}, {5.5, 20}, {10, 20}, {10, 14.5}, {14, 14.5}, {14, 20}, {18.5, 20}, {18.5, 10}}));
        break;
    case Bolt:
        g.stroke.addPath(poly({{13.5, 3}, {5.5, 13.5}, {11.5, 13.5}, {10.5, 21}, {18.5, 10.5}, {12.5, 10.5}}, true));
        break;
    case Chip:
        g.stroke.addRoundedRect(QRectF(7, 7, 10, 10), 1.5, 1.5);
        for (double t : {10.0, 14.0}) {
            g.stroke.addPath(poly({{t, 3.5}, {t, 7}}));
            g.stroke.addPath(poly({{t, 17}, {t, 20.5}}));
            g.stroke.addPath(poly({{3.5, t}, {7, t}}));
            g.stroke.addPath(poly({{17, t}, {20.5, t}}));
        }
        break;
    case Gear:
        g.stroke.addPath(ring(c, 6));
        g.stroke.addPath(ring(c, 2.4));
        for (int i = 0; i < 8; ++i)
            g.stroke.addPath(poly({onCircle(c, 6, 45.0 * i), onCircle(c, 9, 45.0 * i)}));
        break;
    case Code:
        g.stroke.addPath(poly({{8.5, 7}, {3.5, 12}, {8.5, 17}}));
        g.stroke.addPath(poly({{15.5, 7}, {20.5, 12}, {15.5, 17}}));
        g.stroke.addPath(poly({{13.5, 5}, {10.5, 19}}));
        break;
    case Flow:
        g.stroke.addRoundedRect(QRectF(8.5, 3, 7, 5), 1.2, 1.2);
        g.stroke.addRoundedRect(QRectF(2.5, 16, 7, 5), 1.2, 1.2);
        g.stroke.addRoundedRect(QRectF(14.5, 16, 7, 5), 1.2, 1.2);
        g.stroke.addPath(poly({{12, 8}, {12, 12}}));
        g.stroke.addPath(poly({{6, 16}, {6, 12}, {18, 12}, {18, 16}}));
        break;
    case Move:
        g.stroke.addPath(poly({{12, 3}, {12, 21}}));
        g.stroke.addPath(poly({{3, 12}, {21, 12}}));
        g.stroke.addPath(poly({{9, 6}, {12, 3}, {15, 6}}));
        g.stroke.addPath(poly({{9, 18}, {12, 21}, {15, 18}}));
        g.stroke.addPath(poly({{6, 9}, {3, 12}, {6, 15}}));
        g.stroke.addPath(poly({{18, 9}, {21, 12}, {18, 15}}));
        break;
    case Wave:
        g.stroke.addPath(poly({{2.5, 12}, {6.5, 12}, {9.5, 5}, {14, 19}, {17, 12}, {21.5, 12}}));
        break;
    case Terminal:
        g.stroke.addRoundedRect(QRectF(3, 4.5, 18, 15), 2, 2);
        g.stroke.addPath(poly({{7, 9.5}, {10.5, 12}, {7, 14.5}}));
        g.stroke.addPath(poly({{12.5, 15}, {16.5, 15}}));
        break;
    case Plus:
        g.stroke.addPath(poly({{12, 5}, {12, 19}}));
        g.stroke.addPath(poly({{5, 12}, {19, 12}}));
        break;
    case Minus:
        g.stroke.addPath(poly({{5, 12}, {19, 12}}));
        break;
    case ChevLeft:  g.stroke.addPath(poly({{14.5, 5.5}, {8, 12}, {14.5, 18.5}})); break;
    case ChevRight: g.stroke.addPath(poly({{9.5, 5.5}, {16, 12}, {9.5, 18.5}})); break;
    case ChevUp:    g.stroke.addPath(poly({{5.5, 14.5}, {12, 8}, {18.5, 14.5}})); break;
    case ChevDown:  g.stroke.addPath(poly({{5.5, 9.5}, {12, 16}, {18.5, 9.5}})); break;
    case Crosshair:
        g.stroke.addPath(ring(c, 6));
        g.stroke.addPath(poly({{12, 2.5}, {12, 7}}));
        g.stroke.addPath(poly({{12, 17}, {12, 21.5}}));
        g.stroke.addPath(poly({{2.5, 12}, {7, 12}}));
        g.stroke.addPath(poly({{17, 12}, {21.5, 12}}));
        break;
    case Record:
        g.stroke.addPath(ring(c, 8.5));
        g.fill.addEllipse(c, 4.2, 4.2);
        break;
    case Warning:
        g.stroke.addPath(poly({{12, 3.5}, {21.5, 20}, {2.5, 20}}, true));
        g.stroke.addPath(poly({{12, 10}, {12, 14.5}}));
        g.fill.addEllipse(QPointF(12, 17.3), 1.1, 1.1);
        break;
    case Check:
        g.stroke.addPath(poly({{4.5, 12.5}, {9.5, 17.5}, {19.5, 6.5}}));
        break;
    case Cross:
        g.stroke.addPath(poly({{6, 6}, {18, 18}}));
        g.stroke.addPath(poly({{18, 6}, {6, 18}}));
        break;
    case Download:
        g.stroke.addPath(poly({{12, 4}, {12, 15}}));
        g.stroke.addPath(poly({{7.5, 10.5}, {12, 15}, {16.5, 10.5}}));
        g.stroke.addPath(poly({{4.5, 19.5}, {19.5, 19.5}}));
        break;
    case Gauge:
        g.stroke.addPath(arc(QPointF(12, 14), 8.5, 0, 180));
        g.stroke.addPath(poly({{12, 14}, {16.5, 8.5}}));
        g.fill.addEllipse(QPointF(12, 14), 1.3, 1.3);
        g.stroke.addPath(poly({{3.5, 14}, {5.5, 14}}));
        g.stroke.addPath(poly({{18.5, 14}, {20.5, 14}}));
        break;
    case Hand:
        g.stroke.addPath(poly({{8, 12}, {8, 5.5}}));
        g.stroke.addPath(poly({{11, 11}, {11, 3.8}}));
        g.stroke.addPath(poly({{14, 11}, {14, 4.8}}));
        g.stroke.addPath(poly({{17, 12}, {17, 7}}));
        g.stroke.addPath(poly({{8, 12}, {8, 15}, {11, 20}, {16, 20}, {18.5, 17}, {18.5, 12}, {17, 12}}));
        break;
    case Undo:
    case Redo: {
        P p;
        p.moveTo(5, 11);
        p.lineTo(14, 11);
        p.cubicTo(18.5, 11, 18.5, 19, 14, 19);
        p.lineTo(8, 19);
        p.addPath(poly({{8.5, 6.5}, {4.5, 11}, {8.5, 15.5}}));
        if (id == Redo) {
            QTransform t;
            t.translate(24, 0);
            t.scale(-1, 1);
            p = t.map(p);
        }
        g.stroke = p;
        break;
    }
    case Help:
        g.stroke.addPath(ring(c, 9));
        g.stroke.addPath(arc(QPointF(12, 10), 2.6, 180, -250));
        g.stroke.addPath(poly({{12, 12.6}, {12, 14.4}}));
        g.fill.addEllipse(QPointF(12, 17.3), 1.1, 1.1);
        break;
    case Fit:
        g.stroke.addPath(poly({{4, 9}, {4, 4}, {9, 4}}));
        g.stroke.addPath(poly({{15, 4}, {20, 4}, {20, 9}}));
        g.stroke.addPath(poly({{20, 15}, {20, 20}, {15, 20}}));
        g.stroke.addPath(poly({{9, 20}, {4, 20}, {4, 15}}));
        break;
    case Trash:
        g.stroke.addPath(poly({{4, 7}, {20, 7}}));
        g.stroke.addPath(poly({{9, 7}, {9, 4.5}, {15, 4.5}, {15, 7}}));
        g.stroke.addPath(poly({{6, 7}, {7, 20}, {17, 20}, {18, 7}}));
        g.stroke.addPath(poly({{10, 11}, {10, 16}}));
        g.stroke.addPath(poly({{14, 11}, {14, 16}}));
        break;
    case Copy:
        g.stroke.addRoundedRect(QRectF(8.5, 8.5, 11, 11), 2, 2);
        g.stroke.addPath(poly({{15.5, 8.5}, {15.5, 5.5}, {5.5, 5.5}, {5.5, 15.5}, {8.5, 15.5}}));
        break;
    default:
        break;
    }
    return g;
}

class VectorEngine : public QIconEngine
{
public:
    VectorEngine(Id id, const QColor &n, const QColor &a) : m_id(id), m_n(n), m_a(a) {}

    void paint(QPainter *p, const QRect &r, QIcon::Mode mode, QIcon::State state) override
    {
        QColor col = m_n;
        if (mode == QIcon::Disabled)
            col = QColor(0xB7, 0xC0, 0xCB);
        else if (mode == QIcon::Active || mode == QIcon::Selected || state == QIcon::On)
            col = m_a;

        const Glyph g = glyph(m_id);
        p->save();
        p->setRenderHint(QPainter::Antialiasing, true);
        const double side = qMin(r.width(), r.height());
        p->translate(r.x() + (r.width() - side) / 2.0,
                     r.y() + (r.height() - side) / 2.0);
        p->scale(side / 24.0, side / 24.0);

        if (!g.fill.isEmpty()) {
            p->setPen(Qt::NoPen);
            p->setBrush(col);
            p->drawPath(g.fill);
        }
        if (!g.stroke.isEmpty()) {
            QPen pen(col, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            p->setPen(pen);
            p->setBrush(Qt::NoBrush);
            p->drawPath(g.stroke);
        }
        if (!g.whiteOnFill.isEmpty()) {
            QPen pen(mode == QIcon::Disabled ? QColor(Qt::white) : QColor(Qt::white), 2.2,
                     Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            p->setPen(pen);
            p->setBrush(Qt::NoBrush);
            p->drawPath(g.whiteOnFill);
        }
        p->restore();
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        QPixmap pm(size);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        paint(&p, QRect(QPoint(0, 0), size), mode, state);
        return pm;
    }

    QIconEngine *clone() const override { return new VectorEngine(m_id, m_n, m_a); }

private:
    Id m_id;
    QColor m_n, m_a;
};

} // namespace

QIcon make(Id id, const QColor &normal, const QColor &active)
{
    return QIcon(new VectorEngine(id, normal, active));
}

} // namespace icons
