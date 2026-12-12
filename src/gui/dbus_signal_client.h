#pragma once

#include "monitor_data.h"         // Định nghĩa struct SystemInfo
#include "process_table_widget.h" // Định nghĩa struct ProcessInfo của GUI
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <vector>

class ComSystemmonitorMonitorInterface;
class QDBusServiceWatcher;

class DBusSignalClient : public QObject
{
    Q_OBJECT

public:
    static constexpr const char* kServiceName = "com.systemmonitor.Service";
    static constexpr const char* kObjectPath  = "/com/systemmonitor/Monitor";

    explicit DBusSignalClient(QObject* parent = nullptr);
    ~DBusSignalClient() override;

    void subscribe();          // Đăng ký lắng nghe D-Bus Signals từ Service A
    void unsubscribe();        // Ngắt kết nối lắng nghe D-Bus Signals
    bool isSubscribed() const; // Trả về trạng thái đã subscribe hay chưa
    void SetRefreshInterval(int intervalMs); // Gửi chu kỳ mới xuống Service A và in thông báo ra terminal Client


public slots:
    void refreshNow();         // Kéo dữ liệu bất đồng bộ 1 lần ngay lập tức

signals:
    void systemInfoReceived(const SystemInfo& info);
    void processListReceived(const std::vector<ProcessInfo>& processes);
    void errorOccurred(const QString& errorMessage);

private slots:
    void onSystemStatsUpdated(const QVariantMap& stats);
    void onProcessListUpdated(const QList<QVariantMap>& rawList);

private:
    SystemInfo parseSystemInfo(const QVariantMap& map) const;
    std::vector<ProcessInfo> parseProcessList(const QList<QVariantMap>& raw) const;

    ComSystemmonitorMonitorInterface* proxy_{nullptr};
    QDBusServiceWatcher* serviceWatcher_{nullptr};
    bool isSubscribed_{false};
    int desiredIntervalMs_{1000};
};