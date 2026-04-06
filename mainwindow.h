#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QElapsedTimer>
#include <QMainWindow>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QPointer>
#include <QSerialPort>
#include <QTimer>

#include <limits>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QCheckBox;
class QBoxLayout;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QGridLayout;
class QGroupBox;
class QLabel;
class QLCDNumber;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QTabWidget;
class QTextEdit;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

    enum class ParserMode {
        Auto,
        Csv,
        KeyValue,
        Json
    };

    enum class TransportMode {
        Serial,
        TcpServer,
        TcpClient,
        Udp
    };

    struct TelemetryData {
        bool valid = false;
        double timestampMs = std::numeric_limits<double>::quiet_NaN();
        double target = std::numeric_limits<double>::quiet_NaN();
        double current = std::numeric_limits<double>::quiet_NaN();
        double output = std::numeric_limits<double>::quiet_NaN();
        double innerTarget = std::numeric_limits<double>::quiet_NaN();
        double innerCurrent = std::numeric_limits<double>::quiet_NaN();
        double innerOutput = std::numeric_limits<double>::quiet_NaN();
        QString rawLine;
    };

    struct LoopControls {
        QString prefix;
        QGroupBox *group = nullptr;
        QLabel *modeLabel = nullptr;
        QSlider *kpSlider = nullptr;
        QSlider *kiSlider = nullptr;
        QSlider *kdSlider = nullptr;
        QDoubleSpinBox *kpSpin = nullptr;
        QDoubleSpinBox *kiSpin = nullptr;
        QDoubleSpinBox *kdSpin = nullptr;
        QDoubleSpinBox *setpointSpin = nullptr;
        QLabel *currentValueLabel = nullptr;
        QLabel *outputValueLabel = nullptr;
    };

    void buildUi();
    QWidget *createSidebar();
    QWidget *createSerialPage();
    QWidget *createPidPage();
    void updateSidebarState();
    void updateResponsiveLayouts();
    void setTransportMode(TransportMode mode);
    TransportMode currentTransportMode() const;
    bool isTransportConnected() const;
    void closeCurrentTransport();
    bool writeToCurrentTransport(const QByteArray &payload);
    void appendIncomingData(const QByteArray &data);
    void updateTransportStatus();
    void handleSocketReadyRead();
    void handleUdpReadyRead();
    void startTcpServer();
    void startTcpClient();
    void startUdpBinding();
    void stopTcpServer();
    void stopTcpClient();
    void stopUdp();
    QFrame *createInfoCard(const QString &title, const QString &valueObjectName, QLabel **valueLabel);
    QWidget *createLoopPanel(LoopControls &controls,
                             const QString &title,
                             const QString &prefix,
                             bool cascadeLoop);
    void wireSignals();
    void applyTheme();
    void refreshSerialPorts();
    void setSerialConnected(bool connected);
    void appendLog(const QString &text, bool incoming, bool parsed = false);
    QByteArray buildPayloadFromInput() const;
    QByteArray normalizeLineEnding(const QByteArray &data) const;
    QString formatTimestamp() const;
    void handleSerialReadyRead();
    void parseIncomingBuffer();
    ParserMode currentParserMode() const;
    void handleIncomingLine(const QString &line);
    TelemetryData parseLine(const QString &line) const;
    TelemetryData parseCsvLine(const QString &line) const;
    TelemetryData parseKeyValueLine(const QString &line) const;
    TelemetryData parseJsonLine(const QString &line) const;
    void consumeTelemetry(const TelemetryData &data);
    void updateDashboard(const TelemetryData &data);
    void appendSeriesPoint(QLineSeries *series, double x, double y);
    void trimSeries(QLineSeries *series, int maxPoints);
    void updateChartAxes();
    void syncSliderToSpin(QSlider *slider, QDoubleSpinBox *spin);
    void syncSpinToSlider(QDoubleSpinBox *spin, QSlider *slider);
    void updateLoopSummary(const LoopControls &controls, double current, double output);
    void sendPidParameters();
    void sendQuickCommand(const QString &command);
    QString buildPidCommand() const;
    void setSimulationRunning(bool enabled);
    void generateSimulationSample();
    static int doubleToSlider(double value);
    static double sliderToDouble(int value);
    static bool isFinite(double value);

    Ui::MainWindow *ui;
    QSerialPort *m_serial = nullptr;
    QTcpServer *m_tcpServer = nullptr;
    QTcpSocket *m_tcpServerClient = nullptr;
    QTcpSocket *m_tcpClient = nullptr;
    QUdpSocket *m_udpSocket = nullptr;
    QByteArray m_serialBuffer;
    QTimer *m_simulationTimer = nullptr;
    QElapsedTimer m_plotClock;

    QStackedWidget *m_pages = nullptr;
    QFrame *m_sidebarPanel = nullptr;
    QLabel *m_sidebarTitleLabel = nullptr;
    QLabel *m_sidebarSubtitleLabel = nullptr;
    QFrame *m_sidebarTipCard = nullptr;
    QPushButton *m_sidebarToggleButton = nullptr;
    QPushButton *m_serialPageButton = nullptr;
    QPushButton *m_pidPageButton = nullptr;

    QComboBox *m_transportCombo = nullptr;
    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QComboBox *m_dataBitsCombo = nullptr;
    QComboBox *m_parityCombo = nullptr;
    QComboBox *m_stopBitsCombo = nullptr;
    QComboBox *m_flowControlCombo = nullptr;
    QComboBox *m_parserCombo = nullptr;
    QComboBox *m_lineEndingCombo = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QPushButton *m_openPortButton = nullptr;
    QPushButton *m_clearLogButton = nullptr;
    QPushButton *m_exportLogButton = nullptr;
    QCheckBox *m_hexSendCheck = nullptr;
    QCheckBox *m_appendNewLineCheck = nullptr;
    QCheckBox *m_timestampCheck = nullptr;
    QWidget *m_serialLogContainer = nullptr;
    QWidget *m_serialSendContainer = nullptr;
    QFrame *m_serialSettingsCard = nullptr;
    QBoxLayout *m_serialBottomLayout = nullptr;
    QStackedWidget *m_transportSettingsStack = nullptr;
    QPlainTextEdit *m_serialLog = nullptr;
    QTextEdit *m_sendEdit = nullptr;
    QLabel *m_portStatusLabel = nullptr;
    QLabel *m_parserHintLabel = nullptr;
    QLabel *m_localEndpointLabel = nullptr;
    QLabel *m_remoteEndpointLabel = nullptr;
    QLineEdit *m_tcpServerListenAddressEdit = nullptr;
    QSpinBox *m_tcpServerPortSpin = nullptr;
    QLineEdit *m_tcpClientHostEdit = nullptr;
    QSpinBox *m_tcpClientPortSpin = nullptr;
    QLineEdit *m_udpBindAddressEdit = nullptr;
    QSpinBox *m_udpBindPortSpin = nullptr;
    QLineEdit *m_udpTargetAddressEdit = nullptr;
    QSpinBox *m_udpTargetPortSpin = nullptr;
    QPushButton *m_transportActionButton = nullptr;

    LoopControls m_outerLoop;
    LoopControls m_innerLoop;

    QLabel *m_parseStatusLabel = nullptr;
    QLabel *m_streamRateLabel = nullptr;
    QLabel *m_targetCardValue = nullptr;
    QLabel *m_currentCardValue = nullptr;
    QLabel *m_outputCardValue = nullptr;
    QLabel *m_innerTargetCardValue = nullptr;
    QLabel *m_innerCurrentCardValue = nullptr;
    QLabel *m_innerOutputCardValue = nullptr;
    QLabel *m_lastPacketLabel = nullptr;

    QChartView *m_chartView = nullptr;
    QChart *m_chart = nullptr;
    QLineSeries *m_targetSeries = nullptr;
    QLineSeries *m_currentSeries = nullptr;
    QLineSeries *m_outputSeries = nullptr;
    QValueAxis *m_axisX = nullptr;
    QValueAxis *m_axisY = nullptr;
    QSpinBox *m_maxPointsSpin = nullptr;
    QPushButton *m_pauseChartButton = nullptr;
    QPushButton *m_clearChartButton = nullptr;
    QPushButton *m_applyPidButton = nullptr;
    QPushButton *m_requestSnapshotButton = nullptr;
    QPushButton *m_toggleSimulationButton = nullptr;

    bool m_chartPaused = false;
    bool m_simulationRunning = false;
    double m_simulatedOuterState = 15.0;
    double m_simulatedInnerState = 8.0;
    double m_outerIntegral = 0.0;
    double m_innerIntegral = 0.0;
    double m_outerPrevError = 0.0;
    double m_innerPrevError = 0.0;
    double m_lastTimestampMs = 0.0;
    int m_parsedFrames = 0;
    bool m_sidebarCollapsed = false;
};
#endif // MAINWINDOW_H
