import QtQuick
import QtQuick.Controls

Button {
    id: control
    required property Theme theme
    property bool primary: false
    property bool destructive: false
    property bool compact: false

    implicitHeight: compact ? 34 : 43
    leftPadding: compact ? 12 : 16
    rightPadding: leftPadding
    hoverEnabled: true

    contentItem: Text {
        text: control.text
        font: control.font
        color: !control.enabled ? control.theme.muted
             : control.destructive ? control.theme.warning
             : control.theme.ink
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: control.compact ? 8 : 10
        color: !control.enabled ? control.theme.secondary
             : control.primary ? (control.hovered ? "#794AE6" : "#6F45D2")
             : control.down ? "#343050" : control.hovered ? "#2D3449" : control.theme.insetPanel
        border.color: control.activeFocus ? control.theme.accentLight
                    : control.primary && control.enabled ? control.theme.accent : control.theme.line
        border.width: 1
    }
}
