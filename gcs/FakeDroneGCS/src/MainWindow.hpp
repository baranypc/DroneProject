#pragma once

#include "MapBridge.hpp"
#include "MavlinkClient.hpp"

#include <QMainWindow>
#include <QString>

class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QQuickWidget;
class QSpinBox;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void buildInterface();
    void connectSignals();

    void appendLog(const QString &message);

    void updateConnectionLabel();
    void updateControlStates();

    MavlinkClient m_client;
    MapBridge m_mapBridge;

    QQuickWidget *m_mapWidget = nullptr;

    bool m_tcpConnected = false;
    bool m_vehicleConnected = false;
    bool m_armed = false;

    QString m_currentMode =
        QStringLiteral("UNKNOWN");

    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portSpin = nullptr;

    QPushButton *m_connectButton = nullptr;

    QLabel *m_connectionLabel = nullptr;
    QLabel *m_modeLabel = nullptr;
    QLabel *m_armedLabel = nullptr;

    QLabel *m_latitudeLabel = nullptr;
    QLabel *m_longitudeLabel = nullptr;
    QLabel *m_altitudeLabel = nullptr;

    QLabel *m_rollLabel = nullptr;
    QLabel *m_pitchLabel = nullptr;
    QLabel *m_yawLabel = nullptr;

    QLabel *m_localXLabel = nullptr;
    QLabel *m_localYLabel = nullptr;
    QLabel *m_localZLabel = nullptr;

    QLabel *m_gpsFixLabel = nullptr;
    QLabel *m_satelliteLabel = nullptr;

    QLabel *m_batteryLabel = nullptr;
    QLabel *m_groundSpeedLabel = nullptr;
    QLabel *m_climbRateLabel = nullptr;

    QDoubleSpinBox *m_takeoffAltitudeSpin = nullptr;
    QDoubleSpinBox *m_cruiseSpeedSpin = nullptr;

    QPushButton *m_guidedButton = nullptr;
    QPushButton *m_armButton = nullptr;
    QPushButton *m_takeoffButton = nullptr;

    QPushButton *m_cruiseButton = nullptr;
    QPushButton *m_stopButton = nullptr;

    QPushButton *m_landButton = nullptr;
    QPushButton *m_rtlButton = nullptr;

    QPlainTextEdit *m_logEdit = nullptr;
};