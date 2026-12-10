#include "widgets/projecttree.h"

#include "widgets/icons.h"

#include <QFileInfo>
#include <QFont>
#include <QPainter>
#include <QPixmap>

namespace {
QIcon dotIcon(const QColor &c)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    p.drawEllipse(QRectF(9, 9, 14, 14));
    return QIcon(pm);
}

QColor levelColor(const QString &level)
{
    if (level == QLatin1String("ok"))   return QColor(0x2E, 0x9E, 0x6B);
    if (level == QLatin1String("warn")) return QColor(0xE0, 0xA1, 0x00);
    if (level == QLatin1String("bad"))  return QColor(0xD6, 0x45, 0x45);
    return QColor(0xA3, 0xAD, 0xB9);
}
} // namespace

ProjectTree::ProjectTree(QWidget *parent)
    : QTreeWidget(parent)
{
    setObjectName(QStringLiteral("projectTree"));
    setHeaderHidden(true);
    setMinimumWidth(200);
    setUniformRowHeights(true);
    setIconSize(QSize(16, 16));
    setIndentation(14);
    setTextElideMode(Qt::ElideMiddle);
    QObject::connect(this, &QTreeWidget::itemActivated, this,
                     [this](QTreeWidgetItem *item, int) {
                         if (!item)
                             return;
                         const QString path = item->data(0, Qt::UserRole).toString();
                         if (!path.isEmpty())
                             Q_EMIT scriptActivated(path);
                     });
    rebuild();
}

void ProjectTree::setProject(const etcapp::EtcProject &project)
{
    m_project = project;
    rebuild();
}

void ProjectTree::setConnectionText(const QString &text, const QString &level)
{
    m_connection = text;
    m_level = level;
    if (m_linkItem) {
        m_linkItem->setText(0, text);
        m_linkItem->setToolTip(0, text);
        m_linkItem->setIcon(0, dotIcon(levelColor(level)));
    }
}

void ProjectTree::rebuild()
{
    clear();
    m_linkItem = nullptr;

    auto *proj = new QTreeWidgetItem(this, {tr("工程")});
    QFont bold = proj->font(0);
    bold.setBold(true);
    proj->setFont(0, bold);
    proj->setFlags(Qt::ItemIsEnabled);
    proj->setIcon(0, icons::make(icons::Folder));

    if (!m_project.isOpen()) {
        auto *empty = new QTreeWidgetItem(proj, {tr("（未打开工程）")});
        empty->setFlags(Qt::ItemIsEnabled);
    } else {
        auto *name = new QTreeWidgetItem(proj, {m_project.name});
        name->setFlags(Qt::ItemIsEnabled);
        name->setToolTip(0, m_project.projFile());

        auto *scripts = new QTreeWidgetItem(proj, {tr("脚本")});
        scripts->setIcon(0, icons::make(icons::Code));
        scripts->setFlags(Qt::ItemIsEnabled);
        QStringList files = m_project.scripts;
        const QString mainName = m_project.mainScript.isEmpty() ? QStringLiteral("main.py")
                                                                : m_project.mainScript;
        if (!files.contains(mainName))
            files.prepend(mainName);
        for (const QString &rel : files) {
            if (rel.trimmed().isEmpty())
                continue;
            auto *leaf = new QTreeWidgetItem(scripts, {QFileInfo(rel).fileName()});
            leaf->setIcon(0, icons::make(icons::File));
            const QString abs = m_project.absPath(rel);
            leaf->setData(0, Qt::UserRole, abs);
            leaf->setToolTip(0, abs);
            if (rel == mainName)
                leaf->setText(0, QFileInfo(rel).fileName() + tr("  （主）"));
        }

        auto *machine = new QTreeWidgetItem(proj, {tr("机型")});
        machine->setIcon(0, icons::make(icons::Chip));
        machine->setFlags(Qt::ItemIsEnabled);
        const QString machineText = m_project.machine.isEmpty()
                                        ? tr("（未指定）")
                                        : QFileInfo(m_project.machine).fileName();
        auto *machineLeaf = new QTreeWidgetItem(machine, {machineText});
        machineLeaf->setFlags(Qt::ItemIsEnabled);
        if (!m_project.machine.isEmpty())
            machineLeaf->setToolTip(0, m_project.absPath(m_project.machine));
        machine->setExpanded(true);
        scripts->setExpanded(true);
    }
    proj->setExpanded(true);

    auto *link = new QTreeWidgetItem(this, {tr("连接")});
    link->setFont(0, bold);
    link->setIcon(0, icons::make(icons::Plug));
    link->setFlags(Qt::ItemIsEnabled);
    m_linkItem = new QTreeWidgetItem(link, {m_connection.isEmpty() ? tr("未连接") : m_connection});
    m_linkItem->setFlags(Qt::ItemIsEnabled);
    m_linkItem->setIcon(0, dotIcon(levelColor(m_level)));
    m_linkItem->setToolTip(0, m_linkItem->text(0));
    link->setExpanded(true);

    expandAll();
}
