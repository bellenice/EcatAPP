#ifndef ETCAPP_FLOWMODEL_H
#define ETCAPP_FLOWMODEL_H

#include <QColor>
#include <QHash>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

#include <functional>

/**
 * 结构化流程图的数据模型（不含任何界面代码，可单独测试）。
 *
 * 程序是一棵树：顺序执行的积木列表；「如果/否则」「重复」「当」「连续轨迹」是容器积木，
 * 里面再放积木。因此不需要手动连线，也不会出现悬空线 / 死环，循环和条件天然成立。
 */
namespace flow {

enum class Shape { Leaf, Branch, Loop };

struct Field {
    enum Type { Axis, Expr, Text, Bool, Choice, Joints, Code };
    Type type = Expr;
    QString key, label, def, unit, tip, showIf; // showIf: "key=value"
    QStringList choices;                          // Choice：值为选项序号
};

struct KindDef {
    QString id, title, group, help;
    QColor color;
    Shape shape = Shape::Leaf;
    QList<Field> fields;
};

const QList<KindDef> &kinds();
const KindDef *kindDef(const QString &id);
QStringList groupNames();

struct Node {
    QString id, kind;
    QMap<QString, QString> p;
    QList<Node *> body[2]; // [0] 容器体 / 「是」分支，[1]「否」分支
    Node *parent = nullptr;
    int slot = 0;
    bool breakpoint = false;
    bool disabled = false;

    Node() = default;
    Node(const Node &) = delete;
    Node &operator=(const Node &) = delete;
    ~Node() { for (auto &l : body) qDeleteAll(l); }

    QString get(const QString &key) const;
    void set(const QString &key, const QString &value) { p.insert(key, value); }
    const KindDef *def() const { return kindDef(kind); }
};

struct Issue {
    enum Level { Info = 0, Warning = 1, Error = 2 };
    QString nodeId;
    int level = Warning;
    QString text;
};

struct Settings {
    int waitTimeoutMs = 60000; // 「完成后等待到位」的超时
};

struct GenOptions {
    bool trace = false;  // 运行用：每个积木前插入 r.trace(id)，界面据此高亮
    int axisCount = -1;  // 已知轴数则校验轴号
};

struct GenResult {
    QString code;
    QHash<QString, int> headLine;  // 积木 id → 它的代码起始行（1 起，不含运行环境引导行）
    QMap<int, QString> lineNode;   // 行号 → 积木 id
    QList<Issue> issues;
};

class Program
{
public:
    Program();
    ~Program();
    Program(const Program &) = delete;
    Program &operator=(const Program &) = delete;

    Node *root() { return &m_root; }
    const Node *root() const { return &m_root; }

    Node *create(const QString &kind);            // 新建（未挂到树上），带默认参数与新 id
    Node *clone(const Node *n);                   // 深拷贝，全部换新 id
    Node *find(const QString &id) const;
    QByteArray exportNode(const Node *n) const;   // 复制：把一个积木（含子积木）序列化
    Node *importNode(const QByteArray &json);     // 粘贴：生成带新 id 的积木（未挂到树上）
    void insert(Node *parent, int slot, int index, Node *n);
    Node *detach(Node *n);                        // 从树上取下（所有权交给调用方）
    bool isAncestorOrSelf(const Node *anc, const Node *n) const;
    int indexOf(const Node *n) const;
    int loopDepth(const Node *n) const;           // n 外面有几层重复/当
    void clear();

    QList<Node *> flatten() const;                // 先序（文档顺序）
    int nodeCount() const;

    Settings settings;
    QStringList axisNames;                        // 界面据实际机型设置，用于摘要显示

    QByteArray toJson() const;
    bool fromJson(const QByteArray &json, QString *error = nullptr); // 同时兼容旧版连线格式
    GenResult generate(const GenOptions &opt = GenOptions()) const;
    QString summary(const Node *n) const;         // 积木上显示的一行摘要
    QStringList codeOf(const Node *n) const;      // 这个积木自己会生成的代码（属性面板里预览）

private:
    void adoptIds();
    Node m_root;
    int m_seq = 1;
};

struct Example {
    QString title, description;
    std::function<void(Program &)> build;
};
const QList<Example> &examples();

} // namespace flow

#endif
