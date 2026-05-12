/****************************************************************************
** Meta object code from reading C++ file 'turnsignalmanager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.12.9)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "interfaces/turnsignalmanager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'turnsignalmanager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.12.9. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_TurnSignalManager_t {
    QByteArrayData data[14];
    char stringdata0[194];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_TurnSignalManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_TurnSignalManager_t qt_meta_stringdata_TurnSignalManager = {
    {
QT_MOC_LITERAL(0, 0, 17), // "TurnSignalManager"
QT_MOC_LITERAL(1, 18, 22), // "leftTurnVisibleChanged"
QT_MOC_LITERAL(2, 41, 0), // ""
QT_MOC_LITERAL(3, 42, 23), // "rightTurnVisibleChanged"
QT_MOC_LITERAL(4, 66, 19), // "hazardActiveChanged"
QT_MOC_LITERAL(5, 86, 11), // "setLeftTurn"
QT_MOC_LITERAL(6, 98, 2), // "on"
QT_MOC_LITERAL(7, 101, 12), // "setRightTurn"
QT_MOC_LITERAL(8, 114, 9), // "setHazard"
QT_MOC_LITERAL(9, 124, 10), // "turnOffAll"
QT_MOC_LITERAL(10, 135, 12), // "onBlinkTimer"
QT_MOC_LITERAL(11, 148, 15), // "leftTurnVisible"
QT_MOC_LITERAL(12, 164, 16), // "rightTurnVisible"
QT_MOC_LITERAL(13, 181, 12) // "hazardActive"

    },
    "TurnSignalManager\0leftTurnVisibleChanged\0"
    "\0rightTurnVisibleChanged\0hazardActiveChanged\0"
    "setLeftTurn\0on\0setRightTurn\0setHazard\0"
    "turnOffAll\0onBlinkTimer\0leftTurnVisible\0"
    "rightTurnVisible\0hazardActive"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_TurnSignalManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       8,   14, // methods
       3,   68, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   54,    2, 0x06 /* Public */,
       3,    0,   55,    2, 0x06 /* Public */,
       4,    0,   56,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       5,    1,   57,    2, 0x0a /* Public */,
       7,    1,   60,    2, 0x0a /* Public */,
       8,    1,   63,    2, 0x0a /* Public */,
       9,    0,   66,    2, 0x0a /* Public */,
      10,    0,   67,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, QMetaType::Bool,    6,
    QMetaType::Void, QMetaType::Bool,    6,
    QMetaType::Void, QMetaType::Bool,    6,
    QMetaType::Void,
    QMetaType::Void,

 // properties: name, type, flags
      11, QMetaType::Bool, 0x00495001,
      12, QMetaType::Bool, 0x00495001,
      13, QMetaType::Bool, 0x00495001,

 // properties: notify_signal_id
       0,
       1,
       2,

       0        // eod
};

void TurnSignalManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<TurnSignalManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->leftTurnVisibleChanged(); break;
        case 1: _t->rightTurnVisibleChanged(); break;
        case 2: _t->hazardActiveChanged(); break;
        case 3: _t->setLeftTurn((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->setRightTurn((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 5: _t->setHazard((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 6: _t->turnOffAll(); break;
        case 7: _t->onBlinkTimer(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (TurnSignalManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TurnSignalManager::leftTurnVisibleChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (TurnSignalManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TurnSignalManager::rightTurnVisibleChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (TurnSignalManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&TurnSignalManager::hazardActiveChanged)) {
                *result = 2;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<TurnSignalManager *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< bool*>(_v) = _t->leftTurnVisible(); break;
        case 1: *reinterpret_cast< bool*>(_v) = _t->rightTurnVisible(); break;
        case 2: *reinterpret_cast< bool*>(_v) = _t->hazardActive(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject TurnSignalManager::staticMetaObject = { {
    &QObject::staticMetaObject,
    qt_meta_stringdata_TurnSignalManager.data,
    qt_meta_data_TurnSignalManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *TurnSignalManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TurnSignalManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_TurnSignalManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int TurnSignalManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 8)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 8)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 8;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 3;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void TurnSignalManager::leftTurnVisibleChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void TurnSignalManager::rightTurnVisibleChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void TurnSignalManager::hazardActiveChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
