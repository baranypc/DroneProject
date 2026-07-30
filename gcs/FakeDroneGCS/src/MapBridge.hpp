#pragma once

#include <QObject>

class MapBridge final : public QObject
{
    Q_OBJECT

    Q_PROPERTY(
        bool hasPosition
            READ hasPosition
                NOTIFY positionChanged
        )

    Q_PROPERTY(
        double latitude
            READ latitude
                NOTIFY positionChanged
        )

    Q_PROPERTY(
        double longitude
            READ longitude
                NOTIFY positionChanged
        )

    Q_PROPERTY(
        double altitude
            READ altitude
                NOTIFY positionChanged
        )

    Q_PROPERTY(
        double headingDegrees
            READ headingDegrees
                NOTIFY headingChanged
        )

    Q_PROPERTY(
        bool hasHome
            READ hasHome
                NOTIFY homeChanged
        )

    Q_PROPERTY(
        double homeLatitude
            READ homeLatitude
                NOTIFY homeChanged
        )

    Q_PROPERTY(
        double homeLongitude
            READ homeLongitude
                NOTIFY homeChanged
        )

public:
    explicit MapBridge(QObject *parent = nullptr);

    bool hasPosition() const noexcept;

    double latitude() const noexcept;
    double longitude() const noexcept;
    double altitude() const noexcept;

    double headingDegrees() const noexcept;

    bool hasHome() const noexcept;

    double homeLatitude() const noexcept;
    double homeLongitude() const noexcept;

public slots:
    void updatePosition(
        double latitude,
        double longitude,
        double altitude
        );

    void updateHeading(double headingDegrees);

    void clearTrack();
    void reset();

signals:
    void positionChanged();
    void headingChanged();
    void homeChanged();

    void trackPointAdded(
        double latitude,
        double longitude
        );

    void trackCleared();

private:
    static double distanceMetres(
        double latitude1,
        double longitude1,
        double latitude2,
        double longitude2
        );

    bool m_hasPosition = false;

    double m_latitude = 0.0;
    double m_longitude = 0.0;
    double m_altitude = 0.0;

    double m_headingDegrees = 0.0;

    bool m_hasHome = false;

    double m_homeLatitude = 0.0;
    double m_homeLongitude = 0.0;

    bool m_hasLastTrackPoint = false;

    double m_lastTrackLatitude = 0.0;
    double m_lastTrackLongitude = 0.0;

    static constexpr double TrackPointDistanceMetres = 0.75;
};