#pragma once

#include <QColor>
#include <QIcon>

/**
 * 代码绘制的矢量图标（线性风格，24×24 网格，圆角描边）。
 * 好处：不依赖 Qt5Svg 插件；任意 DPI 下清晰；按启用/悬停/禁用状态自动变色。
 */
namespace icons {

enum Id {
    New, Open, Save, File, Folder,
    Plug, Unplug, Power, PowerOff, Reset, Refresh, Estop,
    Play, Stop, Pause, Step, Home, Bolt, Chip, Gear,
    Code, Flow, Move, Wave, Terminal,
    Plus, Minus, ChevLeft, ChevRight, ChevUp, ChevDown,
    Crosshair, Record, Warning, Check, Cross, Download, Gauge, Hand,
    Undo, Redo, Help, Fit, Trash, Copy,
    IdCount
};

/** normal：常态色；active：悬停/选中/按下色。禁用态固定为浅灰。 */
QIcon make(Id id,
           const QColor &normal = QColor(0x4B, 0x5B, 0x6E),
           const QColor &active = QColor(0x1F, 0x5F, 0xA8));

} // namespace icons
