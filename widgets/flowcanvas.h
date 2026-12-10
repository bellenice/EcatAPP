#ifndef ETCAPP_FLOWCANVAS_H
#define ETCAPP_FLOWCANVAS_H

#include "widgets/flowmodel.h"

#include <QHash>
#include <QLineF>
#include <QPointF>
#include <QRectF>
#include <QWidget>

/**
 * 流程图画布：自动布局（竖向流程，条件分两栏，循环是带缩进的容器）。
 * 没有连线要拉：点箭头上的 + 插入积木，拖动积木到别的 + 位置排序，也可从左侧调色板拖入。
 */
class FlowCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit FlowCanvas(flow::Program *prog, QWidget *parent = nullptr);

    static QString blockMime();

    flow::Node *selected() const;
    void setSelected(flow::Node *n, bool reveal = true);
    void setCurrent(const QString &nodeId, int state); // state: 0 无 1 运行中 2 暂停在此 3 出错
    void setLocked(bool on) { m_locked = on; }          // 运行时锁定结构编辑（仍可选中、设断点）
    bool locked() const { return m_locked; }
    QString currentId() const { return m_curId; }
    void setIssues(const QList<flow::Issue> &issues);
    void setZoom(double z);
    double zoom() const { return m_zoom; }
    void fitWidth(int viewportWidth);
    void relayout();

    // 编辑动作（也供页面的按钮/快捷键调用）
    flow::Node *insertKind(flow::Node *parent, int slot, int index, const QString &kind);
    void insertAfterSelection(const QString &kind);
    void deleteSelected();
    void copySelected();
    void cutSelected();
    void pasteAfterSelection();
    void duplicateSelected();
    void moveSelected(int delta);
    void toggleDisabled();
    void toggleBreakpoint();
    bool hasClipboard() const;

    // 控件坐标（测试 / 自动化用）
    QPoint blockCenter(const flow::Node *n) const;
    QPoint slotPoint(const flow::Node *parent, int slot, int index) const;

Q_SIGNALS:
    void selectionChanged(flow::Node *n);
    void structureChanged(const QString &label); // 结构变了：页面据此存撤销点、重新生成代码
    void editRequested(flow::Node *n);
    void breakpointsChanged();
    void zoomChanged(double zoom);

protected:
    void paintEvent(QPaintEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dragMoveEvent(QDragMoveEvent *e) override;
    void dragLeaveEvent(QDragLeaveEvent *e) override;
    void dropEvent(QDropEvent *e) override;
    bool event(QEvent *e) override;
    QSize sizeHint() const override;

private:
    struct Slot {
        flow::Node *parent;
        int slot, index;
        QPointF center;
        QRectF hit;
    };
    struct Block {
        flow::Node *node;
        QRectF rect;
        double headerH;
    };
    struct Label {
        QRectF rect;
        QString text;
        QColor color;
    };

    QSizeF seqSize(const QList<flow::Node *> &l);
    QSizeF blockSize(const flow::Node *n);
    double layoutSeq(const QList<flow::Node *> &l, flow::Node *parent, int slot, double cx, double y);
    void layoutBlock(flow::Node *n, double cx, double y);

    double offX() const { return qMax(0.0, (width() / m_zoom - m_total.width()) / 2.0); }
    QPointF toScene(const QPoint &p) const { return QPointF(p) / m_zoom - QPointF(offX(), 0); }
    int slotAt(const QPointF &scenePos, bool forDrop, flow::Node *exclude) const;
    int blockAt(const QPointF &scenePos) const;
    bool validTarget(const Slot &s, flow::Node *moving) const;
    void showInsertMenu(flow::Node *parent, int slot, int index, const QPoint &globalPos);
    void showBlockMenu(flow::Node *n, const QPoint &globalPos);
    void moveNodeTo(flow::Node *n, const Slot &s);
    void reveal(const QRectF &sceneRect);
    QString issueText(const flow::Node *n) const;
    void paintBlock(QPainter &p, const Block &b);
    void paintLeaf(QPainter &p, const Block &b, int state);
    void paintContainer(QPainter &p, const Block &b, int state);
    void select(flow::Node *n, bool emitSignal);
    flow::Node *neighbor(int delta) const;

    flow::Program *m_prog;
    QString m_selId, m_curId;
    int m_curState = 0;
    bool m_locked = false;
    double m_zoom = 1.0;

    QList<Block> m_blocks;
    QList<Slot> m_slots;
    QList<QLineF> m_arrows;
    QList<QLineF> m_seps;
    QList<Label> m_labels;
    QList<QRectF> m_placeholders;
    QHash<const flow::Node *, QSizeF> m_sizes;
    QSizeF m_total;
    double m_cx = 0;

    QHash<QString, int> m_issueLevel;
    QHash<QString, QStringList> m_issueText;

    int m_hoverSlot = -1;
    int m_hoverBlock = -1;
    int m_dropSlot = -1;
    int m_pressSlot = -1;
    flow::Node *m_pressNode = nullptr;
    QPoint m_pressPos;
    bool m_dragging = false;
    QPointF m_dragPos;
    flow::Node *m_dragNode = nullptr;

    static QByteArray s_clipboard;
};

#endif
