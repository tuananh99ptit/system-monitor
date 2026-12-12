#include "main_window.h"          // Khai báo lớp MainWindow
#include "dashboard_widget.h"     // Khai báo DashboardWidget (hiển thị CPU, RAM, Disk, Process)
#include "dbus_signal_client.h"   // [Mới ở Task 5] Khai báo DBusSignalClient (Event-Driven D-Bus Signals)
#include "process_table_widget.h" // Khai báo ProcessTableWidget (bảng tiến trình)
#include "settings_dialog.h"      // Khai báo SettingsDialog và struct AppSettings
#include "top_toolbar.h"          // Khai báo TopToolbar (Refresh, Settings)

#include <QDebug>
#include <QMetaType>
#include <QVBoxLayout>
#include <QWidget>
#include <vector>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {

    // Đăng ký kiểu dữ liệu tùy chỉnh với hệ thống Meta-Object của Qt
    qRegisterMetaType<SystemInfo>("SystemInfo");
    qRegisterMetaType<std::vector<ProcessInfo>>("std::vector<ProcessInfo>");
    qRegisterMetaType<AppSettings>("AppSettings");

    // Đọc cấu hình người dùng đã lưu từ QSettings
    const AppSettings initialSettings = SettingsDialog::loadFromStorage();

    resize(800, 600);
    setWindowTitle("System Monitor");
    applyTheme(initialSettings.theme);

    auto* centralContainer = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralContainer);

    toolbar_ = new TopToolbar(centralContainer);
    dashboard_ = new DashboardWidget(centralContainer);
    processTable_ = new ProcessTableWidget(centralContainer);

    mainLayout->addWidget(toolbar_, 0);
    mainLayout->addWidget(dashboard_, 0);
    mainLayout->addWidget(processTable_, 1);
    centralContainer->setLayout(mainLayout);
    setCentralWidget(centralContainer);

    // Khởi tạo DBusSignalClient ngay trên GUI thread (parent = this tự giải phóng bộ nhớ)
    dbusClient_ = new DBusSignalClient(this);

    // Tự đồng bộ mức đã lưu (500ms) ngay lúc mở app
    dbusClient_->SetRefreshInterval(initialSettings.refreshIntervalMs); 
    // Đấu nối 1: Khi Service A phát SystemStatsUpdated -> cập nhật 4 thẻ thông số & biểu đồ CPU
    connect(dbusClient_, &DBusSignalClient::systemInfoReceived,
            dashboard_, &DashboardWidget::updateStatus);

    // Đấu nối 2: Khi Service A phát ProcessListUpdated -> cập nhật bảng tiến trình
    connect(dbusClient_, &DBusSignalClient::processListReceived,
            this, &MainWindow::updateProcesses);

    // Đấu nối 3: In cảnh báo ra terminal nếu Service A chưa bật hoặc gặp lỗi D-Bus
    connect(dbusClient_, &DBusSignalClient::errorOccurred, this, [](const QString& err) {
        qWarning() << "[DBusSignalClient]" << err;
    });

    // Đấu nối các nút bấm trên thanh công cụ
    connect(toolbar_, &TopToolbar::refreshClicked, this, &MainWindow::onRefreshClicked);
    connect(toolbar_, &TopToolbar::settingsClicked, this, &MainWindow::onOpenSettings);

    // Đăng ký nhận D-Bus Signals ngay lập tức nếu autoConnect được bật
    if (initialSettings.autoConnect) {
        dbusClient_->subscribe();
    } else {
        qDebug() << "Auto-connect disabled in settings; press Refresh to subscribe to D-Bus signals";
    }
}

MainWindow::~MainWindow() {
    if (dbusClient_) {
        dbusClient_->unsubscribe();
    }
}

void MainWindow::updateProcesses(const std::vector<ProcessInfo>& processes) {
    if (processTable_) {
        processTable_->updateProcesses(processes);
    }
}

void MainWindow::onRefreshClicked() {
    qDebug() << "Refresh requested";

    if (!dbusClient_) {
        return;
    }

    // Nếu trước đó autoConnect tắt và chưa subscribe -> đăng ký nhận signal ngay bây giờ
    if (!dbusClient_->isSubscribed()) {
        dbusClient_->subscribe();
        return;
    }

    // Nếu đã subscribe -> kéo dữ liệu tức thì 1 lần không cần đợi nhịp broadcast kế tiếp
    dbusClient_->refreshNow();
}

void MainWindow::onOpenSettings() {
    SettingsDialog dialog(this);

    connect(&dialog, &SettingsDialog::settingsApplied,
            this, &MainWindow::onSettingsApplied);

    dialog.exec();
}

// 2. Trong MainWindow::onSettingsApplied():
void MainWindow::onSettingsApplied(const AppSettings& newSettings) {
    applyTheme(newSettings.theme); // Cập nhật giao diện Dark / Light

    // In thông báo thay đổi cấu hình ra terminal của Client
    qInfo() << "[MainWindow] Settings saved -> Refresh interval:" << newSettings.refreshIntervalMs << "ms";

    if (dbusClient_) {
        dbusClient_->SetRefreshInterval(newSettings.refreshIntervalMs); // Đẩy số ms mới xuống Service A
        if (dbusClient_->isSubscribed()) {
            dbusClient_->refreshNow(); // Làm mới dữ liệu ngay lập tức 1 nhịp
        }
    }
}

void MainWindow::applyTheme(const QString& theme) {
    if (theme == QStringLiteral("light")) {
        setStyleSheet(QStringLiteral(
            "QMainWindow, QWidget { background-color: #f4f6f9; color: #1f242d; }"
            "QPushButton { background-color: #ffffff; border: 1px solid #c5cdd8; border-radius: 4px; padding: 4px 10px; }"
            "QTableView, QTableWidget { background-color: #ffffff; alternate-background-color: #eef2f6; gridline-color: #dce2ea; }"
            "QListWidget, QListView { background-color: #ffffff; color: #1f242d; alternate-background-color: #ffffff; border: 1px solid #c5cdd8; border-radius: 4px; }"
            "QListWidget::item, QListView::item { background-color: #ffffff; color: #1f242d; padding: 4px 8px; }"
            "QListWidget::item:hover, QListView::item:hover { background-color: #eef2f6; color: #1f242d; }"
            "QListWidget::item:selected, QListView::item:selected { background-color: #2563eb; color: #ffffff; }"
        ));
    } else {
        setStyleSheet(QStringLiteral(
            "QMainWindow, QWidget { background-color: #1e222a; color: #e4e8f0; }"
            "QPushButton { background-color: #2b313c; border: 1px solid #3f4756; border-radius: 4px; padding: 4px 10px; }"
            "QTableView, QTableWidget { background-color: #232832; alternate-background-color: #292f3b; gridline-color: #343b48; }"
            "QListWidget, QListView { background-color: #232832; color: #e4e8f0; alternate-background-color: #232832; border: 1px solid #383f4d; border-radius: 4px; }"
            "QListWidget::item, QListView::item { background-color: #232832; color: #e4e8f0; padding: 4px 8px; }"
            "QListWidget::item:hover, QListView::item:hover { background-color: #2c3340; color: #ffffff; }"
            "QListWidget::item:selected, QListView::item:selected { background-color: #2563eb; color: #ffffff; }"
        ));
    }
}