#include "MainWindow.hpp"

#include <QDateTime>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickWidget>
#include <QScrollArea>
#include <QSpinBox>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildInterface();
    connectSignals();

    updateConnectionLabel();
    updateControlStates();
}

void MainWindow::buildInterface()
{
    setWindowTitle(
        QStringLiteral("Fake Drone GCS")
        );

    /*
     * Laptop ekranına daha uygun başlangıç boyutu.
     * İçerik sığmazsa scroll bar çıkacak.
     */
    resize(1280, 820);

    setMinimumSize(900, 650);

    setStyleSheet(
        QStringLiteral(
            "QMainWindow {"
            "  background: #171a20;"
            "}"

            "QWidget {"
            "  color: #e8e8e8;"
            "  font-size: 14px;"
            "}"

            "QScrollArea {"
            "  border: none;"
            "  background: #171a20;"
            "}"

            "QScrollArea > QWidget > QWidget {"
            "  background: #171a20;"
            "}"

            "QScrollBar:vertical {"
            "  background: #171a20;"
            "  width: 13px;"
            "  margin: 0;"
            "}"

            "QScrollBar::handle:vertical {"
            "  background: #566174;"
            "  min-height: 35px;"
            "  border-radius: 6px;"
            "}"

            "QScrollBar::add-line:vertical,"
            "QScrollBar::sub-line:vertical {"
            "  height: 0;"
            "}"

            "QScrollBar:horizontal {"
            "  background: #171a20;"
            "  height: 13px;"
            "}"

            "QScrollBar::handle:horizontal {"
            "  background: #566174;"
            "  min-width: 35px;"
            "  border-radius: 6px;"
            "}"

            "QScrollBar::add-line:horizontal,"
            "QScrollBar::sub-line:horizontal {"
            "  width: 0;"
            "}"

            "QGroupBox {"
            "  border: 1px solid #3b414c;"
            "  border-radius: 8px;"
            "  margin-top: 12px;"
            "  padding-top: 12px;"
            "  font-weight: bold;"
            "}"

            "QGroupBox::title {"
            "  subcontrol-origin: margin;"
            "  left: 12px;"
            "  padding: 0 5px;"
            "}"

            "QLineEdit,"
            "QSpinBox,"
            "QDoubleSpinBox {"
            "  background: #262b34;"
            "  border: 1px solid #4c5564;"
            "  border-radius: 5px;"
            "  padding: 6px;"
            "}"

            "QPushButton {"
            "  background: #303744;"
            "  border: 1px solid #566174;"
            "  border-radius: 6px;"
            "  padding: 9px 14px;"
            "}"

            "QPushButton:hover {"
            "  background: #3c4657;"
            "}"

            "QPushButton:pressed {"
            "  background: #252b35;"
            "}"

            "QPushButton:disabled {"
            "  color: #777;"
            "  background: #22262d;"
            "}"

            "QPlainTextEdit {"
            "  background: #101216;"
            "  border: 1px solid #3b414c;"
            "  font-family: Menlo, monospace;"
            "}"
            )
        );

    /*
     * Ana pencerenin merkezine scroll area koyuyoruz.
     */
    auto *scrollArea =
        new QScrollArea(this);

    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    /*
     * Asıl arayüz içeriği bu widget içinde.
     */
    auto *contentWidget =
        new QWidget(scrollArea);

    contentWidget->setMinimumWidth(880);

    auto *rootLayout =
        new QVBoxLayout(contentWidget);

    rootLayout->setContentsMargins(
        14,
        14,
        14,
        14
        );

    rootLayout->setSpacing(12);

    rootLayout->setSizeConstraint(
        QLayout::SetMinimumSize
        );

    /*
     * TCP bağlantısı.
     */
    auto *connectionGroup =
        new QGroupBox(
            QStringLiteral("TCP Bağlantısı"),
            contentWidget
            );

    auto *connectionLayout =
        new QHBoxLayout(connectionGroup);

    connectionLayout->addWidget(
        new QLabel(
            QStringLiteral("Host:"),
            connectionGroup
            )
        );

    m_hostEdit =
        new QLineEdit(
            QStringLiteral("127.0.0.1"),
            connectionGroup
            );

    m_hostEdit->setMinimumWidth(220);

    connectionLayout->addWidget(
        m_hostEdit,
        1
        );

    connectionLayout->addWidget(
        new QLabel(
            QStringLiteral("Port:"),
            connectionGroup
            )
        );

    m_portSpin =
        new QSpinBox(connectionGroup);

    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(5770);
    m_portSpin->setMinimumWidth(90);

    connectionLayout->addWidget(
        m_portSpin
        );

    m_connectButton =
        new QPushButton(
            QStringLiteral("Bağlan"),
            connectionGroup
            );

    connectionLayout->addWidget(
        m_connectButton
        );

    m_connectionLabel =
        new QLabel(
            QStringLiteral("Bağlı değil"),
            connectionGroup
            );

    m_connectionLabel->setMinimumWidth(210);

    connectionLayout->addWidget(
        m_connectionLabel
        );

    connectionLayout->addStretch();

    rootLayout->addWidget(
        connectionGroup
        );

    /*
     * Telemetri.
     */
    auto *telemetryGroup =
        new QGroupBox(
            QStringLiteral("Drone Telemetrisi"),
            contentWidget
            );

    auto *telemetryLayout =
        new QGridLayout(telemetryGroup);

    telemetryLayout->setHorizontalSpacing(20);
    telemetryLayout->setVerticalSpacing(6);

    telemetryLayout->setColumnStretch(1, 1);
    telemetryLayout->setColumnStretch(3, 1);

    const auto createValueLabel =
        [telemetryGroup](
            const QString &initialValue
            ) {
            auto *label =
                new QLabel(
                    initialValue,
                    telemetryGroup
                    );

            label->setMinimumWidth(125);

            label->setStyleSheet(
                QStringLiteral(
                    "font-weight: bold;"
                    "color: #69b9ff;"
                    )
                );

            return label;
        };

    m_modeLabel =
        createValueLabel(
            QStringLiteral("UNKNOWN")
            );

    m_armedLabel =
        createValueLabel(
            QStringLiteral("DISARMED")
            );

    m_latitudeLabel =
        createValueLabel(
            QStringLiteral("0.0000000")
            );

    m_longitudeLabel =
        createValueLabel(
            QStringLiteral("0.0000000")
            );

    m_altitudeLabel =
        createValueLabel(
            QStringLiteral("0.0 m")
            );

    m_rollLabel =
        createValueLabel(
            QStringLiteral("0.0°")
            );

    m_pitchLabel =
        createValueLabel(
            QStringLiteral("0.0°")
            );

    m_yawLabel =
        createValueLabel(
            QStringLiteral("0.0°")
            );

    m_localXLabel =
        createValueLabel(
            QStringLiteral("0.0 m")
            );

    m_localYLabel =
        createValueLabel(
            QStringLiteral("0.0 m")
            );

    m_localZLabel =
        createValueLabel(
            QStringLiteral("0.0 m")
            );

    m_gpsFixLabel =
        createValueLabel(
            QStringLiteral("0")
            );

    m_satelliteLabel =
        createValueLabel(
            QStringLiteral("0")
            );

    m_batteryLabel =
        createValueLabel(
            QStringLiteral("--")
            );

    m_groundSpeedLabel =
        createValueLabel(
            QStringLiteral("0.0 m/s")
            );

    m_climbRateLabel =
        createValueLabel(
            QStringLiteral("0.0 m/s")
            );

    int row = 0;

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Mode:")),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_modeLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Armed:")),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_armedLabel,
        row,
        3
        );

    ++row;

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Latitude:")),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_latitudeLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Longitude:")),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_longitudeLabel,
        row,
        3
        );

    ++row;

    telemetryLayout->addWidget(
        new QLabel(
            QStringLiteral("Relative altitude:")
            ),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_altitudeLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(
            QStringLiteral("Ground speed:")
            ),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_groundSpeedLabel,
        row,
        3
        );

    ++row;

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Roll:")),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_rollLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Pitch:")),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_pitchLabel,
        row,
        3
        );

    ++row;

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Yaw:")),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_yawLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(
            QStringLiteral("Climb rate:")
            ),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_climbRateLabel,
        row,
        3
        );

    ++row;

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Local X:")),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_localXLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Local Y:")),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_localYLabel,
        row,
        3
        );

    ++row;

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Local Z:")),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_localZLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("GPS Fix:")),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_gpsFixLabel,
        row,
        3
        );

    ++row;

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Satellites:")),
        row,
        0
        );

    telemetryLayout->addWidget(
        m_satelliteLabel,
        row,
        1
        );

    telemetryLayout->addWidget(
        new QLabel(QStringLiteral("Battery:")),
        row,
        2
        );

    telemetryLayout->addWidget(
        m_batteryLabel,
        row,
        3
        );

    rootLayout->addWidget(
        telemetryGroup
        );

    /*
     * QML harita.
     */
    auto *mapGroup =
        new QGroupBox(
            QStringLiteral("Drone Haritası"),
            contentWidget
            );

    auto *mapLayout =
        new QVBoxLayout(mapGroup);

    m_mapWidget =
        new QQuickWidget(mapGroup);

    m_mapWidget->setResizeMode(
        QQuickWidget::SizeRootObjectToView
        );

    m_mapWidget->setMinimumHeight(400);

    m_mapWidget
        ->rootContext()
        ->setContextProperty(
            QStringLiteral("mapBridge"),
            &m_mapBridge
            );

    m_mapWidget->setSource(
        QUrl(
            QStringLiteral(
                "qrc:/qml/DroneMap.qml"
                )
            )
        );

    connect(
        m_mapWidget,
        &QQuickWidget::statusChanged,
        this,
        [this](
            const QQuickWidget::Status status
            ) {
            if (status !=
                QQuickWidget::Error) {

                return;
            }

            const auto errors =
                m_mapWidget->errors();

            for (const QQmlError &error : errors) {
                appendLog(
                    QStringLiteral(
                        "QML HATA: %1"
                        )
                        .arg(
                            error.toString()
                            )
                    );
            }
        }
        );

    mapLayout->addWidget(
        m_mapWidget
        );

    rootLayout->addWidget(
        mapGroup
        );

    /*
     * Uçuş kontrolleri.
     */
    auto *controlGroup =
        new QGroupBox(
            QStringLiteral("Uçuş Kontrolleri"),
            contentWidget
            );

    auto *controlLayout =
        new QGridLayout(controlGroup);

    controlLayout->setHorizontalSpacing(12);
    controlLayout->setVerticalSpacing(10);

    m_takeoffAltitudeSpin =
        new QDoubleSpinBox(controlGroup);

    m_takeoffAltitudeSpin->setRange(
        1.0,
        100.0
        );

    m_takeoffAltitudeSpin->setDecimals(1);
    m_takeoffAltitudeSpin->setValue(10.0);

    m_takeoffAltitudeSpin->setSuffix(
        QStringLiteral(" m")
        );

    m_cruiseSpeedSpin =
        new QDoubleSpinBox(controlGroup);

    m_cruiseSpeedSpin->setRange(
        0.1,
        10.0
        );

    m_cruiseSpeedSpin->setDecimals(1);
    m_cruiseSpeedSpin->setValue(3.0);

    m_cruiseSpeedSpin->setSuffix(
        QStringLiteral(" m/s")
        );

    m_guidedButton =
        new QPushButton(
            QStringLiteral("GUIDED"),
            controlGroup
            );

    m_armButton =
        new QPushButton(
            QStringLiteral("ARM"),
            controlGroup
            );

    m_takeoffButton =
        new QPushButton(
            QStringLiteral("TAKEOFF"),
            controlGroup
            );

    m_cruiseButton =
        new QPushButton(
            QStringLiteral("CRUISE İLERİ"),
            controlGroup
            );

    m_stopButton =
        new QPushButton(
            QStringLiteral("STOP / HOVER"),
            controlGroup
            );

    m_landButton =
        new QPushButton(
            QStringLiteral("LAND"),
            controlGroup
            );

    m_rtlButton =
        new QPushButton(
            QStringLiteral("RTL"),
            controlGroup
            );

    controlLayout->addWidget(
        new QLabel(
            QStringLiteral("Takeoff irtifası:")
            ),
        0,
        0
        );

    controlLayout->addWidget(
        m_takeoffAltitudeSpin,
        0,
        1
        );

    controlLayout->addWidget(
        new QLabel(
            QStringLiteral("Cruise hızı:")
            ),
        0,
        2
        );

    controlLayout->addWidget(
        m_cruiseSpeedSpin,
        0,
        3
        );

    controlLayout->addWidget(
        m_guidedButton,
        1,
        0
        );

    controlLayout->addWidget(
        m_armButton,
        1,
        1
        );

    controlLayout->addWidget(
        m_takeoffButton,
        1,
        2
        );

    controlLayout->addWidget(
        m_cruiseButton,
        1,
        3
        );

    controlLayout->addWidget(
        m_stopButton,
        2,
        0,
        1,
        2
        );

    controlLayout->addWidget(
        m_rtlButton,
        2,
        2
        );

    controlLayout->addWidget(
        m_landButton,
        2,
        3
        );

    for (int column = 0; column < 4; ++column) {
        controlLayout->setColumnStretch(
            column,
            1
            );
    }

    rootLayout->addWidget(
        controlGroup
        );

    /*
     * Log.
     */
    auto *logGroup =
        new QGroupBox(
            QStringLiteral(
                "MAVLink / ArduPilot Log"
                ),
            contentWidget
            );

    auto *logLayout =
        new QVBoxLayout(logGroup);

    m_logEdit =
        new QPlainTextEdit(logGroup);

    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumBlockCount(1000);
    m_logEdit->setMinimumHeight(180);

    logLayout->addWidget(
        m_logEdit
        );

    rootLayout->addWidget(
        logGroup
        );

    scrollArea->setWidget(
        contentWidget
        );

    setCentralWidget(
        scrollArea
        );
}

void MainWindow::connectSignals()
{
    connect(
        m_connectButton,
        &QPushButton::clicked,
        this,
        [this]() {
            if (m_tcpConnected) {
                m_client.disconnectFromSimulator();
                return;
            }

            m_client.connectToSimulator(
                m_hostEdit->text().trimmed(),
                static_cast<quint16>(
                    m_portSpin->value()
                    )
                );
        }
        );

    connect(
        m_guidedButton,
        &QPushButton::clicked,
        &m_client,
        &MavlinkClient::setGuidedMode
        );

    connect(
        m_armButton,
        &QPushButton::clicked,
        &m_client,
        &MavlinkClient::arm
        );

    connect(
        m_takeoffButton,
        &QPushButton::clicked,
        this,
        [this]() {
            m_client.takeoff(
                m_takeoffAltitudeSpin->value()
                );
        }
        );

    connect(
        m_cruiseButton,
        &QPushButton::clicked,
        this,
        [this]() {
            m_client.startCruise(
                m_cruiseSpeedSpin->value()
                );
        }
        );

    connect(
        m_stopButton,
        &QPushButton::clicked,
        &m_client,
        &MavlinkClient::stopCruise
        );

    connect(
        m_landButton,
        &QPushButton::clicked,
        &m_client,
        &MavlinkClient::land
        );

    connect(
        m_rtlButton,
        &QPushButton::clicked,
        &m_client,
        &MavlinkClient::rtl
        );

    connect(
        &m_client,
        &MavlinkClient::tcpConnectionChanged,
        this,
        [this](const bool connected) {
            m_tcpConnected = connected;

            m_connectButton->setText(
                connected
                    ? QStringLiteral(
                          "Bağlantıyı Kes"
                          )
                    : QStringLiteral(
                          "Bağlan"
                          )
                );

            m_hostEdit->setEnabled(
                !connected
                );

            m_portSpin->setEnabled(
                !connected
                );

            updateConnectionLabel();
            updateControlStates();
        }
        );

    connect(
        &m_client,
        &MavlinkClient::vehicleConnectionChanged,
        this,
        [this](const bool connected) {
            m_vehicleConnected = connected;

            if (!connected) {
                m_currentMode =
                    QStringLiteral("UNKNOWN");

                m_armed = false;

                m_mapBridge.reset();

                m_modeLabel->setText(
                    m_currentMode
                    );

                m_armedLabel->setText(
                    QStringLiteral("DISARMED")
                    );

                m_armedLabel->setStyleSheet(
                    QStringLiteral(
                        "font-weight: bold;"
                        "color: #62df88;"
                        )
                    );
            }

            updateConnectionLabel();
            updateControlStates();
        }
        );

    connect(
        &m_client,
        &MavlinkClient::vehicleStateChanged,
        this,
        [this](
            const QString &modeName,
            const bool armed,
            const int systemStatus
            ) {
            Q_UNUSED(systemStatus);

            const bool modeChanged =
                m_currentMode != modeName;

            const bool armedChanged =
                m_armed != armed;

            m_currentMode = modeName;
            m_armed = armed;

            m_modeLabel->setText(
                modeName
                );

            m_armedLabel->setText(
                armed
                    ? QStringLiteral("ARMED")
                    : QStringLiteral("DISARMED")
                );

            m_armedLabel->setStyleSheet(
                armed
                    ? QStringLiteral(
                          "font-weight: bold;"
                          "color: #ff6767;"
                          )
                    : QStringLiteral(
                          "font-weight: bold;"
                          "color: #62df88;"
                          )
                );

            /*
             * Her heartbeat'te aynı satırı basmak yerine
             * yalnızca mode veya armed değişince logla.
             */
            if (modeChanged || armedChanged) {
                appendLog(
                    QStringLiteral(
                        "Durum değişti: mode=%1 armed=%2"
                        )
                        .arg(modeName)
                        .arg(
                            armed
                                ? QStringLiteral("true")
                                : QStringLiteral("false")
                            )
                    );
            }

            updateControlStates();
        }
        );

    connect(
        &m_client,
        &MavlinkClient::positionChanged,
        this,
        [this](
            const double latitude,
            const double longitude,
            const double altitude
            ) {
            m_mapBridge.updatePosition(
                latitude,
                longitude,
                altitude
                );

            m_latitudeLabel->setText(
                QString::number(
                    latitude,
                    'f',
                    7
                    )
                );

            m_longitudeLabel->setText(
                QString::number(
                    longitude,
                    'f',
                    7
                    )
                );

            m_altitudeLabel->setText(
                QStringLiteral("%1 m")
                    .arg(
                        altitude,
                        0,
                        'f',
                        2
                        )
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::attitudeChanged,
        this,
        [this](
            const double roll,
            const double pitch,
            const double yaw
            ) {
            m_mapBridge.updateHeading(
                yaw
                );

            m_rollLabel->setText(
                QStringLiteral("%1°")
                    .arg(
                        roll,
                        0,
                        'f',
                        1
                        )
                );

            m_pitchLabel->setText(
                QStringLiteral("%1°")
                    .arg(
                        pitch,
                        0,
                        'f',
                        1
                        )
                );

            m_yawLabel->setText(
                QStringLiteral("%1°")
                    .arg(
                        yaw,
                        0,
                        'f',
                        1
                        )
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::localPositionChanged,
        this,
        [this](
            const double x,
            const double y,
            const double z
            ) {
            m_localXLabel->setText(
                QStringLiteral("%1 m")
                    .arg(
                        x,
                        0,
                        'f',
                        2
                        )
                );

            m_localYLabel->setText(
                QStringLiteral("%1 m")
                    .arg(
                        y,
                        0,
                        'f',
                        2
                        )
                );

            m_localZLabel->setText(
                QStringLiteral("%1 m")
                    .arg(
                        z,
                        0,
                        'f',
                        2
                        )
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::gpsChanged,
        this,
        [this](
            const int fixType,
            const int satelliteCount
            ) {
            m_gpsFixLabel->setText(
                QString::number(
                    fixType
                    )
                );

            m_satelliteLabel->setText(
                QString::number(
                    satelliteCount
                    )
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::batteryChanged,
        this,
        [this](
            const double voltage,
            const double current,
            const int remainingPercent
            ) {
            const QString currentText =
                current < 0.0
                    ? QStringLiteral("--")
                    : QStringLiteral("%1 A")
                          .arg(
                              current,
                              0,
                              'f',
                              1
                              );

            /*
             * Bazı SITL konfigürasyonlarında batarya
             * yüzdesi güvenilir gelmeyebilir.
             */
            const QString remainingText =
                remainingPercent < 0
                    ? QStringLiteral("--")
                    : QStringLiteral("%1%")
                          .arg(remainingPercent);

            m_batteryLabel->setText(
                QStringLiteral(
                    "%1 V | %2 | %3"
                    )
                    .arg(
                        voltage,
                        0,
                        'f',
                        1
                        )
                    .arg(currentText)
                    .arg(remainingText)
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::motionChanged,
        this,
        [this](
            const double groundSpeed,
            const double heading,
            const double climbRate
            ) {
            Q_UNUSED(heading);

            m_groundSpeedLabel->setText(
                QStringLiteral("%1 m/s")
                    .arg(
                        groundSpeed,
                        0,
                        'f',
                        2
                        )
                );

            m_climbRateLabel->setText(
                QStringLiteral("%1 m/s")
                    .arg(
                        climbRate,
                        0,
                        'f',
                        2
                        )
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::commandAcknowledged,
        this,
        [this](
            const int command,
            const int result,
            const QString &resultName
            ) {
            appendLog(
                QStringLiteral(
                    "COMMAND_ACK command=%1 "
                    "result=%2 %3"
                    )
                    .arg(command)
                    .arg(result)
                    .arg(resultName)
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::statusTextReceived,
        this,
        [this](const QString &text) {
            appendLog(
                QStringLiteral(
                    "AUTOPILOT: %1"
                    )
                    .arg(text)
                );
        }
        );

    connect(
        &m_client,
        &MavlinkClient::logMessage,
        this,
        &MainWindow::appendLog
        );

    connect(
        &m_client,
        &MavlinkClient::errorOccurred,
        this,
        [this](const QString &message) {
            appendLog(
                QStringLiteral(
                    "HATA: %1"
                    )
                    .arg(message)
                );
        }
        );
}

void MainWindow::appendLog(
    const QString &message
    )
{
    const QString timestamp =
        QDateTime::currentDateTime()
            .toString(
                QStringLiteral("HH:mm:ss")
                );

    m_logEdit->appendPlainText(
        QStringLiteral("[%1] %2")
            .arg(timestamp)
            .arg(message)
        );
}

void MainWindow::updateConnectionLabel()
{
    if (m_vehicleConnected) {
        m_connectionLabel->setText(
            QStringLiteral("DRONE BAĞLI")
            );

        m_connectionLabel->setStyleSheet(
            QStringLiteral(
                "font-weight: bold;"
                "color: #62df88;"
                )
            );

        return;
    }

    if (m_tcpConnected) {
        m_connectionLabel->setText(
            QStringLiteral(
                "TCP bağlı / HEARTBEAT bekleniyor"
                )
            );

        m_connectionLabel->setStyleSheet(
            QStringLiteral(
                "font-weight: bold;"
                "color: #ffd166;"
                )
            );

        return;
    }

    m_connectionLabel->setText(
        QStringLiteral("BAĞLI DEĞİL")
        );

    m_connectionLabel->setStyleSheet(
        QStringLiteral(
            "font-weight: bold;"
            "color: #ff6767;"
            )
        );
}

void MainWindow::updateControlStates()
{
    const bool guided =
        m_currentMode ==
        QStringLiteral("GUIDED");

    m_guidedButton->setEnabled(
        m_vehicleConnected &&
        !guided
        );

    m_armButton->setEnabled(
        m_vehicleConnected &&
        !m_armed
        );

    m_takeoffButton->setEnabled(
        m_vehicleConnected &&
        m_armed &&
        guided
        );

    m_cruiseButton->setEnabled(
        m_vehicleConnected &&
        m_armed &&
        guided
        );

    m_stopButton->setEnabled(
        m_vehicleConnected &&
        m_armed &&
        guided
        );

    m_landButton->setEnabled(
        m_vehicleConnected &&
        m_armed
        );

    m_rtlButton->setEnabled(
        m_vehicleConnected &&
        m_armed
        );
}