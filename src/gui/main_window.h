#pragma once

#include "process_table_widget.h" // Giữ nguyên struct ProcessInfo cho slot updateProcesses()
#include <QMainWindow>
#include <QString>

// Khai báo trước các lớp thành phần để giảm phụ thuộc chéo giữa các header
struct AppSettings;
class DashboardWidget;
class ProcessTableWidget;
class TopToolbar;
class DBusSignalClient; // [Mới ở Task 5] Lớp nhận D-Bus Signals (Event-Driven) thay cho DBusPollingClient

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

public slots:
    // Slot nhận danh sách tiến trình từ DBusSignalClient và đẩy xuống ProcessTableWidget
    void updateProcesses(const std::vector<ProcessInfo>& processes);

private slots:
    void onRefreshClicked();
    void onOpenSettings();
    void onSettingsApplied(const AppSettings& newSettings);

private:
    void applyTheme(const QString& theme);

    TopToolbar* toolbar_ = nullptr;
    DashboardWidget* dashboard_ = nullptr;
    ProcessTableWidget* processTable_ = nullptr;
    DBusSignalClient* dbusClient_ = nullptr; // Điều phối nhận D-Bus Signals trên GUI Event Loop
};