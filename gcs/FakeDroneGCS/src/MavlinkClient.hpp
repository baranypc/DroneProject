#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTimer>

#include <cstdint>

extern "C" {
#include <ardupilotmega/mavlink.h>
}

class MavlinkClient final : public QObject
{
    Q_OBJECT

public:
    explicit MavlinkClient(QObject *parent = nullptr);

    bool isTcpConnected() const noexcept;
    bool hasVehicle() const noexcept;

public slots:
    void connectToSimulator(
        const QString &host,
        quint16 port
    );

    void disconnectFromSimulator();

    void setGuidedMode();
    void arm();
    void disarm();

    void takeoff(double altitudeMetres);

    void startCruise(double forwardSpeedMps);
    void stopCruise();

    void land();
    void rtl();

signals:
    void tcpConnectionChanged(bool connected);
    void vehicleConnectionChanged(bool connected);

    void vehicleStateChanged(
        const QString &modeName,
        bool armed,
        int systemStatus
    );

    void positionChanged(
        double latitude,
        double longitude,
        double relativeAltitudeMetres
    );

    void attitudeChanged(
        double rollDegrees,
        double pitchDegrees,
        double yawDegrees
    );

    void localPositionChanged(
        double x,
        double y,
        double z
    );

    void gpsChanged(
        int fixType,
        int satelliteCount
    );

    void batteryChanged(
        double voltage,
        double current,
        int remainingPercent
    );

    void motionChanged(
        double groundSpeed,
        double heading,
        double climbRate
    );

    void commandAcknowledged(
        int command,
        int result,
        const QString &resultName
    );

    void statusTextReceived(const QString &text);
    void logMessage(const QString &message);
    void errorOccurred(const QString &message);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();

    void onSocketError(
        QAbstractSocket::SocketError socketError
    );

    void sendGcsHeartbeat();
    void sendVelocitySetpoint();
    void checkHeartbeatTimeout();

private:
    bool sendMessage(
        const mavlink_message_t &message
    );

    bool sendCommandLong(
        std::uint16_t command,
        float param1 = 0.0F,
        float param2 = 0.0F,
        float param3 = 0.0F,
        float param4 = 0.0F,
        float param5 = 0.0F,
        float param6 = 0.0F,
        float param7 = 0.0F
    );

    void handleMessage(
        const mavlink_message_t &message
    );

    static QString copterModeName(
        std::uint32_t customMode
    );

    static QString commandResultName(
        std::uint8_t result
    );

    static constexpr std::uint8_t GcsSystemId = 255;

    static constexpr std::uint8_t GcsComponentId =
        MAV_COMP_ID_MISSIONPLANNER;

    static constexpr std::uint32_t GuidedMode = 4;

    static constexpr std::uint16_t VelocityOnlyMask =
        3527;

    QTcpSocket m_socket;

    mavlink_message_t m_receivedMessage {};
    mavlink_status_t m_parserStatus {};

    std::uint8_t m_targetSystemId = 0;
    std::uint8_t m_targetComponentId = 0;

    std::uint32_t m_customMode = 0;
    bool m_armed = false;

    bool m_vehicleConnected = false;

    float m_commandedVx = 0.0F;
    float m_commandedVy = 0.0F;
    float m_commandedVz = 0.0F;

    QTimer m_gcsHeartbeatTimer;
    QTimer m_velocityTimer;
    QTimer m_linkCheckTimer;

    QElapsedTimer m_applicationClock;
    QElapsedTimer m_lastVehicleHeartbeat;
};
