import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card
    required property Theme theme
    required property var transfer
    signal cancelRequested()

    color: theme.insetPanel
    border.color: theme.line
    radius: 11
    implicitHeight: content.implicitHeight + 24

    ColumnLayout {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        spacing: 9

        Label {
            Layout.fillWidth: true
            text: card.transfer.name
            color: card.theme.ink
            font.pixelSize: 13
            font.weight: Font.DemiBold
            elide: Text.ElideMiddle
        }

        Label {
            Layout.fillWidth: true
            text: card.transfer.status + (card.transfer.active && !card.transfer.incoming
                  ? " · " + Math.floor(card.transfer.value * 100) + "%" : "")
            color: card.theme.accentLight
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }

        ProgressBar {
            id: progress
            Layout.fillWidth: true
            visible: card.transfer.active
            value: card.transfer.value
            indeterminate: card.transfer.incoming
            Accessible.name: card.transfer.status + " " + card.transfer.name
            implicitHeight: 6
            background: Rectangle {
                implicitWidth: 140
                implicitHeight: 6
                radius: 3
                color: card.theme.secondary
            }
            contentItem: Item {
                clip: true
                Rectangle {
                    id: fill
                    height: parent.height
                    width: progress.indeterminate ? parent.width * 0.32 : progress.visualPosition * parent.width
                    radius: 3
                    color: card.transfer.incoming ? card.theme.blue : card.theme.accent
                    x: 0
                    NumberAnimation on x {
                        running: progress.indeterminate && progress.visible
                        from: -fill.width
                        to: fill.parent.width
                        duration: 1250
                        loops: Animation.Infinite
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: card.transfer.details
                color: card.theme.subtle
                elide: Text.ElideRight
                font.pixelSize: 12
            }
            ActionButton {
                theme: card.theme
                visible: card.transfer.active
                compact: true
                text: "Отменить"
                onClicked: card.cancelRequested()
            }
        }
    }
}
