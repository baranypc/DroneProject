#include "MavlinkClient.hpp"

#include <QByteArray>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <cstring>

MavlinkClient::MavlinkClient(QObject *parent)
    : QObject(parent)
{
    m_applicationClock.start();

    m_gcsHeartbeatTimer.setInterval(1000);

    m_velocityTimer.setInterval(200);

    m_linkCheckTimer.setInterval(500);

    connect(
        &m_socket,
        &QTcpSocket::connected,
        this,
        &MavlinkClient::onConnected
    );

    connect(
        &m_socket,
        &QTcpSocket::disconnected,
        this,
        &MavlinkClient::onDisconnected
    );

    connect(
        &m_socket,
        &QTcpSocket::readyRead,
        this,
        &MavlinkClient::onReadyRead
    );

    connect(
        &m_socket,
        &QAbstractSocket::errorOccurred,
        this,
        &MavlinkClient::onSocketError
    );

    connect(
        &m_gcsHeartbeatTimer,
        &QTimer::timeout,
        this,
        &MavlinkClient::sendGcsHeartbeat
    );

    connect(
        &m_velocityTimer,
        &QTimer::timeout,
        this,
        &MavlinkClient::sendVelocitySetpoint
    );

    connect(
        &m_linkCheckTimer,
        &QTimer::timeout,
        this,
        &MavlinkClient::checkHeartbeatTimeout
    );
}

bool MavlinkClient::isTcpConnected() const noexcept
{
    return m_socket.state() ==
        QAbstractSocket::ConnectedState;
}

bool MavlinkClient::hasVehicle() const noexcept
{
    return m_vehicleConnected;
}

void MavlinkClient::connectToSimulator(
    const QString &host,
    const quint16 port
)
{
    if (m_socket.state() !=
        QAbstractSocket::UnconnectedState) {

        m_socket.abort();
    }

    m_targetSystemId = 0;
    m_targetComponentId = 0;

    m_customMode = 0;
    m_armed = false;

    if (m_vehicleConnected) {
        m_vehicleConnected = false;
        emit vehicleConnectionChanged(false);
    }

    emit logMessage(
        QStringLiteral(
            "TCP bağlantısı başlatılıyor: %1:%2"
        )
            .arg(host)
            .arg(port)
    );

    m_socket.connectToHost(host, port);
}

void MavlinkClient::disconnectFromSimulator()
{
    m_velocityTimer.stop();
    m_gcsHeartbeatTimer.stop();
    m_linkCheckTimer.stop();

    m_socket.disconnectFromHost();
}

void MavlinkClient::onConnected()
{
    emit tcpConnectionChanged(true);

    emit logMessage(
        QStringLiteral("TCP bağlantısı kuruldu.")
    );

    sendGcsHeartbeat();

    m_gcsHeartbeatTimer.start();
    m_linkCheckTimer.start();
}

void MavlinkClient::onDisconnected()
{
    m_gcsHeartbeatTimer.stop();
    m_velocityTimer.stop();
    m_linkCheckTimer.stop();

    m_targetSystemId = 0;
    m_targetComponentId = 0;

    m_customMode = 0;
    m_armed = false;

    emit tcpConnectionChanged(false);

    if (m_vehicleConnected) {
        m_vehicleConnected = false;
        emit vehicleConnectionChanged(false);
    }

    emit logMessage(
        QStringLiteral("TCP bağlantısı kesildi.")
    );
}

void MavlinkClient::onSocketError(
    const QAbstractSocket::SocketError socketError
)
{
    Q_UNUSED(socketError);

    emit errorOccurred(
        QStringLiteral("TCP hatası: %1")
            .arg(m_socket.errorString())
    );
}

void MavlinkClient::onReadyRead()
{
    const QByteArray receivedBytes =
        m_socket.readAll();

    for (const char rawByte : receivedBytes) {
        const auto byte =
            static_cast<std::uint8_t>(
                static_cast<unsigned char>(rawByte)
            );

        const std::uint8_t parseResult =
            mavlink_parse_char(
                MAVLINK_COMM_0,
                byte,
                &m_receivedMessage,
                &m_parserStatus
            );

        if (parseResult != MAVLINK_FRAMING_OK) {
            continue;
        }

        handleMessage(m_receivedMessage);
    }
}

bool MavlinkClient::sendMessage(
    const mavlink_message_t &message
)
{
    if (!isTcpConnected()) {
        emit errorOccurred(
            QStringLiteral(
                "MAVLink mesajı gönderilemedi: TCP bağlı değil."
            )
        );

        return false;
    }

    std::uint8_t buffer[MAVLINK_MAX_PACKET_LEN] {};

    const std::uint16_t length =
        mavlink_msg_to_send_buffer(
            buffer,
            &message
        );

    const qint64 written =
        m_socket.write(
            reinterpret_cast<const char *>(buffer),
            static_cast<qint64>(length)
        );

    m_socket.flush();

    if (written != static_cast<qint64>(length)) {
        emit errorOccurred(
            QStringLiteral(
                "MAVLink mesajı tam yazılamadı: %1/%2"
            )
                .arg(written)
                .arg(length)
        );

        return false;
    }

    return true;
}

bool MavlinkClient::sendCommandLong(
    const std::uint16_t command,
    const float param1,
    const float param2,
    const float param3,
    const float param4,
    const float param5,
    const float param6,
    const float param7
)
{
    if (!m_vehicleConnected ||
        m_targetSystemId == 0 ||
        m_targetComponentId == 0) {

        emit errorOccurred(
            QStringLiteral(
                "Komut gönderilemedi: drone HEARTBEAT'i yok."
            )
        );

        return false;
    }

    mavlink_message_t commandMessage {};

    mavlink_msg_command_long_pack(
        GcsSystemId,
        GcsComponentId,
        &commandMessage,

        m_targetSystemId,
        m_targetComponentId,

        command,

        0,

        param1,
        param2,
        param3,
        param4,
        param5,
        param6,
        param7
    );

    const bool success =
        sendMessage(commandMessage);

    if (success) {
        emit logMessage(
            QStringLiteral("MAVLink komutu gönderildi: %1")
                .arg(command)
        );
    }

    return success;
}

void MavlinkClient::sendGcsHeartbeat()
{
    if (!isTcpConnected()) {
        return;
    }

    mavlink_message_t heartbeatMessage {};

    mavlink_msg_heartbeat_pack(
        GcsSystemId,
        GcsComponentId,
        &heartbeatMessage,

        MAV_TYPE_GCS,
        MAV_AUTOPILOT_INVALID,

        0,
        0,

        MAV_STATE_ACTIVE
    );

    sendMessage(heartbeatMessage);
}

void MavlinkClient::setGuidedMode()
{
    sendCommandLong(
        MAV_CMD_DO_SET_MODE,

        static_cast<float>(
            MAV_MODE_FLAG_CUSTOM_MODE_ENABLED
        ),

        static_cast<float>(GuidedMode)
    );
}

void MavlinkClient::arm()
{
    sendCommandLong(
        MAV_CMD_COMPONENT_ARM_DISARM,

        1.0F,
        0.0F
    );
}

void MavlinkClient::disarm()
{
    sendCommandLong(
        MAV_CMD_COMPONENT_ARM_DISARM,

        0.0F,
        0.0F
    );
}

void MavlinkClient::takeoff(
    const double altitudeMetres
)
{
    if (!std::isfinite(altitudeMetres) ||
        altitudeMetres < 1.0 ||
        altitudeMetres > 100.0) {

        emit errorOccurred(
            QStringLiteral(
                "Takeoff irtifası 1–100 metre arasında olmalı."
            )
        );

        return;
    }

    if (m_customMode != GuidedMode) {
        emit errorOccurred(
            QStringLiteral(
                "Takeoff için önce GUIDED moda geçilmelidir."
            )
        );

        return;
    }

    if (!m_armed) {
        emit errorOccurred(
            QStringLiteral(
                "Takeoff için önce ARM işlemi yapılmalıdır."
            )
        );

        return;
    }

    sendCommandLong(
        MAV_CMD_NAV_TAKEOFF,

        0.0F,
        0.0F,
        0.0F,
        0.0F,
        0.0F,
        0.0F,

        static_cast<float>(altitudeMetres)
    );
}

void MavlinkClient::startCruise(
    const double forwardSpeedMps
)
{
    if (m_customMode != GuidedMode || !m_armed) {
        emit errorOccurred(
            QStringLiteral(
                "Cruise için drone GUIDED ve ARMED olmalıdır."
            )
        );

        return;
    }

    m_commandedVx =
        std::clamp(
            static_cast<float>(forwardSpeedMps),
            -10.0F,
            10.0F
        );

    m_commandedVy = 0.0F;
    m_commandedVz = 0.0F;

    sendVelocitySetpoint();
    m_velocityTimer.start();

    emit logMessage(
        QStringLiteral(
            "İleri hız setpoint'i başlatıldı: %1 m/s"
        )
            .arg(m_commandedVx)
    );
}

void MavlinkClient::stopCruise()
{
    m_commandedVx = 0.0F;
    m_commandedVy = 0.0F;
    m_commandedVz = 0.0F;

    sendVelocitySetpoint();

    if (m_armed && m_customMode == GuidedMode) {
        m_velocityTimer.start();
    }
    else {
        m_velocityTimer.stop();
    }

    emit logMessage(
        QStringLiteral(
            "STOP/HOVER: hız setpoint'i 0 m/s."
        )
    );
}

void MavlinkClient::sendVelocitySetpoint()
{
    if (!m_vehicleConnected ||
        m_targetSystemId == 0 ||
        m_targetComponentId == 0) {

        return;
    }

    mavlink_message_t velocityMessage {};

    mavlink_msg_set_position_target_local_ned_pack(
        GcsSystemId,
        GcsComponentId,
        &velocityMessage,

        static_cast<std::uint32_t>(
            m_applicationClock.elapsed()
        ),

        m_targetSystemId,
        m_targetComponentId,

        MAV_FRAME_BODY_OFFSET_NED,

        VelocityOnlyMask,

        0.0F,
        0.0F,
        0.0F,

        m_commandedVx,
        m_commandedVy,
        m_commandedVz,

        0.0F,
        0.0F,
        0.0F,

        0.0F,
        0.0F
    );

    sendMessage(velocityMessage);
}

void MavlinkClient::land()
{
    m_commandedVx = 0.0F;
    m_commandedVy = 0.0F;
    m_commandedVz = 0.0F;

    sendVelocitySetpoint();
    m_velocityTimer.stop();

    sendCommandLong(
        MAV_CMD_NAV_LAND
    );
}

void MavlinkClient::rtl()
{
    m_commandedVx = 0.0F;
    m_commandedVy = 0.0F;
    m_commandedVz = 0.0F;

    sendVelocitySetpoint();
    m_velocityTimer.stop();

    sendCommandLong(
        MAV_CMD_NAV_RETURN_TO_LAUNCH
    );
}

void MavlinkClient::checkHeartbeatTimeout()
{
    if (!m_vehicleConnected ||
        !m_lastVehicleHeartbeat.isValid()) {

        return;
    }

    if (m_lastVehicleHeartbeat.elapsed() <= 5000) {
        return;
    }

    m_vehicleConnected = false;

    m_targetSystemId = 0;
    m_targetComponentId = 0;

    m_velocityTimer.stop();

    emit vehicleConnectionChanged(false);

    emit errorOccurred(
        QStringLiteral(
            "Drone HEARTBEAT zaman aşımı."
        )
    );
}

void MavlinkClient::handleMessage(
    const mavlink_message_t &message
)
{
    switch (message.msgid) {
    case MAVLINK_MSG_ID_HEARTBEAT: {
        mavlink_heartbeat_t heartbeat {};

        mavlink_msg_heartbeat_decode(
            &message,
            &heartbeat
        );

        if (heartbeat.type == MAV_TYPE_GCS ||
            heartbeat.autopilot ==
                MAV_AUTOPILOT_INVALID) {

            return;
        }

        m_targetSystemId = message.sysid;
        m_targetComponentId = message.compid;

        m_lastVehicleHeartbeat.restart();

        if (!m_vehicleConnected) {
            m_vehicleConnected = true;

            emit vehicleConnectionChanged(true);

            emit logMessage(
                QStringLiteral(
                    "Drone bulundu: system=%1 component=%2"
                )
                    .arg(m_targetSystemId)
                    .arg(m_targetComponentId)
            );
        }

        m_customMode = heartbeat.custom_mode;

        m_armed =
            (heartbeat.base_mode &
             MAV_MODE_FLAG_SAFETY_ARMED) != 0;

        emit vehicleStateChanged(
            copterModeName(m_customMode),
            m_armed,
            heartbeat.system_status
        );

        break;
    }

    case MAVLINK_MSG_ID_GLOBAL_POSITION_INT: {
        mavlink_global_position_int_t position {};

        mavlink_msg_global_position_int_decode(
            &message,
            &position
        );

        emit positionChanged(
            static_cast<double>(position.lat) / 1.0e7,
            static_cast<double>(position.lon) / 1.0e7,
            static_cast<double>(position.relative_alt) /
                1000.0
        );

        break;
    }

    case MAVLINK_MSG_ID_ATTITUDE: {
        mavlink_attitude_t attitude {};

        mavlink_msg_attitude_decode(
            &message,
            &attitude
        );

        double yawDegrees =
            qRadiansToDegrees(
                static_cast<double>(attitude.yaw)
            );

        if (yawDegrees < 0.0) {
            yawDegrees += 360.0;
        }

        emit attitudeChanged(
            qRadiansToDegrees(
                static_cast<double>(attitude.roll)
            ),

            qRadiansToDegrees(
                static_cast<double>(attitude.pitch)
            ),

            yawDegrees
        );

        break;
    }

    case MAVLINK_MSG_ID_LOCAL_POSITION_NED: {
        mavlink_local_position_ned_t position {};

        mavlink_msg_local_position_ned_decode(
            &message,
            &position
        );

        emit localPositionChanged(
            position.x,
            position.y,
            position.z
        );

        break;
    }

    case MAVLINK_MSG_ID_GPS_RAW_INT: {
        mavlink_gps_raw_int_t gps {};

        mavlink_msg_gps_raw_int_decode(
            &message,
            &gps
        );

        emit gpsChanged(
            gps.fix_type,
            gps.satellites_visible
        );

        break;
    }

    case MAVLINK_MSG_ID_SYS_STATUS: {
        mavlink_sys_status_t status {};

        mavlink_msg_sys_status_decode(
            &message,
            &status
        );

        const double voltage =
            static_cast<double>(
                status.voltage_battery
            ) /
            1000.0;

        const double current =
            status.current_battery < 0
                ? -1.0
                : static_cast<double>(
                      status.current_battery
                  ) /
                  100.0;

        emit batteryChanged(
            voltage,
            current,
            status.battery_remaining
        );

        break;
    }

    case MAVLINK_MSG_ID_VFR_HUD: {
        mavlink_vfr_hud_t hud {};

        mavlink_msg_vfr_hud_decode(
            &message,
            &hud
        );

        emit motionChanged(
            hud.groundspeed,
            hud.heading,
            hud.climb
        );

        break;
    }

    case MAVLINK_MSG_ID_COMMAND_ACK: {
        mavlink_command_ack_t acknowledgement {};

        mavlink_msg_command_ack_decode(
            &message,
            &acknowledgement
        );

        emit commandAcknowledged(
            acknowledgement.command,
            acknowledgement.result,
            commandResultName(
                acknowledgement.result
            )
        );

        break;
    }

    case MAVLINK_MSG_ID_STATUSTEXT: {
        mavlink_statustext_t statusText {};

        mavlink_msg_statustext_decode(
            &message,
            &statusText
        );

        const std::size_t length =
            strnlen(
                statusText.text,
                MAVLINK_MSG_STATUSTEXT_FIELD_TEXT_LEN
            );

        emit statusTextReceived(
            QString::fromUtf8(
                statusText.text,
                static_cast<int>(length)
            )
        );

        break;
    }

    default:
        break;
    }
}

QString MavlinkClient::copterModeName(
    const std::uint32_t customMode
)
{
    switch (customMode) {
    case 0:
        return QStringLiteral("STABILIZE");

    case 1:
        return QStringLiteral("ACRO");

    case 2:
        return QStringLiteral("ALT_HOLD");

    case 3:
        return QStringLiteral("AUTO");

    case 4:
        return QStringLiteral("GUIDED");

    case 5:
        return QStringLiteral("LOITER");

    case 6:
        return QStringLiteral("RTL");

    case 9:
        return QStringLiteral("LAND");

    case 16:
        return QStringLiteral("POSHOLD");

    case 17:
        return QStringLiteral("BRAKE");

    case 20:
        return QStringLiteral("GUIDED_NOGPS");

    case 21:
        return QStringLiteral("SMART_RTL");

    default:
        return QStringLiteral("UNKNOWN_%1")
            .arg(customMode);
    }
}

QString MavlinkClient::commandResultName(
    const std::uint8_t result
)
{
    switch (result) {
    case MAV_RESULT_ACCEPTED:
        return QStringLiteral("ACCEPTED");

    case MAV_RESULT_TEMPORARILY_REJECTED:
        return QStringLiteral(
            "TEMPORARILY_REJECTED"
        );

    case MAV_RESULT_DENIED:
        return QStringLiteral("DENIED");

    case MAV_RESULT_UNSUPPORTED:
        return QStringLiteral("UNSUPPORTED");

    case MAV_RESULT_FAILED:
        return QStringLiteral("FAILED");

    case MAV_RESULT_IN_PROGRESS:
        return QStringLiteral("IN_PROGRESS");

    default:
        return QStringLiteral("UNKNOWN_%1")
            .arg(result);
    }
}
