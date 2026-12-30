import Cutie
import Cutie.QrScanner
import QtMultimedia
import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

CutieWindow {
    id: mainWindow
    width: 400
    height: 800
    visible: true
    title: qsTr("QR Scanner")

    FileDialog {
        id: imagePicker
        title: qsTr("Select an image containing a QR code")
        nameFilters: [ qsTr("Images (*.png *.jpg *.jpeg *.bmp *.webp)") ]
        onAccepted: QrScanner.scanImageFile(selectedFile)
    }

    initialPage: CutiePage {
        width: mainWindow.width
        height: mainWindow.height

        Flickable {
            anchors.fill: parent
            contentHeight: mainColumn.height + 36
            clip: true

            Column {
                id: mainColumn
                width: parent.width
                spacing: 16

                CutiePageHeader {
                    width: parent.width
                    title: mainWindow.title
                    description: QrScanner.statusText
                }

                // ── Camera Viewfinder Card ───────────────────────────────────
                Card {
                    padding: 12
                    spacing: 12

                    Rectangle {
                        id: viewfinderBox
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(width, 320)
                        radius: 12
                        color: "#111111"
                        clip: true

                        VideoOutput {
                            id: videoOutput
                            anchors.fill: parent
                            fillMode: VideoOutput.PreserveAspectCrop

                            Component.onCompleted: {
                                QrScanner.videoSink = videoOutput.videoSink
                            }
                        }

                        // Subtle framing guide box in the center of the viewfinder
                        Rectangle {
                            width: Math.min(parent.width, parent.height) * 0.65
                            height: width
                            anchors.centerIn: parent
                            color: "transparent"
                            radius: 14
                            border.color: QrScanner.lastResult !== ""
                                ? "#22c55e"
                                : Atmosphere.primaryColor
                            border.width: 3
                            opacity: 0.85
                        }

                        CutieLabel {
                            visible: !QrScanner.cameraAvailable
                            anchors.centerIn: parent
                            text: qsTr("No Camera Found")
                            font.pixelSize: 14
                            opacity: 0.75
                        }
                    }

                    // Camera action controls
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        CutieButton {
                            Layout.fillWidth: true
                            enabled: QrScanner.cameraAvailable
                            text: QrScanner.scanning ? qsTr("Pause") : qsTr("Scan")
                            onClicked: {
                                if (QrScanner.scanning)
                                    QrScanner.stopScanning()
                                else
                                    QrScanner.startScanning()
                            }
                        }

                        CutieButton {
                            visible: QrScanner.cameraCount > 1
                            text: qsTr("Flip")
                            onClicked: QrScanner.switchCamera()
                        }

                        CutieButton {
                            text: qsTr("Image")
                            onClicked: imagePicker.open()
                        }
                    }
                }

                // ── Decoded Result Card ──────────────────────────────────────
                Card {
                    visible: QrScanner.lastResult !== ""
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true

                        CutieLabel {
                            text: QrScanner.lastResultType === "url"
                                ? qsTr("Link Detected")
                                : (QrScanner.lastResultType === "wifi"
                                    ? qsTr("Wi-Fi QR Detected")
                                    : qsTr("Scanned Result"))
                            font.pixelSize: 16
                            font.bold: true
                            Layout.fillWidth: true
                        }

                        CutieButton {
                            text: qsTr("Scan Again")
                            onClicked: QrScanner.clearResult()
                        }
                    }

                    CutieLabel {
                        text: QrScanner.lastResult
                        font.pixelSize: 14
                        wrapMode: Text.WrapAnywhere
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        CutieButton {
                            Layout.fillWidth: true
                            text: qsTr("Copy")
                            onClicked: QrScanner.copyText(QrScanner.lastResult)
                        }

                        CutieButton {
                            Layout.fillWidth: true
                            visible: QrScanner.lastResultType === "url"
                            text: qsTr("Open Link")
                            onClicked: Qt.openUrlExternally(QrScanner.lastResult)
                        }
                    }
                }

                // ── Recent Scans History Card ────────────────────────────────
                Card {
                    visible: QrScanner.history.length > 0
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true

                        CutieLabel {
                            text: qsTr("Recent Scans")
                            font.pixelSize: 16
                            font.bold: true
                            Layout.fillWidth: true
                        }

                        CutieButton {
                            text: qsTr("Clear")
                            color: "transparent"
                            onClicked: QrScanner.clearHistory()
                        }
                    }

                    Repeater {
                        model: QrScanner.history

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    CutieLabel {
                                        text: modelData.text
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                        maximumLineCount: 2
                                        wrapMode: Text.WrapAnywhere
                                        Layout.fillWidth: true
                                    }

                                    CutieLabel {
                                        text: modelData.time
                                        font.pixelSize: 11
                                        opacity: 0.6
                                    }
                                }

                                CutieButton {
                                    text: qsTr("Copy")
                                    onClicked: QrScanner.copyText(modelData.text)
                                }
                            }

                            Rectangle {
                                visible: index < QrScanner.history.length - 1
                                Layout.fillWidth: true
                                height: 1
                                color: Atmosphere.secondaryAlphaColor
                                opacity: 0.15
                            }
                        }
                    }
                }
            }
        }
    }
}
