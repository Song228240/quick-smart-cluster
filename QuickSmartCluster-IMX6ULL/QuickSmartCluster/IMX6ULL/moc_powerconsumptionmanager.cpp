/****************************************************************************
** Meta object code from reading C++ file 'powerconsumptionmanager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.12.9)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "interfaces/powerconsumptionmanager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'powerconsumptionmanager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.12.9. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_PowerConsumptionManager_t {
    QByteArrayData data[15];
    char stringdata0[194];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_PowerConsumptionManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_PowerConsumptionManager_t qt_meta_stringdata_PowerConsumptionManager = {
    {
QT_MOC_LITERAL(0, 0, 23), // "PowerConsumptionManager"
QT_MOC_LITERAL(1, 24, 22), // "instantaneousKwChanged"
QT_MOC_LITERAL(2, 47, 0), // ""
QT_MOC_LITERAL(3, 48, 19), // "ingestThrottlePedal"
QT_MOC_LITERAL(4, 68, 5), // "level"
QT_MOC_LITERAL(5, 74, 6), // "adcRaw"
QT_MOC_LITERAL(6, 81, 16), // "ingestBrakePedal"
QT_MOC_LITERAL(7, 98, 18), // "setVehicleSpeedKmh"
QT_MOC_LITERAL(8, 117, 3), // "kmh"
QT_MOC_LITERAL(9, 121, 18), // "ingestDcBusPowerKw"
QT_MOC_LITERAL(10, 140, 2), // "kw"
QT_MOC_LITERAL(11, 143, 15), // "instantaneousKw"
QT_MOC_LITERAL(12, 159, 10), // "DataSource"
QT_MOC_LITERAL(13, 170, 14), // "SimulatedPedal"
QT_MOC_LITERAL(14, 185, 8) // "CanDcBus"

    },
    "PowerConsumptionManager\0instantaneousKwChanged\0"
    "\0ingestThrottlePedal\0level\0adcRaw\0"
    "ingestBrakePedal\0setVehicleSpeedKmh\0"
    "kmh\0ingestDcBusPowerKw\0kw\0instantaneousKw\0"
    "DataSource\0SimulatedPedal\0CanDcBus"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_PowerConsumptionManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       5,   14, // methods
       1,   56, // properties
       1,   60, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   39,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       3,    2,   40,    2, 0x0a /* Public */,
       6,    2,   45,    2, 0x0a /* Public */,
       7,    1,   50,    2, 0x0a /* Public */,
       9,    1,   53,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, QMetaType::UChar, QMetaType::UShort,    4,    5,
    QMetaType::Void, QMetaType::UChar, QMetaType::UShort,    4,    5,
    QMetaType::Void, QMetaType::Int,    8,
    QMetaType::Void, QMetaType::QReal,   10,

 // properties: name, type, flags
      11, QMetaType::QReal, 0x00495001,

 // properties: notify_signal_id
       0,

 // enums: name, alias, flags, count, data
      12,   12, 0x0,    2,   65,

 // enum data: key, value
      13, uint(PowerConsumptionManager::SimulatedPedal),
      14, uint(PowerConsumptionManager::CanDcBus),

       0        // eod
};

void PowerConsumptionManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<PowerConsumptionManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->instantaneousKwChanged(); break;
        case 1: _t->ingestThrottlePedal((*reinterpret_cast< quint8(*)>(_a[1])),(*reinterpret_cast< quint16(*)>(_a[2]))); break;
        case 2: _t->ingestBrakePedal((*reinterpret_cast< quint8(*)>(_a[1])),(*reinterpret_cast< quint16(*)>(_a[2]))); break;
        case 3: _t->setVehicleSpeedKmh((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 4: _t->ingestDcBusPowerKw((*reinterpret_cast< qreal(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (PowerConsumptionManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&PowerConsumptionManager::instantaneousKwChanged)) {
                *result = 0;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<PowerConsumptionManager *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< qreal*>(_v) = _t->instantaneousKw(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject PowerConsumptionManager::staticMetaObject = { {
    &QObject::staticMetaObject,
    qt_meta_stringdata_PowerConsumptionManager.data,
    qt_meta_data_PowerConsumptionManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *PowerConsumptionManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PowerConsumptionManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_PowerConsumptionManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int PowerConsumptionManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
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
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 1;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void PowerConsumptionManager::instantaneousKwChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
