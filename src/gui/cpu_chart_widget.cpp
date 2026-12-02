#include "cpu_chart_widget.h" 

#include <QChart>        // Qt Charts' main chart class
#include <QChartView>    // Widget embedding QChart into the UI
#include <QLabel>        // Displays the Min / Max / Avg statistics string and time
#include <QLineSeries>   // Line data series for CPU and the average line
#include <QPen>          // Customizes color, thickness, and stroke style (solid / dashed)
#include <QStringLiteral>// Creates constant QString values lightweightly
#include <QVBoxLayout>   // Vertical layout containing the statistics label and the chart
#include <QValueAxis>    // Numeric coordinate axis for the X and Y axes

#include <algorithm>     // Provides std::clamp, std::min, std::max

CpuChartWidget::CpuChartWidget(QWidget* parent, int maxSamples)
    : QWidget(parent),
      maxSamples_(maxSamples > 1 ? maxSamples : 60) { // Ensure a valid minimum sample count > 1
    setupChart(); // Build the UI components and the chart
}

void CpuChartWidget::setupChart() {
    cpuSeries_ = new QLineSeries(this);                 // Create the main % CPU data line
    cpuSeries_->setName(QStringLiteral("CPU (%)"));     // Legend label for the CPU line

    avgSeries_ = new QLineSeries(this);                 // Create the line showing the average of the sample window
    avgSeries_->setName(QStringLiteral("Average (%)")); // Legend label for the average line
    QPen avgPen(Qt::DashLine);                          // Use a dashed line to clearly distinguish it from the main CPU line
    avgPen.setWidth(2);                                 // Set a visible stroke width
    avgPen.setColor(QColor(QStringLiteral("#e67e22"))); // A prominent orange color on light/dark backgrounds
    avgSeries_->setPen(avgPen);                         // Apply the pen style to the average line

    chart_ = new QChart();                              // Create the chart frame
    chart_->addSeries(cpuSeries_);                      // Attach the CPU line to the chart
    chart_->addSeries(avgSeries_);                      // Attach the average line to the same chart
    chart_->setTitle(QStringLiteral("CPU History"));    // Chart title
    chart_->legend()->setAlignment(Qt::AlignBottom);    // Place the legend at the bottom

    // Create the horizontal X axis
    axisX_ = new QValueAxis(this); 
    axisX_->setRange(0, maxSamples_ - 1);               // Sample index range from 0 to maxSamples_ - 1
    axisX_->setLabelFormat(QStringLiteral("%d"));       // Integer format for the X axis
    axisX_->setTitleText(QStringLiteral("Samples"));    // X axis label

    // Create the vertical Y axis
    axisY_ = new QValueAxis(this); 
    axisY_->setRange(0.0, 100.0);                       // Fix the percentage range from 0% to 100%
    axisY_->setLabelFormat(QStringLiteral("%.0f%%"));   // Display labels with a % sign
    axisY_->setTitleText(QStringLiteral("CPU"));        // Short label to avoid text clipping on the left

    // Attach the X axis at the bottom & attach the Y axis on the left
    chart_->addAxis(axisX_, Qt::AlignBottom); 
    chart_->addAxis(axisY_, Qt::AlignLeft);  

    cpuSeries_->attachAxis(axisX_); // Link the CPU line to the X axis
    cpuSeries_->attachAxis(axisY_); // Link the CPU line to the Y axis
    avgSeries_->attachAxis(axisX_); // Link the average line to the X axis
    avgSeries_->attachAxis(axisY_); // Link the average line to the Y axis

    // Initial statistics label
    statsLabel_ = new QLabel(QStringLiteral("Min: --% | Max: --% | Avg: --% | Time: --:--:--"), this); 

    chartView_ = new QChartView(chart_, this);      // Create the view displaying the chart
    chartView_->setRenderHint(QPainter::Antialiasing); // Enable anti-aliasing for smoother lines

    auto* layout = new QVBoxLayout(this);           // Create the main vertical layout
    layout->setContentsMargins(0, 0, 0, 0);         // Remove unnecessary outer margins
    layout->addWidget(statsLabel_);                 // Place the Min / Max / Avg / Time statistics line above the chart
    layout->addWidget(chartView_, 1);               // Let the chart take up the main space
    setLayout(layout);                              // Assign the layout to the widget
}

void CpuChartWidget::appendCpuUsage(double usage, const QDateTime& timestamp) {
    // Create a new sample record
    // Clamp the value within [0.0, 100.0]
    CpuSample sample; 
    sample.usage = std::clamp(usage, 0.0, 100.0);
    // Store a valid timestamp 
    sample.timestamp = timestamp.isValid() ? timestamp : QDateTime::currentDateTime();

    // Push the new sample to the end of the queue
    cpuHistory_.push_back(sample);

    // Keep the size from exceeding maxSamples_
    while (static_cast<int>(cpuHistory_.size()) > maxSamples_) { 
        // Remove the oldest sample at the front of the window
        cpuHistory_.pop_front(); 
    }
    // Update the CPU line, the average line, and the Min / Max / Avg statistics
    refreshChart(); 
}

void CpuChartWidget::clearHistory() {
    // Clear all samples in the buffer
    cpuHistory_.clear(); 
    if (cpuSeries_) {
        // Clear the points on the CPU line
        cpuSeries_->clear(); 
    }
    if (avgSeries_) {
        // Clear the average line
        avgSeries_->clear(); 
    }
    if (statsLabel_) {
        // Reset the statistics label
        statsLabel_->setText(QStringLiteral("Min: --% | Max: --% | Avg: --% | Time: --:--:--")); 
    }
}

void CpuChartWidget::refreshChart() {
    // Safety check before operating
    if (!cpuSeries_ || !avgSeries_) { 
        return;
    }

    cpuSeries_->clear(); // Clear the old points of the CPU line
    avgSeries_->clear(); // Clear the old points of the average line

    // If there are no samples yet, stop after clearing the lines
    if (cpuHistory_.empty()) { 
        return;
    }

    double minVal = cpuHistory_.front().usage; // Initialize Min from the first sample
    double maxVal = cpuHistory_.front().usage; // Initialize Max from the first sample
    double sumVal = 0.0; // Sum of values for computing the average

    // Iterate over each sample in the window
    for (std::size_t i = 0; i < cpuHistory_.size(); ++i) { 
        // Get the % CPU value of the i-th sample
        const double val = cpuHistory_[i].usage; 
        
        minVal = std::min(minVal, val); // Update the minimum value
        maxVal = std::max(maxVal, val); // Update the maximum value
        sumVal += val; // Add to the running sum
        cpuSeries_->append(static_cast<qreal>(i), val); // Add the point (index i, % CPU) to the CPU line
    }

    const double avgVal = sumVal / static_cast<double>(cpuHistory_.size()); // Compute the average over the current window
    const qreal lastX = static_cast<qreal>(cpuHistory_.size() - 1); // The last available X coordinate

    // Draw the average segment from the first point (0, avgVal) to the last point (lastX, avgVal)
    avgSeries_->append(0.0, avgVal);
    avgSeries_->append(lastX, avgVal);

    // Get the hour:minute:second string of the latest sample to display with the statistics
    const QString lastTimeStr = cpuHistory_.back().timestamp.toString(QStringLiteral("HH:mm:ss"));

    if (statsLabel_) {
        statsLabel_->setText(
            QStringLiteral("Min: %1% | Max: %2% | Avg: %3% | Last: %4")
                .arg(minVal, 0, 'f', 1)
                .arg(maxVal, 0, 'f', 1)
                .arg(avgVal, 0, 'f', 1)
                .arg(lastTimeStr)
        );
    }
}