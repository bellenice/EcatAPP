# EtCapp / RTSys 一体上位机

**不修改** `controller_sdk`。控制走本机已启动的 `controller_ecs_gateway`（TCP）。

一个软件集成：连接控制、手动调试、Python 编程、拖拽可视化、断点调试、示波。

## 界面（固定工作区）

| 区域 | 内容 |
|------|------|
| 顶栏 | 文字功能区：工程 / 控制器 / 运动 / 调试；最右红色急停 |
| 左 | 工程树 + 连接状态 |
| 中 | **程序** \| **可视化** \| **手动**（三页常驻） |
| 右 | 状态快照 + 流程图节点属性 |
| 底 | 输出 \| 变量 \| 示波 |

## 可视化（拖拽）

1. 左侧功能块拖到画布（或双击放置）
2. 从节点**下方圆点**拖到下一节点**上方圆点**连线
3. 选中节点 → 右侧改参数
4. 「生成 Python」写入程序页（`r.*` 调用）

## 运行

```bash
# 终端1：SDK 网关（你自己的仓库，勿改）
./build/bin/controller_ecs_gateway

# 终端2
/home/ljl/learn_rosQt/EtCapp-RTSys-layout/EtherCATapp/build/p0/EtCapp
```

脚本运行时会短暂释放网关给 Python，结束后自动重连。
