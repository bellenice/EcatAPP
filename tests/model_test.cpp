// 流程模型单元测试（不依赖界面）。编译：
//   g++ -std=c++17 -fPIC -I.. $(pkg-config --cflags Qt5Gui Qt5Core) model_test.cpp ../widgets/flowmodel.cpp -o model_test $(pkg-config --libs Qt5Gui Qt5Core)
#include "widgets/flowmodel.h"
#include <QCoreApplication>
#include <QJsonDocument>
#include <cstdio>
using namespace flow;
static int fails=0;
static void check(bool ok,const char*m){ std::printf("%s  %s\n",ok?"PASS":"FAIL",m); if(!ok)++fails; }
int main(int argc,char**argv){
    QCoreApplication a(argc,argv);
    for (const Example &e : examples()) {
        Program p; e.build(p);
        GenResult g = p.generate();
        Program q; QString err; bool ok=q.fromJson(p.toJson(), &err);
        std::printf("--- %s (%d 积木)\n", e.title.toUtf8().constData(), p.nodeCount());
        check(ok && q.generate().code==g.code, "JSON 往返后代码一致");
        bool hasErr=false; for(auto&i:g.issues) if(i.level==Issue::Error) hasErr=true;
        check(!hasErr, "示例无错误级问题");
        if (e.title.startsWith(QStringLiteral("点阵"))) std::printf("%s", g.code.toUtf8().constData());
    }
    // trace 模式：每个积木前有 r.trace，行号映射正确
    { Program p; examples()[0].build(p); GenOptions o; o.trace=true; GenResult g=p.generate(o);
      bool okmap=true; for(Node*n:p.flatten()){ int ln=g.headLine.value(n->id); if(ln<=0|| !g.code.split('\n').value(ln-1).contains(QStringLiteral("r.trace(\"%1\")").arg(n->id))) okmap=false; }
      check(okmap,"trace 模式：每个积木的起始行就是它的 r.trace 行"); }
    // 旧版格式迁移：Start -> Enable -> MoveAbs -> Branch(true: Print? 用 Delay / false: Home) -> 汇合 MoveLine -> End
    { const char *legacy = R"({"nodes":[
        {"id":"n1","kind":"Start","x":0,"y":0,"params":{}},
        {"id":"n2","kind":"Enable","x":0,"y":0,"params":{}},
        {"id":"n3","kind":"MoveAbs","x":0,"y":0,"params":{"axis":0,"pos":25}},
        {"id":"n4","kind":"Branch","x":0,"y":0,"params":{"cond":"r.pos(0) > 20"}},
        {"id":"n5","kind":"Delay","x":0,"y":0,"params":{"seconds":1}},
        {"id":"n6","kind":"Home","x":0,"y":0,"params":{}},
        {"id":"n7","kind":"MoveLine","x":0,"y":0,"params":{"sx":0,"sy":0,"sz":0,"sa":0,"sb":0,"sc":0,"ex":10,"ey":0,"ez":0,"ea":0,"eb":0,"ec":0,"vmax":30,"amax":200}},
        {"id":"n8","kind":"JogAxis","x":0,"y":0,"params":{"axis":1,"vel":2}},
        {"id":"n9","kind":"End","x":0,"y":0,"params":{}}],
       "edges":[{"from":"n1","to":"n2","fromPort":"out"},{"from":"n2","to":"n3","fromPort":"out"},{"from":"n3","to":"n4","fromPort":"out"},
                {"from":"n4","to":"n5","fromPort":"true"},{"from":"n4","to":"n6","fromPort":"false"},
                {"from":"n5","to":"n7","fromPort":"out"},{"from":"n6","to":"n7","fromPort":"out"},
                {"from":"n7","to":"n8","fromPort":"out"},{"from":"n8","to":"n9","fromPort":"out"}]})";
      Program p; QString err; bool ok=p.fromJson(QByteArray(legacy),&err); GenResult g=p.generate();
      std::printf("--- 旧版迁移结果:\n%s", g.code.toUtf8().constData());
      check(ok,"旧版 JSON 能读入");
      check(g.code.contains("if r.pos(0) > 20:") && g.code.contains("time.sleep(1)") && g.code.contains("r.home()") , "分支被还原为 如果/否则");
      check(g.code.indexOf("r.move_line([0, 0, 0, 0, 0, 0]")>g.code.indexOf("else:"), "汇合后的 MoveLine 在分支之后（保留原起点）");
      check(g.code.contains("r.jog_axis(1, 2)"), "旧 JogAxis 原样保留"); }
    // 旧版环路：n2->n3->n2
    { const char *cyc = R"({"nodes":[{"id":"a","kind":"Start","params":{}},{"id":"b","kind":"Enable","params":{}},{"id":"c","kind":"Delay","params":{"seconds":1}}],
        "edges":[{"from":"a","to":"b","fromPort":"out"},{"from":"b","to":"c","fromPort":"out"},{"from":"c","to":"b","fromPort":"out"}]})";
      Program p; bool ok=p.fromJson(QByteArray(cyc)); check(ok && p.generate().code.contains("环路"),"旧版环路不会死循环，转为注释提示"); }
    // 复制粘贴 / 移动 / 深度
    { Program p; examples()[2].build(p); Node *outer=p.root()->body[0][2]; QByteArray b=p.exportNode(outer); Node *c=p.importNode(b);
      check(c && c->kind=="Repeat" && c->body[0].size()==1 && c->body[0][0]->body[0].size()==2, "导出/导入保留嵌套结构");
      QSet<QString> ids; bool dup=false; p.insert(p.root(),0,99,c); for(Node*n:p.flatten()){ if(ids.contains(n->id)) dup=true; ids.insert(n->id);} check(!dup,"粘贴后 id 不重复");
      check(p.loopDepth(c->body[0][0]->body[0][0])==2,"嵌套深度=2"); }
    // 校验
    { Program p; Node *r=p.root();
      Node *b=p.create("Break"); p.insert(r,0,0,b);
      Node *pl=p.create("PathLine"); p.insert(r,0,1,pl);
      Node *m=p.create("MoveAbs"); m->set("axis","7"); p.insert(r,0,2,m);
      Node *as=p.create("Assign"); as->set("name","1bad"); p.insert(r,0,3,as);
      Node *e=p.create("MoveAbs"); e->set("pos","(1+2"); p.insert(r,0,4,e);
      GenOptions o; o.axisCount=3; GenResult g=p.generate(o); int errs=0; for(auto&i:g.issues) if(i.level==Issue::Error) ++errs;
      check(errs==5, "5 类错误全部被检出（break 在循环外/轨迹直线在外/轴号越界/变量名/括号）");
      std::printf("   errs=%d\n",errs); }
    std::printf("\n%d FAIL\n",fails); return fails?1:0;
}
