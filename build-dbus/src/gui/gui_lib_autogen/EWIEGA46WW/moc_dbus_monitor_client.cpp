/****************************************************************************
** Meta object code from reading C++ file 'dbus_monitor_client.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.4.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../../src/gui/dbus_monitor_client.h"
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'dbus_monitor_client.h' doesn't include <QObject>."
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
struct qt_meta_stringdata_DBusMonitorClient_t {
    uint offsetsAndSizes[28];
    char stringdata0[18];
    char stringdata1[19];
    char stringdata2[1];
    char stringdata3[11];
    char stringdata4[5];
    char stringdata5[20];
    char stringdata6[25];
    char stringdata7[10];
    char stringdata8[14];
    char stringdata9[13];
    char stringdata10[11];
    char stringdata11[16];
    char stringdata12[17];
    char stringdata13[20];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(sizeof(qt_meta_stringdata_DBusMonitorClient_t::offsetsAndSizes) + ofs), len 
Q_CONSTINIT static const qt_meta_stringdata_DBusMonitorClient_t qt_meta_stringdata_DBusMonitorClient = {
    {
        QT_MOC_LITERAL(0, 17),  // "DBusMonitorClient"
        QT_MOC_LITERAL(18, 18),  // "systemInfoReceived"
        QT_MOC_LITERAL(37, 0),  // ""
        QT_MOC_LITERAL(38, 10),  // "SystemInfo"
        QT_MOC_LITERAL(49, 4),  // "info"
        QT_MOC_LITERAL(54, 19),  // "processListReceived"
        QT_MOC_LITERAL(74, 24),  // "std::vector<ProcessInfo>"
        QT_MOC_LITERAL(99, 9),  // "processes"
        QT_MOC_LITERAL(109, 13),  // "errorOccurred"
        QT_MOC_LITERAL(123, 12),  // "errorMessage"
        QT_MOC_LITERAL(136, 10),  // "refreshNow"
        QT_MOC_LITERAL(147, 15),  // "fetchSystemInfo"
        QT_MOC_LITERAL(163, 16),  // "fetchProcessList"
        QT_MOC_LITERAL(180, 19)   // "onSystemInfoUpdated"
    },
    "DBusMonitorClient",
    "systemInfoReceived",
    "",
    "SystemInfo",
    "info",
    "processListReceived",
    "std::vector<ProcessInfo>",
    "processes",
    "errorOccurred",
    "errorMessage",
    "refreshNow",
    "fetchSystemInfo",
    "fetchProcessList",
    "onSystemInfoUpdated"
};
#undef QT_MOC_LITERAL
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_DBusMonitorClient[] = {

 // content:
      10,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    1,   56,    2, 0x06,    1 /* Public */,
       5,    1,   59,    2, 0x06,    3 /* Public */,
       8,    1,   62,    2, 0x06,    5 /* Public */,

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
      10,    0,   65,    2, 0x0a,    7 /* Public */,
      11,    0,   66,    2, 0x0a,    8 /* Public */,
      12,    0,   67,    2, 0x0a,    9 /* Public */,
      13,    1,   68,    2, 0x08,   10 /* Private */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, 0x80000000 | 6,    7,
    QMetaType::Void, QMetaType::QString,    9,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QVariantMap,    4,

       0        // eod
};

Q_CONSTINIT const QMetaObject DBusMonitorClient::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_DBusMonitorClient.offsetsAndSizes,
    qt_meta_data_DBusMonitorClient,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_DBusMonitorClient_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<DBusMonitorClient, std::true_type>,
        // method 'systemInfoReceived'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const SystemInfo &, std::false_type>,
        // method 'processListReceived'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const std::vector<ProcessInfo> &, std::false_type>,
        // method 'errorOccurred'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'refreshNow'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'fetchSystemInfo'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'fetchProcessList'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'onSystemInfoUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QVariantMap &, std::false_type>
    >,
    nullptr
} };

void DBusMonitorClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DBusMonitorClient *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->systemInfoReceived((*reinterpret_cast< std::add_pointer_t<SystemInfo>>(_a[1]))); break;
        case 1: _t->processListReceived((*reinterpret_cast< std::add_pointer_t<std::vector<ProcessInfo>>>(_a[1]))); break;
        case 2: _t->errorOccurred((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 3: _t->refreshNow(); break;
        case 4: _t->fetchSystemInfo(); break;
        case 5: _t->fetchProcessList(); break;
        case 6: _t->onSystemInfoUpdated((*reinterpret_cast< std::add_pointer_t<QVariantMap>>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (DBusMonitorClient::*)(const SystemInfo & );
            if (_t _q_method = &DBusMonitorClient::systemInfoReceived; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (DBusMonitorClient::*)(const std::vector<ProcessInfo> & );
            if (_t _q_method = &DBusMonitorClient::processListReceived; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (DBusMonitorClient::*)(const QString & );
            if (_t _q_method = &DBusMonitorClient::errorOccurred; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
    }
}

const QMetaObject *DBusMonitorClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DBusMonitorClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DBusMonitorClient.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DBusMonitorClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 7;
    }
    return _id;
}

// SIGNAL 0
void DBusMonitorClient::systemInfoReceived(const SystemInfo & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void DBusMonitorClient::processListReceived(const std::vector<ProcessInfo> & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void DBusMonitorClient::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
