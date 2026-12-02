#include "dashboard_widget.h" // Includes the declaration of DashboardWidget and SystemInfo
#include "cpu_chart_widget.h" // Includes the full definition of CpuChartWidget to instantiate and call its methods

#include <QLabel>             // Displays the system metric lines
#include <QVBoxLayout>        // Arranges the labels and chart vertically

DashboardWidget::DashboardWidget(QWidget* parent) : QWidget(parent) {
    // Initialize the initial value for the CPU label
    cpuLabel_ = new QLabel("CPU : 0%", this);

    // Initialize the initial value for the Memory label
    memoryLabel_ = new QLabel("Memory : 0%", this);

    // Initialize the initial value for the Disk label
    diskLabel_ = new QLabel("Disk : 0%", this);

    // Initialize the initial value for the Process label
    processLabel_ = new QLabel("Process : 0", this);

    // Initialize the CPU history chart with a default sliding window of 60 samples
    cpuChartWidget_ = new CpuChartWidget(this, 60);

    // Set a minimum height so the chart displays clearly in the dashboard
    cpuChartWidget_->setMinimumHeight(180);

    // Vertical layout attached directly to DashboardWidget
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(cpuLabel_);
    layout->addWidget(memoryLabel_);
    layout->addWidget(diskLabel_);
    layout->addWidget(processLabel_);
    layout->addWidget(cpuChartWidget_, 1); // Let the chart expand into the remaining vertical space
    setLayout(layout);
}

void DashboardWidget::updateMetrics(int cpuPercent, int memoryPercent, int diskPercent, int processCount) {
    // Update the text displaying the CPU %
    cpuLabel_->setText(QString("CPU : %1%").arg(cpuPercent));

    // Update the text displaying the Memory %
    memoryLabel_->setText(QString("Memory : %1%").arg(memoryPercent));

    // Update the text displaying the Disk %
    diskLabel_->setText(QString("Disk : %1%").arg(diskPercent));

    // Update the text displaying the total Process count
    processLabel_->setText(QString("Process : %1").arg(processCount));

    // Push the new CPU % sample into the history chart if the chart widget exists
    if (cpuChartWidget_ != nullptr) {
        cpuChartWidget_->appendCpuUsage(static_cast<double>(cpuPercent));
    }
}

void DashboardWidget::updateStatus(const SystemInfo& info) {
    // Push the real data from SystemInfo through updateMetrics to update both the labels and the CPU chart
    updateMetrics(
        static_cast<int>(info.cpuUsage),    // CPU % from the service / IPC
        static_cast<int>(info.memoryUsage), // Memory % from the service / IPC
        static_cast<int>(info.diskUsage),   // Disk % from the service / IPC
        info.processCount                   // Process count from the service / IPC
    );
}