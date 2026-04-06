#include "mainwindow.h"

#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QRegularExpression>
#include <QSerialPortInfo>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTextStream>
#include <QTextEdit>

void MainWindow::setTransportMode(TransportMode mode)
{
    if (m_transportSettingsStack) {
        m_transportSettingsStack->setCurrentIndex(static_cast<int>(mode));
    }
    if (m_refreshButton) {
        m_refreshButton->setVisible(mode == TransportMode::Serial);
    }
    if (m_transportActionButton) {
        switch (mode) {
        case TransportMode::Serial:
            m_transportActionButton->setText(m_serial->isOpen() ? QStringLiteral("关闭串口") : QStringLiteral("打开串口"));
            break;
        case TransportMode::TcpServer:
            m_transportActionButton->setText(m_tcpServer->isListening() ? QStringLiteral("停止监听") : QStringLiteral("启动监听"));
            break;
        case TransportMode::TcpClient:
            m_transportActionButton->setText(m_tcpClient->state() == QAbstractSocket::ConnectedState ? QStringLiteral("断开连接") : QStringLiteral("连接服务端"));
            break;
        case TransportMode::Udp:
            m_transportActionButton->setText(m_udpSocket->state() == QAbstractSocket::BoundState ? QStringLiteral("关闭 UDP") : QStringLiteral("绑定 UDP"));
            break;
        }
    }
    updateTransportStatus();
}

MainWindow::TransportMode MainWindow::currentTransportMode() const
{
    return m_transportCombo ? static_cast<TransportMode>(m_transportCombo->currentData().toInt()) : TransportMode::Serial;
}

MainWindow::ParserMode MainWindow::currentParserMode() const
{
    return m_parserCombo ? static_cast<ParserMode>(m_parserCombo->currentData().toInt()) : ParserMode::Auto;
}

bool MainWindow::isTransportConnected() const
{
    switch (currentTransportMode()) {
    case TransportMode::Serial: return m_serial->isOpen();
    case TransportMode::TcpServer: return m_tcpServer->isListening() && m_tcpServerClient && m_tcpServerClient->state() == QAbstractSocket::ConnectedState;
    case TransportMode::TcpClient: return m_tcpClient->state() == QAbstractSocket::ConnectedState;
    case TransportMode::Udp: return m_udpSocket->state() == QAbstractSocket::BoundState;
    }
    return false;
}

void MainWindow::closeCurrentTransport()
{
    if (m_serial->isOpen()) m_serial->close();
    stopTcpServer();
    stopTcpClient();
    stopUdp();
}

bool MainWindow::writeToCurrentTransport(const QByteArray &payload)
{
    switch (currentTransportMode()) {
    case TransportMode::Serial: return m_serial->write(payload) != -1;
    case TransportMode::TcpServer: return m_tcpServerClient && m_tcpServerClient->write(payload) != -1;
    case TransportMode::TcpClient: return m_tcpClient->write(payload) != -1;
    case TransportMode::Udp:
        return m_udpSocket->writeDatagram(payload, QHostAddress(m_udpTargetAddressEdit->text().trimmed()), static_cast<quint16>(m_udpTargetPortSpin->value())) != -1;
    }
    return false;
}

void MainWindow::appendIncomingData(const QByteArray &data)
{
    m_serialBuffer.append(data);
    parseIncomingBuffer();
}

void MainWindow::updateTransportStatus()
{
    QString statusText = QStringLiteral("未连接");
    QString localText = QStringLiteral("本地: --");
    QString remoteText = QStringLiteral("远程: --");
    switch (currentTransportMode()) {
    case TransportMode::Serial:
        statusText = m_serial->isOpen() ? QStringLiteral("串口已连接 %1").arg(m_serial->portName()) : QStringLiteral("串口未连接");
        if (m_serial->isOpen()) localText = QStringLiteral("本地: %1").arg(m_serial->portName());
        break;
    case TransportMode::TcpServer:
        if (m_tcpServer->isListening()) {
            statusText = m_tcpServerClient && m_tcpServerClient->state() == QAbstractSocket::ConnectedState ? QStringLiteral("TCP Server 已接入客户端") : QStringLiteral("TCP Server 监听中，等待客户端");
            localText = QStringLiteral("本地: %1:%2").arg(m_tcpServer->serverAddress().toString()).arg(m_tcpServer->serverPort());
            remoteText = m_tcpServerClient && m_tcpServerClient->state() == QAbstractSocket::ConnectedState ? QStringLiteral("远程: %1:%2").arg(m_tcpServerClient->peerAddress().toString()).arg(m_tcpServerClient->peerPort()) : QStringLiteral("远程: 等待客户端");
        } else {
            statusText = QStringLiteral("TCP Server 未启动");
        }
        break;
    case TransportMode::TcpClient:
        statusText = m_tcpClient->state() == QAbstractSocket::ConnectedState ? QStringLiteral("TCP Client 已连接") : QStringLiteral("TCP Client 未连接");
        if (m_tcpClient->state() == QAbstractSocket::ConnectedState) {
            localText = QStringLiteral("本地: %1:%2").arg(m_tcpClient->localAddress().toString()).arg(m_tcpClient->localPort());
            remoteText = QStringLiteral("远程: %1:%2").arg(m_tcpClient->peerAddress().toString()).arg(m_tcpClient->peerPort());
        } else {
            remoteText = QStringLiteral("远程: %1:%2").arg(m_tcpClientHostEdit->text()).arg(m_tcpClientPortSpin->value());
        }
        break;
    case TransportMode::Udp:
        statusText = m_udpSocket->state() == QAbstractSocket::BoundState ? QStringLiteral("UDP 已绑定") : QStringLiteral("UDP 未绑定");
        localText = QStringLiteral("本地: %1:%2").arg(m_udpBindAddressEdit->text()).arg(m_udpBindPortSpin->value());
        remoteText = QStringLiteral("远程: %1:%2").arg(m_udpTargetAddressEdit->text()).arg(m_udpTargetPortSpin->value());
        break;
    }
    if (m_portStatusLabel) m_portStatusLabel->setText(statusText);
    if (m_localEndpointLabel) m_localEndpointLabel->setText(localText);
    if (m_remoteEndpointLabel) m_remoteEndpointLabel->setText(remoteText);
}

void MainWindow::handleSocketReadyRead()
{
    if (auto *socket = qobject_cast<QTcpSocket *>(sender())) {
        appendIncomingData(socket->readAll());
    }
}

void MainWindow::handleUdpReadyRead()
{
    while (m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(static_cast<int>(m_udpSocket->pendingDatagramSize()));
        m_udpSocket->readDatagram(datagram.data(), datagram.size());
        appendIncomingData(datagram);
    }
}

void MainWindow::startTcpServer()
{
    stopTcpServer();
    if (!m_tcpServer->listen(QHostAddress(m_tcpServerListenAddressEdit->text().trimmed()), static_cast<quint16>(m_tcpServerPortSpin->value()))) {
        QMessageBox::warning(this, QStringLiteral("启动失败"), m_tcpServer->errorString());
    }
}

void MainWindow::startTcpClient()
{
    m_tcpClient->abort();
    m_tcpClient->connectToHost(m_tcpClientHostEdit->text().trimmed(), static_cast<quint16>(m_tcpClientPortSpin->value()));
}

void MainWindow::startUdpBinding()
{
    stopUdp();
    if (!m_udpSocket->bind(QHostAddress(m_udpBindAddressEdit->text().trimmed()), static_cast<quint16>(m_udpBindPortSpin->value()), QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        QMessageBox::warning(this, QStringLiteral("绑定失败"), m_udpSocket->errorString());
    }
}

void MainWindow::stopTcpServer()
{
    if (m_tcpServerClient) {
        m_tcpServerClient->deleteLater();
        m_tcpServerClient = nullptr;
    }
    m_tcpServer->close();
}

void MainWindow::stopTcpClient()
{
    m_tcpClient->disconnectFromHost();
}

void MainWindow::stopUdp()
{
    m_udpSocket->close();
}

void MainWindow::wireSignals()
{
    connect(m_serialPageButton, &QPushButton::clicked, this, [this]() {
        m_serialPageButton->setChecked(true);
        m_pidPageButton->setChecked(false);
        m_pages->setCurrentIndex(0);
    });
    connect(m_pidPageButton, &QPushButton::clicked, this, [this]() {
        m_serialPageButton->setChecked(false);
        m_pidPageButton->setChecked(true);
        m_pages->setCurrentIndex(1);
    });
    connect(m_sidebarToggleButton, &QPushButton::clicked, this, [this]() {
        m_sidebarCollapsed = !m_sidebarCollapsed;
        updateSidebarState();
        updateResponsiveLayouts();
    });
    connect(m_transportCombo, &QComboBox::currentIndexChanged, this, [this]() { setTransportMode(currentTransportMode()); });
    connect(m_refreshButton, &QPushButton::clicked, this, &MainWindow::refreshSerialPorts);
    connect(m_transportActionButton, &QPushButton::clicked, this, [this]() {
        switch (currentTransportMode()) {
        case TransportMode::Serial:
            if (m_serial->isOpen()) {
                m_serial->close();
            } else {
                if (m_portCombo->currentData().toString().isEmpty()) {
                    QMessageBox::warning(this, QStringLiteral("无法打开"), QStringLiteral("请先选择可用串口。"));
                    return;
                }
                m_serial->setPortName(m_portCombo->currentData().toString());
                m_serial->setBaudRate(m_baudCombo->currentText().toInt());
                m_serial->setDataBits(static_cast<QSerialPort::DataBits>(m_dataBitsCombo->currentData().toInt()));
                m_serial->setParity(static_cast<QSerialPort::Parity>(m_parityCombo->currentData().toInt()));
                m_serial->setStopBits(static_cast<QSerialPort::StopBits>(m_stopBitsCombo->currentData().toInt()));
                m_serial->setFlowControl(static_cast<QSerialPort::FlowControl>(m_flowControlCombo->currentData().toInt()));
                if (!m_serial->open(QIODevice::ReadWrite)) {
                    QMessageBox::critical(this, QStringLiteral("打开失败"), m_serial->errorString());
                }
            }
            break;
        case TransportMode::TcpServer:
            m_tcpServer->isListening() ? stopTcpServer() : startTcpServer();
            break;
        case TransportMode::TcpClient:
            m_tcpClient->state() == QAbstractSocket::ConnectedState ? stopTcpClient() : startTcpClient();
            break;
        case TransportMode::Udp:
            m_udpSocket->state() == QAbstractSocket::BoundState ? stopUdp() : startUdpBinding();
            break;
        }
        setTransportMode(currentTransportMode());
    });
    connect(m_clearLogButton, &QPushButton::clicked, m_serialLog, &QPlainTextEdit::clear);
    connect(m_exportLogButton, &QPushButton::clicked, this, [this]() {
        const QString fileName = QFileDialog::getSaveFileName(this, QStringLiteral("导出日志"), QStringLiteral("pid_log.txt"), QStringLiteral("Text Files (*.txt)"));
        if (fileName.isEmpty()) return;
        QFile file(fileName);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << m_serialLog->toPlainText();
        }
    });
    connect(m_serial, &QSerialPort::readyRead, this, &MainWindow::handleSerialReadyRead);
    connect(m_serial, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
        if (error != QSerialPort::NoError) appendLog(QStringLiteral("串口错误: %1").arg(m_serial->errorString()), false, false);
    });
    connect(m_tcpServer, &QTcpServer::newConnection, this, [this]() {
        if (m_tcpServerClient) m_tcpServerClient->deleteLater();
        m_tcpServerClient = m_tcpServer->nextPendingConnection();
        connect(m_tcpServerClient, &QTcpSocket::readyRead, this, &MainWindow::handleSocketReadyRead);
        connect(m_tcpServerClient, &QTcpSocket::disconnected, this, [this]() { m_tcpServerClient->deleteLater(); m_tcpServerClient = nullptr; updateTransportStatus(); setTransportMode(currentTransportMode()); });
        updateTransportStatus();
    });
    connect(m_tcpClient, &QTcpSocket::readyRead, this, &MainWindow::handleSocketReadyRead);
    connect(m_tcpClient, &QTcpSocket::connected, this, [this]() { updateTransportStatus(); setTransportMode(currentTransportMode()); });
    connect(m_tcpClient, &QTcpSocket::disconnected, this, [this]() { updateTransportStatus(); setTransportMode(currentTransportMode()); });
    connect(m_udpSocket, &QUdpSocket::readyRead, this, &MainWindow::handleUdpReadyRead);

    const QList<QPair<QSlider *, QDoubleSpinBox *>> pairs{{m_outerLoop.kpSlider, m_outerLoop.kpSpin}, {m_outerLoop.kiSlider, m_outerLoop.kiSpin}, {m_outerLoop.kdSlider, m_outerLoop.kdSpin}, {m_innerLoop.kpSlider, m_innerLoop.kpSpin}, {m_innerLoop.kiSlider, m_innerLoop.kiSpin}, {m_innerLoop.kdSlider, m_innerLoop.kdSpin}};
    for (const auto &pair : pairs) {
        connect(pair.first, &QSlider::valueChanged, this, [this, pair]() { syncSliderToSpin(pair.first, pair.second); });
        connect(pair.second, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this, pair]() { syncSpinToSlider(pair.second, pair.first); });
    }
    connect(m_applyPidButton, &QPushButton::clicked, this, &MainWindow::sendPidParameters);
    connect(m_requestSnapshotButton, &QPushButton::clicked, this, [this]() { sendQuickCommand(QStringLiteral("SNAPSHOT")); });
    connect(m_pauseChartButton, &QPushButton::clicked, this, [this]() {
        m_chartPaused = !m_chartPaused;
        m_pauseChartButton->setText(m_chartPaused ? QStringLiteral("恢复曲线") : QStringLiteral("暂停曲线"));
    });
    connect(m_clearChartButton, &QPushButton::clicked, this, [this]() { m_targetSeries->clear(); m_currentSeries->clear(); m_outputSeries->clear(); updateChartAxes(); });
    connect(m_toggleSimulationButton, &QPushButton::clicked, this, [this](bool checked) { setSimulationRunning(checked); });
    connect(m_simulationTimer, &QTimer::timeout, this, &MainWindow::generateSimulationSample);
}

void MainWindow::refreshSerialPorts()
{
    const QString currentPort = m_portCombo ? m_portCombo->currentData().toString() : QString();
    m_portCombo->clear();
    for (const QSerialPortInfo &port : QSerialPortInfo::availablePorts()) {
        m_portCombo->addItem(QStringLiteral("%1 (%2)").arg(port.portName(), port.description()), port.portName());
    }
    if (m_portCombo->count() == 0) {
        m_portCombo->addItem(QStringLiteral("未发现串口"), QString());
    }
    const int idx = m_portCombo->findData(currentPort);
    if (idx >= 0) m_portCombo->setCurrentIndex(idx);
}

void MainWindow::setSerialConnected(bool connected)
{
    Q_UNUSED(connected);
    setTransportMode(currentTransportMode());
}

void MainWindow::appendLog(const QString &text, bool incoming, bool parsed)
{
    QString line;
    if (m_timestampCheck && m_timestampCheck->isChecked()) line += QStringLiteral("[") + formatTimestamp() + QStringLiteral("] ");
    line += incoming ? QStringLiteral("RX ") : QStringLiteral("TX ");
    if (parsed) line += QStringLiteral("[解析] ");
    m_serialLog->appendPlainText(line + text);
}

QByteArray MainWindow::buildPayloadFromInput() const
{
    QString text = m_sendEdit->toPlainText().trimmed();
    if (text.isEmpty()) return {};
    QByteArray payload = m_hexSendCheck->isChecked() ? QByteArray::fromHex(text.remove(' ').toUtf8()) : text.toUtf8();
    if (m_appendNewLineCheck->isChecked()) payload = normalizeLineEnding(payload);
    return payload;
}

QByteArray MainWindow::normalizeLineEnding(const QByteArray &data) const
{
    return data + m_lineEndingCombo->currentData().toByteArray();
}

QString MainWindow::formatTimestamp() const
{
    return QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz"));
}

void MainWindow::handleSerialReadyRead()
{
    appendIncomingData(m_serial->readAll());
}

void MainWindow::parseIncomingBuffer()
{
    while (true) {
        int splitIndex = -1;
        int lineLength = 1;
        for (int i = 0; i < m_serialBuffer.size(); ++i) {
            if (m_serialBuffer.at(i) == '\n') { splitIndex = i; lineLength = 1; break; }
            if (m_serialBuffer.at(i) == '\r') { splitIndex = i; lineLength = (i + 1 < m_serialBuffer.size() && m_serialBuffer.at(i + 1) == '\n') ? 2 : 1; break; }
        }
        if (splitIndex < 0) break;
        const QByteArray lineBytes = m_serialBuffer.left(splitIndex);
        m_serialBuffer.remove(0, splitIndex + lineLength);
        const QString line = QString::fromUtf8(lineBytes).trimmed();
        if (!line.isEmpty()) handleIncomingLine(line);
    }
}

void MainWindow::handleIncomingLine(const QString &line)
{
    appendLog(line, true, false);
    const TelemetryData data = parseLine(line);
    if (data.valid) {
        appendLog(line, true, true);
        consumeTelemetry(data);
    }
}

void MainWindow::sendQuickCommand(const QString &command)
{
    m_sendEdit->setPlainText(command);
    if (!isTransportConnected()) {
        appendLog(QStringLiteral("当前传输未连接，命令 %1 未发出。").arg(command), false, false);
        return;
    }
    const QByteArray payload = normalizeLineEnding(command.toUtf8());
    writeToCurrentTransport(payload);
    appendLog(command, false, false);
}

