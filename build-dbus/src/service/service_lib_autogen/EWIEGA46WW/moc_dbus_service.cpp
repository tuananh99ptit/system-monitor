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
    uint offsetsAndSizes[14];
    char stringdata0[19];
    char stringdata1[16];
    char stringdata2[26];
    char stringdata3[14];
    char stringdata4[1];
    char stringdata5[15];
    char stringdata6[19];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(sizeof(qt_meta_stringdata_MonitorDBusService_t::offsetsAndSizes) + ofs), len 
Q_CONSTINIT static const qt_meta_stringdata_MonitorDBusService_t qt_meta_stringdata_MonitorDBusService = {
    {
        QT_MOC_LITERAL(0, 18),  // "MonitorDBusService"
        QT_MOC_LITERAL(19, 15),  // "D-Bus Interface"
        QT_MOC_LITERAL(35, 25),  // "com.systemmonitor.Monitor"
        QT_MOC_LITERAL(61, 13),  // "GetSystemInfo"
        QT_MOC_LITERAL(75, 0),  // ""
        QT_MOC_LITERAL(76, 14),  // "GetProcessList"
        QT_MOC_LITERAL(91, 18)   // "QList<QVariantMap>"
    },
    "MonitorDBusService",
    "D-Bus Interface",
    "com.systemmonitor.Monitor",
    "GetSystemInfo",
    "",
    "GetProcessList",
    "QList<QVariantMap>"
};
#undef QT_MOC_LITERAL
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_MonitorDBusService[] = {

 // content:
      10,       // revision
       0,       // classname
       1,   14, // classinfo
       2,   16, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // classinfo: key, value
       1,    2,

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       3,    0,   28,    4, 0x0a,    1 /* Public */,
       5,    0,   29,    4, 0x0a,    2 /* Public */,

 // slots: parameters
    QMetaType::QVariantMap,
    0x80000000 | 6,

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
        // method 'GetSystemInfo'
        QtPrivate::TypeAndForceComplete<QVariantMap, std::false_type>,
        // method 'GetProcessList'
        QtPrivate::TypeAndForceComplete<QList<QVariantMap>, std::false_type>
    >,
    nullptr
} };

void MonitorDBusService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MonitorDBusService *>(_o);
        (void)_t;
        switch (_id) {
        case 0: { QVariantMap _r = _t->GetSystemInfo();
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 1: { QList<QVariantMap> _r = _t->GetProcessList();
            if (_a[0]) *reinterpret_cast< QList<QVariantMap>*>(_a[0]) = std::move(_r); }  break;
        default: ;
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
        if (_id < 2)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 2;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 2)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 2;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
