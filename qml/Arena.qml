import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: arena
    property string tab: "daily"
    property var battle: null
    property string note
    property bool good: false
    property real until: 0
    property real remaining: 0
    property var result: null
    property string trial
    property var trialOut: null
    property var drafts: ({})
    property bool busy: false
    property bool testing: false
    property string trialError
    readonly property var r: S.arena

    function startBattle(id) { Theme.act("battle_start", {id: id}, function (b) { arena.note = ""; arena.show(b) }) }
    function show(b) { battle = b; until = Date.now() + b.left * 1000; answer.text = ""; answer.take(); tick.restart() }
    function send(timedOut) {
        if (busy || !battle) return
        busy = true
        tick.stop()
        Theme.act("battle_answer", {value: answer.text}, function (r) {
            arena.busy = false
            if (r.result) {
                arena.battle = null
                arena.result = r.result === "won" ? {title: "You won", stars: r.flawless ? 3 : 0, text: (r.xp ? "+" + r.xp + " XP. " : "") + Theme.coinWords(r.coins) + " coins are in your chest."}
                    : {title: "Not this time", stars: 0, text: "You got " + r.n + " of " + r.total + ". The last answer was " + r.answer + ". " + r.tries + " tries left today."}
                return
            }
            arena.good = r.correct
            arena.note = r.correct ? "Right." : (r.late || timedOut === true ? "Time is up. " : "Wrong. ") + "The answer was " + r.answer + "."
            arena.show(r.next)
        }, function () { arena.busy = false; arena.battle = null })
    }
    Timer {
        id: tick
        interval: 250
        repeat: true
        triggeredOnStart: true
        onTriggered: { arena.remaining = Math.max(0, (arena.until - Date.now()) / 1000); if (arena.remaining <= 0) arena.send(true) }
    }

    function openTrial(id) { trial = id; trialOut = null; trialError = ""; editor.text = drafts[id] !== undefined ? drafts[id] : "def solve(x):\n    return x\n"; editor.take() }
    function runTrial() {
        var id = trial
        testing = true; trialError = ""; trialOut = null
        sh.call("sys.trial", {id: id, code: editor.text}, function (ok, data) {
            arena.testing = false
            if (arena.trial !== id) return
            if (ok) arena.trialOut = data; else arena.trialError = data
        })
    }
    function shown(o) {
        if (testing) return "Testing…"
        if (!o) return trialError
        if (o.passed) return "All " + o.total + " tests passed." + (o.xp ? " +" + o.xp + " XP and " + Theme.coinWords(o.coins) + " coins." : "")
        return o.right + " of " + o.total + " tests passed.\nFor solve(" + o.fail.input + ") you gave " + o.fail.got + ", but it should be " + o.fail.expected + "." + (o.out ? "\n\n" + o.out : "")
    }

    Result {
        visible: arena.result !== null
        anchors.fill: parent
        result: arena.result || ({title: "", stars: 0, text: "", retry: ""})
        onBack: arena.result = null
    }

    // ---------- the hall ----------
    ColumnLayout {
        id: hall
        visible: !arena.result && !arena.battle && !arena.trial
        anchors.fill: parent
        spacing: 14
        RowLayout {
            Label { Layout.fillWidth: true; text: "Arena"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
            Price { cost: S.wallet; coinSize: 20; spacing: 14 }
        }
        Tabs { Layout.alignment: Qt.AlignHCenter; list: [["daily", "Daily"], ["bosses", "Bosses"], ["trials", "Code trials"]]; current: arena.tab; onPicked: function (k) { arena.tab = k } }
        Scroll {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true

            // daily
            Card {
                visible: arena.tab === "daily"
                width: parent.width
                height: daily.height + 36
                readonly property var d: arena.r.daily
                Column {
                    id: daily
                    x: 20; y: 18
                    width: parent.width - 40
                    spacing: 12
                    Label { text: "Daily challenge"; size: 22; tight: -0.025; font.weight: Font.DemiBold }
                    Muted { width: parent.width; text: "5 new questions from the lessons you have finished. 60 seconds each, 3 hearts. Win it for 30 XP and 3 silver, or 5 silver with no mistakes." }
                    Row {
                        spacing: 12
                        Cta {
                            readonly property var d: arena.r.daily
                            enabled: arena.r.battle === "daily" || !(d.why || d.won || !d.left)
                            label: arena.r.battle === "daily" ? "Continue" : d.why ? d.why : d.won ? "Won today" : d.left ? "Start" : "No tries left today"
                            onClicked: arena.startBattle("daily")
                        }
                        Muted { anchors.verticalCenter: parent.verticalCenter; text: arena.r.daily.why || arena.r.daily.won ? "" : arena.r.daily.left + " of 3 tries left" }
                    }
                }
            }
            Card {
                visible: arena.tab === "daily"
                width: parent.width
                height: bonus.height + 36
                Column {
                    id: bonus
                    x: 20; y: 18
                    width: parent.width - 40
                    spacing: 6
                    Label { text: "Coin bonus"; size: 16; font.weight: Font.DemiBold }
                    Muted {
                        width: parent.width
                        text: (S.mult > 1 ? "Your " + S.streak + " day streak pays " + Math.round((S.mult - 1) * 100) + "% more coins." : "Learn 3 days in a row and your coins pay 10% more, 7 days 25%, 14 days 50%.")
                              + (arena.r.extra_heart ? " Next battle: one extra heart." : "") + (arena.r.slow_clock ? " Next battle: slow clock." : "")
                    }
                }
            }

            // bosses
            Posters {
                id: posters
                visible: arena.tab === "bosses"
                Repeater {
                    model: arena.r.bosses
                    Poster {
                        readonly property bool current: arena.r.battle === modelData.id
                        readonly property bool off: !current && (modelData.why !== "" || modelData.rematched || !modelData.left)
                        width: posters.cell
                        title: modelData.title
                        sub: modelData.sub + ". " + modelData.total + " questions, " + modelData.sec + " s each."
                        cost: modelData.beaten ? ({b: 10}) : ({g: modelData.gold})
                        lead: modelData.beaten ? "Rematch: " : ""
                        tail: modelData.beaten ? "" : " +" + modelData.xp + " XP"
                        action: current ? "Continue" : modelData.why ? "Locked" : modelData.rematched ? "Won today" : !modelData.left ? "No tries today" : modelData.beaten ? "Rematch" : "Fight"
                        able: !off
                        foot: modelData.why ? modelData.why : off ? "" : modelData.left + " of 3 tries left"
                        onPressed: arena.startBattle(modelData.id)
                        Emblem { size: 64; skin: modelData.art; anchors.centerIn: parent }
                    }
                }
            }

            // code trials
            Muted { visible: arena.tab === "trials"; width: parent.width; text: "Write a function called solve. It is tested on new numbers and words every run." }
            Repeater {
                model: arena.tab === "trials" ? arena.r.trials : []
                LessonRow {
                    number: index + 1; title: modelData.title; sub: modelData.why || modelData.text
                    done: modelData.done; enabled: !modelData.why
                    cost: modelData.coins
                    word: modelData.done ? "Passed" : "+" + modelData.xp + " XP"
                    onClicked: arena.openTrial(modelData.id)
                }
            }
        }
    }

    // ---------- a battle ----------
    ColumnLayout {
        id: fight
        visible: !arena.result && arena.battle !== null
        anchors.fill: parent
        spacing: 14
        RowLayout {
            spacing: 12
            Cta { ghost: true; small: true; label: "Give up"; onClicked: { tick.stop(); Theme.act("battle_quit", {}, function () { arena.battle = null }) } }
            Label { Layout.fillWidth: true; text: arena.battle ? arena.battle.title : ""; size: 22; tight: -0.025; font.weight: Font.DemiBold }
            Pips { shape: "heart"; count: arena.battle ? arena.battle.hearts : 0 }
            Muted { text: arena.battle ? arena.battle.n + " of " + arena.battle.total + " right" : ""; wrapMode: Text.NoWrap }
        }
        Bar { Layout.fillWidth: true; value: arena.battle ? arena.battle.n / arena.battle.total : 0 }
        Bar { Layout.fillWidth: true; slide: 250; fill: Theme.streak; value: arena.battle ? arena.remaining / arena.battle.sec : 0 }
        Scroll {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Label { visible: !!arena.note; width: parent.width; text: arena.note; wrapMode: Text.Wrap; font.weight: Font.DemiBold; color: arena.good ? Theme.accent : Theme.lesson }
            Label { width: parent.width; text: arena.battle ? arena.battle.q : ""; size: 16; font.weight: Font.DemiBold; wrapMode: Text.Wrap }
            CodeBlock { visible: !!(arena.battle && arena.battle.code); width: parent.width; text: arena.battle ? arena.battle.code : "" }
            Row {
                spacing: 12
                width: parent.width
                Field { id: answer; width: parent.width - go.width - 12; hint: "Your answer"; onAccepted: arena.send(false) }
                Cta { id: go; label: "Answer"; onClicked: arena.send(false) }
            }
            Muted { text: Math.ceil(arena.remaining) + " seconds" }
        }
    }

    // ---------- a code trial ----------
    ColumnLayout {
        id: trialView
        visible: !arena.result && !!arena.trial
        anchors.fill: parent
        spacing: 14
        readonly property var t: (arena.r.trials || []).filter(function (x) { return x.id === arena.trial })[0] || ({title: "", text: "", example: "", coins: {}})
        RowLayout {
            spacing: 12
            Cta { ghost: true; small: true; label: "Back"; onClicked: arena.trial = "" }
            Label { Layout.fillWidth: true; text: trialView.t.title; size: 22; tight: -0.025; font.weight: Font.DemiBold }
            Price { cost: trialView.t.coins }
            Cta { label: "Run tests"; enabled: !arena.testing; onClicked: arena.runTrial() }
        }
        Muted { Layout.fillWidth: true; text: trialView.t.text + " Example: " + trialView.t.example + "." }
        Editor {
            id: editor
            Layout.fillWidth: true
            Layout.fillHeight: true
            onTextChanged: if (arena.trial) arena.drafts[arena.trial] = text
        }
        Editor { Layout.fillWidth: true; Layout.preferredHeight: 120; text: arena.shown(arena.trialOut); enabled: false }
    }

    Enter { id: toList; item: list; rise: 16; from: 1; time: 450 }
    Enter { id: toHall; item: hall; rise: 16; from: 1; time: 450 }
    Enter { id: toFight; item: fight; rise: 22; from: 0.98; time: 500 }
    Enter { id: toTrial; item: trialView; rise: 22; from: 0.98; time: 500 }
    onTabChanged: toList.go()
    readonly property int place: result ? 3 : battle ? 1 : trial ? 2 : 0
    onPlaceChanged: place === 0 ? toHall.go() : place === 1 ? toFight.go() : place === 2 ? toTrial.go() : 0
}
