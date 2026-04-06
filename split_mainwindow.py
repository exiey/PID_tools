from pathlib import Path

root = Path(r'd:\code\qt_code\PID_tools')
text = (root / 'mainwindow.cpp').read_text(encoding='utf-8')
markers = [
    'bool MainWindow::eventFilter',
    'void MainWindow::resizeEvent',
    'void MainWindow::buildUi',
    'QWidget *MainWindow::createSidebar',
    'QWidget *MainWindow::createSerialPage',
    'QWidget *MainWindow::createPidPage',
    'void MainWindow::updateSidebarState',
    'void MainWindow::updateResponsiveLayouts',
    'void MainWindow::setTransportMode',
    'MainWindow::TransportMode MainWindow::currentTransportMode',
    'bool MainWindow::isTransportConnected',
    'void MainWindow::closeCurrentTransport',
    'bool MainWindow::writeToCurrentTransport',
    'void MainWindow::appendIncomingData',
    'void MainWindow::updateTransportStatus',
    'void MainWindow::handleSocketReadyRead',
    'void MainWindow::handleUdpReadyRead',
    'void MainWindow::startTcpServer',
    'void MainWindow::startTcpClient',
    'void MainWindow::startUdpBinding',
    'void MainWindow::stopTcpServer',
    'void MainWindow::stopTcpClient',
    'void MainWindow::stopUdp',
    'QFrame *MainWindow::createInfoCard',
    'QWidget *MainWindow::createLoopPanel',
    'void MainWindow::wireSignals',
    'void MainWindow::applyTheme',
    'void MainWindow::refreshSerialPorts',
    'void MainWindow::setSerialConnected',
    'void MainWindow::appendLog',
    'QByteArray MainWindow::buildPayloadFromInput',
    'QByteArray MainWindow::normalizeLineEnding',
    'QString MainWindow::formatTimestamp',
    'void MainWindow::handleSerialReadyRead',
    'void MainWindow::parseIncomingBuffer',
    'void MainWindow::handleIncomingLine',
    'MainWindow::TelemetryData MainWindow::parseLine',
    'MainWindow::TelemetryData MainWindow::parseCsvLine',
    'MainWindow::TelemetryData MainWindow::parseKeyValueLine',
    'MainWindow::TelemetryData MainWindow::parseJsonLine',
    'void MainWindow::consumeTelemetry',
    'void MainWindow::updateDashboard',
    'void MainWindow::appendSeriesPoint',
    'void MainWindow::trimSeries',
    'void MainWindow::updateChartAxes',
    'void MainWindow::syncSliderToSpin',
    'void MainWindow::syncSpinToSlider',
    'void MainWindow::updateLoopSummary',
    'void MainWindow::sendPidParameters',
    'QString MainWindow::buildPidCommand',
    'void MainWindow::setSimulationRunning',
    'void MainWindow::generateSimulationSample',
    'int MainWindow::doubleToSlider',
    'double MainWindow::sliderToDouble',
    'bool MainWindow::isFinite',
]
positions = []
for m in markers:
    idx = text.find(m)
    if idx == -1:
        raise SystemExit(f'marker not found: {m}')
    positions.append(idx)
blocks = {}
for i, m in enumerate(markers):
    start = positions[i]
    end = positions[i + 1] if i + 1 < len(positions) else len(text)
    blocks[m] = text[start:end].rstrip() + '\n\n'
ui_markers = [
    'bool MainWindow::eventFilter','void MainWindow::resizeEvent','void MainWindow::buildUi','QWidget *MainWindow::createSidebar','QWidget *MainWindow::createSerialPage','QWidget *MainWindow::createPidPage','void MainWindow::updateSidebarState','void MainWindow::updateResponsiveLayouts','QFrame *MainWindow::createInfoCard','QWidget *MainWindow::createLoopPanel','void MainWindow::applyTheme']
transport_markers = [
    'void MainWindow::setTransportMode','MainWindow::TransportMode MainWindow::currentTransportMode','bool MainWindow::isTransportConnected','void MainWindow::closeCurrentTransport','bool MainWindow::writeToCurrentTransport','void MainWindow::appendIncomingData','void MainWindow::updateTransportStatus','void MainWindow::handleSocketReadyRead','void MainWindow::handleUdpReadyRead','void MainWindow::startTcpServer','void MainWindow::startTcpClient','void MainWindow::startUdpBinding','void MainWindow::stopTcpServer','void MainWindow::stopTcpClient','void MainWindow::stopUdp','void MainWindow::wireSignals','void MainWindow::refreshSerialPorts','void MainWindow::setSerialConnected','void MainWindow::appendLog','QByteArray MainWindow::buildPayloadFromInput','QByteArray MainWindow::normalizeLineEnding','QString MainWindow::formatTimestamp','void MainWindow::handleSerialReadyRead','void MainWindow::parseIncomingBuffer','void MainWindow::handleIncomingLine','void MainWindow::sendQuickCommand']
pid_markers = [
    'MainWindow::TelemetryData MainWindow::parseLine','MainWindow::TelemetryData MainWindow::parseCsvLine','MainWindow::TelemetryData MainWindow::parseKeyValueLine','MainWindow::TelemetryData MainWindow::parseJsonLine','void MainWindow::consumeTelemetry','void MainWindow::updateDashboard','void MainWindow::appendSeriesPoint','void MainWindow::trimSeries','void MainWindow::updateChartAxes','void MainWindow::syncSliderToSpin','void MainWindow::syncSpinToSlider','void MainWindow::updateLoopSummary','void MainWindow::sendPidParameters','QString MainWindow::buildPidCommand','void MainWindow::setSimulationRunning','void MainWindow::generateSimulationSample','int MainWindow::doubleToSlider','double MainWindow::sliderToDouble','bool MainWindow::isFinite']
main_cpp = '''#include "mainwindow.h"\n#include "ui_mainwindow.h"\n\n#include <QStatusBar>\n\nMainWindow::MainWindow(QWidget *parent)\n    : QMainWindow(parent)\n    , ui(new Ui::MainWindow)\n    , m_serial(new QSerialPort(this))\n    , m_tcpServer(new QTcpServer(this))\n    , m_tcpClient(new QTcpSocket(this))\n    , m_udpSocket(new QUdpSocket(this))\n    , m_simulationTimer(new QTimer(this))\n{\n    ui->setupUi(this);\n    buildUi();\n    wireSignals();\n    applyTheme();\n    refreshSerialPorts();\n    setSerialConnected(false);\n    setTransportMode(TransportMode::Serial);\n\n    m_simulationTimer->setInterval(100);\n    m_plotClock.start();\n\n    setWindowTitle(QStringLiteral("PID 调参助手"));\n    resize(1480, 920);\n    statusBar()->showMessage(QStringLiteral("准备就绪，可连接串口或启动仿真。"));\n}\n\nMainWindow::~MainWindow()\n{\n    if (m_serial->isOpen()) {\n        m_serial->close();\n    }\n    delete ui;\n}\n'''
ui_cpp = '''#include "mainwindow.h"\n\n#include <QAbstractSpinBox>\n#include <QApplication>\n#include <QBoxLayout>\n#include <QCheckBox>\n#include <QComboBox>\n#include <QDoubleSpinBox>\n#include <QEvent>\n#include <QFrame>\n#include <QGridLayout>\n#include <QGroupBox>\n#include <QHBoxLayout>\n#include <QLabel>\n#include <QLineEdit>\n#include <QPlainTextEdit>\n#include <QPushButton>\n#include <QResizeEvent>\n#include <QScrollArea>\n#include <QSerialPortInfo>\n#include <QSlider>\n#include <QSpinBox>\n#include <QStackedWidget>\n#include <QTextEdit>\n#include <QVBoxLayout>\n\nnamespace {\nconstexpr int kDefaultMaxPoints = 240;\nconstexpr int kMaximumLogBlocks = 1200;\n} // namespace\n\n''' + ''.join(blocks[m] for m in ui_markers)
transport_cpp = '''#include "mainwindow.h"\n\n#include <QComboBox>\n#include <QDateTime>\n#include <QFile>\n#include <QFileDialog>\n#include <QHostAddress>\n#include <QMessageBox>\n#include <QPlainTextEdit>\n#include <QPushButton>\n#include <QSerialPortInfo>\n#include <QStatusBar>\n#include <QTextEdit>\n#include <QTextStream>\n\n''' + ''.join(blocks[m] for m in transport_markers)
pid_cpp = '''#include "mainwindow.h"\n\n#include <QDateTime>\n#include <QDoubleSpinBox>\n#include <QJsonDocument>\n#include <QJsonObject>\n#include <QLabel>\n#include <QMap>\n#include <QRegularExpression>\n#include <QSlider>\n\n#include <algorithm>\n#include <cmath>\n#include <limits>\n\nnamespace {\nconstexpr int kSliderScale = 100;\nQString valueOrDash(double value, int precision = 3)\n{\n    return std::isfinite(value) ? QString::number(value, 'f', precision) : "--";\n}\nQString trimDecorators(QString text)\n{\n    text = text.trimmed();\n    if (text.startsWith('{') && text.endsWith('}')) {\n        text = text.mid(1, text.size() - 2);\n    }\n    return text;\n}\n} // namespace\n\n''' + ''.join(blocks[m] for m in pid_markers)
(root / 'mainwindow.cpp').write_text(main_cpp, encoding='utf-8')
(root / 'mainwindow_ui.cpp').write_text(ui_cpp, encoding='utf-8')
(root / 'mainwindow_transport.cpp').write_text(transport_cpp, encoding='utf-8')
(root / 'mainwindow_pid.cpp').write_text(pid_cpp, encoding='utf-8')
print('split ok')
