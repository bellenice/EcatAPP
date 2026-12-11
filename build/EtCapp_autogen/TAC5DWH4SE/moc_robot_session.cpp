/****************************************************************************
** Meta object code from reading C++ file 'robot_session.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../core/robot_session.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QVector>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'robot_session.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_etcapp__RobotSession_t {
    QByteArrayData data[122];
    char stringdata0[1081];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_etcapp__RobotSession_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_etcapp__RobotSession_t qt_meta_stringdata_etcapp__RobotSession = {
    {
QT_MOC_LITERAL(0, 0, 20), // "etcapp::RobotSession"
QT_MOC_LITERAL(1, 21, 12), // "phaseChanged"
QT_MOC_LITERAL(2, 34, 0), // ""
QT_MOC_LITERAL(3, 35, 20), // "etcapp::SessionPhase"
QT_MOC_LITERAL(4, 56, 5), // "phase"
QT_MOC_LITERAL(5, 62, 10), // "logMessage"
QT_MOC_LITERAL(6, 73, 4), // "line"
QT_MOC_LITERAL(7, 78, 15), // "snapshotUpdated"
QT_MOC_LITERAL(8, 94, 16), // "etcapp::Snapshot"
QT_MOC_LITERAL(9, 111, 4), // "snap"
QT_MOC_LITERAL(10, 116, 16), // "faultDetailReady"
QT_MOC_LITERAL(11, 133, 6), // "detail"
QT_MOC_LITERAL(12, 140, 13), // "limitsUpdated"
QT_MOC_LITERAL(13, 154, 15), // "QVector<double>"
QT_MOC_LITERAL(14, 170, 4), // "vmax"
QT_MOC_LITERAL(15, 175, 4), // "amax"
QT_MOC_LITERAL(16, 180, 4), // "jerk"
QT_MOC_LITERAL(17, 185, 13), // "errorOccurred"
QT_MOC_LITERAL(18, 199, 7), // "message"
QT_MOC_LITERAL(19, 207, 14), // "connectGateway"
QT_MOC_LITERAL(20, 222, 4), // "host"
QT_MOC_LITERAL(21, 227, 4), // "port"
QT_MOC_LITERAL(22, 232, 11), // "openMachine"
QT_MOC_LITERAL(23, 244, 8), // "OpenMode"
QT_MOC_LITERAL(24, 253, 4), // "mode"
QT_MOC_LITERAL(25, 258, 11), // "machinePath"
QT_MOC_LITERAL(26, 270, 16), // "startRtAfterOpen"
QT_MOC_LITERAL(27, 287, 17), // "disconnectGateway"
QT_MOC_LITERAL(28, 305, 7), // "startRt"
QT_MOC_LITERAL(29, 313, 6), // "stopRt"
QT_MOC_LITERAL(30, 320, 6), // "enable"
QT_MOC_LITERAL(31, 327, 7), // "disable"
QT_MOC_LITERAL(32, 335, 5), // "estop"
QT_MOC_LITERAL(33, 341, 7), // "stopJog"
QT_MOC_LITERAL(34, 349, 15), // "resyncCartesian"
QT_MOC_LITERAL(35, 365, 10), // "clearFault"
QT_MOC_LITERAL(36, 376, 19), // "controllerLastError"
QT_MOC_LITERAL(37, 396, 4), // "home"
QT_MOC_LITERAL(38, 401, 7), // "moveAbs"
QT_MOC_LITERAL(39, 409, 4), // "axis"
QT_MOC_LITERAL(40, 414, 3), // "pos"
QT_MOC_LITERAL(41, 418, 7), // "moveRel"
QT_MOC_LITERAL(42, 426, 5), // "delta"
QT_MOC_LITERAL(43, 432, 7), // "jogAxis"
QT_MOC_LITERAL(44, 440, 8), // "velocity"
QT_MOC_LITERAL(45, 449, 7), // "jogCart"
QT_MOC_LITERAL(46, 457, 2), // "vx"
QT_MOC_LITERAL(47, 460, 2), // "vy"
QT_MOC_LITERAL(48, 463, 2), // "vz"
QT_MOC_LITERAL(49, 466, 2), // "va"
QT_MOC_LITERAL(50, 469, 2), // "vb"
QT_MOC_LITERAL(51, 472, 2), // "vc"
QT_MOC_LITERAL(52, 475, 10), // "moveJoints"
QT_MOC_LITERAL(53, 486, 9), // "positions"
QT_MOC_LITERAL(54, 496, 8), // "moveLine"
QT_MOC_LITERAL(55, 505, 5), // "start"
QT_MOC_LITERAL(56, 511, 3), // "end"
QT_MOC_LITERAL(57, 515, 8), // "moveCart"
QT_MOC_LITERAL(58, 524, 8), // "waitIdle"
QT_MOC_LITERAL(59, 533, 9), // "timeoutMs"
QT_MOC_LITERAL(60, 543, 3), // "tol"
QT_MOC_LITERAL(61, 547, 13), // "setAxisLimits"
QT_MOC_LITERAL(62, 561, 13), // "getAxisLimits"
QT_MOC_LITERAL(63, 575, 7), // "double&"
QT_MOC_LITERAL(64, 583, 8), // "axisInfo"
QT_MOC_LITERAL(65, 592, 8), // "QString&"
QT_MOC_LITERAL(66, 601, 4), // "unit"
QT_MOC_LITERAL(67, 606, 4), // "lead"
QT_MOC_LITERAL(68, 611, 12), // "setLookahead"
QT_MOC_LITERAL(69, 624, 7), // "blendMm"
QT_MOC_LITERAL(70, 632, 7), // "pathEnd"
QT_MOC_LITERAL(71, 640, 4), // "hold"
QT_MOC_LITERAL(72, 645, 8), // "moveArcR"
QT_MOC_LITERAL(73, 654, 6), // "radius"
QT_MOC_LITERAL(74, 661, 9), // "clockwise"
QT_MOC_LITERAL(75, 671, 10), // "moveArcVia"
QT_MOC_LITERAL(76, 682, 3), // "via"
QT_MOC_LITERAL(77, 686, 13), // "moveArcCenter"
QT_MOC_LITERAL(78, 700, 2), // "cx"
QT_MOC_LITERAL(79, 703, 2), // "cy"
QT_MOC_LITERAL(80, 706, 2), // "cz"
QT_MOC_LITERAL(81, 709, 9), // "moveHelix"
QT_MOC_LITERAL(82, 719, 2), // "ax"
QT_MOC_LITERAL(83, 722, 2), // "ay"
QT_MOC_LITERAL(84, 725, 2), // "az"
QT_MOC_LITERAL(85, 728, 5), // "turns"
QT_MOC_LITERAL(86, 734, 8), // "movePoly"
QT_MOC_LITERAL(87, 743, 5), // "order"
QT_MOC_LITERAL(88, 749, 10), // "moveSpline"
QT_MOC_LITERAL(89, 760, 5), // "poses"
QT_MOC_LITERAL(90, 766, 5), // "moveT"
QT_MOC_LITERAL(91, 772, 8), // "position"
QT_MOC_LITERAL(92, 781, 14), // "moveSplineAxis"
QT_MOC_LITERAL(93, 796, 6), // "points"
QT_MOC_LITERAL(94, 803, 7), // "movePvt"
QT_MOC_LITERAL(95, 811, 10), // "posVelTime"
QT_MOC_LITERAL(96, 822, 4), // "gear"
QT_MOC_LITERAL(97, 827, 5), // "slave"
QT_MOC_LITERAL(98, 833, 6), // "master"
QT_MOC_LITERAL(99, 840, 5), // "ratio"
QT_MOC_LITERAL(100, 846, 3), // "cam"
QT_MOC_LITERAL(101, 850, 5), // "table"
QT_MOC_LITERAL(102, 856, 6), // "gantry"
QT_MOC_LITERAL(103, 863, 5), // "axisA"
QT_MOC_LITERAL(104, 869, 5), // "axisB"
QT_MOC_LITERAL(105, 875, 13), // "maxCorrection"
QT_MOC_LITERAL(106, 889, 15), // "cycleStatsReset"
QT_MOC_LITERAL(107, 905, 10), // "cycleStats"
QT_MOC_LITERAL(108, 916, 4), // "json"
QT_MOC_LITERAL(109, 921, 13), // "fetchSnapshot"
QT_MOC_LITERAL(110, 935, 13), // "refreshLimits"
QT_MOC_LITERAL(111, 949, 17), // "setPollingEnabled"
QT_MOC_LITERAL(112, 967, 2), // "on"
QT_MOC_LITERAL(113, 970, 17), // "setPollIntervalMs"
QT_MOC_LITERAL(114, 988, 2), // "ms"
QT_MOC_LITERAL(115, 991, 10), // "beginRelay"
QT_MOC_LITERAL(116, 1002, 8), // "endRelay"
QT_MOC_LITERAL(117, 1011, 13), // "relayExchange"
QT_MOC_LITERAL(118, 1025, 13), // "CommandResult"
QT_MOC_LITERAL(119, 1039, 18), // "flushPendingInject"
QT_MOC_LITERAL(120, 1058, 10), // "postInject"
QT_MOC_LITERAL(121, 1069, 11) // "relayActive"

    },
    "etcapp::RobotSession\0phaseChanged\0\0"
    "etcapp::SessionPhase\0phase\0logMessage\0"
    "line\0snapshotUpdated\0etcapp::Snapshot\0"
    "snap\0faultDetailReady\0detail\0limitsUpdated\0"
    "QVector<double>\0vmax\0amax\0jerk\0"
    "errorOccurred\0message\0connectGateway\0"
    "host\0port\0openMachine\0OpenMode\0mode\0"
    "machinePath\0startRtAfterOpen\0"
    "disconnectGateway\0startRt\0stopRt\0"
    "enable\0disable\0estop\0stopJog\0"
    "resyncCartesian\0clearFault\0"
    "controllerLastError\0home\0moveAbs\0axis\0"
    "pos\0moveRel\0delta\0jogAxis\0velocity\0"
    "jogCart\0vx\0vy\0vz\0va\0vb\0vc\0moveJoints\0"
    "positions\0moveLine\0start\0end\0moveCart\0"
    "waitIdle\0timeoutMs\0tol\0setAxisLimits\0"
    "getAxisLimits\0double&\0axisInfo\0QString&\0"
    "unit\0lead\0setLookahead\0blendMm\0pathEnd\0"
    "hold\0moveArcR\0radius\0clockwise\0"
    "moveArcVia\0via\0moveArcCenter\0cx\0cy\0"
    "cz\0moveHelix\0ax\0ay\0az\0turns\0movePoly\0"
    "order\0moveSpline\0poses\0moveT\0position\0"
    "moveSplineAxis\0points\0movePvt\0posVelTime\0"
    "gear\0slave\0master\0ratio\0cam\0table\0"
    "gantry\0axisA\0axisB\0maxCorrection\0"
    "cycleStatsReset\0cycleStats\0json\0"
    "fetchSnapshot\0refreshLimits\0"
    "setPollingEnabled\0on\0setPollIntervalMs\0"
    "ms\0beginRelay\0endRelay\0relayExchange\0"
    "CommandResult\0flushPendingInject\0"
    "postInject\0relayActive"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_etcapp__RobotSession[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      63,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       6,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  329,    2, 0x06 /* Public */,
       5,    1,  332,    2, 0x06 /* Public */,
       7,    1,  335,    2, 0x06 /* Public */,
      10,    1,  338,    2, 0x06 /* Public */,
      12,    3,  341,    2, 0x06 /* Public */,
      17,    1,  348,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      19,    2,  351,    2, 0x0a /* Public */,
      22,    3,  356,    2, 0x0a /* Public */,
      22,    2,  363,    2, 0x2a /* Public | MethodCloned */,
      22,    1,  368,    2, 0x2a /* Public | MethodCloned */,
      27,    0,  371,    2, 0x0a /* Public */,
      28,    0,  372,    2, 0x0a /* Public */,
      29,    0,  373,    2, 0x0a /* Public */,
      30,    0,  374,    2, 0x0a /* Public */,
      31,    0,  375,    2, 0x0a /* Public */,
      32,    0,  376,    2, 0x0a /* Public */,
      33,    0,  377,    2, 0x0a /* Public */,
      34,    0,  378,    2, 0x0a /* Public */,
      35,    0,  379,    2, 0x0a /* Public */,
      36,    0,  380,    2, 0x0a /* Public */,
      37,    0,  381,    2, 0x0a /* Public */,
      38,    2,  382,    2, 0x0a /* Public */,
      41,    2,  387,    2, 0x0a /* Public */,
      43,    2,  392,    2, 0x0a /* Public */,
      45,    6,  397,    2, 0x0a /* Public */,
      45,    5,  410,    2, 0x2a /* Public | MethodCloned */,
      45,    4,  421,    2, 0x2a /* Public | MethodCloned */,
      45,    3,  430,    2, 0x2a /* Public | MethodCloned */,
      52,    1,  437,    2, 0x0a /* Public */,
      54,    4,  440,    2, 0x0a /* Public */,
      57,    4,  449,    2, 0x0a /* Public */,
      58,    2,  458,    2, 0x0a /* Public */,
      58,    1,  463,    2, 0x2a /* Public | MethodCloned */,
      61,    4,  466,    2, 0x0a /* Public */,
      62,    4,  475,    2, 0x0a /* Public */,
      64,    3,  484,    2, 0x0a /* Public */,
      68,    2,  491,    2, 0x0a /* Public */,
      70,    0,  496,    2, 0x0a /* Public */,
      71,    0,  497,    2, 0x0a /* Public */,
      72,    6,  498,    2, 0x0a /* Public */,
      75,    5,  511,    2, 0x0a /* Public */,
      77,    8,  522,    2, 0x0a /* Public */,
      81,   12,  539,    2, 0x0a /* Public */,
      86,    5,  564,    2, 0x0a /* Public */,
      88,    3,  575,    2, 0x0a /* Public */,
      90,    2,  582,    2, 0x0a /* Public */,
      92,    2,  587,    2, 0x0a /* Public */,
      94,    2,  592,    2, 0x0a /* Public */,
      96,    3,  597,    2, 0x0a /* Public */,
     100,    3,  604,    2, 0x0a /* Public */,
     102,    3,  611,    2, 0x0a /* Public */,
     106,    0,  618,    2, 0x0a /* Public */,
     107,    1,  619,    2, 0x0a /* Public */,
     109,    0,  622,    2, 0x0a /* Public */,
     110,    0,  623,    2, 0x0a /* Public */,
     111,    1,  624,    2, 0x0a /* Public */,
     113,    1,  627,    2, 0x0a /* Public */,
     115,    0,  630,    2, 0x0a /* Public */,
     116,    0,  631,    2, 0x0a /* Public */,
     117,    2,  632,    2, 0x0a /* Public */,
     119,    0,  637,    2, 0x0a /* Public */,
     120,    1,  638,    2, 0x0a /* Public */,
     121,    0,  641,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, 0x80000000 | 8,    9,
    QMetaType::Void, QMetaType::QString,   11,
    QMetaType::Void, 0x80000000 | 13, 0x80000000 | 13, 0x80000000 | 13,   14,   15,   16,
    QMetaType::Void, QMetaType::QString,   18,

 // slots: parameters
    QMetaType::Bool, QMetaType::QString, QMetaType::UShort,   20,   21,
    QMetaType::Bool, 0x80000000 | 23, QMetaType::QString, QMetaType::Bool,   24,   25,   26,
    QMetaType::Bool, 0x80000000 | 23, QMetaType::QString,   24,   25,
    QMetaType::Bool, 0x80000000 | 23,   24,
    QMetaType::Void,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::QString,
    QMetaType::Bool,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   39,   40,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   39,   42,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   39,   44,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,   46,   47,   48,   49,   50,   51,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,   46,   47,   48,   49,   50,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,   46,   47,   48,   49,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double,   46,   47,   48,
    QMetaType::Bool, 0x80000000 | 13,   53,
    QMetaType::Bool, 0x80000000 | 13, 0x80000000 | 13, QMetaType::Double, QMetaType::Double,   55,   56,   14,   15,
    QMetaType::Bool, 0x80000000 | 13, 0x80000000 | 13, QMetaType::Double, QMetaType::Double,   55,   56,   14,   15,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   59,   60,
    QMetaType::Bool, QMetaType::Int,   59,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double, QMetaType::Double, QMetaType::Double,   39,   14,   15,   16,
    QMetaType::Bool, QMetaType::Int, 0x80000000 | 63, 0x80000000 | 63, 0x80000000 | 63,   39,   14,   15,   16,
    QMetaType::Bool, QMetaType::Int, 0x80000000 | 65, 0x80000000 | 63,   39,   66,   67,
    QMetaType::Bool, QMetaType::Bool, QMetaType::Double,   30,   69,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Bool, 0x80000000 | 13, 0x80000000 | 13, QMetaType::Double, QMetaType::Bool, QMetaType::Double, QMetaType::Double,   55,   56,   73,   74,   14,   15,
    QMetaType::Bool, 0x80000000 | 13, 0x80000000 | 13, 0x80000000 | 13, QMetaType::Double, QMetaType::Double,   55,   76,   56,   14,   15,
    QMetaType::Bool, 0x80000000 | 13, 0x80000000 | 13, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Bool, QMetaType::Double, QMetaType::Double,   55,   56,   78,   79,   80,   74,   14,   15,
    QMetaType::Bool, 0x80000000 | 13, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,   55,   78,   79,   80,   82,   83,   84,   73,   67,   85,   14,   15,
    QMetaType::Bool, 0x80000000 | 13, 0x80000000 | 13, QMetaType::Int, QMetaType::Double, QMetaType::Double,   55,   56,   87,   14,   15,
    QMetaType::Bool, 0x80000000 | 13, QMetaType::Double, QMetaType::Double,   89,   14,   15,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   39,   91,
    QMetaType::Bool, QMetaType::Int, 0x80000000 | 13,   39,   93,
    QMetaType::Bool, QMetaType::Int, 0x80000000 | 13,   39,   95,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int, QMetaType::Double,   97,   98,   99,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int, 0x80000000 | 13,   97,   98,  101,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int, QMetaType::Double,  103,  104,  105,
    QMetaType::Bool,
    QMetaType::Bool, 0x80000000 | 65,  108,
    QMetaType::Bool,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,  112,
    QMetaType::Void, QMetaType::Int,  114,
    QMetaType::Bool,
    QMetaType::Void,
    0x80000000 | 118, QMetaType::QString, QMetaType::Int,    6,   59,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Bool,

       0        // eod
};

void etcapp::RobotSession::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<RobotSession *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->phaseChanged((*reinterpret_cast< etcapp::SessionPhase(*)>(_a[1]))); break;
        case 1: _t->logMessage((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->snapshotUpdated((*reinterpret_cast< const etcapp::Snapshot(*)>(_a[1]))); break;
        case 3: _t->faultDetailReady((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->limitsUpdated((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< const QVector<double>(*)>(_a[3]))); break;
        case 5: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: { bool _r = _t->connectGateway((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< quint16(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 7: { bool _r = _t->openMachine((*reinterpret_cast< OpenMode(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 8: { bool _r = _t->openMachine((*reinterpret_cast< OpenMode(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 9: { bool _r = _t->openMachine((*reinterpret_cast< OpenMode(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 10: _t->disconnectGateway(); break;
        case 11: { bool _r = _t->startRt();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 12: { bool _r = _t->stopRt();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 13: { bool _r = _t->enable();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 14: { bool _r = _t->disable();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 15: { bool _r = _t->estop();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 16: { bool _r = _t->stopJog();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 17: { bool _r = _t->resyncCartesian();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 18: { bool _r = _t->clearFault();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 19: { QString _r = _t->controllerLastError();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 20: { bool _r = _t->home();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 21: { bool _r = _t->moveAbs((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 22: { bool _r = _t->moveRel((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 23: { bool _r = _t->jogAxis((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 24: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< double(*)>(_a[6])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 25: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 26: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 27: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 28: { bool _r = _t->moveJoints((*reinterpret_cast< const QVector<double>(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 29: { bool _r = _t->moveLine((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 30: { bool _r = _t->moveCart((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 31: { bool _r = _t->waitIdle((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 32: { bool _r = _t->waitIdle((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 33: { bool _r = _t->setAxisLimits((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 34: { bool _r = _t->getAxisLimits((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 35: { bool _r = _t->axisInfo((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 36: { bool _r = _t->setLookahead((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 37: { bool _r = _t->pathEnd();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 38: { bool _r = _t->hold();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 39: { bool _r = _t->moveArcR((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< bool(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< double(*)>(_a[6])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 40: { bool _r = _t->moveArcVia((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< const QVector<double>(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 41: { bool _r = _t->moveArcCenter((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< bool(*)>(_a[6])),(*reinterpret_cast< double(*)>(_a[7])),(*reinterpret_cast< double(*)>(_a[8])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 42: { bool _r = _t->moveHelix((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< double(*)>(_a[6])),(*reinterpret_cast< double(*)>(_a[7])),(*reinterpret_cast< double(*)>(_a[8])),(*reinterpret_cast< double(*)>(_a[9])),(*reinterpret_cast< double(*)>(_a[10])),(*reinterpret_cast< double(*)>(_a[11])),(*reinterpret_cast< double(*)>(_a[12])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 43: { bool _r = _t->movePoly((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 44: { bool _r = _t->moveSpline((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 45: { bool _r = _t->moveT((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 46: { bool _r = _t->moveSplineAxis((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 47: { bool _r = _t->movePvt((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 48: { bool _r = _t->gear((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 49: { bool _r = _t->cam((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QVector<double>(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 50: { bool _r = _t->gantry((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 51: { bool _r = _t->cycleStatsReset();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 52: { bool _r = _t->cycleStats((*reinterpret_cast< QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 53: { bool _r = _t->fetchSnapshot();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 54: _t->refreshLimits(); break;
        case 55: _t->setPollingEnabled((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 56: _t->setPollIntervalMs((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 57: { bool _r = _t->beginRelay();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 58: _t->endRelay(); break;
        case 59: { CommandResult _r = _t->relayExchange((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< CommandResult*>(_a[0]) = std::move(_r); }  break;
        case 60: _t->flushPendingInject(); break;
        case 61: _t->postInject((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 62: { bool _r = _t->relayActive();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 0:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< etcapp::SessionPhase >(); break;
            }
            break;
        case 2:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< etcapp::Snapshot >(); break;
            }
            break;
        case 4:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 2:
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 28:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 29:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 30:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 39:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 40:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 2:
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 41:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 42:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 43:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 44:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 46:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 47:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 49:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 2:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (RobotSession::*)(etcapp::SessionPhase );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RobotSession::phaseChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (RobotSession::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RobotSession::logMessage)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (RobotSession::*)(const etcapp::Snapshot & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RobotSession::snapshotUpdated)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (RobotSession::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RobotSession::faultDetailReady)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (RobotSession::*)(const QVector<double> & , const QVector<double> & , const QVector<double> & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RobotSession::limitsUpdated)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (RobotSession::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RobotSession::errorOccurred)) {
                *result = 5;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject etcapp::RobotSession::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_etcapp__RobotSession.data,
    qt_meta_data_etcapp__RobotSession,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *etcapp::RobotSession::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *etcapp::RobotSession::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_etcapp__RobotSession.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int etcapp::RobotSession::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 63)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 63;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 63)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 63;
    }
    return _id;
}

// SIGNAL 0
void etcapp::RobotSession::phaseChanged(etcapp::SessionPhase _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void etcapp::RobotSession::logMessage(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void etcapp::RobotSession::snapshotUpdated(const etcapp::Snapshot & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void etcapp::RobotSession::faultDetailReady(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void etcapp::RobotSession::limitsUpdated(const QVector<double> & _t1, const QVector<double> & _t2, const QVector<double> & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void etcapp::RobotSession::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
