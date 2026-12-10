#ifndef ETCAPP_PROJECTTREE_H
#define ETCAPP_PROJECTTREE_H

#include "core/project.h"

#include <QTreeWidget>

/** 左侧工程与连接状态。双击 .py 在程序页打开。 */
class ProjectTree : public QTreeWidget
{
    Q_OBJECT

public:
    explicit ProjectTree(QWidget *parent = nullptr);

    void setProject(const etcapp::EtcProject &project);
    void setConnectionText(const QString &text, const QString &level = QStringLiteral("idle"));

Q_SIGNALS:
    void scriptActivated(const QString &absolutePath);

private:
    void rebuild();

    etcapp::EtcProject m_project;
    QString m_connection;
    QString m_level = QStringLiteral("idle");
    QTreeWidgetItem *m_linkItem = nullptr;
};

#endif
