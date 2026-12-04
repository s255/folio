import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import Folio

ApplicationWindow {
    id: win
    width: 640
    height: 420
    minimumWidth: 280
    minimumHeight: 200
    visible: true
    title: "Folio"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool asking: false
    property bool helpVisible: false
    property int step: 0
    property int line: 0
    readonly property string face: "JetBrainsMono Nerd Font"
    readonly property int bodyAlign: Qt.application.layoutDirection === Qt.RightToLeft ? Text.AlignRight : Text.AlignLeft

    function steps() {
        translator.language
        return [
            { panel: 1, ask: qsTr("Which to-dos for today?"), hint: qsTr("[ ] Bread") },
            { panel: 6, ask: qsTr("Which appointments today?"), hint: qsTr("09:00 Market") },
            { panel: 2, ask: qsTr("Where to?"), hint: qsTr("Market") },
            { panel: 4, ask: qsTr("A note?"), hint: "" },
            { panel: 7, ask: qsTr("Who is it for?"), hint: qsTr("Name") }
        ]
    }
    function history() {
        translator.language
        backend.revision
        const all = steps()
        const out = []
        for (let i = 0; i < step && i < all.length; ++i) {
            out.push(all[i])
            if (i === 0)
                out.push({ weather: true })
        }
        return out
    }
    function linesOf(panel) {
        backend.revision
        if (panel === undefined || panel === null)
            return []
        return backend.panelText(panel).split("\n").filter(function (line) { return line.trim().length > 0 })
    }
    function currentStep() {
        const all = steps()
        if (step < 0 || step >= all.length)
            return all[0]
        return all[step]
    }
    function weatherText() {
        backend.revision
        translator.language
        if (backend.weatherBusy)
            return qsTr("Fetching the weather.")
        if (backend.weatherNote.length > 0)
            return backend.weatherNote
        if (backend.error.length > 0)
            return backend.error
        return qsTr("Fetching the weather.")
    }
    function acceptLine() {
        const line = prompt.text
        prompt.text = ""
        const panel = currentStep().panel
        if (line.trim().length > 0)
            backend.appendLine(panel, line)
        if (step >= steps().length - 1) {
            asking = false
            return
        }
        if (line.trim().length === 0)
            step += 1
        Qt.callLater(revealPrompt)
    }
    function revealPrompt() {
        if (!asking)
            return
        prompt.forceActiveFocus()
        const y = prompt.mapToItem(termColumn, 0, 0).y
        const bottom = y + 64
        if (bottom > termFlick.contentY + termFlick.height)
            termFlick.contentY = bottom - termFlick.height
        if (y < termFlick.contentY)
            termFlick.contentY = Math.max(0, y - 12)
    }
    function fitWindow() {
        const hint = String(folioSize)
        if (hint.indexOf("x") > 0) {
            const parts = hint.split("x")
            const w = parseInt(parts[0], 10)
            const h = parseInt(parts[1], 10)
            if (w > 0 && h > 0) {
                width = w
                height = h
                return
            }
        }
        const availW = Screen.desktopAvailableWidth
        const availH = Screen.desktopAvailableHeight
        if (availW > 0 && availH > 0) {
            width = Math.min(960, Math.max(minimumWidth, availW - 32))
            height = Math.min(620, Math.max(minimumHeight, availH - 32))
        }
    }
    function deleteLine() {
        const lines = linesOf(backend.panel)
        if (lines.length === 0 || backend.panel === 3)
            return
        const index = Math.min(line, lines.length - 1)
        backend.removeLine(backend.panel, index)
        if (line > 0 && line >= lines.length - 1)
            line = line - 1
    }
    function exportSheet() {
        const path = backend.exportPdf("")
        if (path.length > 0)
            backend.reveal(path)
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !win.asking; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; enabled: !win.asking; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: win.exportSheet() }
    Shortcut { sequence: "W"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.fetchWeather() }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: win.line = Math.max(0, win.line - 1) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: win.line = Math.min(Math.max(0, win.linesOf(backend.panel).length - 1), win.line + 1) }
    Shortcut { sequence: "Backspace"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: win.deleteLine() }
    Shortcut { sequence: "H"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = Math.max(0, backend.panel - 1) }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = Math.min(7, backend.panel + 1) }
    Shortcut { sequence: "Return"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: win.asking = true }
    Shortcut { sequence: "Enter"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: win.asking = true }
    Shortcut { sequence: "Escape"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible ? win.helpVisible = false : (win.asking ? win.asking = false : null) }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; enabled: backend.canUndo && !win.asking && !win.helpVisible; onActivated: backend.undo() }
    Shortcut { sequences: [StandardKey.Redo]; context: Qt.ApplicationShortcut; enabled: backend.canRedo && !win.asking && !win.helpVisible; onActivated: backend.redo() }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 0 }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 1 }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 2 }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 3 }
    Shortcut { sequence: "5"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 4 }
    Shortcut { sequence: "6"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 5 }
    Shortcut { sequence: "7"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 6 }
    Shortcut { sequence: "8"; context: Qt.ApplicationShortcut; enabled: !win.asking && !win.helpVisible; onActivated: backend.panel = 7 }

    Connections {
        target: backend
        function onPanelChanged() { win.line = 0 }
    }

    onAskingChanged: {
        if (!asking)
            return
        step = 0
        prompt.text = ""
        backend.fetchWeather()
        Qt.callLater(revealPrompt)
    }

    Item {
        anchors.fill: parent
        clip: true
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        Item {
            id: sheetPage
            anchors.fill: parent
            anchors.margins: 16
            visible: !win.asking

            Text {
                id: bar
                width: parent.width
                text: "Enter   " + qsTr("Questions") + "    " + qsTr("Fold the top half away from you, then bring the cover to the front.")
                color: "#8d8d8d"
                font.pixelSize: 13
                font.family: "Noto Sans"
                elide: Text.ElideRight
                horizontalAlignment: win.bodyAlign
            }
            Text {
                id: lineBar
                anchors.top: bar.bottom
                width: parent.width
                text: {
                    backend.revision
                    translator.language
                    const lines = win.linesOf(backend.panel)
                    const shown = backend.panel === 3 ? qsTr("Ruled lines")
                            : (lines.length === 0 ? qsTr("Empty") : lines[Math.min(win.line, lines.length - 1)])
                    return backend.panelName(backend.panel) + "   " + shown
                }
                color: theme.accent
                font.pixelSize: 13
                font.family: "Noto Sans"
                elide: Text.ElideRight
                horizontalAlignment: win.bodyAlign
            }
            Text {
                id: err
                anchors.top: lineBar.bottom
                width: parent.width
                height: text.length > 0 ? implicitHeight : 0
                visible: text.length > 0
                text: backend.error
                color: "#ff5f57"
                font.pixelSize: 13
                font.family: "Noto Sans"
                elide: Text.ElideRight
            }
            Sheet {
                anchors.top: err.bottom
                anchors.topMargin: 8
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                source: backend
                accent: theme.accent
                onPanelPressed: function (index) { backend.panel = index }
            }
        }

        Flickable {
            id: termFlick
            anchors.fill: parent
            anchors.margins: 28
            visible: win.asking
            contentWidth: width
            contentHeight: termColumn.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: termColumn
                width: termFlick.width
                spacing: 14

                Repeater {
                    model: win.history()
                    delegate: Column {
                        required property var modelData
                        width: termColumn.width
                        spacing: 6

                        Text {
                            width: parent.width
                            visible: !modelData.weather
                            text: modelData.ask || ""
                            color: "#8d8d8d"
                            font.pixelSize: 16
                            font.family: win.face
                            wrapMode: Text.WordWrap
                            horizontalAlignment: win.bodyAlign
                        }
                        Repeater {
                            model: modelData.weather ? [] : win.linesOf(modelData.panel)
                            delegate: Text {
                                required property string modelData
                                width: termColumn.width
                                text: modelData
                                color: "#e4e4e4"
                                font.pixelSize: 16
                                font.family: win.face
                                wrapMode: Text.WordWrap
                                horizontalAlignment: win.bodyAlign
                            }
                        }
                        Text {
                            width: parent.width
                            visible: !!modelData.weather
                            text: qsTr("Weather")
                            color: "#8d8d8d"
                            font.pixelSize: 16
                            font.family: win.face
                            horizontalAlignment: win.bodyAlign
                        }
                        Text {
                            width: parent.width
                            visible: !!modelData.weather
                            text: win.weatherText()
                            color: "#e4e4e4"
                            font.pixelSize: 16
                            font.family: win.face
                            wrapMode: Text.WordWrap
                            horizontalAlignment: win.bodyAlign
                        }
                    }
                }

                Text {
                    width: parent.width
                    text: win.currentStep().ask
                    color: "#8d8d8d"
                    font.pixelSize: 16
                    font.family: win.face
                    wrapMode: Text.WordWrap
                    horizontalAlignment: win.bodyAlign
                }
                Repeater {
                    model: win.linesOf(win.currentStep().panel)
                    delegate: Text {
                        required property string modelData
                        width: termColumn.width
                        text: modelData
                        color: "#e4e4e4"
                        font.pixelSize: 16
                        font.family: win.face
                        wrapMode: Text.WordWrap
                        horizontalAlignment: win.bodyAlign
                    }
                }
                Row {
                    width: termColumn.width
                    spacing: 10
                    Text {
                        id: caret
                        text: ">"
                        color: theme.accent
                        font.pixelSize: 16
                        font.family: win.face
                    }
                    Item {
                        width: parent.width - caret.width - parent.spacing
                        height: 24
                        Text {
                            anchors.fill: parent
                            verticalAlignment: Text.AlignVCenter
                            visible: prompt.text.length === 0
                            text: win.currentStep().hint
                            color: "#5c5c5c"
                            font.pixelSize: 16
                            font.family: win.face
                            elide: Text.ElideRight
                            horizontalAlignment: win.bodyAlign
                        }
                        TextInput {
                            id: prompt
                            anchors.fill: parent
                            verticalAlignment: Text.AlignVCenter
                            color: "#e4e4e4"
                            font.pixelSize: 16
                            font.family: win.face
                            clip: true
                            selectByMouse: true
                            horizontalAlignment: win.bodyAlign
                            Keys.onReturnPressed: function (event) { win.acceptLine(); event.accepted = true }
                            Keys.onEnterPressed: function (event) { win.acceptLine(); event.accepted = true }
                            Keys.onEscapePressed: function (event) { win.asking = false; event.accepted = true }
                        }
                    }
                }
                Text {
                    width: parent.width
                    text: qsTr("Leave a line empty and press Enter.")
                    color: "#5c5c5c"
                    font.pixelSize: 13
                    font.family: win.face
                    wrapMode: Text.WordWrap
                    horizontalAlignment: win.bodyAlign
                }
                Column {
                    width: parent.width
                    spacing: 6
                    visible: win.step === 0
                    Text {
                        width: parent.width
                        text: qsTr("Weather")
                        color: "#8d8d8d"
                        font.pixelSize: 16
                        font.family: win.face
                        horizontalAlignment: win.bodyAlign
                    }
                    Text {
                        width: parent.width
                        text: win.weatherText()
                        color: "#e4e4e4"
                        font.pixelSize: 16
                        font.family: win.face
                        wrapMode: Text.WordWrap
                        horizontalAlignment: win.bodyAlign
                    }
                }
                Item { width: 1; height: 8 }
            }
        }
    }

    Component.onCompleted: {
        fitWindow()
        if (!startOnSheet)
            backend.fetchWeather()
        if (startHelp)
            win.helpVisible = true
    }

    Rectangle {
        anchors.fill: parent
        visible: win.helpVisible
        color: "#0e0e10"
        z: 10

        MouseArea { anchors.fill: parent }

        Flickable {
            anchors.fill: parent
            anchors.margins: 36
            contentHeight: helpList.implicitHeight
            clip: true

            Column {
                id: helpList
                width: Math.min(640, parent.width)
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 10

                Text {
                    width: parent.width
                    text: qsTr("Shortcuts")
                    color: "#e4e4e4"
                    font.pixelSize: 18
                    font.family: "Noto Sans"
                    bottomPadding: 8
                }

                Repeater {
                    model: {
                        translator.language
                        return [
                            ["Enter", qsTr("Questions")],
                            ["Up    Down", qsTr("Previous line") + "    " + qsTr("Next line")],
                            ["Backspace", qsTr("Delete the line")],
                            ["1 … 8", qsTr("Weather") + " … " + qsTr("Cover")],
                            ["H    L", qsTr("Previous panel") + "    " + qsTr("Next panel")],
                            ["W", qsTr("Fetch the weather")],
                            ["Space", qsTr("Export the sheet")],
                            ["Ctrl+Z", qsTr("Undo")],
                            ["Ctrl+Shift+Z", qsTr("Redo")],
                            ["?", qsTr("Shortcuts")],
                            ["Q", qsTr("Quit")]
                        ]
                    }
                    delegate: Row {
                        required property var modelData
                        width: helpList.width
                        spacing: 22
                        Text {
                            id: key
                            width: Math.max(implicitWidth, 120)
                            text: modelData[0]
                            color: theme.accent
                            font.pixelSize: 15
                            font.family: "Noto Sans"
                        }
                        Text {
                            width: parent.width - key.width - parent.spacing
                            text: modelData[1]
                            color: "#e4e4e4"
                            font.pixelSize: 15
                            font.family: "Noto Sans"
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
}
