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
    QByteArrayData data[73];
    char stringdata0[658];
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
QT_MOC_LITERAL(10, 116, 13), // "errorOccurred"
QT_MOC_LITERAL(11, 130, 7), // "message"
QT_MOC_LITERAL(12, 138, 14), // "connectGateway"
QT_MOC_LITERAL(13, 153, 4), // "host"
QT_MOC_LITERAL(14, 158, 4), // "port"
QT_MOC_LITERAL(15, 163, 11), // "openMachine"
QT_MOC_LITERAL(16, 175, 8), // "OpenMode"
QT_MOC_LITERAL(17, 184, 4), // "mode"
QT_MOC_LITERAL(18, 189, 11), // "machinePath"
QT_MOC_LITERAL(19, 201, 16), // "startRtAfterOpen"
QT_MOC_LITERAL(20, 218, 17), // "disconnectGateway"
QT_MOC_LITERAL(21, 236, 7), // "startRt"
QT_MOC_LITERAL(22, 244, 6), // "stopRt"
QT_MOC_LITERAL(23, 251, 6), // "enable"
QT_MOC_LITERAL(24, 258, 7), // "disable"
QT_MOC_LITERAL(25, 266, 5), // "estop"
QT_MOC_LITERAL(26, 272, 7), // "stopJog"
QT_MOC_LITERAL(27, 280, 15), // "resyncCartesian"
QT_MOC_LITERAL(28, 296, 10), // "clearFault"
QT_MOC_LITERAL(29, 307, 19), // "controllerLastError"
QT_MOC_LITERAL(30, 327, 4), // "home"
QT_MOC_LITERAL(31, 332, 7), // "moveAbs"
QT_MOC_LITERAL(32, 340, 4), // "axis"
QT_MOC_LITERAL(33, 345, 3), // "pos"
QT_MOC_LITERAL(34, 349, 7), // "moveRel"
QT_MOC_LITERAL(35, 357, 5), // "delta"
QT_MOC_LITERAL(36, 363, 7), // "jogAxis"
QT_MOC_LITERAL(37, 371, 8), // "velocity"
QT_MOC_LITERAL(38, 380, 7), // "jogCart"
QT_MOC_LITERAL(39, 388, 2), // "vx"
QT_MOC_LITERAL(40, 391, 2), // "vy"
QT_MOC_LITERAL(41, 394, 2), // "vz"
QT_MOC_LITERAL(42, 397, 2), // "va"
QT_MOC_LITERAL(43, 400, 2), // "vb"
QT_MOC_LITERAL(44, 403, 2), // "vc"
QT_MOC_LITERAL(45, 406, 10), // "moveJoints"
QT_MOC_LITERAL(46, 417, 15), // "QVector<double>"
QT_MOC_LITERAL(47, 433, 9), // "positions"
QT_MOC_LITERAL(48, 443, 8), // "moveLine"
QT_MOC_LITERAL(49, 452, 5), // "start"
QT_MOC_LITERAL(50, 458, 3), // "end"
QT_MOC_LITERAL(51, 462, 4), // "vmax"
QT_MOC_LITERAL(52, 467, 4), // "amax"
QT_MOC_LITERAL(53, 472, 8), // "moveCart"
QT_MOC_LITERAL(54, 481, 8), // "waitIdle"
QT_MOC_LITERAL(55, 490, 9), // "timeoutMs"
QT_MOC_LITERAL(56, 500, 3), // "tol"
QT_MOC_LITERAL(57, 504, 13), // "setAxisLimits"
QT_MOC_LITERAL(58, 518, 4), // "jerk"
QT_MOC_LITERAL(59, 523, 13), // "getAxisLimits"
QT_MOC_LITERAL(60, 537, 7), // "double&"
QT_MOC_LITERAL(61, 545, 8), // "axisInfo"
QT_MOC_LITERAL(62, 554, 8), // "QString&"
QT_MOC_LITERAL(63, 563, 4), // "unit"
QT_MOC_LITERAL(64, 568, 4), // "lead"
QT_MOC_LITERAL(65, 573, 12), // "setLookahead"
QT_MOC_LITERAL(66, 586, 7), // "blendMm"
QT_MOC_LITERAL(67, 594, 7), // "pathEnd"
QT_MOC_LITERAL(68, 602, 13), // "fetchSnapshot"
QT_MOC_LITERAL(69, 616, 17), // "setPollingEnabled"
QT_MOC_LITERAL(70, 634, 2), // "on"
QT_MOC_LITERAL(71, 637, 17), // "setPollIntervalMs"
QT_MOC_LITERAL(72, 655, 2) // "ms"

    },
    "etcapp::RobotSession\0phaseChanged\0\0"
    "etcapp::SessionPhase\0phase\0logMessage\0"
    "line\0snapshotUpdated\0etcapp::Snapshot\0"
    "snap\0errorOccurred\0message\0connectGateway\0"
    "host\0port\0openMachine\0OpenMode\0mode\0"
    "machinePath\0startRtAfterOpen\0"
    "disconnectGateway\0startRt\0stopRt\0"
    "enable\0disable\0estop\0stopJog\0"
    "resyncCartesian\0clearFault\0"
    "controllerLastError\0home\0moveAbs\0axis\0"
    "pos\0moveRel\0delta\0jogAxis\0velocity\0"
    "jogCart\0vx\0vy\0vz\0va\0vb\0vc\0moveJoints\0"
    "QVector<double>\0positions\0moveLine\0"
    "start\0end\0vmax\0amax\0moveCart\0waitIdle\0"
    "timeoutMs\0tol\0setAxisLimits\0jerk\0"
    "getAxisLimits\0double&\0axisInfo\0QString&\0"
    "unit\0lead\0setLookahead\0blendMm\0pathEnd\0"
    "fetchSnapshot\0setPollingEnabled\0on\0"
    "setPollIntervalMs\0ms"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_etcapp__RobotSession[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      39,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  209,    2, 0x06 /* Public */,
       5,    1,  212,    2, 0x06 /* Public */,
       7,    1,  215,    2, 0x06 /* Public */,
      10,    1,  218,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      12,    2,  221,    2, 0x0a /* Public */,
      15,    3,  226,    2, 0x0a /* Public */,
      15,    2,  233,    2, 0x2a /* Public | MethodCloned */,
      15,    1,  238,    2, 0x2a /* Public | MethodCloned */,
      20,    0,  241,    2, 0x0a /* Public */,
      21,    0,  242,    2, 0x0a /* Public */,
      22,    0,  243,    2, 0x0a /* Public */,
      23,    0,  244,    2, 0x0a /* Public */,
      24,    0,  245,    2, 0x0a /* Public */,
      25,    0,  246,    2, 0x0a /* Public */,
      26,    0,  247,    2, 0x0a /* Public */,
      27,    0,  248,    2, 0x0a /* Public */,
      28,    0,  249,    2, 0x0a /* Public */,
      29,    0,  250,    2, 0x0a /* Public */,
      30,    0,  251,    2, 0x0a /* Public */,
      31,    2,  252,    2, 0x0a /* Public */,
      34,    2,  257,    2, 0x0a /* Public */,
      36,    2,  262,    2, 0x0a /* Public */,
      38,    6,  267,    2, 0x0a /* Public */,
      38,    5,  280,    2, 0x2a /* Public | MethodCloned */,
      38,    4,  291,    2, 0x2a /* Public | MethodCloned */,
      38,    3,  300,    2, 0x2a /* Public | MethodCloned */,
      45,    1,  307,    2, 0x0a /* Public */,
      48,    4,  310,    2, 0x0a /* Public */,
      53,    4,  319,    2, 0x0a /* Public */,
      54,    2,  328,    2, 0x0a /* Public */,
      54,    1,  333,    2, 0x2a /* Public | MethodCloned */,
      57,    4,  336,    2, 0x0a /* Public */,
      59,    4,  345,    2, 0x0a /* Public */,
      61,    3,  354,    2, 0x0a /* Public */,
      65,    2,  361,    2, 0x0a /* Public */,
      67,    0,  366,    2, 0x0a /* Public */,
      68,    0,  367,    2, 0x0a /* Public */,
      69,    1,  368,    2, 0x0a /* Public */,
      71,    1,  371,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, 0x80000000 | 8,    9,
    QMetaType::Void, QMetaType::QString,   11,

 // slots: parameters
    QMetaType::Bool, QMetaType::QString, QMetaType::UShort,   13,   14,
    QMetaType::Bool, 0x80000000 | 16, QMetaType::QString, QMetaType::Bool,   17,   18,   19,
    QMetaType::Bool, 0x80000000 | 16, QMetaType::QString,   17,   18,
    QMetaType::Bool, 0x80000000 | 16,   17,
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
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   32,   33,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   32,   35,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   32,   37,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,   39,   40,   41,   42,   43,   44,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,   39,   40,   41,   42,   43,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Double,   39,   40,   41,   42,
    QMetaType::Bool, QMetaType::Double, QMetaType::Double, QMetaType::Double,   39,   40,   41,
    QMetaType::Bool, 0x80000000 | 46,   47,
    QMetaType::Bool, 0x80000000 | 46, 0x80000000 | 46, QMetaType::Double, QMetaType::Double,   49,   50,   51,   52,
    QMetaType::Bool, 0x80000000 | 46, 0x80000000 | 46, QMetaType::Double, QMetaType::Double,   49,   50,   51,   52,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double,   55,   56,
    QMetaType::Bool, QMetaType::Int,   55,
    QMetaType::Bool, QMetaType::Int, QMetaType::Double, QMetaType::Double, QMetaType::Double,   32,   51,   52,   58,
    QMetaType::Bool, QMetaType::Int, 0x80000000 | 60, 0x80000000 | 60, 0x80000000 | 60,   32,   51,   52,   58,
    QMetaType::Bool, QMetaType::Int, 0x80000000 | 62, 0x80000000 | 60,   32,   63,   64,
    QMetaType::Bool, QMetaType::Bool, QMetaType::Double,   23,   66,
    QMetaType::Bool,
    QMetaType::Bool,
    QMetaType::Void, QMetaType::Bool,   70,
    QMetaType::Void, QMetaType::Int,   72,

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
        case 3: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: { bool _r = _t->connectGateway((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< quint16(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 5: { bool _r = _t->openMachine((*reinterpret_cast< OpenMode(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 6: { bool _r = _t->openMachine((*reinterpret_cast< OpenMode(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 7: { bool _r = _t->openMachine((*reinterpret_cast< OpenMode(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 8: _t->disconnectGateway(); break;
        case 9: { bool _r = _t->startRt();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 10: { bool _r = _t->stopRt();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 11: { bool _r = _t->enable();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 12: { bool _r = _t->disable();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 13: { bool _r = _t->estop();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 14: { bool _r = _t->stopJog();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 15: { bool _r = _t->resyncCartesian();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 16: { bool _r = _t->clearFault();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 17: { QString _r = _t->controllerLastError();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 18: { bool _r = _t->home();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 19: { bool _r = _t->moveAbs((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 20: { bool _r = _t->moveRel((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 21: { bool _r = _t->jogAxis((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 22: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< double(*)>(_a[6])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 23: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 24: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 25: { bool _r = _t->jogCart((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 26: { bool _r = _t->moveJoints((*reinterpret_cast< const QVector<double>(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 27: { bool _r = _t->moveLine((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 28: { bool _r = _t->moveCart((*reinterpret_cast< const QVector<double>(*)>(_a[1])),(*reinterpret_cast< const QVector<double>(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 29: { bool _r = _t->waitIdle((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 30: { bool _r = _t->waitIdle((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 31: { bool _r = _t->setAxisLimits((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 32: { bool _r = _t->getAxisLimits((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 33: { bool _r = _t->axisInfo((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 34: { bool _r = _t->setLookahead((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 35: { bool _r = _t->pathEnd();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 36: { bool _r = _t->fetchSnapshot();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 37: _t->setPollingEnabled((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 38: _t->setPollIntervalMs((*reinterpret_cast< int(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 26:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 27:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<double> >(); break;
            }
            break;
        case 28:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
            case 0:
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
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&RobotSession::errorOccurred)) {
                *result = 3;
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
        if (_id < 39)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 39;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 39)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 39;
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
void etcapp::RobotSession::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
