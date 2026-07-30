import QtQuick
import QtLocation
import QtPositioning

Rectangle {
    id: root

    color: "#11151c"

    property bool followVehicle: true

    readonly property var fallbackCoordinate:
        QtPositioning.coordinate(
            -35.363261,
            149.165230
        )

    Plugin {
        id: osmPlugin

        name: "osm"

        PluginParameter {
            name: "osm.useragent"
            value: "FakeDroneGCS/0.4"
        }

        /*
         * Qt'nin internetten Thunderforest gibi farklı
         * sağlayıcı bilgileri indirmesini engeller.
         *
         * Böylece API Key Required yazısı çıkmaz ve
         * yerleşik OpenStreetMap sunucuları kullanılır.
         */
        PluginParameter {
            name: "osm.mapping.providersrepository.disabled"
            value: true
        }

        /*
         * Yalnızca ekranda gerekli olan harita
         * parçalarını indirsin.
         */
        PluginParameter {
            name: "osm.mapping.prefetching_style"
            value: 2
        }
    }

    Map {
        id: map

        anchors.fill: parent

        plugin: osmPlugin

        center: root.fallbackCoordinate
        zoomLevel: 18

        copyrightsVisible: true

        /*
         * Fare ile haritayı hareket ettirince
         * otomatik drone takibini kapat.
         */
        WheelHandler {
            id: wheelHandler

            target: null

            acceptedDevices:
                PointerDevice.Mouse |
                PointerDevice.TouchPad

            onWheel: function(event) {
                if (event.angleDelta.y > 0) {
                    map.zoomLevel =
                        Math.min(
                            map.maximumZoomLevel,
                            map.zoomLevel + 1
                        )
                }
                else {
                    map.zoomLevel =
                        Math.max(
                            map.minimumZoomLevel,
                            map.zoomLevel - 1
                        )
                }

                event.accepted = true
            }
        }

        DragHandler {
            id: mapDragHandler

            target: null

            onActiveChanged: {
                if (active) {
                    root.followVehicle = false
                }
            }

            onTranslationChanged: {
                map.pan(
                    -translation.x,
                    -translation.y
                )

                translation.x = 0
                translation.y = 0
            }
        }

        /*
         * Drone'un geçtiği rota.
         */
        MapPolyline {
            id: flightPath

            line.width: 4
            line.color: "#168bd2"

            path: []
        }

        /*
         * Home noktası.
         */
        MapQuickItem {
            id: homeMarker

            visible: mapBridge.hasHome

            coordinate:
                QtPositioning.coordinate(
                    mapBridge.homeLatitude,
                    mapBridge.homeLongitude
                )

            anchorPoint.x:
                homeItem.width / 2

            anchorPoint.y:
                homeItem.height / 2

            sourceItem: Item {
                id: homeItem

                width: 34
                height: 34

                Rectangle {
                    anchors.centerIn: parent

                    width: 28
                    height: 28

                    radius: 14

                    color: "#f1c40f"

                    border.width: 3
                    border.color: "white"
                }

                Text {
                    anchors.centerIn: parent

                    text: "H"

                    color: "#171a20"

                    font.bold: true
                    font.pixelSize: 14
                }
            }
        }

        /*
         * Drone marker'ı.
         */
        MapQuickItem {
            id: droneMarker

            visible: mapBridge.hasPosition

            coordinate:
                QtPositioning.coordinate(
                    mapBridge.latitude,
                    mapBridge.longitude
                )

            anchorPoint.x:
                droneItem.width / 2

            anchorPoint.y:
                droneItem.height / 2

            sourceItem: Item {
                id: droneItem

                width: 50
                height: 50

                rotation:
                    mapBridge.headingDegrees

                transformOrigin:
                    Item.Center

                Canvas {
                    anchors.fill: parent

                    onPaint: {
                        const context =
                            getContext("2d")

                        context.clearRect(
                            0,
                            0,
                            width,
                            height
                        )

                        context.beginPath()

                        context.moveTo(
                            width / 2,
                            3
                        )

                        context.lineTo(
                            width - 8,
                            height - 7
                        )

                        context.lineTo(
                            width / 2,
                            height - 15
                        )

                        context.lineTo(
                            8,
                            height - 7
                        )

                        context.closePath()

                        context.fillStyle =
                            "#ff4f5e"

                        context.fill()

                        context.lineWidth = 3

                        context.strokeStyle =
                            "white"

                        context.stroke()
                    }
                }
            }
        }
    }

    /*
     * Konum bilgi paneli.
     */
    Rectangle {
        anchors {
            top: parent.top
            left: parent.left

            topMargin: 12
            leftMargin: 12
        }

        width: 245
        height: 104

        radius: 8

        color: "#e6171a20"

        border.width: 1
        border.color: "#687386"

        Column {
            anchors {
                fill: parent
                margins: 10
            }

            spacing: 5

            Text {
                text:
                    mapBridge.hasPosition
                    ? "DRONE KONUMU"
                    : "KONUM BEKLENİYOR"

                color:
                    mapBridge.hasPosition
                    ? "#62df88"
                    : "#ffd166"

                font.bold: true
            }

            Text {
                text:
                    "Lat: " +
                    mapBridge.latitude.toFixed(7)

                color: "white"
            }

            Text {
                text:
                    "Lon: " +
                    mapBridge.longitude.toFixed(7)

                color: "white"
            }

            Text {
                text:
                    "Alt: " +
                    mapBridge.altitude.toFixed(1) +
                    " m"

                color: "white"
            }

            Text {
                text:
                    "Heading: " +
                    mapBridge.headingDegrees.toFixed(1) +
                    "°"

                color: "white"
            }
        }
    }

    /*
     * Takip butonu.
     */
    Rectangle {
        id: followButton

        anchors {
            top: parent.top
            right: parent.right

            topMargin: 12
            rightMargin: 12
        }

        width: 140
        height: 40

        radius: 7

        color:
            root.followVehicle
            ? "#2878b5"
            : "#303744"

        border.width: 1
        border.color: "#8491a6"

        Text {
            anchors.centerIn: parent

            text:
                root.followVehicle
                ? "TAKİP: AÇIK"
                : "TAKİP: KAPALI"

            color: "white"
            font.bold: true
        }

        MouseArea {
            anchors.fill: parent

            cursorShape:
                Qt.PointingHandCursor

            onClicked: {
                root.followVehicle =
                    !root.followVehicle

                if (root.followVehicle &&
                    mapBridge.hasPosition) {

                    map.center =
                        QtPositioning.coordinate(
                            mapBridge.latitude,
                            mapBridge.longitude
                        )
                }
            }
        }
    }

    /*
     * İzi temizle butonu.
     */
    Rectangle {
        id: clearTrackButton

        anchors {
            top: followButton.bottom
            right: parent.right

            topMargin: 8
            rightMargin: 12
        }

        width: 140
        height: 40

        radius: 7

        color: "#303744"

        border.width: 1
        border.color: "#8491a6"

        Text {
            anchors.centerIn: parent

            text: "İZİ TEMİZLE"

            color: "white"
            font.bold: true
        }

        MouseArea {
            anchors.fill: parent

            cursorShape:
                Qt.PointingHandCursor

            onClicked:
                mapBridge.clearTrack()
        }
    }

    /*
     * Zoom kontrolü.
     */
    Column {
        anchors {
            right: parent.right
            bottom: parent.bottom

            rightMargin: 12
            bottomMargin: 24
        }

        spacing: 6

        Repeater {
            model: ["+", "−"]

            Rectangle {
                required property string modelData
                required property int index

                width: 44
                height: 44

                radius: 7

                color: "#e6303744"

                border.width: 1
                border.color: "#8491a6"

                Text {
                    anchors.centerIn: parent

                    text: parent.modelData

                    color: "white"
                    font.bold: true
                    font.pixelSize: 24
                }

                MouseArea {
                    anchors.fill: parent

                    cursorShape:
                        Qt.PointingHandCursor

                    onClicked: {
                        if (parent.index === 0) {
                            map.zoomLevel =
                                Math.min(
                                    map.maximumZoomLevel,
                                    map.zoomLevel + 1
                                )
                        }
                        else {
                            map.zoomLevel =
                                Math.max(
                                    map.minimumZoomLevel,
                                    map.zoomLevel - 1
                                )
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: mapBridge

        function onPositionChanged() {
            if (!mapBridge.hasPosition) {
                return
            }

            if (root.followVehicle) {
                map.center =
                    QtPositioning.coordinate(
                        mapBridge.latitude,
                        mapBridge.longitude
                    )
            }
        }

        function onTrackPointAdded(
            latitude,
            longitude
        ) {
            flightPath.addCoordinate(
                QtPositioning.coordinate(
                    latitude,
                    longitude
                )
            )
        }

        function onTrackCleared() {
            flightPath.path = []
        }
    }
}