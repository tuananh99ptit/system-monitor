/****************************************************************************
** Meta object code from reading C++ file 'dbus_signal_client.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.4.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../../../src/gui/dbus_signal_client.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'dbus_signal_client.h' doesn't include <QObject>."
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
struct qt_meta_stringdata_DBusSignalClient_t {
    uint offsetsAndSizes[32];
    char stringdata0[17];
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
    char stringdata11[21];
    char stringdata12[6];
    char stringdata13[21];
    char stringdata14[19];
    char stringdata15[8];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(sizeof(qt_meta_stringdata_DBusSignalClient_t::offsetsAndSizes) + ofs), len 
Q_CONSTINIT static const qt_meta_stringdata_DBusSignalClient_t qt_meta_stringdata_DBusSignalClient = {
    {
        QT_MOC_LITERAL(0, 16),  // "DBusSignalClient"
        QT_MOC_LITERAL(17, 18),  // "systemInfoReceived"
        QT_MOC_LITERAL(36, 0),  // ""
        QT_MOC_LITERAL(37, 10),  // "SystemInfo"
        QT_MOC_LITERAL(48, 4),  // "info"
        QT_MOC_LITERAL(53, 19),  // "processListReceived"
        QT_MOC_LITERAL(73, 24),  // "std::vector<ProcessInfo>"
        QT_MOC_LITERAL(98, 9),  // "processes"
        QT_MOC_LITERAL(108, 13),  // "errorOccurred"
        QT_MOC_LITERAL(122, 12),  // "errorMessage"
        QT_MOC_LITERAL(135, 10),  // "refreshNow"
        QT_MOC_LITERAL(146, 20),  // "onSystemStatsUpdated"
        QT_MOC_LITERAL(167, 5),  // "stats"
        QT_MOC_LITERAL(173, 20),  // "onProcessListUpdated"
        QT_MOC_LITERAL(194, 18),  // "QList<QVariantMap>"
        QT_MOC_LITERAL(213, 7)   // "rawList"
    },
    "DBusSignalClient",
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
    "onSystemStatsUpdated",
    "stats",
    "onProcessListUpdated",
    "QList<QVariantMap>",
    "rawList"
};
#undef QT_MOC_LITERAL
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_DBusSignalClient[] = {

 // content:
      10,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    1,   50,    2, 0x06,    1 /* Public */,
       5,    1,   53,    2, 0x06,    3 /* Public */,
       8,    1,   56,    2, 0x06,    5 /* Public */,

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
      10,    0,   59,    2, 0x0a,    7 /* Public */,
      11,    1,   60,    2, 0x08,    8 /* Private */,
      13,    1,   63,    2, 0x08,   10 /* Private */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, 0x80000000 | 6,    7,
    QMetaType::Void, QMetaType::QString,    9,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::QVariantMap,   12,
    QMetaType::Void, 0x80000000 | 14,   15,

       0        // eod
};

Q_CONSTINIT const QMetaObject DBusSignalClient::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_DBusSignalClient.offsetsAndSizes,
    qt_meta_data_DBusSignalClient,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_DBusSignalClient_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<DBusSignalClient, std::true_type>,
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
        // method 'onSystemStatsUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QVariantMap &, std::false_type>,
        // method 'onProcessListUpdated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QList<QVariantMap> &, std::false_type>
    >,
    nullptr
} };

void DBusSignalClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DBusSignalClient *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->systemInfoReceived((*reinterpret_cast< std::add_pointer_t<SystemInfo>>(_a[1]))); break;
        case 1: _t->processListReceived((*reinterpret_cast< std::add_pointer_t<std::vector<ProcessInfo>>>(_a[1]))); break;
        case 2: _t->errorOccurred((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 3: _t->refreshNow(); break;
        case 4: _t->onSystemStatsUpdated((*reinterpret_cast< std::add_pointer_t<QVariantMap>>(_a[1]))); break;
        case 5: _t->onProcessListUpdated((*reinterpret_cast< std::add_pointer_t<QList<QVariantMap>>>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 5:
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
            using _t = void (DBusSignalClient::*)(const SystemInfo & );
            if (_t _q_method = &DBusSignalClient::systemInfoReceived; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (DBusSignalClient::*)(const std::vector<ProcessInfo> & );
            if (_t _q_method = &DBusSignalClient::processListReceived; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (DBusSignalClient::*)(const QString & );
            if (_t _q_method = &DBusSignalClient::errorOccurred; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
    }
}

const QMetaObject *DBusSignalClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DBusSignalClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DBusSignalClient.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DBusSignalClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
void DBusSignalClient::systemInfoReceived(const SystemInfo & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void DBusSignalClient::processListReceived(const std::vector<ProcessInfo> & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void DBusSignalClient::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
