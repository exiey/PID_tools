#include "mainwindow.h"

#include <QtCharts/QLegend>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QColor>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPen>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextEdit>
#include <QVBoxLayout>

namespace {

constexpr int kDefaultMaxPoints = 240;
constexpr int kMaximumLogBlocks = 1200;

}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Wheel) {
        if (qobject_cast<QComboBox *>(watched) || qobject_cast<QAbstractSpinBox *>(watched)
            || qobject_cast<QSlider *>(watched)) {
            event->ignore();
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    const int w = event->size().width();
    if (w < 1180 && !m_sidebarCollapsed) {
        m_sidebarCollapsed = true;
        updateSidebarState();
    } else if (w > 1320 && m_sidebarCollapsed) {
        m_sidebarCollapsed = false;
        updateSidebarState();
    }
    updateResponsiveLayouts();
    QMainWindow::resizeEvent(event);
}

void MainWindow::buildUi()
{
    auto *root = new QWidget(this);
    auto *rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(16, 16, 16, 16);
    rootLayout->setSpacing(16);

    m_pages = new QStackedWidget(root);
    m_pages->addWidget(createSerialPage());
    m_pages->addWidget(createPidPage());

    rootLayout->addWidget(createSidebar(), 0);
    rootLayout->addWidget(m_pages, 1);
    setCentralWidget(root);
    updateSidebarState();
}

QWidget *MainWindow::createSidebar()
{
    auto *panel = new QFrame;
    m_sidebarPanel = panel;
    panel->setObjectName(QStringLiteral("sidebar"));

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 20, 18, 20);
    layout->setSpacing(14);

    auto *topRow = new QHBoxLayout;
    auto *title = new QLabel(QStringLiteral("PID 调参助手"));
    m_sidebarTitleLabel = title;
    title->setObjectName(QStringLiteral("brandTitle"));

    m_sidebarToggleButton = new QPushButton(QStringLiteral("收起"));
    m_sidebarToggleButton->setObjectName(QStringLiteral("sidebarToggle"));

    topRow->addWidget(title, 1);
    topRow->addWidget(m_sidebarToggleButton);

    auto *subtitle = new QLabel(QStringLiteral("串口采集、网络调试、双环整定、实时观测，一套流程直接跑通。"));
    m_sidebarSubtitleLabel = subtitle;
    subtitle->setWordWrap(true);
    subtitle->setObjectName(QStringLiteral("brandSubtitle"));

    m_serialPageButton = new QPushButton(QStringLiteral("串口助手"));
    m_pidPageButton = new QPushButton(QStringLiteral("PID 调参"));
    m_serialPageButton->setCheckable(true);
    m_pidPageButton->setCheckable(true);
    m_serialPageButton->setChecked(true);
    m_serialPageButton->setObjectName(QStringLiteral("navButton"));
    m_pidPageButton->setObjectName(QStringLiteral("navButton"));

    auto *tipCard = new QFrame;
    m_sidebarTipCard = tipCard;
    tipCard->setObjectName(QStringLiteral("sidebarCard"));
    auto *tipLayout = new QVBoxLayout(tipCard);
    auto *tipTitle = new QLabel(QStringLiteral("推荐协议"));
    tipTitle->setObjectName(QStringLiteral("sidebarCardTitle"));
    auto *tipBody = new QLabel(QStringLiteral(
        "键值格式最稳妥：\n"
        "target=120,current=95,output=30,innerTarget=25,innerCurrent=21,innerOutput=18\n\n"
        "也兼容 CSV / JSON。"));
    tipBody->setWordWrap(true);
    tipBody->setObjectName(QStringLiteral("sidebarCardBody"));
    tipLayout->addWidget(tipTitle);
    tipLayout->addWidget(tipBody);

    layout->addLayout(topRow);
    layout->addWidget(subtitle);
    layout->addSpacing(8);
    layout->addWidget(m_serialPageButton);
    layout->addWidget(m_pidPageButton);
    layout->addSpacing(14);
    layout->addWidget(tipCard);
    layout->addStretch();
    return panel;
}

QWidget *MainWindow::createSerialPage()
{
    auto *scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *page = new QWidget;
    auto *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(16);

    auto *header = new QFrame;
    header->setObjectName(QStringLiteral("heroCard"));
    auto *headerLayout = new QVBoxLayout(header);
    auto *title = new QLabel(QStringLiteral("串口助手 / 网络调试"));
    title->setObjectName(QStringLiteral("pageTitle"));
    auto *desc = new QLabel(QStringLiteral("支持串口、TCP Server、TCP Client、UDP，统一收发日志与数据解析。"));
    desc->setObjectName(QStringLiteral("pageSubtitle"));
    desc->setWordWrap(true);
    headerLayout->addWidget(title);
    headerLayout->addWidget(desc);

    m_transportCombo = new QComboBox;
    m_transportCombo->addItem(QStringLiteral("串口"), static_cast<int>(TransportMode::Serial));
    m_transportCombo->addItem(QStringLiteral("TCP Server"), static_cast<int>(TransportMode::TcpServer));
    m_transportCombo->addItem(QStringLiteral("TCP Client"), static_cast<int>(TransportMode::TcpClient));
    m_transportCombo->addItem(QStringLiteral("UDP"), static_cast<int>(TransportMode::Udp));

    m_portCombo = new QComboBox;
    m_baudCombo = new QComboBox;
    m_dataBitsCombo = new QComboBox;
    m_parityCombo = new QComboBox;
    m_stopBitsCombo = new QComboBox;
    m_flowControlCombo = new QComboBox;
    m_parserCombo = new QComboBox;
    m_lineEndingCombo = new QComboBox;
    m_refreshButton = new QPushButton(QStringLiteral("刷新串口"));
    m_openPortButton = new QPushButton(QStringLiteral("打开串口"));
    m_transportActionButton = m_openPortButton;

    const QList<QComboBox *> combos{m_transportCombo, m_portCombo, m_baudCombo, m_dataBitsCombo,
                                    m_parityCombo, m_stopBitsCombo, m_flowControlCombo,
                                    m_parserCombo, m_lineEndingCombo};
    for (QComboBox *combo : combos) {
        combo->installEventFilter(this);
        combo->setMinimumWidth(220);
    }

    m_baudCombo->addItems({QStringLiteral("9600"), QStringLiteral("19200"), QStringLiteral("38400"),
                           QStringLiteral("57600"), QStringLiteral("115200"), QStringLiteral("230400"),
                           QStringLiteral("460800"), QStringLiteral("921600")});
    m_baudCombo->setCurrentText(QStringLiteral("115200"));
    m_dataBitsCombo->addItem(QStringLiteral("5"), QSerialPort::Data5);
    m_dataBitsCombo->addItem(QStringLiteral("6"), QSerialPort::Data6);
    m_dataBitsCombo->addItem(QStringLiteral("7"), QSerialPort::Data7);
    m_dataBitsCombo->addItem(QStringLiteral("8"), QSerialPort::Data8);
    m_dataBitsCombo->setCurrentIndex(3);
    m_parityCombo->addItem(QStringLiteral("None"), QSerialPort::NoParity);
    m_parityCombo->addItem(QStringLiteral("Even"), QSerialPort::EvenParity);
    m_parityCombo->addItem(QStringLiteral("Odd"), QSerialPort::OddParity);
    m_stopBitsCombo->addItem(QStringLiteral("1"), QSerialPort::OneStop);
    m_stopBitsCombo->addItem(QStringLiteral("1.5"), QSerialPort::OneAndHalfStop);
    m_stopBitsCombo->addItem(QStringLiteral("2"), QSerialPort::TwoStop);
    m_flowControlCombo->addItem(QStringLiteral("None"), QSerialPort::NoFlowControl);
    m_flowControlCombo->addItem(QStringLiteral("RTS/CTS"), QSerialPort::HardwareControl);
    m_flowControlCombo->addItem(QStringLiteral("XON/XOFF"), QSerialPort::SoftwareControl);
    m_parserCombo->addItem(QStringLiteral("自动识别"), static_cast<int>(ParserMode::Auto));
    m_parserCombo->addItem(QStringLiteral("CSV"), static_cast<int>(ParserMode::Csv));
    m_parserCombo->addItem(QStringLiteral("键值对"), static_cast<int>(ParserMode::KeyValue));
    m_parserCombo->addItem(QStringLiteral("JSON"), static_cast<int>(ParserMode::Json));
    m_lineEndingCombo->addItem(QStringLiteral("LF (\\n)"), "\n");
    m_lineEndingCombo->addItem(QStringLiteral("CRLF (\\r\\n)"), "\r\n");
    m_lineEndingCombo->addItem(QStringLiteral("CR (\\r)"), "\r");
    m_lineEndingCombo->setCurrentIndex(1);

    m_tcpServerListenAddressEdit = new QLineEdit(QStringLiteral("0.0.0.0"));
    m_tcpServerPortSpin = new QSpinBox;
    m_tcpServerPortSpin->setRange(1, 65535);
    m_tcpServerPortSpin->setValue(6000);
    m_tcpClientHostEdit = new QLineEdit(QStringLiteral("127.0.0.1"));
    m_tcpClientPortSpin = new QSpinBox;
    m_tcpClientPortSpin->setRange(1, 65535);
    m_tcpClientPortSpin->setValue(6000);
    m_udpBindAddressEdit = new QLineEdit(QStringLiteral("0.0.0.0"));
    m_udpBindPortSpin = new QSpinBox;
    m_udpBindPortSpin->setRange(1, 65535);
    m_udpBindPortSpin->setValue(7000);
    m_udpTargetAddressEdit = new QLineEdit(QStringLiteral("127.0.0.1"));
    m_udpTargetPortSpin = new QSpinBox;
    m_udpTargetPortSpin->setRange(1, 65535);
    m_udpTargetPortSpin->setValue(7001);

    const QList<QAbstractSpinBox *> spinBoxes{m_tcpServerPortSpin, m_tcpClientPortSpin,
                                              m_udpBindPortSpin, m_udpTargetPortSpin};
    for (QAbstractSpinBox *spin : spinBoxes) {
        spin->installEventFilter(this);
    }

    m_serialSettingsCard = new QFrame;
    m_serialSettingsCard->setObjectName(QStringLiteral("surfaceCard"));
    auto *settingsLayout = new QVBoxLayout(m_serialSettingsCard);
    auto *settingsTitle = new QLabel(QStringLiteral("通信设置"));
    settingsTitle->setObjectName(QStringLiteral("cardTitle"));

    auto *statusCard = new QFrame;
    statusCard->setObjectName(QStringLiteral("softPanel"));
    auto *statusLayout = new QVBoxLayout(statusCard);
    m_portStatusLabel = new QLabel(QStringLiteral("串口未连接"));
    m_portStatusLabel->setObjectName(QStringLiteral("statusPill"));
    m_parserHintLabel = new QLabel(QStringLiteral("支持自动识别 CSV / 键值 / JSON。"));
    m_parserHintLabel->setWordWrap(true);
    m_localEndpointLabel = new QLabel(QStringLiteral("本地: --"));
    m_remoteEndpointLabel = new QLabel(QStringLiteral("远程: --"));
    m_localEndpointLabel->setWordWrap(true);
    m_remoteEndpointLabel->setWordWrap(true);
    statusLayout->addWidget(m_portStatusLabel);
    statusLayout->addWidget(m_parserHintLabel);
    statusLayout->addWidget(m_localEndpointLabel);
    statusLayout->addWidget(m_remoteEndpointLabel);

    auto *commonGrid = new QGridLayout;
    commonGrid->setColumnStretch(1, 1);
    commonGrid->addWidget(new QLabel(QStringLiteral("传输方式")), 0, 0);
    commonGrid->addWidget(m_transportCombo, 0, 1);
    commonGrid->addWidget(new QLabel(QStringLiteral("解析格式")), 1, 0);
    commonGrid->addWidget(m_parserCombo, 1, 1);
    commonGrid->addWidget(new QLabel(QStringLiteral("发送换行")), 2, 0);
    commonGrid->addWidget(m_lineEndingCombo, 2, 1);

    m_transportSettingsStack = new QStackedWidget;

    auto makeGridPage = [this](const QList<QPair<QString, QWidget *>> &rows) {
        auto *page = new QWidget;
        auto *grid = new QGridLayout(page);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setHorizontalSpacing(14);
        grid->setVerticalSpacing(10);
        grid->setColumnStretch(1, 1);
        int r = 0;
        for (const auto &row : rows) {
            grid->addWidget(new QLabel(row.first), r, 0);
            grid->addWidget(row.second, r, 1);
            ++r;
        }
        return page;
    };

    m_transportSettingsStack->addWidget(makeGridPage({
        {QStringLiteral("串口"), m_portCombo},
        {QStringLiteral("波特率"), m_baudCombo},
        {QStringLiteral("数据位"), m_dataBitsCombo},
        {QStringLiteral("校验位"), m_parityCombo},
        {QStringLiteral("停止位"), m_stopBitsCombo},
        {QStringLiteral("流控"), m_flowControlCombo},
    }));
    m_transportSettingsStack->addWidget(makeGridPage({
        {QStringLiteral("监听地址"), m_tcpServerListenAddressEdit},
        {QStringLiteral("监听端口"), m_tcpServerPortSpin},
    }));
    m_transportSettingsStack->addWidget(makeGridPage({
        {QStringLiteral("目标地址"), m_tcpClientHostEdit},
        {QStringLiteral("目标端口"), m_tcpClientPortSpin},
    }));
    m_transportSettingsStack->addWidget(makeGridPage({
        {QStringLiteral("绑定地址"), m_udpBindAddressEdit},
        {QStringLiteral("绑定端口"), m_udpBindPortSpin},
        {QStringLiteral("目标地址"), m_udpTargetAddressEdit},
        {QStringLiteral("目标端口"), m_udpTargetPortSpin},
    }));

    auto *actionButtons = new QHBoxLayout;
    actionButtons->addWidget(m_refreshButton);
    actionButtons->addWidget(m_transportActionButton);

    settingsLayout->addWidget(settingsTitle);
    settingsLayout->addWidget(statusCard);
    settingsLayout->addLayout(commonGrid);
    settingsLayout->addWidget(m_transportSettingsStack);
    settingsLayout->addLayout(actionButtons);
    settingsLayout->addStretch();

    m_sendEdit = new QTextEdit;
    m_sendEdit->setPlaceholderText(QStringLiteral("输入要发送的指令。\n例如：SET_PID,1.20,0.08,0.02,100"));
    m_sendEdit->setMinimumHeight(180);
    m_serialLog = new QPlainTextEdit;
    m_serialLog->setReadOnly(true);
    m_serialLog->setMaximumBlockCount(kMaximumLogBlocks);
    m_serialLog->setMinimumHeight(500);

    m_hexSendCheck = new QCheckBox(QStringLiteral("HEX 发送"));
    m_appendNewLineCheck = new QCheckBox(QStringLiteral("自动追加换行"));
    m_appendNewLineCheck->setChecked(true);
    m_timestampCheck = new QCheckBox(QStringLiteral("日志显示时间戳"));
    m_timestampCheck->setChecked(true);
    m_clearLogButton = new QPushButton(QStringLiteral("清空日志"));
    m_exportLogButton = new QPushButton(QStringLiteral("导出日志"));
    auto *sendButton = new QPushButton(QStringLiteral("发送数据"));
    auto *snapshotButton = new QPushButton(QStringLiteral("发送快照请求"));
    auto *startButton = new QPushButton(QStringLiteral("发送启动指令"));
    auto *stopButton = new QPushButton(QStringLiteral("发送停止指令"));

    auto *logLayout = new QVBoxLayout;
    auto *logTitle = new QLabel(QStringLiteral("收发日志"));
    logTitle->setObjectName(QStringLiteral("cardTitle"));
    auto *quickActions = new QHBoxLayout;
    quickActions->addWidget(snapshotButton);
    quickActions->addWidget(startButton);
    quickActions->addWidget(stopButton);
    quickActions->addStretch();
    quickActions->addWidget(m_clearLogButton);
    quickActions->addWidget(m_exportLogButton);
    logLayout->addWidget(logTitle);
    logLayout->addWidget(m_serialLog, 1);
    logLayout->addLayout(quickActions);
    m_serialLogContainer = new QWidget;
    m_serialLogContainer->setLayout(logLayout);

    auto *sendLayout = new QVBoxLayout;
    auto *sendTitle = new QLabel(QStringLiteral("发送区"));
    sendTitle->setObjectName(QStringLiteral("cardTitle"));
    auto *sendOptions = new QHBoxLayout;
    sendOptions->addWidget(m_hexSendCheck);
    sendOptions->addWidget(m_appendNewLineCheck);
    sendOptions->addWidget(m_timestampCheck);
    sendOptions->addStretch();
    sendOptions->addWidget(sendButton);
    sendLayout->addWidget(sendTitle);
    sendLayout->addWidget(m_sendEdit);
    sendLayout->addLayout(sendOptions);
    m_serialSendContainer = new QWidget;
    m_serialSendContainer->setLayout(sendLayout);

    auto *bottomRow = new QWidget;
    m_serialBottomLayout = new QBoxLayout(QBoxLayout::LeftToRight, bottomRow);
    m_serialBottomLayout->setContentsMargins(0, 0, 0, 0);
    m_serialBottomLayout->setSpacing(14);
    m_serialBottomLayout->addWidget(m_serialSendContainer, 3);
    m_serialBottomLayout->addWidget(m_serialSettingsCard, 2);

    auto *surface = new QFrame;
    surface->setObjectName(QStringLiteral("surfaceCard"));
    auto *surfaceLayout = new QVBoxLayout(surface);
    surfaceLayout->setContentsMargins(18, 18, 18, 18);
    surfaceLayout->setSpacing(14);
    surfaceLayout->addWidget(m_serialLogContainer, 4);
    surfaceLayout->addWidget(bottomRow, 2);

    pageLayout->addWidget(header);
    pageLayout->addWidget(surface, 1);
    pageLayout->addStretch();

    connect(sendButton, &QPushButton::clicked, this, [this]() {
        const QByteArray payload = buildPayloadFromInput();
        if (payload.isEmpty()) {
            statusBar()->showMessage(QStringLiteral("发送内容为空，已忽略。"), 3000);
            return;
        }
        if (!isTransportConnected()) {
            appendLog(QStringLiteral("当前传输未连接，未发送。"), false, false);
            return;
        }
        if (writeToCurrentTransport(payload)) {
            appendLog(QString::fromUtf8(payload.toHex(' ')), false, false);
        }
    });
    connect(snapshotButton, &QPushButton::clicked, this, [this]() { sendQuickCommand(QStringLiteral("SNAPSHOT")); });
    connect(startButton, &QPushButton::clicked, this, [this]() { sendQuickCommand(QStringLiteral("START")); });
    connect(stopButton, &QPushButton::clicked, this, [this]() { sendQuickCommand(QStringLiteral("STOP")); });

    scrollArea->setWidget(page);
    updateResponsiveLayouts();
    return scrollArea;
}

QWidget *MainWindow::createPidPage()
{
    auto *scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    auto *hero = new QFrame;
    hero->setObjectName(QStringLiteral("heroCard"));
    auto *heroLayout = new QVBoxLayout(hero);
    auto *title = new QLabel(QStringLiteral("PID 调参工作台"));
    title->setObjectName(QStringLiteral("pageTitle"));
    auto *desc = new QLabel(QStringLiteral("页面支持滚轮浏览。先看趋势，再调外环和内环参数。"));
    desc->setObjectName(QStringLiteral("pageSubtitle"));
    desc->setWordWrap(true);
    heroLayout->addWidget(title);
    heroLayout->addWidget(desc);

    auto *dashboard = new QFrame;
    dashboard->setObjectName(QStringLiteral("surfaceCard"));
    auto *dashboardLayout = new QGridLayout(dashboard);
    dashboardLayout->addWidget(createInfoCard(QStringLiteral("目标值"), QStringLiteral("targetCardValue"), &m_targetCardValue), 0, 0);
    dashboardLayout->addWidget(createInfoCard(QStringLiteral("当前值"), QStringLiteral("currentCardValue"), &m_currentCardValue), 0, 1);
    dashboardLayout->addWidget(createInfoCard(QStringLiteral("PID 输出"), QStringLiteral("outputCardValue"), &m_outputCardValue), 0, 2);
    dashboardLayout->addWidget(createInfoCard(QStringLiteral("内环目标"), QStringLiteral("innerTargetCardValue"), &m_innerTargetCardValue), 1, 0);
    dashboardLayout->addWidget(createInfoCard(QStringLiteral("内环当前"), QStringLiteral("innerCurrentCardValue"), &m_innerCurrentCardValue), 1, 1);
    dashboardLayout->addWidget(createInfoCard(QStringLiteral("内环输出"), QStringLiteral("innerOutputCardValue"), &m_innerOutputCardValue), 1, 2);

    auto *chartCard = new QFrame;
    chartCard->setObjectName(QStringLiteral("surfaceCard"));
    auto *chartLayout = new QVBoxLayout(chartCard);
    auto *chartTitle = new QLabel(QStringLiteral("实时趋势"));
    chartTitle->setObjectName(QStringLiteral("cardTitle"));
    auto *chartHint = new QLabel(QStringLiteral("黄线 = 期望值，蓝线 = 当前值，橙色虚线 = PID 输出。"));
    chartHint->setObjectName(QStringLiteral("chartHint"));
    chartHint->setWordWrap(true);
    m_chart = new QChart;
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignBottom);
    m_chart->setBackgroundVisible(false);
    m_chart->setTitle(QStringLiteral("期望 / 当前 / PID 输出"));
    m_targetSeries = new QLineSeries;
    m_currentSeries = new QLineSeries;
    m_outputSeries = new QLineSeries;
    m_targetSeries->setName(QStringLiteral("期望值"));
    m_currentSeries->setName(QStringLiteral("当前值"));
    m_outputSeries->setName(QStringLiteral("PID 输出"));
    m_chart->addSeries(m_targetSeries);
    m_chart->addSeries(m_currentSeries);
    m_chart->addSeries(m_outputSeries);
    m_axisX = new QValueAxis;
    m_axisY = new QValueAxis;
    m_axisX->setLabelFormat("%.1f");
    m_axisY->setLabelFormat("%.2f");
    m_axisX->setTitleText(QStringLiteral("时间 (s)"));
    m_axisY->setTitleText(QStringLiteral("数值"));
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_targetSeries->attachAxis(m_axisX);
    m_targetSeries->attachAxis(m_axisY);
    m_currentSeries->attachAxis(m_axisX);
    m_currentSeries->attachAxis(m_axisY);
    m_outputSeries->attachAxis(m_axisX);
    m_outputSeries->attachAxis(m_axisY);
    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setMinimumHeight(520);
    chartLayout->addWidget(chartTitle);
    chartLayout->addWidget(chartHint);
    chartLayout->addWidget(m_chartView);

    auto *controlsRow = new QWidget;
    auto *controlsLayout = new QHBoxLayout(controlsRow);
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->setSpacing(16);
    auto *loopsColumn = new QWidget;
    auto *loopsLayout = new QVBoxLayout(loopsColumn);
    loopsLayout->setContentsMargins(0, 0, 0, 0);
    loopsLayout->addWidget(createLoopPanel(m_outerLoop, QStringLiteral("外环 PID"), QStringLiteral("OUTER"), true));
    loopsLayout->addWidget(createLoopPanel(m_innerLoop, QStringLiteral("内环 PID"), QStringLiteral("INNER"), true));

    auto *actionCard = new QFrame;
    actionCard->setObjectName(QStringLiteral("surfaceCard"));
    auto *actionLayout = new QVBoxLayout(actionCard);
    auto *actionTitle = new QLabel(QStringLiteral("操作区"));
    actionTitle->setObjectName(QStringLiteral("cardTitle"));
    m_parseStatusLabel = new QLabel(QStringLiteral("等待数据帧"));
    m_streamRateLabel = new QLabel(QStringLiteral("流速: 0 fps"));
    m_lastPacketLabel = new QLabel(QStringLiteral("最近一帧: --"));
    m_lastPacketLabel->setWordWrap(true);
    m_maxPointsSpin = new QSpinBox;
    m_maxPointsSpin->setRange(50, 2000);
    m_maxPointsSpin->setValue(kDefaultMaxPoints);
    m_maxPointsSpin->installEventFilter(this);
    m_pauseChartButton = new QPushButton(QStringLiteral("暂停曲线"));
    m_clearChartButton = new QPushButton(QStringLiteral("清空曲线"));
    m_applyPidButton = new QPushButton(QStringLiteral("下发 PID 参数"));
    m_requestSnapshotButton = new QPushButton(QStringLiteral("请求当前快照"));
    m_toggleSimulationButton = new QPushButton(QStringLiteral("启动仿真"));
    m_toggleSimulationButton->setCheckable(true);
    auto *protocolTip = new QLabel(QStringLiteral("建议设备回传示例：\n"
                                                  "target=100,current=84.2,output=28.5,innerTarget=33.1,innerCurrent=30.4,innerOutput=19.6"));
    protocolTip->setWordWrap(true);
    protocolTip->setObjectName(QStringLiteral("tipLabel"));
    actionLayout->addWidget(actionTitle);
    actionLayout->addWidget(m_parseStatusLabel);
    actionLayout->addWidget(m_streamRateLabel);
    actionLayout->addWidget(m_lastPacketLabel);
    actionLayout->addWidget(new QLabel(QStringLiteral("曲线窗口点数")));
    actionLayout->addWidget(m_maxPointsSpin);
    actionLayout->addWidget(m_applyPidButton);
    actionLayout->addWidget(m_requestSnapshotButton);
    actionLayout->addWidget(m_pauseChartButton);
    actionLayout->addWidget(m_clearChartButton);
    actionLayout->addWidget(m_toggleSimulationButton);
    actionLayout->addStretch();
    actionLayout->addWidget(protocolTip);

    controlsLayout->addWidget(loopsColumn, 2);
    controlsLayout->addWidget(actionCard, 1);

    layout->addWidget(hero);
    layout->addWidget(dashboard);
    layout->addWidget(chartCard);
    layout->addWidget(controlsRow);
    layout->addStretch();
    scrollArea->setWidget(page);
    return scrollArea;
}

void MainWindow::updateSidebarState()
{
    if (!m_sidebarPanel) {
        return;
    }
    const bool collapsed = m_sidebarCollapsed;
    m_sidebarPanel->setMinimumWidth(collapsed ? 88 : 240);
    m_sidebarPanel->setMaximumWidth(collapsed ? 88 : 320);
    if (m_sidebarTitleLabel) m_sidebarTitleLabel->setVisible(!collapsed);
    if (m_sidebarSubtitleLabel) m_sidebarSubtitleLabel->setVisible(!collapsed);
    if (m_sidebarTipCard) m_sidebarTipCard->setVisible(!collapsed);
    if (m_sidebarToggleButton) m_sidebarToggleButton->setText(collapsed ? QStringLiteral("展开") : QStringLiteral("收起"));
    if (m_serialPageButton) m_serialPageButton->setText(collapsed ? QStringLiteral("串") : QStringLiteral("串口助手"));
    if (m_pidPageButton) m_pidPageButton->setText(collapsed ? QStringLiteral("调") : QStringLiteral("PID 调参"));
}

void MainWindow::updateResponsiveLayouts()
{
    if (!m_serialBottomLayout || !m_serialSendContainer || !m_serialSettingsCard || !m_serialLogContainer) {
        return;
    }
    const int availableWidth = m_pages ? m_pages->width() : width();
    const bool stackSerialBottom = availableWidth < 1220;
    m_serialBottomLayout->setDirection(stackSerialBottom ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    m_serialSendContainer->setMinimumWidth(stackSerialBottom ? 0 : 620);
    m_serialSettingsCard->setMinimumWidth(stackSerialBottom ? 0 : 420);
    m_serialLogContainer->setMinimumHeight(stackSerialBottom ? 460 : 560);
}

QFrame *MainWindow::createInfoCard(const QString &title, const QString &valueObjectName, QLabel **valueLabel)
{
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("infoCard"));
    auto *layout = new QVBoxLayout(card);
    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName(QStringLiteral("infoCardTitle"));
    auto *value = new QLabel(QStringLiteral("--"));
    value->setObjectName(valueObjectName);
    value->setProperty("class", QStringLiteral("infoCardValue"));
    auto *caption = new QLabel(QStringLiteral("实时更新"));
    caption->setObjectName(QStringLiteral("infoCardCaption"));
    layout->addWidget(titleLabel);
    layout->addWidget(value);
    layout->addWidget(caption);
    *valueLabel = value;
    return card;
}

QWidget *MainWindow::createLoopPanel(LoopControls &controls, const QString &title, const QString &prefix, bool cascadeLoop)
{
    Q_UNUSED(cascadeLoop);
    controls.prefix = prefix;
    controls.group = new QGroupBox(title);
    controls.group->setObjectName(QStringLiteral("loopGroup"));
    auto *layout = new QGridLayout(controls.group);
    controls.modeLabel = new QLabel(prefix == QStringLiteral("OUTER") ? QStringLiteral("负责给内环提供目标量")
                                                                       : QStringLiteral("负责快速收敛执行量"));
    controls.modeLabel->setObjectName(QStringLiteral("loopModeLabel"));
    controls.kpSlider = new QSlider(Qt::Horizontal);
    controls.kiSlider = new QSlider(Qt::Horizontal);
    controls.kdSlider = new QSlider(Qt::Horizontal);
    controls.kpSpin = new QDoubleSpinBox;
    controls.kiSpin = new QDoubleSpinBox;
    controls.kdSpin = new QDoubleSpinBox;
    controls.setpointSpin = new QDoubleSpinBox;
    controls.currentValueLabel = new QLabel(QStringLiteral("当前值 --"));
    controls.outputValueLabel = new QLabel(QStringLiteral("输出值 --"));
    const QList<QSlider *> sliders{controls.kpSlider, controls.kiSlider, controls.kdSlider};
    for (QSlider *slider : sliders) {
        slider->setRange(0, 5000);
        slider->installEventFilter(this);
    }
    const QList<QDoubleSpinBox *> spins{controls.kpSpin, controls.kiSpin, controls.kdSpin};
    for (QDoubleSpinBox *spin : spins) {
        spin->setRange(0.0, 50.0);
        spin->setDecimals(3);
        spin->setSingleStep(0.01);
        spin->installEventFilter(this);
    }
    controls.setpointSpin->setRange(-99999.0, 99999.0);
    controls.setpointSpin->setDecimals(3);
    controls.setpointSpin->installEventFilter(this);
    controls.kpSpin->setValue(prefix == QStringLiteral("OUTER") ? 1.20 : 0.90);
    controls.kiSpin->setValue(prefix == QStringLiteral("OUTER") ? 0.08 : 0.05);
    controls.kdSpin->setValue(prefix == QStringLiteral("OUTER") ? 0.02 : 0.01);
    controls.setpointSpin->setValue(prefix == QStringLiteral("OUTER") ? 100.0 : 30.0);
    syncSpinToSlider(controls.kpSpin, controls.kpSlider);
    syncSpinToSlider(controls.kiSpin, controls.kiSlider);
    syncSpinToSlider(controls.kdSpin, controls.kdSlider);
    controls.currentValueLabel->setObjectName(QStringLiteral("loopMetric"));
    controls.outputValueLabel->setObjectName(QStringLiteral("loopMetric"));
    int row = 0;
    layout->addWidget(controls.modeLabel, row++, 0, 1, 3);
    layout->addWidget(new QLabel(QStringLiteral("Kp")), row, 0);
    layout->addWidget(controls.kpSlider, row, 1);
    layout->addWidget(controls.kpSpin, row++, 2);
    layout->addWidget(new QLabel(QStringLiteral("Ki")), row, 0);
    layout->addWidget(controls.kiSlider, row, 1);
    layout->addWidget(controls.kiSpin, row++, 2);
    layout->addWidget(new QLabel(QStringLiteral("Kd")), row, 0);
    layout->addWidget(controls.kdSlider, row, 1);
    layout->addWidget(controls.kdSpin, row++, 2);
    layout->addWidget(new QLabel(QStringLiteral("设定值")), row, 0);
    layout->addWidget(controls.setpointSpin, row++, 1, 1, 2);
    layout->addWidget(controls.currentValueLabel, row++, 0, 1, 3);
    layout->addWidget(controls.outputValueLabel, row++, 0, 1, 3);
    return controls.group;
}

void MainWindow::applyTheme()
{
    qApp->setStyleSheet(QStringLiteral(R"(
        QMainWindow { background: #f4f7fb; }
        QWidget { background: transparent; color: #203047; font-family: "Microsoft YaHei UI", "Segoe UI"; font-size: 14px; }
        #sidebar { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #15263f, stop:1 #0f1c30); border-radius: 24px; }
        #brandTitle { color: white; font-size: 26px; font-weight: 700; }
        #brandSubtitle, #sidebarCardBody { color: rgba(235,242,255,0.82); }
        #sidebarCard { background: rgba(255,255,255,0.08); border: 1px solid rgba(255,255,255,0.08); border-radius: 18px; }
        #sidebarCardTitle { color: white; font-weight: 600; }
        QPushButton#navButton { background: transparent; color: #d8e3f7; border: 1px solid rgba(255,255,255,0.1); border-radius: 16px; padding: 14px 16px; text-align: left; font-weight: 600; }
        QPushButton#navButton:checked { background: #36c4a4; color: #0d2331; border: none; }
        QPushButton#sidebarToggle { background: rgba(255,255,255,0.12); color: white; border: 1px solid rgba(255,255,255,0.18); border-radius: 12px; padding: 8px 10px; }
        #heroCard { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #14344d, stop:0.6 #1e5877, stop:1 #2c7da0); border-radius: 24px; }
        #pageTitle { color: white; font-size: 24px; font-weight: 700; }
        #pageSubtitle { color: rgba(255,255,255,0.88); }
        #surfaceCard, #infoCard, QGroupBox#loopGroup { background: white; border: 1px solid #dce6f2; border-radius: 22px; }
        #softPanel { background: #f4f8fc; border: 1px solid #dce6f2; border-radius: 16px; }
        #infoCardTitle, #cardTitle { font-weight: 600; color: #49617a; }
        QLabel#infoCardValue, #infoCardValue { font-size: 24px; font-weight: 700; color: #17324d; }
        #infoCardCaption, #tipLabel, #loopModeLabel { color: #6f8298; }
        QLabel { background: transparent; }
        #chartHint { color: #5d7288; background: #f5f9fd; border: 1px solid #d9e5f1; border-radius: 12px; padding: 10px 12px; }
        QLabel#statusPill { background: #edf7f4; color: #0b7d63; border-radius: 12px; padding: 8px 14px; font-weight: 600; }
        QTextEdit, QPlainTextEdit, QComboBox, QDoubleSpinBox, QSpinBox, QLineEdit { background: #fbfdff; border: 1px solid #cfdceb; border-radius: 14px; padding: 8px 10px; }
        QPushButton { background: #17324d; color: white; border: none; border-radius: 14px; padding: 10px 16px; font-weight: 600; }
        QPushButton:hover { background: #244768; }
        QPushButton:checked { background: #36c4a4; color: #0f2535; }
        QSlider::groove:horizontal { background: #d8e4f0; height: 8px; border-radius: 4px; }
        QSlider::handle:horizontal { background: #36c4a4; width: 18px; margin: -5px 0; border-radius: 9px; }
        QGroupBox#loopGroup { margin-top: 10px; padding-top: 12px; font-weight: 700; color: #17324d; }
        QLabel#loopMetric { background: #f3f8fc; border-radius: 12px; padding: 10px 12px; color: #23415f; }
    )"));
    if (m_targetSeries) m_targetSeries->setPen(QPen(QColor("#ffb703"), 2.2));
    if (m_currentSeries) m_currentSeries->setPen(QPen(QColor("#219ebc"), 2.4));
    if (m_outputSeries) m_outputSeries->setPen(QPen(QColor("#fb8500"), 2.0, Qt::DashLine));
}

