#ifndef ETCAPP_PROJECT_H
#define ETCAPP_PROJECT_H

// EtCapp 工程模型：一个目录 + .etcproj（JSON：机型/主脚本/脚本列表）。

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace etcapp {

struct EtcProject {
    QString dir;         // 工程目录（绝对）
    QString name;        // 工程名
    QString machine;     // 机型 JSON（绝对或相对工程目录）
    QString mainScript;  // 主脚本（相对工程目录）
    QStringList scripts; // 脚本（相对工程目录）

    bool isOpen() const { return !dir.isEmpty(); }

    QString projFile() const
    {
        return QDir(dir).filePath(name + QStringLiteral(".etcproj"));
    }

    QString absPath(const QString &rel) const
    {
        const QFileInfo fi(rel);
        if (fi.isAbsolute())
            return rel;
        return QDir(dir).filePath(rel);
    }

    bool save(QString &err) const
    {
        QJsonObject o;
        o.insert(QStringLiteral("name"), name);
        o.insert(QStringLiteral("machine"), machine);
        o.insert(QStringLiteral("main"), mainScript);
        QJsonArray a;
        for (const QString &s : scripts)
            a.append(s);
        o.insert(QStringLiteral("scripts"), a);
        QFile f(projFile());
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            err = QStringLiteral("写工程文件失败：") + projFile();
            return false;
        }
        f.write(QJsonDocument(o).toJson());
        return true;
    }

    static bool load(const QString &file, EtcProject &out, QString &err)
    {
        QFile f(file);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            err = QStringLiteral("打不开工程文件");
            return false;
        }
        QJsonParseError pe{};
        const QJsonDocument d = QJsonDocument::fromJson(f.readAll(), &pe);
        if (pe.error != QJsonParseError::NoError || !d.isObject()) {
            err = QStringLiteral("工程文件不是合法 JSON");
            return false;
        }
        const QJsonObject o = d.object();
        out.dir = QFileInfo(file).absolutePath();
        out.name = o.value(QStringLiteral("name")).toString(QFileInfo(file).baseName());
        out.machine = o.value(QStringLiteral("machine")).toString();
        out.mainScript = o.value(QStringLiteral("main")).toString();
        out.scripts.clear();
        for (const QJsonValue &v : o.value(QStringLiteral("scripts")).toArray())
            out.scripts << v.toString();
        return true;
    }
};

} // namespace etcapp

#endif
