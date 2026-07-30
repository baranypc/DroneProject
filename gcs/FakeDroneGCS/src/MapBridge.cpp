#include "MapBridge.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

MapBridge::MapBridge(QObject *parent)
    : QObject(parent)
{
}

bool MapBridge::hasPosition() const noexcept
{
    return m_hasPosition;
}

double MapBridge::latitude() const noexcept
{
    return m_latitude;
}

double MapBridge::longitude() const noexcept
{
    return m_longitude;
}

double MapBridge::altitude() const noexcept
{
    return m_altitude;
}

double MapBridge::headingDegrees() const noexcept
{
    return m_headingDegrees;
}

bool MapBridge::hasHome() const noexcept
{
    return m_hasHome;
}

double MapBridge::homeLatitude() const noexcept
{
    return m_homeLatitude;
}

double MapBridge::homeLongitude() const noexcept
{
    return m_homeLongitude;
}

void MapBridge::updatePosition(
    const double latitude,
    const double longitude,
    const double altitude
    )
{
    if (!std::isfinite(latitude) ||
        !std::isfinite(longitude) ||
        !std::isfinite(altitude)) {

        return;
    }

    if (latitude < -90.0 ||
        latitude > 90.0 ||
        longitude < -180.0 ||
        longitude > 180.0) {

        return;
    }

    m_latitude = latitude;
    m_longitude = longitude;
    m_altitude = altitude;
    m_hasPosition = true;

    /*
     * İlk geçerli konumu home noktası kabul ediyoruz.
     */
    if (!m_hasHome) {
        m_hasHome = true;

        m_homeLatitude = latitude;
        m_homeLongitude = longitude;

        emit homeChanged();
    }

    emit positionChanged();

    /*
     * İlk konum doğrudan uçuş izine eklenir.
     */
    if (!m_hasLastTrackPoint) {
        m_hasLastTrackPoint = true;

        m_lastTrackLatitude = latitude;
        m_lastTrackLongitude = longitude;

        emit trackPointAdded(
            latitude,
            longitude
            );

        return;
    }

    /*
     * Çok yakın noktaları uçuş izine eklemiyoruz.
     */
    const double travelledDistance =
        distanceMetres(
            m_lastTrackLatitude,
            m_lastTrackLongitude,
            latitude,
            longitude
            );

    if (travelledDistance <
        TrackPointDistanceMetres) {

        return;
    }

    m_lastTrackLatitude = latitude;
    m_lastTrackLongitude = longitude;

    emit trackPointAdded(
        latitude,
        longitude
        );
}

void MapBridge::updateHeading(
    const double headingDegrees
    )
{
    if (!std::isfinite(headingDegrees)) {
        return;
    }

    double normalizedHeading =
        std::fmod(headingDegrees, 360.0);

    if (normalizedHeading < 0.0) {
        normalizedHeading += 360.0;
    }

    if (std::abs(
            normalizedHeading -
            m_headingDegrees
            ) < 0.05) {

        return;
    }

    m_headingDegrees = normalizedHeading;

    emit headingChanged();
}

void MapBridge::clearTrack()
{
    m_hasLastTrackPoint = false;

    emit trackCleared();

    /*
     * Drone konumu varsa temizlenen izin ilk noktası
     * tekrar mevcut drone konumu olur.
     */
    if (m_hasPosition) {
        m_hasLastTrackPoint = true;

        m_lastTrackLatitude = m_latitude;
        m_lastTrackLongitude = m_longitude;

        emit trackPointAdded(
            m_latitude,
            m_longitude
            );
    }
}

void MapBridge::reset()
{
    m_hasPosition = false;

    m_latitude = 0.0;
    m_longitude = 0.0;
    m_altitude = 0.0;

    m_headingDegrees = 0.0;

    m_hasHome = false;

    m_homeLatitude = 0.0;
    m_homeLongitude = 0.0;

    m_hasLastTrackPoint = false;

    emit positionChanged();
    emit headingChanged();
    emit homeChanged();
    emit trackCleared();
}

double MapBridge::distanceMetres(
    const double latitude1,
    const double longitude1,
    const double latitude2,
    const double longitude2
    )
{
    constexpr double EarthRadiusMetres =
        6'371'000.0;

    const auto toRadians =
        [](const double degrees) {
            return degrees *
                   std::numbers::pi /
                   180.0;
        };

    const double latitude1Radians =
        toRadians(latitude1);

    const double latitude2Radians =
        toRadians(latitude2);

    const double latitudeDifference =
        toRadians(
            latitude2 -
            latitude1
            );

    const double longitudeDifference =
        toRadians(
            longitude2 -
            longitude1
            );

    const double sinLatitude =
        std::sin(
            latitudeDifference / 2.0
            );

    const double sinLongitude =
        std::sin(
            longitudeDifference / 2.0
            );

    const double haversine =
        sinLatitude * sinLatitude +
        std::cos(latitude1Radians) *
            std::cos(latitude2Radians) *
            sinLongitude *
            sinLongitude;

    const double angularDistance =
        2.0 *
        std::atan2(
            std::sqrt(haversine),
            std::sqrt(
                std::max(
                    0.0,
                    1.0 - haversine
                    )
                )
            );

    return EarthRadiusMetres *
           angularDistance;
}