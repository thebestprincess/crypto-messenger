pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

ApplicationWindow {
    id: root
    required property var backend
    width: 1376
    height: 900
    minimumWidth: 1050
    minimumHeight: 700
    visible: true
    color: paletteValues.background
    title: "Crypto Messenger"

    Theme { id: paletteValues }

    palette.window: paletteValues.background
    palette.base: paletteValues.secondary
    palette.alternateBase: paletteValues.panel
    palette.light: paletteValues.panel
    palette.midlight: paletteValues.insetPanel
    palette.mid: paletteValues.line
    palette.dark: paletteValues.background
    palette.button: paletteValues.insetPanel
    palette.shadow: paletteValues.background
    palette.windowText: paletteValues.ink
    palette.text: paletteValues.ink
    palette.buttonText: paletteValues.ink
    palette.placeholderText: paletteValues.subtle
    palette.highlight: paletteValues.accent
    palette.highlightedText: paletteValues.ink

    readonly property bool loggedIn: backend.profile.length > 0
    onActiveChanged: {
        if (backend)
            backend.setHistoryVisible(active && loggedIn)
    }
    onLoggedInChanged: backend.setHistoryVisible(active && loggedIn)
    readonly property var currentChat: backend.selected
    readonly property bool canCompose: Boolean(currentChat.id && backend.connected && backend.keyReady)
    readonly property var fileMessages: Array.from(backend.messages).filter(message => message.file)
    readonly property var chatTransfers: Array.from(backend.transfers).filter(transfer => transfer.chat === backend.chatId)
    property bool showingContacts: false
    property bool signingUp: false
    property url attachmentToSave

    function initials(name) {
        return name ? name.trim().slice(0, 2).toUpperCase() : "?"
    }
    function chatStatus(chat) {
        if (!chat.id) return ""
        if (chat.state === 3) return "Чат закрыт"
        if (!backend.connected) return "Не подключён"
        if (!backend.keyReady) return "Ожидаем собеседника"
        return "Ключ готов"
    }
    function compose() {
        if (!canCompose || backend.sending || composer.text.trim().length === 0)
            return
        backend.sendText(composer.text)
        composer.clear()
    }
    function save(url) {
        attachmentToSave = url
        saveFile.open()
    }
    function beginNewChat(peer) {
        createPeer.text = peer
        createName.clear()
        createChat.open()
    }
    function login() {
        if (!backend.authenticating)
            backend.authenticate(loginField.text, passwordField.text, signingUp)
    }

    component Surface: Rectangle {
        radius: 15
        color: paletteValues.panel
        border.color: paletteValues.line
        border.width: 1
    }

    component Input: TextField {
        id: edit
        color: paletteValues.ink
        placeholderTextColor: paletteValues.subtle
        selectionColor: paletteValues.accent
        selectByMouse: true
        font.pixelSize: 14
        implicitHeight: 43
        leftPadding: 12
        rightPadding: 12
        background: Rectangle {
            radius: 9
            color: paletteValues.secondary
            border.color: edit.activeFocus ? paletteValues.accent : paletteValues.line
        }
    }

    component Avatar: Rectangle {
        required property string name
        property int diameter: 42
        property bool selected: false
        implicitWidth: diameter
        implicitHeight: diameter
        radius: diameter / 3
        color: selected ? "#3E2C71" : "#26304B"
        border.color: selected ? "#59428B" : paletteValues.line
        Label {
            anchors.centerIn: parent
            text: root.initials(parent.name)
            color: parent.selected ? paletteValues.accentLight : "#CBD5F8"
            font.pixelSize: Math.floor(parent.diameter * 0.33)
            font.weight: Font.DemiBold
        }
    }

    component Picker: ComboBox {
        id: picker
        Layout.fillWidth: true
        textRole: "title"
        valueRole: "key"
        implicitHeight: 43
        leftPadding: 12
        font.pixelSize: 14
        background: Rectangle {
            color: paletteValues.secondary
            radius: 9
            border.color: picker.activeFocus ? paletteValues.accent : paletteValues.line
        }
    }

    component DialogActions: DialogButtonBox {
        id: actions
        required property string confirmText
        property bool destructive: false

        alignment: Qt.AlignRight
        padding: 14
        spacing: 8
        background: Item {}

        ActionButton {
            theme: paletteValues
            text: "Отмена"
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }

        ActionButton {
            theme: paletteValues
            text: actions.confirmText
            primary: !actions.destructive
            destructive: actions.destructive
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    Connections {
        target: root.backend
        function onAccountChanged() {
            if (root.loggedIn)
                passwordField.clear()
        }
    }

    FileDialog {
        id: openFile
        title: "Выбрать файл"
        fileMode: FileDialog.OpenFile
        options: FileDialog.DontUseNativeDialog
        Component.onCompleted: {
            if ("popupType" in openFile)
                openFile.popupType = Popup.Item
        }
        onAccepted: root.backend.sendFile(selectedFile)
    }

    FileDialog {
        id: saveFile
        title: "Сохранить файл"
        fileMode: FileDialog.SaveFile
        options: FileDialog.DontUseNativeDialog
        Component.onCompleted: {
            if ("popupType" in saveFile)
                saveFile.popupType = Popup.Item
        }
        onAccepted: root.backend.saveAttachment(root.attachmentToSave, selectedFile)
    }

    Dialog {
        id: createChat
        title: "Новый секретный чат"
        modal: true
        anchors.centerIn: parent
        width: 460
        padding: 21
        footer: DialogActions { confirmText: "Создать" }
        background: Surface {}
        onAccepted: root.backend.createChat(createPeer.text, createName.text, algorithmPicker.currentValue,
                                               modePicker.currentValue, paddingPicker.currentValue)

        ColumnLayout {
            width: parent.width
            spacing: 10
            Label { text: "ID контакта"; color: paletteValues.subtle }
            Input { id: createPeer; Layout.fillWidth: true; placeholderText: "Например, 12"; inputMethodHints: Qt.ImhDigitsOnly }
            Label { text: "Название чата"; color: paletteValues.subtle }
            Input { id: createName; Layout.fillWidth: true; placeholderText: "Название"; maximumLength: 32 }
            Label { text: "Алгоритм"; color: paletteValues.subtle }
            Picker { id: algorithmPicker; model: root.backend.algorithms }
            Label { text: "Режим"; color: paletteValues.subtle }
            Picker {
                id: modePicker
                model: root.backend.modes
                Component.onCompleted: currentIndex = indexOfValue("cbc")
            }
            Label { text: "Набивка"; color: paletteValues.subtle }
            Picker {
                id: paddingPicker
                model: root.backend.paddings(modePicker.currentValue || "cbc")
                onModelChanged: currentIndex = Math.max(0, indexOfValue("pkcs7"))
            }
        }
    }

    Dialog {
        id: addContact
        title: "Добавить контакт"
        modal: true
        anchors.centerIn: parent
        width: 370
        padding: 18
        footer: DialogActions { confirmText: "Отправить запрос" }
        background: Surface {}
        onAccepted: root.backend.sendRequest(contactId.text)
        onOpened: contactId.forceActiveFocus()
        Input {
            id: contactId
            width: parent.width
            placeholderText: "ID пользователя"
            inputMethodHints: Qt.ImhDigitsOnly
        }
    }

    Dialog {
        id: closeChat
        title: "Закрыть секретный чат?"
        modal: true
        anchors.centerIn: parent
        width: 390
        padding: 18
        footer: DialogActions {
            confirmText: "Закрыть чат"
            destructive: true
        }
        background: Surface {}
        onAccepted: root.backend.closeChat()
        Label {
            width: parent.width
            text: "Участники смогут читать сохранённую историю."
            color: paletteValues.subtle
            wrapMode: Text.Wrap
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: !root.loggedIn
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#17152C" }
            GradientStop { position: 0.62; color: paletteValues.background }
            GradientStop { position: 1.0; color: paletteValues.secondary }
        }

        Surface {
            anchors.centerIn: parent
            width: 438
            height: loginContents.implicitHeight + 64
            ColumnLayout {
                id: loginContents
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 32
                spacing: 15
                Rectangle {
                    implicitWidth: 52; implicitHeight: 52; radius: 14
                    color: "#362662"
                    Label { anchors.centerIn: parent; text: "◇"; font.pixelSize: 30; color: paletteValues.accentLight }
                }
                Label {
                    text: "Crypto Messenger"
                    color: paletteValues.ink
                    font.pixelSize: 29
                    font.weight: Font.DemiBold
                }
                RowLayout {
                    Layout.fillWidth: true
                    ActionButton {
                        theme: paletteValues
                        Layout.fillWidth: true
                        text: "Вход"
                        primary: !root.signingUp
                        onClicked: root.signingUp = false
                    }
                    ActionButton {
                        theme: paletteValues
                        Layout.fillWidth: true
                        text: "Регистрация"
                        primary: root.signingUp
                        onClicked: root.signingUp = true
                    }
                }
                Input {
                    id: loginField
                    objectName: "loginField"
                    Layout.fillWidth: true
                    placeholderText: "Логин"
                    onAccepted: passwordField.forceActiveFocus()
                }
                Input {
                    id: passwordField
                    objectName: "passwordField"
                    Layout.fillWidth: true
                    placeholderText: "Пароль"
                    echoMode: TextInput.Password
                    onAccepted: root.login()
                }
                ActionButton {
                    objectName: "loginButton"
                    theme: paletteValues
                    primary: true
                    Layout.fillWidth: true
                    text: root.signingUp ? "Создать аккаунт" : "Войти"
                    enabled: !root.backend.authenticating && loginField.text.length > 0 && passwordField.text.length > 0
                    onClicked: root.login()
                }
                ProgressBar {
                    Layout.fillWidth: true
                    visible: root.backend.authenticating
                    indeterminate: true
                }
                Label {
                    Layout.fillWidth: true
                    visible: root.backend.feedback.length > 0
                    text: root.backend.feedback
                    color: root.backend.feedbackError ? paletteValues.warning : paletteValues.subtle
                    wrapMode: Text.Wrap
                }
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 14
        visible: root.loggedIn

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 53
            spacing: 11
            Rectangle {
                implicitWidth: 42; implicitHeight: 42; radius: 12; color: "#362662"
                Label { anchors.centerIn: parent; text: "◇"; font.pixelSize: 25; color: paletteValues.accentLight }
            }
            Label {
                text: "Crypto Messenger"
                color: paletteValues.ink
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            Label { text: root.backend.profile; color: paletteValues.subtle; font.pixelSize: 14 }
            ActionButton { theme: paletteValues; compact: true; text: "Обновить"; onClicked: root.backend.refresh() }
            ActionButton {
                theme: paletteValues; compact: true; text: "Выйти"
                onClicked: {
                    passwordField.clear()
                    root.backend.logout()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14

            Surface {
                Layout.preferredWidth: root.width > 1210 ? 288 : 242
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        ActionButton {
                            theme: paletteValues
                            compact: true
                            primary: !root.showingContacts
                            text: "Чаты"
                            onClicked: { search.clear(); root.showingContacts = false }
                        }
                        ActionButton {
                            theme: paletteValues
                            compact: true
                            primary: root.showingContacts
                            text: root.backend.requests.length > 0 ? "Контакты  " + root.backend.requests.length : "Контакты"
                            onClicked: { search.clear(); root.showingContacts = true; root.backend.refresh() }
                        }
                        Item { Layout.fillWidth: true }
                    }

                    Input {
                        id: search
                        Layout.fillWidth: true
                        placeholderText: root.showingContacts ? "Найти контакт" : "Найти чат"
                    }

                    ListView {
                        id: chatList
                        Layout.fillHeight: true
                        Layout.fillWidth: true
                        clip: true
                        visible: !root.showingContacts
                        spacing: 5
                        model: Array.from(root.backend.chats).filter(item =>
                            item.name.toLowerCase().includes(search.text.trim().toLowerCase()))
                        ScrollBar.vertical: ScrollBar {}
                        delegate: ItemDelegate {
                            id: chatDelegate
                            required property var modelData
                            width: chatList.width
                            height: 68
                            hoverEnabled: true
                            highlighted: modelData.id === root.backend.chatId
                            onClicked: root.backend.selectChat(modelData.id)
                            background: Rectangle {
                                radius: 10
                                color: chatDelegate.highlighted ? "#27213E" : chatDelegate.hovered ? paletteValues.insetPanel : "transparent"
                                border.color: chatDelegate.highlighted ? "#463465" : "transparent"
                            }
                            contentItem: RowLayout {
                                spacing: 10
                                Avatar { name: chatDelegate.modelData.name; selected: chatDelegate.highlighted }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Label {
                                        Layout.fillWidth: true
                                        text: chatDelegate.modelData.name
                                        color: paletteValues.ink
                                        font.weight: Font.DemiBold
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: chatDelegate.modelData.state === 3 ? "Закрыт"
                                            : chatDelegate.modelData.state === 2 ? "Активный чат" : "Ожидание подключения"
                                        color: paletteValues.subtle
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                    }
                                }
                                Rectangle {
                                    visible: Number(chatDelegate.modelData.unread) > 0
                                    implicitWidth: 25; implicitHeight: 22; radius: 7; color: "#3D2B68"
                                    Label {
                                        anchors.centerIn: parent
                                        text: Math.min(99, Number(chatDelegate.modelData.unread))
                                        color: paletteValues.accentLight
                                        font.pixelSize: 11
                                    }
                                }
                            }
                        }
                    }

                    ScrollView {
                        id: contacts
                        visible: root.showingContacts
                        Layout.fillHeight: true
                        Layout.fillWidth: true
                        contentWidth: availableWidth
                        clip: true
                        ColumnLayout {
                            width: contacts.availableWidth
                            spacing: 8

                            Label {
                                visible: root.backend.requests.length > 0
                                text: "Входящие запросы"
                                color: paletteValues.subtle
                                font.weight: Font.DemiBold
                            }
                            Repeater {
                                model: root.backend.requests
                                delegate: ColumnLayout {
                                    id: request
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Label { text: request.modelData.name; color: paletteValues.ink }
                                    RowLayout {
                                        ActionButton {
                                            theme: paletteValues; compact: true; text: "Принять"
                                            onClicked: root.backend.respondToRequest(request.modelData.id, true)
                                        }
                                        ActionButton {
                                            theme: paletteValues; compact: true; text: "Отклонить"
                                            onClicked: root.backend.respondToRequest(request.modelData.id, false)
                                        }
                                    }
                                }
                            }
                            Repeater {
                                model: Array.from(root.backend.contacts).filter(item =>
                                    item.name.toLowerCase().includes(search.text.trim().toLowerCase()))
                                delegate: ColumnLayout {
                                    id: contact
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: paletteValues.line }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Avatar { name: contact.modelData.name; diameter: 34 }
                                        Label {
                                            Layout.fillWidth: true
                                            text: contact.modelData.name
                                            elide: Text.ElideRight
                                            color: paletteValues.ink
                                        }
                                        ActionButton {
                                            theme: paletteValues; compact: true; text: "Чат"
                                            onClicked: root.beginNewChat(contact.modelData.id)
                                        }
                                        ActionButton {
                                            theme: paletteValues; compact: true; text: "×"
                                            Accessible.name: "Удалить контакт " + contact.modelData.name
                                            onClicked: root.backend.removeContact(contact.modelData.id)
                                        }
                                    }
                                }
                            }
                        }
                    }
                    ActionButton {
                        theme: paletteValues
                        primary: true
                        Layout.fillWidth: true
                        text: root.showingContacts ? "Добавить контакт" : "Новый чат"
                        onClicked: root.showingContacts ? addContact.open() : root.beginNewChat("")
                    }
                }
            }

            Surface {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 16
                        spacing: 12
                        Avatar {
                            visible: !!root.currentChat.id
                            name: root.currentChat.name || ""
                            selected: true
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 5
                            Label {
                                Layout.fillWidth: true
                                text: root.currentChat.name || "Переписка"
                                color: paletteValues.ink
                                font.pixelSize: 20
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Label {
                                visible: !!root.currentChat.id
                                text: root.chatStatus(root.currentChat)
                                color: root.canCompose ? paletteValues.success : paletteValues.subtle
                                font.pixelSize: 12
                            }
                        }
                        ActionButton {
                            theme: paletteValues
                            compact: true
                            visible: !!root.currentChat.id && root.currentChat.state !== 3
                            text: root.backend.connected ? "Отключиться" : "Подключиться"
                            onClicked: root.backend.connected ? root.backend.disconnectChat() : root.backend.connectChat()
                        }
                        ActionButton {
                            theme: paletteValues; compact: true; destructive: true
                            visible: !!root.currentChat.id && root.currentChat.state !== 3
                            text: "Закрыть"
                            onClicked: closeChat.open()
                        }
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: paletteValues.line }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        Label {
                            anchors.centerIn: parent
                            visible: root.backend.messages.length === 0
                            text: root.currentChat.id ? "Здесь появятся сообщения" : "Выберите чат"
                            color: paletteValues.subtle
                            font.pixelSize: 15
                        }

                        ListView {
                            id: history
                            objectName: "messageHistory"
                            anchors.fill: parent
                            anchors.margins: 14
                            clip: true
                            spacing: 11
                            model: root.backend.messages
                            ScrollBar.vertical: ScrollBar {}
                            onCountChanged: Qt.callLater(positionViewAtEnd)
                            delegate: Item {
                                id: entry
                                required property var modelData
                                width: history.width
                                height: bubble.height
                                TextMetrics { id: measured; text: entry.modelData.text || ""; font.pixelSize: 14 }
                                Rectangle {
                                    id: bubble
                                    width: Math.min(entry.width * 0.81,
                                        entry.modelData.file ? 374 : Math.max(105, measured.advanceWidth + 30))
                                    height: bubbleLayout.implicitHeight + 22
                                    x: entry.modelData.outgoing ? entry.width - width - 7 : 0
                                    radius: 12
                                    color: entry.modelData.outgoing ? "#31254F" : paletteValues.insetPanel
                                    border.color: entry.modelData.outgoing ? "#514075" : paletteValues.line

                                    ColumnLayout {
                                        id: bubbleLayout
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        anchors.margins: 11
                                        spacing: 8

                                        Label {
                                            visible: !entry.modelData.file
                                            Layout.fillWidth: true
                                            text: entry.modelData.text || ""
                                            textFormat: Text.PlainText
                                            color: paletteValues.ink
                                            wrapMode: Text.Wrap
                                            font.pixelSize: 14
                                        }
                                        Image {
                                            visible: !!entry.modelData.image
                                            source: visible ? entry.modelData.url : ""
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: visible ? 146 : 0
                                            fillMode: Image.PreserveAspectFit
                                            asynchronous: true
                                            sourceSize: Qt.size(420, 220)
                                        }
                                        RowLayout {
                                            visible: !!entry.modelData.file
                                            Layout.fillWidth: true
                                            Label {
                                                Layout.fillWidth: true
                                                text: entry.modelData.name || ""
                                                elide: Text.ElideMiddle
                                                color: paletteValues.ink
                                            }
                                            ActionButton {
                                                theme: paletteValues; compact: true; text: "Сохранить"
                                                onClicked: root.save(entry.modelData.url)
                                            }
                                        }
                                        Label {
                                            Layout.alignment: Qt.AlignRight
                                            text: entry.modelData.time
                                            color: paletteValues.subtle
                                            font.pixelSize: 11
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: paletteValues.line }
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 15
                        spacing: 9
                        ActionButton {
                            theme: paletteValues
                            text: "+"
                            Accessible.name: "Прикрепить файл"
                            enabled: root.canCompose && !root.backend.sending
                            onClicked: openFile.open()
                        }
                        ScrollView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 53
                            TextArea {
                                id: composer
                                objectName: "messageComposer"
                                enabled: root.canCompose
                                placeholderText: root.canCompose ? "Сообщение" : root.currentChat.id
                                                 ? root.chatStatus(root.currentChat) : "Выберите чат"
                                color: paletteValues.ink
                                placeholderTextColor: paletteValues.subtle
                                selectionColor: paletteValues.accent
                                wrapMode: TextEdit.Wrap
                                selectByMouse: true
                                font.pixelSize: 14
                                padding: 12
                                background: Rectangle { radius: 9; color: paletteValues.secondary; border.color: paletteValues.line }
                                Keys.onReturnPressed: event => {
                                    if (!(event.modifiers & Qt.ShiftModifier)) {
                                        root.compose()
                                        event.accepted = true
                                    }
                                }
                            }
                        }
                        ActionButton {
                            theme: paletteValues; primary: true; text: "Отправить"
                            enabled: root.canCompose && !root.backend.sending && composer.text.trim().length > 0
                            onClicked: root.compose()
                        }
                    }
                }
            }

            Surface {
                Layout.preferredWidth: root.width > 1210 ? 304 : 252
                Layout.fillHeight: true

                ScrollView {
                    id: details
                    anchors.fill: parent
                    anchors.margins: 15
                    contentWidth: availableWidth
                    clip: true
                    ColumnLayout {
                        width: details.availableWidth
                        spacing: 13
                        Label {
                            Layout.fillWidth: true
                            text: "Детали чата"
                            color: paletteValues.ink
                            font.pixelSize: 17
                            font.weight: Font.DemiBold
                        }
                        Surface {
                            visible: !!root.currentChat.id
                            Layout.fillWidth: true
                            implicitHeight: configFields.implicitHeight + 24
                            color: paletteValues.secondary
                            ColumnLayout {
                                id: configFields
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 12
                                spacing: 8
                                Repeater {
                                    model: [
                                        {label: "Участник", value: root.currentChat.peer ? "#" + root.currentChat.peer : ""},
                                        {label: "Алгоритм", value: root.currentChat.algorithm || ""},
                                        {label: "Режим", value: root.currentChat.mode || ""},
                                        {label: "Набивка", value: root.currentChat.padding || ""}
                                    ]
                                    delegate: RowLayout {
                                        id: field
                                        required property var modelData
                                        Layout.fillWidth: true
                                        Label { text: field.modelData.label; color: paletteValues.subtle; font.pixelSize: 12 }
                                        Label {
                                            Layout.fillWidth: true
                                            text: field.modelData.value
                                            color: paletteValues.ink
                                            horizontalAlignment: Text.AlignRight
                                            elide: Text.ElideRight
                                            font.pixelSize: 12
                                        }
                                    }
                                }
                            }
                        }
                        Label {
                            visible: root.chatTransfers.length > 0
                            text: "Передачи"
                            color: paletteValues.ink
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                        }
                        Repeater {
                            model: root.chatTransfers
                            delegate: FileTransferCard {
                                required property var modelData
                                Layout.fillWidth: true
                                theme: paletteValues
                                transfer: modelData
                                onCancelRequested: root.backend.cancelTransfer(modelData.message, modelData.sender, modelData.incoming)
                            }
                        }
                        Label {
                            visible: !!root.currentChat.id
                            text: "Вложения"
                            color: paletteValues.ink
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                        }
                        Label {
                            visible: !!root.currentChat.id && root.fileMessages.length === 0
                            text: "Файлов пока нет"
                            color: paletteValues.subtle
                            font.pixelSize: 13
                        }
                        Repeater {
                            model: root.fileMessages
                            delegate: ItemDelegate {
                                id: fileRow
                                required property var modelData
                                Layout.fillWidth: true
                                hoverEnabled: true
                                onClicked: root.save(modelData.url)
                                background: Rectangle {
                                    color: fileRow.hovered ? paletteValues.insetPanel : paletteValues.secondary
                                    border.color: paletteValues.line
                                    radius: 9
                                }
                                contentItem: RowLayout {
                                    Label { text: "↓"; color: paletteValues.blue; font.pixelSize: 16 }
                                    Label {
                                        Layout.fillWidth: true
                                        text: fileRow.modelData.name
                                        elide: Text.ElideMiddle
                                        color: paletteValues.ink
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: root.backend.feedback.length > 0
            text: root.backend.feedback
            color: root.backend.feedbackError ? paletteValues.warning : paletteValues.subtle
            wrapMode: Text.Wrap
        }
    }
}
