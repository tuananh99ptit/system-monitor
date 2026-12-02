#pragma once 
#include <QDateTime> // Stores the sampling timestamp for each CPU data point
#include <QWidget>   // Base class for Qt GUI widgets
#include <deque>     // Double-ended queue storing sample history as a sliding window

#include <QLabel>
// Forward declarations to reduce header dependencies in the .h file
class QChart;
class QChartView;
class QLabel;
class QLineSeries;
class QValueAxis;

// A CPU data sample consisting of the usage % value and the time it was recorded
struct CpuSample {
    double usage = 0.0; // Normalized CPU usage in [0.0, 100.0]
    QDateTime timestamp; // The time this sample was pushed into the chart
};

// CPU chart widget supporting timestamps, an average line, and Min / Max / Avg statistics
class CpuChartWidget : public QWidget {
    Q_OBJECT // Enable Qt's Meta-Object system

public:
    // Initialize the widget with a default maximum of 60 samples
    explicit CpuChartWidget(QWidget* parent = nullptr, int maxSamples = 60);

    // Add a new CPU % sample with the current timestamp (or the timestamp passed in)
    void appendCpuUsage(double usage, const QDateTime& timestamp = QDateTime::currentDateTime());

    // Clear the entire history and reset the Min / Max / Avg statistics
    void clearHistory();

private:
    // Build the chart, CPU line, average line, axes, and statistics label
    void setupChart();

    // Recompute Min / Max / Avg and update the CPU line + average line + info label
    void refreshChart();

    int maxSamples_ = 60;               // Maximum number of samples kept in the sliding window
    std::deque<CpuSample> cpuHistory_;  // List of samples with timestamps in oldest -> newest order

    QLineSeries* cpuSeries_ = nullptr; // Line representing the % CPU of each sample
    QLineSeries* avgSeries_ = nullptr; // Horizontal line representing the average value in the window
    QChart* chart_ = nullptr;          // The main chart frame of Qt Charts
    QValueAxis* axisX_ = nullptr;      // X axis by sample index (0 .. maxSamples_ - 1)
    QValueAxis* axisY_ = nullptr;      // Y axis by CPU percentage (0% .. 100%)
    QChartView* chartView_ = nullptr;  // Widget displaying the chart
    QLabel* statsLabel_ = nullptr;     // Label displaying Min / Max / Avg and the latest timestamp
};