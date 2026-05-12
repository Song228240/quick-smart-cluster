/****************************************************************************
** Meta object code from reading C++ file 'speedmanager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.12.9)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "interfaces/speedmanager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'speedmanager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.12.9. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_SpeedManager_t {
    QByteArrayData data[21];
    char stringdata0[287];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SpeedManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SpeedManager_t qt_meta_stringdata_SpeedManager = {
    {
QT_MOC_LITERAL(0, 0, 12), // "SpeedManager"
QT_MOC_LITERAL(1, 13, 19), // "currentSpeedChanged"
QT_MOC_LITERAL(2, 33, 0), // ""
QT_MOC_LITERAL(3, 34, 16), // "telemetryChanged"
QT_MOC_LITERAL(4, 51, 22), // "ingestThrottlePedalCan"
QT_MOC_LITERAL(5, 74, 5), // "level"
QT_MOC_LITERAL(6, 80, 6), // "adcRaw"
QT_MOC_LITERAL(7, 87, 19), // "ingestBrakePedalCan"
QT_MOC_LITERAL(8, 107, 8), // "setSpeed"
QT_MOC_LITERAL(9, 116, 5), // "speed"
QT_MOC_LITERAL(10, 122, 10), // "resetSpeed"
QT_MOC_LITERAL(11, 133, 12), // "onDecayTimer"
QT_MOC_LITERAL(12, 146, 12), // "currentSpeed"
QT_MOC_LITERAL(13, 159, 13), // "speedProgress"
QT_MOC_LITERAL(14, 173, 13), // "brakeSeverity"
QT_MOC_LITERAL(15, 187, 18), // "throttlePedalLevel"
QT_MOC_LITERAL(16, 206, 16), // "throttlePedalAdc"
QT_MOC_LITERAL(17, 223, 15), // "brakePedalLevel"
QT_MOC_LITERAL(18, 239, 13), // "brakePedalAdc"
QT_MOC_LITERAL(19, 253, 16), // "lastAccelStepKmh"
QT_MOC_LITERAL(20, 270, 16) // "lastBrakeStepKmh"

    },
    "SpeedManager\0currentSpeedChanged\0\0"
    "telemetryChanged\0ingestThrottlePedalCan\0"
    "level\0adcRaw\0ingestBrakePedalCan\0"
    "setSpeed\0speed\0resetSpeed\0onDecayTimer\0"
    "currentSpeed\0speedProgress\0brakeSeverity\0"
    "throttlePedalLevel\0throttlePedalAdc\0"
    "brakePedalLevel\0brakePedalAdc\0"
    "lastAccelStepKmh\0lastBrakeStepKmh"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SpeedManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       9,   66, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   49,    2, 0x06 /* Public */,
       3,    0,   50,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       4,    2,   51,    2, 0x0a /* Public */,
       7,    2,   56,    2, 0x0a /* Public */,
       8,    1,   61,    2, 0x0a /* Public */,
      10,    0,   64,    2, 0x0a /* Public */,
      11,    0,   65,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, QMetaType::UChar, QMetaType::UShort,    5,    6,
    QMetaType::Void, QMetaType::UChar, QMetaType::UShort,    5,    6,
    QMetaType::Void, QMetaType::Int,    9,
    QMetaType::Void,
    QMetaType::Void,

 // properties: name, type, flags
      12, QMetaType::Int, 0x00495001,
      13, QMetaType::QReal, 0x00495001,
      14, QMetaType::Int, 0x00495001,
      15, QMetaType::Int, 0x00495001,
      16, QMetaType::Int, 0x00495001,
      17, QMetaType::Int, 0x00495001,
      18, QMetaType::Int, 0x00495001,
      19, QMetaType::QReal, 0x00495001,
      20, QMetaType::QReal, 0x00495001,

 // properties: notify_signal_id
       0,
       0,
       1,
       1,
       1,
       1,
       1,
       1,
       1,

       0        // eod
};

void SpeedManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<SpeedManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->currentSpeedChanged(); break;
        case 1: _t->telemetryChanged(); break;
        case 2: _t->ingestThrottlePedalCan((*reinterpret_cast< quint8(*)>(_a[1])),(*reinterpret_cast< quint16(*)>(_a[2]))); break;
        case 3: _t->ingestBrakePedalCan((*reinterpret_cast< quint8(*)>(_a[1])),(*reinterpret_cast< quint16(*)>(_a[2]))); break;
        case 4: _t->setSpeed((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->resetSpeed(); break;
        case 6: _t->onDecayTimer(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (SpeedManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SpeedManager::currentSpeedChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (SpeedManager::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SpeedManager::telemetryChanged)) {
                *result = 1;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<SpeedManager *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< int*>(_v) = _t->currentSpeed(); break;
        case 1: *reinterpret_cast< qreal*>(_v) = _t->speedProgress(); break;
        case 2: *reinterpret_cast< int*>(_v) = _t->brakeSeverity(); break;
        case 3: *reinterpret_cast< int*>(_v) = _t->throttlePedalLevel(); break;
        case 4: *reinterpret_cast< int*>(_v) = _t->throttlePedalAdc(); break;
        case 5: *reinterpret_cast< int*>(_v) = _t->brakePedalLevel(); break;
        case 6: *reinterpret_cast< int*>(_v) = _t->brakePedalAdc(); break;
        case 7: *reinterpret_cast< qreal*>(_v) = _t->lastAccelStepKmh(); break;
        case 8: *reinterpret_cast< qreal*>(_v) = _t->lastBrakeStepKmh(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject SpeedManager::staticMetaObject = { {
    &QObject::staticMetaObject,
    qt_meta_stringdata_SpeedManager.data,
    qt_meta_data_SpeedManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *SpeedManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SpeedManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_SpeedManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int SpeedManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 7;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 9;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 9;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 9;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 9;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 9;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void SpeedManager::currentSpeedChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void SpeedManager::telemetryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
