#include "dbus_signal_client.h"
#include "monitor_proxy.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDebug>


DBusSignalClient::DBusSignalClient(QObject* parent)
    : QObject(parent)
{
    // Đăng ký kiểu QList<QVariantMap> (aa{sv}) trước khi tạo Proxy
    qDBusRegisterMetaType<QList<QVariantMap>>();

    // Tạo đối tượng Proxy kết nối tới Service A trên Session Bus
    proxy_ = new ComSystemmonitorMonitorInterface(
        QString::fromLatin1(kServiceName),
        QString::fromLatin1(kObjectPath),
        QDBusConnection::sessionBus(),
        this
    );

    // Giám sát trạng thái bật/tắt của Service A trên Session Bus
    serviceWatcher_ = new QDBusServiceWatcher(
        QString::fromLatin1(kServiceName),
        QDBusConnection::sessionBus(),
        QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration,
        this
    );

    // Tự động kéo dữ liệu ngay khi Service A khởi động hoặc restart
    connect(serviceWatcher_, &QDBusServiceWatcher::serviceRegistered, this,
            [this](const QString& serviceName) {
                qInfo() << "[DBusSignalClient] Service registered:" << serviceName;
                if (isSubscribed_) {
                    SetRefreshInterval(desiredIntervalMs_); // Đồng bộ lại chu kỳ từ Settings nếu Service A vừa khởi động lại
                    refreshNow();                           // Kéo dữ liệu mới ngay lập tức
                }
            });

    // Cảnh báo nhẹ khi Service A tắt, giữ cho GUI không bị treo
    connect(serviceWatcher_, &QDBusServiceWatcher::serviceUnregistered, this,
            [this](const QString& serviceName) {
                emit errorOccurred(QStringLiteral("D-Bus service stopped: %1").arg(serviceName));
            });
}

DBusSignalClient::~DBusSignalClient()
{
    unsubscribe();
}

void DBusSignalClient::subscribe()
{
    if (isSubscribed_ || !proxy_) {
        return;
    }

    // Đăng ký nhận 2 D-Bus Signals từ Service A
    connect(proxy_, &ComSystemmonitorMonitorInterface::SystemStatsUpdated,
            this, &DBusSignalClient::onSystemStatsUpdated);

    connect(proxy_, &ComSystemmonitorMonitorInterface::ProcessListUpdated,
            this, &DBusSignalClient::onProcessListUpdated);

    isSubscribed_ = true;
    qInfo() << "[DBusSignalClient] Subscribed to D-Bus signals on" << kObjectPath;

    // Kéo dữ liệu 1 lần ngay lúc mở để UI có số liệu tức thì
    refreshNow();
}

void DBusSignalClient::unsubscribe()
{
    if (!isSubscribed_ || !proxy_) {
        return;
    }

    disconnect(proxy_, &ComSystemmonitorMonitorInterface::SystemStatsUpdated,
               this, &DBusSignalClient::onSystemStatsUpdated);
    disconnect(proxy_, &ComSystemmonitorMonitorInterface::ProcessListUpdated,
               this, &DBusSignalClient::onProcessListUpdated);

    isSubscribed_ = false;
    qInfo() << "[DBusSignalClient] Unsubscribed from D-Bus signals";
}

bool DBusSignalClient::isSubscribed() const
{
    return isSubscribed_;
}

void DBusSignalClient::refreshNow()
{
    if (!proxy_ || !proxy_->isValid()) {
        emit errorOccurred(QStringLiteral("D-Bus Service com.systemmonitor.Service is unavailable"));
        return;
    }

    // Gửi yêu cầu bất đồng bộ lấy SystemInfo
    auto* sysWatcher = new QDBusPendingCallWatcher(proxy_->GetSystemInfo(), this);
    connect(sysWatcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                QDBusPendingReply<QVariantMap> reply = *call;
                if (reply.isValid()) {
                    emit systemInfoReceived(parseSystemInfo(reply.value()));
                } else {
                    emit errorOccurred(reply.error().message());
                }
                call->deleteLater();
            });

    // Gửi yêu cầu bất đồng bộ lấy ProcessList
    auto* procWatcher = new QDBusPendingCallWatcher(proxy_->GetProcessList(), this);
    connect(procWatcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* call) {
                QDBusPendingReply<QList<QVariantMap>> reply = *call;
                if (reply.isValid()) {
                    emit processListReceived(parseProcessList(reply.value()));
                } else {
                    emit errorOccurred(reply.error().message());
                }
                call->deleteLater();
            });
}

void DBusSignalClient::onSystemStatsUpdated(const QVariantMap& stats)
{
    emit systemInfoReceived(parseSystemInfo(stats));
}

void DBusSignalClient::onProcessListUpdated(const QList<QVariantMap>& rawList)
{
    emit processListReceived(parseProcessList(rawList));
}

SystemInfo DBusSignalClient::parseSystemInfo(const QVariantMap& map) const
{
    SystemInfo info;
    info.cpuUsage     = map.value(QStringLiteral("cpuUsage")).toDouble();
    info.memoryUsage  = map.value(QStringLiteral("memoryUsage")).toDouble();
    info.diskUsage    = map.value(QStringLiteral("diskUsage")).toDouble();
    info.processCount = map.value(QStringLiteral("processCount")).toInt();
    return info;
}

std::vector<ProcessInfo> DBusSignalClient::parseProcessList(const QList<QVariantMap>& raw) const
{
    std::vector<ProcessInfo> processes;
    processes.reserve(static_cast<size_t>(raw.size()));

    for (const QVariantMap& item : raw) {
        ProcessInfo proc;
        proc.pid   = item.value(QStringLiteral("pid")).toInt();
        proc.name  = item.value(QStringLiteral("name")).toString().toStdString();
        proc.state = item.value(QStringLiteral("state")).toString().toStdString();
        processes.push_back(std::move(proc));
    }
    return processes;
}

// [Mới] Gửi chu kỳ mới sang Service A và in thông báo cập nhật ra terminal của Client
void DBusSignalClient::SetRefreshInterval(int intervalMs)
{
    desiredIntervalMs_ = intervalMs;                      // Lưu lại mức chu kỳ mới người dùng vừa chọn

    // In thông báo ngay lập tức trên terminal của Client (monitor_gui)
    qInfo() << "[DBusSignalClient] Updating refresh interval to" << desiredIntervalMs_ << "ms...";

    if (!proxy_ || !proxy_->isValid()) {                  // Nếu Service A chưa bật, chỉ lưu biến và báo cảnh báo nhẹ
        emit errorOccurred(QStringLiteral("Cannot update interval: D-Bus Service is unavailable"));
        return;
    }

    const int appliedMs = desiredIntervalMs_;             // Sao chép giá trị để bắt vào lambda bên dưới
    QDBusPendingCall pendingCall = proxy_->SetRefreshInterval(appliedMs); // Gửi lệnh bất đồng bộ xuống Service A
    auto* watcher = new QDBusPendingCallWatcher(pendingCall, this);       // Theo dõi phản hồi xác nhận từ Service A

    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, appliedMs](QDBusPendingCallWatcher* call) {
                QDBusPendingReply<> reply = *call;        // Giải nén gói tin phản hồi (kiểu void)
                if (reply.isValid()) {                    // Nếu Service A đã nhận và đổi timer thành công
                    qInfo() << "[DBusSignalClient] Confirmed: refresh interval updated to" << appliedMs << "ms";
                } else {                                  // Nếu lời gọi D-Bus gặp lỗi
                    emit errorOccurred(reply.error().message());
                }
                call->deleteLater();                      // Giải phóng bộ nhớ của Watcher
            });
}