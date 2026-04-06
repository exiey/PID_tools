#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_serial(new QSerialPort(this))
    , m_tcpServer(new QTcpServer(this))
    , m_tcpClient(new QTcpSocket(this))
    , m_udpSocket(new QUdpSocket(this))
    , m_simulationTimer(new QTimer(this))
{
    ui->setupUi(this);
    buildUi();
    wireSignals();
    applyTheme();
    refreshSerialPorts();
    setSerialConnected(false);
    setTransportMode(TransportMode::Serial);

    m_simulationTimer->setInterval(100);
    m_plotClock.start();

    setWindowTitle(QStringLiteral("PID 调参助手"));
    resize(1480, 920);
    statusBar()->showMessage(QStringLiteral("准备就绪，可连接串口或启动仿真。"));
}

MainWindow::~MainWindow()
{
    closeCurrentTransport();
    delete ui;
}
