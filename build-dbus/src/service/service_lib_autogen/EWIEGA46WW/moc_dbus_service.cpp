/****************************************************************************
** Meta object code from reading C++ file 'dbus_service.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.4.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../../src/service/dbus_service.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'dbus_service.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.4.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
namespace {
struct qt_meta_stringdata_MonitorDBusService_t {
    uint offsetsAndSizes[28];
    char stringdata0[19];
    char stringdata1[16];
    char stringdata2[26];
    char stringdata3[19];
    char stringdata4[1];
    char stringdata5[6];
    char stringdata6[19];
    char stringdata7[19];
    char stringdata8[10];
    char stringdata9[14];
    char stringdata10[15];
    char stringdata11[19];
    char stringdata12[11];
    char stringdata13[19];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(sizeof(qt_meta_stringdata_MonitorDBusService_t::offsetsAndSizes) + ofs), len 
Q_CONSTINIT static const qt_meta_stringdata_MonitorDBusService_t qt_meta_stringdata_MonitorDBusService = {
    {
        QT_MOC_LITERAL(0, 18),  // "MonitorDBusService"
        QT_MOC_LITERAL(19, 15),  // "D-Bus Interface"
        QT_MOC_LITERAL(35, 25),  // "com.systemmonitor.Monitor"
        QT_MOC_LITERAL(61, 18),  // "SystemStatsUpdated"
        QT_MOC_LITERAL(80, 0),  // ""
        QT_MOC_LITERAL(81, 5),  // "stats"
        QT_MOC_LITERAL(87, 18),  // "ProcessListUpdated"
        QT_MOC_LITERAL(106, 18),  // "QList<QVariantMap>"
        QT_MOC_LITERAL(125, 9),  // "processes"
        QT_MOC_LITERAL(135, 13),  // "GetSystemInfo"
        QT_MOC_LITERAL(149, 14),  // "GetProcessList"
        QT_MOC_LITERAL(164, 18),  // "SetRefreshInterval"
        QT_MOC_LITERAL(183, 10),  // "intervalMs"
        QT_MOC_LITERAL(194, 18)   // "onBroadcastTimeout"
    },
    "MonitorDBusService",
    "D-Bus Interface",
    "com.systemmonitor.Monitor",
    "SystemStatsUpdated",
    "",
    "stats",
    "ProcessListUpdated",
    "QList<QVariantMap>",
    "processes",
    "GetSystemInfo",
    "GetProcessList",
    "SetRefreshInterval",
    "intervalMs",
    "onBroadcastTimeout"
};
#undef QT_MOC_LITERAL
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_MonitorDBusService[] = {

 // content:
      10,       // revision
       0,       // classname
       1,   14, // classinfo
       6,   16, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // classinfo: key, value
       1,    2,

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       3,    1,   52,    4, 0x06,    1 /* Public */,
       6,    1,   55,    4, 0x06,    3 /* Public */,

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       9,    0,   58,    4, 0x0a,    5 /* Public */,
      10,    0,   59,    4, 0x0a,    6 /* Public */,
      11,    1,   60,    4, 0x0a,    7 /* Public */,
      13,    0,   63,    4, 0x08,    9 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QVariantMap,    5,
    QMetaType::Void, 0x80000000 | 7,    8,

 // slots: parameters
    QMetaType::QVariantMap,
    0x80000000 | 7,
    QMetaType::Void, QMetaType::Int,   12,
    QMetaType::Void,

       0        // eod
};

Q_CONSTINIT const QMetaObject MonitorDBusService::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_MonitorDBusService.offsetsAndSizes,
    qt_meta_data_MonitorDBusService,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_MonitorDBusService_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<MonitorDBusService, std::true_type>,
        // method 'SystemStatsUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QVariantMap &, std::false_type>,
        // method 'ProcessListUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QList<QVariantMap> &, std::false_type>,
        // method 'GetSystemInfo'
        QtPrivate::TypeAndForceComplete<QVariantMap, std::false_type>,
        // method 'GetProcessList'
        QtPrivate::TypeAndForceComplete<QList<QVariantMap>, std::false_type>,
        // method 'SetRefreshInterval'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'onBroadcastTimeout'
        QtPrivate::TypeAndForceComplete<void, std::false_type>
    >,
    nullptr
} };

void MonitorDBusService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MonitorDBusService *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->SystemStatsUpdated((*reinterpret_cast< std::add_pointer_t<QVariantMap>>(_a[1]))); break;
        case 1: _t->ProcessListUpdated((*reinterpret_cast< std::add_pointer_t<QList<QVariantMap>>>(_a[1]))); break;
        case 2: { QVariantMap _r = _t->GetSystemInfo();
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 3: { QList<QVariantMap> _r = _t->GetProcessList();
            if (_a[0]) *reinterpret_cast< QList<QVariantMap>*>(_a[0]) = std::move(_r); }  break;
        case 4: _t->SetRefreshInterval((*reinterpret_cast< std::add_pointer_t<int>>(_a[1]))); break;
        case 5: _t->onBroadcastTimeout(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 1:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 0:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< QList<QVariantMap> >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (MonitorDBusService::*)(const QVariantMap & );
            if (_t _q_method = &MonitorDBusService::SystemStatsUpdated; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (MonitorDBusService::*)(const QList<QVariantMap> & );
            if (_t _q_method = &MonitorDBusService::ProcessListUpdated; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
    }
}

const QMetaObject *MonitorDBusService::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MonitorDBusService::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MonitorDBusService.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int MonitorDBusService::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 6)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 6;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 6)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 6;
    }
    return _id;
}

// SIGNAL 0
void MonitorDBusService::SystemStatsUpdated(const QVariantMap & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MonitorDBusService::ProcessListUpdated(const QList<QVariantMap> & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
