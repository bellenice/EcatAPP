/****************************************************************************
** Meta object code from reading C++ file 'visualpage.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../widgets/visualpage.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QSet>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'visualpage.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_VisualPage_t {
    QByteArrayData data[26];
    char stringdata0[273];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_VisualPage_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_VisualPage_t qt_meta_stringdata_VisualPage = {
    {
QT_MOC_LITERAL(0, 0, 10), // "VisualPage"
QT_MOC_LITERAL(1, 11, 15), // "pythonGenerated"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 4), // "code"
QT_MOC_LITERAL(4, 33, 12), // "runRequested"
QT_MOC_LITERAL(5, 46, 9), // "QSet<int>"
QT_MOC_LITERAL(6, 56, 15), // "breakpointLines"
QT_MOC_LITERAL(7, 72, 13), // "stopRequested"
QT_MOC_LITERAL(8, 86, 14), // "pauseRequested"
QT_MOC_LITERAL(9, 101, 15), // "resumeRequested"
QT_MOC_LITERAL(10, 117, 13), // "stepRequested"
QT_MOC_LITERAL(11, 131, 18), // "breakpointsChanged"
QT_MOC_LITERAL(12, 150, 5), // "lines"
QT_MOC_LITERAL(13, 156, 10), // "logMessage"
QT_MOC_LITERAL(14, 167, 4), // "line"
QT_MOC_LITERAL(15, 172, 7), // "runFlow"
QT_MOC_LITERAL(16, 180, 11), // "setRunState"
QT_MOC_LITERAL(17, 192, 5), // "state"
QT_MOC_LITERAL(18, 198, 13), // "onNodeEntered"
QT_MOC_LITERAL(19, 212, 6), // "nodeId"
QT_MOC_LITERAL(20, 219, 11), // "onStoppedAt"
QT_MOC_LITERAL(21, 231, 8), // "userLine"
QT_MOC_LITERAL(22, 240, 13), // "onRunFinished"
QT_MOC_LITERAL(23, 254, 8), // "exitCode"
QT_MOC_LITERAL(24, 263, 4), // "undo"
QT_MOC_LITERAL(25, 268, 4) // "redo"

    },
    "VisualPage\0pythonGenerated\0\0code\0"
    "runRequested\0QSet<int>\0breakpointLines\0"
    "stopRequested\0pauseRequested\0"
    "resumeRequested\0stepRequested\0"
    "breakpointsChanged\0lines\0logMessage\0"
    "line\0runFlow\0setRunState\0state\0"
    "onNodeEntered\0nodeId\0onStoppedAt\0"
    "userLine\0onRunFinished\0exitCode\0undo\0"
    "redo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_VisualPage[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      15,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       8,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   89,    2, 0x06 /* Public */,
       4,    2,   92,    2, 0x06 /* Public */,
       7,    0,   97,    2, 0x06 /* Public */,
       8,    0,   98,    2, 0x06 /* Public */,
       9,    0,   99,    2, 0x06 /* Public */,
      10,    0,  100,    2, 0x06 /* Public */,
      11,    1,  101,    2, 0x06 /* Public */,
      13,    1,  104,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      15,    0,  107,    2, 0x0a /* Public */,
      16,    1,  108,    2, 0x0a /* Public */,
      18,    1,  111,    2, 0x0a /* Public */,
      20,    1,  114,    2, 0x0a /* Public */,
      22,    1,  117,    2, 0x0a /* Public */,
      24,    0,  120,    2, 0x0a /* Public */,
      25,    0,  121,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString, 0x80000000 | 5,    3,    6,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 5,   12,
    QMetaType::Void, QMetaType::QString,   14,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   17,
    QMetaType::Void, QMetaType::QString,   19,
    QMetaType::Void, QMetaType::Int,   21,
    QMetaType::Void, QMetaType::Int,   23,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void VisualPage::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<VisualPage *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->pythonGenerated((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->runRequested((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QSet<int>(*)>(_a[2]))); break;
        case 2: _t->stopRequested(); break;
        case 3: _t->pauseRequested(); break;
        case 4: _t->resumeRequested(); break;
        case 5: _t->stepRequested(); break;
        case 6: _t->breakpointsChanged((*reinterpret_cast< const QSet<int>(*)>(_a[1]))); break;
        case 7: _t->logMessage((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 8: _t->runFlow(); break;
        case 9: _t->setRunState((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 10: _t->onNodeEntered((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 11: _t->onStoppedAt((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 12: _t->onRunFinished((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 13: _t->undo(); break;
        case 14: _t->redo(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 1:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QSet<int> >(); break;
            }
            break;
        case 6:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QSet<int> >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (VisualPage::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::pythonGenerated)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (VisualPage::*)(const QString & , const QSet<int> & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::runRequested)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (VisualPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::stopRequested)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (VisualPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::pauseRequested)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (VisualPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::resumeRequested)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (VisualPage::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::stepRequested)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (VisualPage::*)(const QSet<int> & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::breakpointsChanged)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (VisualPage::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&VisualPage::logMessage)) {
                *result = 7;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject VisualPage::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_VisualPage.data,
    qt_meta_data_VisualPage,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *VisualPage::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *VisualPage::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_VisualPage.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int VisualPage::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 15)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 15;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 15)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 15;
    }
    return _id;
}

// SIGNAL 0
void VisualPage::pythonGenerated(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void VisualPage::runRequested(const QString & _t1, const QSet<int> & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void VisualPage::stopRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void VisualPage::pauseRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void VisualPage::resumeRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void VisualPage::stepRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void VisualPage::breakpointsChanged(const QSet<int> & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void VisualPage::logMessage(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
