#pragma once 

#include <QWidget>          // Base class for Qt GUI widgets
#include "monitor_data.h"   // Defines the SystemInfo struct shared by the dashboard

// Forward declarations to reduce header dependencies
class CpuChartWidget;       //  Widget for the sliding-window CPU % history chart
class QLabel;               //  Label widget displaying the metric text

class DashboardWidget : public QWidget {
    Q_OBJECT;               // Required for classes using signals/slots or Qt's meta-object system

public:
    // Initialize the layout, the initial metric labels, and the CPU history chart
    explicit DashboardWidget(QWidget* parent = nullptr);

    // Update the content of all metric labels and push a new CPU sample into the chart
    void updateMetrics(int cpuPercent, int memoryPercent, int diskPercent, int processCount);

public slots:
    // Update the CPU, Memory, Disk, and Process metrics from a SystemInfo object
    void updateStatus(const SystemInfo& info);

private:
    // Label displaying the CPU usage percentage
    QLabel* cpuLabel_ = nullptr;

    // Label displaying the RAM usage percentage
    QLabel* memoryLabel_ = nullptr;

    // Label displaying the disk usage percentage
    QLabel* diskLabel_ = nullptr;

    // Label displaying the total number of processes
    QLabel* processLabel_ = nullptr;

    // Line chart widget tracking the real-time CPU % history
    CpuChartWidget* cpuChartWidget_ = nullptr;
};