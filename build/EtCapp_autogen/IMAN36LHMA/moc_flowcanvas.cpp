/****************************************************************************
** Meta object code from reading C++ file 'flowcanvas.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../widgets/flowcanvas.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'flowcanvas.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_FlowCanvas_t {
    QByteArrayData data[11];
    char stringdata0[116];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_FlowCanvas_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_FlowCanvas_t qt_meta_stringdata_FlowCanvas = {
    {
QT_MOC_LITERAL(0, 0, 10), // "FlowCanvas"
QT_MOC_LITERAL(1, 11, 16), // "selectionChanged"
QT_MOC_LITERAL(2, 28, 0), // ""
QT_MOC_LITERAL(3, 29, 11), // "flow::Node*"
QT_MOC_LITERAL(4, 41, 1), // "n"
QT_MOC_LITERAL(5, 43, 16), // "structureChanged"
QT_MOC_LITERAL(6, 60, 5), // "label"
QT_MOC_LITERAL(7, 66, 13), // "editRequested"
QT_MOC_LITERAL(8, 80, 18), // "breakpointsChanged"
QT_MOC_LITERAL(9, 99, 11), // "zoomChanged"
QT_MOC_LITERAL(10, 111, 4) // "zoom"

    },
    "FlowCanvas\0selectionChanged\0\0flow::Node*\0"
    "n\0structureChanged\0label\0editRequested\0"
    "breakpointsChanged\0zoomChanged\0zoom"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_FlowCanvas[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       5,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   39,    2, 0x06 /* Public */,
       5,    1,   42,    2, 0x06 /* Public */,
       7,    1,   45,    2, 0x06 /* Public */,
       8,    0,   48,    2, 0x06 /* Public */,
       9,    1,   49,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Double,   10,

       0        // eod
};

void FlowCanvas::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<FlowCanvas *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->selectionChanged((*reinterpret_cast< flow::Node*(*)>(_a[1]))); break;
        case 1: _t->structureChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->editRequested((*reinterpret_cast< flow::Node*(*)>(_a[1]))); break;
        case 3: _t->breakpointsChanged(); break;
        case 4: _t->zoomChanged((*reinterpret_cast< double(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (FlowCanvas::*)(flow::Node * );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowCanvas::selectionChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (FlowCanvas::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowCanvas::structureChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (FlowCanvas::*)(flow::Node * );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowCanvas::editRequested)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (FlowCanvas::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowCanvas::breakpointsChanged)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (FlowCanvas::*)(double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&FlowCanvas::zoomChanged)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject FlowCanvas::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_FlowCanvas.data,
    qt_meta_data_FlowCanvas,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *FlowCanvas::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *FlowCanvas::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_FlowCanvas.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int FlowCanvas::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 5)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 5)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 5;
    }
    return _id;
}

// SIGNAL 0
void FlowCanvas::selectionChanged(flow::Node * _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void FlowCanvas::structureChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void FlowCanvas::editRequested(flow::Node * _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void FlowCanvas::breakpointsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void FlowCanvas::zoomChanged(double _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
