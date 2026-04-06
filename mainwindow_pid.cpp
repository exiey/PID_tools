#include "mainwindow.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QRegularExpression>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QTextEdit>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr int kSliderScale = 100;

QString valueOrDash(double value, int precision = 3)
{
    return std::isfinite(value) ? QString::number(value, 'f', precision) : "--";
}

QString trimDecorators(QString text)
{
    text = text.trimmed();
    if (text.startsWith('{') && text.endsWith('}')) {
        text = text.mid(1, text.size() - 2);
    }
    return text;
}

} // namespace
MainWindow::TelemetryData MainWindow::parseLine(const QString &line) const
{
    switch (currentParserMode()) {
    case ParserMode::Csv: return parseCsvLine(line);
    case ParserMode::KeyValue: return parseKeyValueLine(line);
    case ParserMode::Json: return parseJsonLine(line);
    case ParserMode::Auto: {
        const QList<TelemetryData> candidates{parseKeyValueLine(line), parseJsonLine(line), parseCsvLine(line)};
        for (const auto &item : candidates) if (item.valid) return item;
        return {};
    }
    }
    return {};
}

MainWindow::TelemetryData MainWindow::parseCsvLine(const QString &line) const
{
    const QStringList tokens = line.split(',', Qt::SkipEmptyParts);
    if (tokens.size() < 4) return {};
    QList<double> values;
    for (const QString &token : tokens) {
        bool ok = false;
        const double value = token.trimmed().toDouble(&ok);
        if (!ok) return {};
        values.append(value);
    }
    TelemetryData data;
    data.valid = true;
    data.rawLine = line;
    if (values.size() == 4) {
        data.timestampMs = m_plotClock.elapsed();
        data.target = values.at(0);
        data.current = values.at(1);
        data.output = values.at(2);
        data.innerCurrent = values.at(3);
        data.innerTarget = values.at(0);
        data.innerOutput = values.at(2);
    } else {
        data.timestampMs = values.at(0);
        data.target = values.at(1);
        data.current = values.at(2);
        data.output = values.at(3);
        data.innerTarget = values.value(4, data.target);
        data.innerCurrent = values.value(5, std::numeric_limits<double>::quiet_NaN());
        data.innerOutput = values.value(6, std::numeric_limits<double>::quiet_NaN());
    }
    return data;
}

MainWindow::TelemetryData MainWindow::parseKeyValueLine(const QString &line) const
{
    const QString normalized = trimDecorators(line);
    if (!normalized.contains('=')) return {};
    QMap<QString, double> values;
    const QStringList pairs = normalized.split(QRegularExpression(QStringLiteral("[,;]")), Qt::SkipEmptyParts);
    for (const QString &pair : pairs) {
        const QStringList kv = pair.split('=');
        if (kv.size() != 2) continue;
        bool ok = false;
        const double value = kv.at(1).trimmed().toDouble(&ok);
        if (!ok) continue;
        values.insert(kv.at(0).trimmed().toLower(), value);
    }
    if (!values.contains(QStringLiteral("target")) || !values.contains(QStringLiteral("current")) || !values.contains(QStringLiteral("output"))) return {};
    TelemetryData data;
    data.valid = true;
    data.rawLine = line;
    data.timestampMs = values.value(QStringLiteral("timestamp"), m_plotClock.elapsed());
    data.target = values.value(QStringLiteral("target"));
    data.current = values.value(QStringLiteral("current"));
    data.output = values.value(QStringLiteral("output"));
    data.innerTarget = values.value(QStringLiteral("innertarget"), data.target);
    data.innerCurrent = values.value(QStringLiteral("innercurrent"), std::numeric_limits<double>::quiet_NaN());
    data.innerOutput = values.value(QStringLiteral("inneroutput"), std::numeric_limits<double>::quiet_NaN());
    return data;
}

MainWindow::TelemetryData MainWindow::parseJsonLine(const QString &line) const
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) return {};
    const QJsonObject obj = doc.object();
    if (!obj.contains(QStringLiteral("target")) || !obj.contains(QStringLiteral("current")) || !obj.contains(QStringLiteral("output"))) return {};
    TelemetryData data;
    data.valid = true;
    data.rawLine = line;
    data.timestampMs = obj.value(QStringLiteral("timestamp")).toDouble(m_plotClock.elapsed());
    data.target = obj.value(QStringLiteral("target")).toDouble();
    data.current = obj.value(QStringLiteral("current")).toDouble();
    data.output = obj.value(QStringLiteral("output")).toDouble();
    data.innerTarget = obj.value(QStringLiteral("innerTarget")).toDouble(data.target);
    data.innerCurrent = obj.value(QStringLiteral("innerCurrent")).toDouble(std::numeric_limits<double>::quiet_NaN());
    data.innerOutput = obj.value(QStringLiteral("innerOutput")).toDouble(std::numeric_limits<double>::quiet_NaN());
    return data;
}

void MainWindow::consumeTelemetry(const TelemetryData &data)
{
    ++m_parsedFrames;
    m_parseStatusLabel->setText(QStringLiteral("解析成功: %1 帧").arg(m_parsedFrames));
    const double elapsedSec = std::max(0.001, m_plotClock.elapsed() / 1000.0);
    m_streamRateLabel->setText(QStringLiteral("流速: %1 fps").arg(QString::number(m_parsedFrames / elapsedSec, 'f', 1)));
    m_lastPacketLabel->setText(QStringLiteral("最近一帧: %1").arg(data.rawLine.left(160)));
    updateDashboard(data);
    if (!m_chartPaused) {
        const double x = std::isfinite(data.timestampMs) ? data.timestampMs / 1000.0 : m_plotClock.elapsed() / 1000.0;
        appendSeriesPoint(m_targetSeries, x, data.target);
        appendSeriesPoint(m_currentSeries, x, data.current);
        appendSeriesPoint(m_outputSeries, x, data.output);
        trimSeries(m_targetSeries, m_maxPointsSpin->value());
        trimSeries(m_currentSeries, m_maxPointsSpin->value());
        trimSeries(m_outputSeries, m_maxPointsSpin->value());
        updateChartAxes();
    }
}

void MainWindow::updateDashboard(const TelemetryData &data)
{
    m_targetCardValue->setText(valueOrDash(data.target));
    m_currentCardValue->setText(valueOrDash(data.current));
    m_outputCardValue->setText(valueOrDash(data.output));
    m_innerTargetCardValue->setText(valueOrDash(data.innerTarget));
    m_innerCurrentCardValue->setText(valueOrDash(data.innerCurrent));
    m_innerOutputCardValue->setText(valueOrDash(data.innerOutput));
    updateLoopSummary(m_outerLoop, data.current, data.output);
    updateLoopSummary(m_innerLoop, data.innerCurrent, data.innerOutput);
}

void MainWindow::appendSeriesPoint(QLineSeries *series, double x, double y)
{
    if (std::isfinite(y)) series->append(x, y);
}

void MainWindow::trimSeries(QLineSeries *series, int maxPoints)
{
    while (series->count() > maxPoints) series->removePoints(0, series->count() - maxPoints);
}

void MainWindow::updateChartAxes()
{
    double minX = 0.0, maxX = 10.0, minY = 0.0, maxY = 100.0;
    bool found = false;
    const QList<QLineSeries *> all{m_targetSeries, m_currentSeries, m_outputSeries};
    for (QLineSeries *series : all) {
        for (const QPointF &point : series->points()) {
            if (!found) {
                minX = maxX = point.x();
                minY = maxY = point.y();
                found = true;
            } else {
                minX = std::min(minX, point.x());
                maxX = std::max(maxX, point.x());
                minY = std::min(minY, point.y());
                maxY = std::max(maxY, point.y());
            }
        }
    }
    if (!found) {
        m_axisX->setRange(0.0, 10.0);
        m_axisY->setRange(0.0, 100.0);
        return;
    }
    if (qFuzzyCompare(minX, maxX)) maxX += 1.0;
    if (qFuzzyCompare(minY, maxY)) { minY -= 1.0; maxY += 1.0; }
    const double pad = std::max(1.0, (maxY - minY) * 0.18);
    m_axisX->setRange(std::max(0.0, minX), maxX);
    m_axisY->setRange(minY - pad, maxY + pad);
}

void MainWindow::syncSliderToSpin(QSlider *slider, QDoubleSpinBox *spin)
{
    const double value = sliderToDouble(slider->value());
    if (!qFuzzyCompare(spin->value() + 1.0, value + 1.0)) {
        spin->blockSignals(true);
        spin->setValue(value);
        spin->blockSignals(false);
    }
}

void MainWindow::syncSpinToSlider(QDoubleSpinBox *spin, QSlider *slider)
{
    const int sliderValue = doubleToSlider(spin->value());
    if (slider->value() != sliderValue) {
        slider->blockSignals(true);
        slider->setValue(sliderValue);
        slider->blockSignals(false);
    }
}

void MainWindow::updateLoopSummary(const LoopControls &controls, double current, double output)
{
    controls.currentValueLabel->setText(QStringLiteral("当前值 %1").arg(valueOrDash(current)));
    controls.outputValueLabel->setText(QStringLiteral("输出值 %1").arg(valueOrDash(output)));
}

void MainWindow::sendPidParameters()
{
    const QString command = buildPidCommand();
    m_sendEdit->setPlainText(command);
    if (isTransportConnected()) {
        writeToCurrentTransport(normalizeLineEnding(command.toUtf8()));
        appendLog(command, false, false);
    } else {
        appendLog(QStringLiteral("当前传输未连接，已将参数命令填入发送区。"), false, false);
    }
}

QString MainWindow::buildPidCommand() const
{
    return QStringLiteral("PID_CFG,outer_kp=%1,outer_ki=%2,outer_kd=%3,outer_sp=%4,inner_kp=%5,inner_ki=%6,inner_kd=%7,inner_sp=%8")
        .arg(QString::number(m_outerLoop.kpSpin->value(), 'f', 3))
        .arg(QString::number(m_outerLoop.kiSpin->value(), 'f', 3))
        .arg(QString::number(m_outerLoop.kdSpin->value(), 'f', 3))
        .arg(QString::number(m_outerLoop.setpointSpin->value(), 'f', 3))
        .arg(QString::number(m_innerLoop.kpSpin->value(), 'f', 3))
        .arg(QString::number(m_innerLoop.kiSpin->value(), 'f', 3))
        .arg(QString::number(m_innerLoop.kdSpin->value(), 'f', 3))
        .arg(QString::number(m_innerLoop.setpointSpin->value(), 'f', 3));
}

void MainWindow::setSimulationRunning(bool enabled)
{
    m_simulationRunning = enabled;
    m_toggleSimulationButton->setChecked(enabled);
    m_toggleSimulationButton->setText(enabled ? QStringLiteral("停止仿真") : QStringLiteral("启动仿真"));
    if (enabled) {
        m_parsedFrames = 0;
        m_plotClock.restart();
        m_simulatedOuterState = 15.0;
        m_simulatedInnerState = 8.0;
        m_outerIntegral = 0.0;
        m_innerIntegral = 0.0;
        m_outerPrevError = 0.0;
        m_innerPrevError = 0.0;
        m_simulationTimer->start();
        m_parseStatusLabel->setText(QStringLiteral("仿真运行中"));
    } else {
        m_simulationTimer->stop();
        if (!isTransportConnected()) m_parseStatusLabel->setText(QStringLiteral("等待数据帧"));
    }
}

void MainWindow::generateSimulationSample()
{
    const double dt = m_simulationTimer->interval() / 1000.0;
    const double outerTarget = m_outerLoop.setpointSpin->value();
    const double outerError = outerTarget - m_simulatedOuterState;
    m_outerIntegral += outerError * dt;
    const double outerDerivative = (outerError - m_outerPrevError) / dt;
    const double innerTarget = m_outerLoop.kpSpin->value() * outerError + m_outerLoop.kiSpin->value() * m_outerIntegral + m_outerLoop.kdSpin->value() * outerDerivative;
    m_outerPrevError = outerError;
    const double innerError = innerTarget - m_simulatedInnerState;
    m_innerIntegral += innerError * dt;
    const double innerDerivative = (innerError - m_innerPrevError) / dt;
    const double innerOutput = m_innerLoop.kpSpin->value() * innerError + m_innerLoop.kiSpin->value() * m_innerIntegral + m_innerLoop.kdSpin->value() * innerDerivative;
    m_innerPrevError = innerError;
    m_simulatedInnerState += dt * (innerOutput - m_simulatedInnerState * 0.65);
    m_simulatedOuterState += dt * (m_simulatedInnerState - m_simulatedOuterState * 0.22);
    TelemetryData data;
    data.valid = true;
    data.timestampMs = m_plotClock.elapsed();
    data.target = outerTarget;
    data.current = m_simulatedOuterState;
    data.output = innerTarget;
    data.innerTarget = innerTarget;
    data.innerCurrent = m_simulatedInnerState;
    data.innerOutput = innerOutput;
    data.rawLine = QStringLiteral("target=%1,current=%2,output=%3,innerTarget=%4,innerCurrent=%5,innerOutput=%6")
        .arg(QString::number(data.target, 'f', 3))
        .arg(QString::number(data.current, 'f', 3))
        .arg(QString::number(data.output, 'f', 3))
        .arg(QString::number(data.innerTarget, 'f', 3))
        .arg(QString::number(data.innerCurrent, 'f', 3))
        .arg(QString::number(data.innerOutput, 'f', 3));
    consumeTelemetry(data);
}

int MainWindow::doubleToSlider(double value)
{
    return qRound(value * kSliderScale);
}

double MainWindow::sliderToDouble(int value)
{
    return static_cast<double>(value) / kSliderScale;
}

bool MainWindow::isFinite(double value)
{
    return std::isfinite(value);
}

