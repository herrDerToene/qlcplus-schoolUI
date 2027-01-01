import UniformTypeIdentifiers
import AppKit
import LocalAuthentication
import AVFoundation

final class Caption: NSTextField { override func hitTest(_ point:NSPoint) -> NSView? { nil } }
final class Canvas: NSView {
    override var isFlipped: Bool { true }
}
final class Tap: NSButton {
    var run: (() -> Void)?
    @objc func fire() { run?() }
}
final class Dial: NSSlider {
    var change: ((Double)->Void)?
    @objc func moveValue() { change?(doubleValue) }
}

final class Desk: NSObject, NSApplicationDelegate {
    let view = Canvas(frame:NSRect(x:0,y:0,width:1040,height:640))
    var window: NSWindow!
    var shows = [
        Show(name:"Schulbetrieb",cues:[
            Cue(name:"Einlass"), Cue(name:"Ganze Bühne",tone:1),
            Cue(name:"Halbe Bühne",tone:1,zone:1), Cue(name:"Flügel",zone:2),
            Cue(name:"Film",tone:2,level:35), Cue(name:"Pause",tone:4)]),
        Show(name:"Musical – Sternenreise",cues:[
            Cue(name:"Ouvertüre"), Cue(name:"Sternenhimmel",tone:3,motion:true),
            Cue(name:"Mondtanz",tone:2,zone:2), Cue(name:"Finale",tone:1)]),
        Show(name:"Adventskonzert",cues:[Cue(name:"Einlass"),Cue(name:"Chor",tone:1),Cue(name:"Applaus",tone:4)])]
    var project = 0, page = 0, index = 0
    var show: Show { shows[project] }
    var unlocked = false
    var master = 80.0 {
        didSet { masterLabel?.stringValue = "Master  \(Int(master)) %" }
    }
    weak var masterLabel: NSTextField?
    var live: Cue?
    var liveProject = -1
    var liveIndex = -1
    var player: AVAudioPlayer?
    var started: TimeInterval?
    var stages: [Stage] = []
    var clock: NSTextField?
    var draft = Cue(name:"Neue Szene")
    var step = 0
    var creating = false
    enum Mode { case home, edit, wizard, performance, rig }
    let lighting = Lighting()
    var lamp = Lamp()
    var editLamp: Int?
    var setupStep = 0, rigPage = 0
    weak var meter: NSTextField?
    weak var outputLabel: NSTextField?
    func applicationWillTerminate(_ notification: Notification) {
        lighting.disable()
        if lighting.process.isRunning { lighting.process.terminate() }
    }
    var mode = Mode.home
    var now: TimeInterval { ProcessInfo.processInfo.systemUptime }

    func applicationDidFinishLaunching(_ notification: Notification) {
        if let data = UserDefaults.standard.data(forKey:"Buehnenlicht.V1"),
           let saved = try? JSONDecoder().decode([Show].self,from:data),
           !saved.isEmpty, saved.allSatisfy({ !$0.cues.isEmpty && $0.cues.allSatisfy {
               tones.indices.contains($0.tone) && areas.indices.contains($0.zone) && $0.seconds > 0
           } }) { shows = saved }
        let menu = NSMenu()
        let item = menu.addItem(withTitle:"Bühnenlicht",action:nil,keyEquivalent:"")
        let appMenu = NSMenu()
        item.submenu = appMenu
        appMenu.addItem(withTitle:"Beenden",action:#selector(NSApplication.terminate(_:)),keyEquivalent:"q")
        let edit = menu.addItem(withTitle:"Bearbeiten",action:nil,keyEquivalent:"")
        let commands = NSMenu(title:"Bearbeiten")
        edit.submenu = commands
        commands.addItem(withTitle:"Ausschneiden", action:#selector(NSText.cut(_:)),keyEquivalent:"x")
        commands.addItem(withTitle:"Kopieren", action:#selector(NSText.copy(_:)),keyEquivalent:"c")
        commands.addItem(withTitle:"Einsetzen", action:#selector(NSText.paste(_:)),keyEquivalent:"v")
        commands.addItem(withTitle:"Alles auswählen", action:#selector(NSText.selectAll(_:)),keyEquivalent:"a")
        NSApp.mainMenu = menu
        window = NSWindow(contentRect:view.bounds,styleMask:[.titled,.closable,.miniaturizable],backing:.buffered,defer:false)
        window.title = "Bühnenlicht"
        window.appearance = NSAppearance(named:.darkAqua)
        window.contentView = view
        window.center()
        render()
        window.makeKeyAndOrderFront(nil)
        NSApp.activate(ignoringOtherApps:true)
        Timer.scheduledTimer(timeInterval:0.05,target:self,selector:#selector(tick),userInfo:nil,repeats:true)
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ sender:NSApplication)->Bool { true }
    func save() {
        guard unlocked, let data = try? JSONEncoder().encode(shows) else { return }
        UserDefaults.standard.set(data,forKey:"Buehnenlicht.V1")
    }
    @discardableResult
    func label(_ title:String,_ x:CGFloat,_ y:CGFloat,_ width:CGFloat,_ size:CGFloat = 16)->NSTextField {
        let field = Caption(labelWithString:title)
        field.frame = NSRect(x:x,y:y,width:width,height:size+10)
        field.font = .systemFont(ofSize:size,weight:.semibold)
        field.lineBreakMode = .byTruncatingTail
        view.addSubview(field)
        return field
    }
    func button(_ title:String,_ x:CGFloat,_ y:CGFloat,_ width:CGFloat,_ height:CGFloat = 38,
                _ active:Bool = false,_ action:@escaping ()->Void) {
        let b = Tap(frame:NSRect(x:x,y:y,width:width,height:height))
        b.title = title
        b.isBordered = false
        b.font = .systemFont(ofSize:height > 90 ? 20 : 15,weight:.semibold)
        b.contentTintColor = active ? .systemMint : .white
        b.wantsLayer = true
        b.layer?.cornerRadius = 10
        b.layer?.backgroundColor = NSColor(white:0.21,alpha:1).cgColor
        b.layer?.borderWidth = active ? 2 : 0.6
        b.layer?.borderColor = (active ? NSColor.systemMint : NSColor.darkGray).cgColor
        b.run = action
        b.target = b
        b.action = #selector(Tap.fire)
        view.addSubview(b)
    }
    func slider(_ value:Double,_ rect:NSRect,_ change:@escaping (Double)->Void) {
        let s = Dial(frame:rect)
        s.isVertical = rect.height > rect.width
        s.minValue = 0
        s.maxValue = 100
        s.doubleValue = value
        s.isContinuous = true
        s.change = change
        s.target = s
        s.action = #selector(Dial.moveValue)
        view.addSubview(s)
    }
    @discardableResult
    func stage(_ cue:Cue,_ rect:NSRect,_ power:Double = 1)->Stage {
        let v = Stage(frame:rect)
        v.cue = cue
        v.power = power
        stages.append(v)
        view.addSubview(v)
        return v
    }
    func render() {
        view.subviews.forEach { $0.removeFromSuperview() }
        stages.removeAll()
        clock = nil
        label("Bühnenlicht",22,20,155,21)
        if mode != .wizard && mode != .rig {
            button(show.name+"  ▾",180,15,270) { self.choose() }
            if unlocked {
                button(mode == .edit ? "Startseite" : "Bearbeiten",465,15,125) {
                    self.stop()
                    self.mode = self.mode == .edit ? .home : .edit
                    self.render()
                }
            }
            button(unlocked ? "🔓 Sperren" : "🔒 Entsperren",610,15,155) { self.lock() }
        }
        outputLabel = label(lighting.status,790,22,244,15)
        if unlocked && mode == .home {
            button("Scheinwerfer",290,75,165) { self.openRig() }
        }
        switch mode {
        case .home: home()
        case .edit, .performance: editor()
        case .wizard: wizard()
        case .rig: rig()
        }
        if mode != .wizard && mode != .rig {
            label("Aktiv  ·  "+(live?.name ?? "Licht aus"),24,592,575,17).textColor = .systemMint
            masterLabel = label("Master  \(Int(master)) %",655,592,180)
            button("Licht aus",865,582,150) {
                self.started = nil
                self.live = nil
                self.lighting.clear()
                self.liveIndex = -1
                self.render()
            }
        }
    }
    func lock() {
        if unlocked {
            unlocked = false
            if mode == .edit { mode = .home }
            render()
            return
        }
        LAContext().evaluatePolicy(.deviceOwnerAuthentication,localizedReason:"Lichtszenen bearbeiten") { ok,_ in
            DispatchQueue.main.async {
                if ok { self.unlocked = true; self.render() }
                else { self.notice("Bearbeitung bleibt gesperrt.") }
            }
        }
    }
    func notice(_ text:String) {
        let a = NSAlert()
        a.messageText = text
        a.runModal()
    }
    func choose() {
        let alert = NSAlert()
        alert.messageText = "Konfiguration laden"
        alert.informativeText = "Licht bleibt erhalten. Musik und Ablauf stoppen beim Wechsel."
        let list = NSPopUpButton(frame:NSRect(x:0,y:0,width:300,height:32),pullsDown:false)
        list.addItems(withTitles:shows.map { $0.name })
        list.selectItem(at:project)
        alert.accessoryView = list
        alert.addButton(withTitle:"Laden")
        alert.addButton(withTitle:"Abbrechen")
        if alert.runModal() == .alertFirstButtonReturn {
            stop()
            project = list.indexOfSelectedItem
            index = 0
            page = 0
            mode = .home
            render()
        }
    }
    func home() {
        label("Licht wählen",24,79,340,29)
        if page > 0 { button("‹",470,75,42) { self.page -= 1; self.render() } }
        if show.cues.count > (page+1)*6 { button("›",522,75,42) { self.page += 1; self.render() } }
        button("Aufführung  ▶",620,75,190) { self.mode = .performance; self.render() }
        for i in show.cues.indices.dropFirst(page*6).prefix(6) {
            let cue = show.cues[i]
            let x = CGFloat(24+266*(i%3)), y = CGFloat(134+215*((i%6)/3))
            let on = liveProject == project && liveIndex == i
            button("",x,y,252,200,on) { self.play(i,false) }
            view.subviews.last?.setAccessibilityLabel(cue.name)
            stage(cue,NSRect(x:x+5,y:y+5,width:242,height:146),on ? master/100 : 1)
            let caption = label((on ? "✓  " : "")+cue.name,x+6,y+160,240,20)
            caption.alignment = .center
            caption.textColor = on ? .systemMint : .white
        }
        label("Master",877,142,130,23)
        let percent = label("\(Int(master)) %",870,188,155,30)
        slider(master,NSRect(x:900,y:250,width:34,height:275)) { value in
            self.master = value
            percent.stringValue = "\(Int(value)) %"
            if self.liveProject == self.project && self.liveIndex >= 0 && self.liveIndex/6 == self.page {
                self.stages[self.liveIndex%6].power = value/100
                self.stages[self.liveIndex%6].needsDisplay = true
            }
        }
    }
    func stop() {
        started = nil
        player?.stop()
        player = nil
    }
    func play(_ i:Int,_ auto:Bool) {
        stop()
        index = i
        page = i/6
        liveProject = project
        liveIndex = i
        let cue = show.cues[i]
        live = cue
        if let file = cue.audio {
            do {
                player = try AVAudioPlayer(contentsOf:URL(fileURLWithPath:file))
                if player?.play() != true { notice("Musik konnte nicht starten.") }
            } catch { notice("Audiodatei fehlt oder ist nicht lesbar.") }
        }
        started = auto ? now : nil
        render()
    }
    @objc func tick() {
        lighting.tick(live,master)
        outputLabel?.stringValue = lighting.status
        outputLabel?.textColor = lighting.enabled ? .systemMint : .systemOrange
        if let i = lighting.testing {
            let item = lighting.lamps[i]
            meter?.stringValue = item.name+"   ·   "+(item.start...item.end).prefix(10).map {
                "\($0) → \(lighting.lastFrame[$0-1])"
            }.joined(separator:"   ")
        } else { meter?.stringValue = "Bereit" }
        for v in stages where v.cue.motion { v.needsDisplay = true }
        guard let start = started else { return }
        let remaining = show.cues[index].seconds - (now-start)
        clock?.stringValue = "Noch \(Int(ceil(max(0,remaining)))) s"
        if remaining <= 0 {
            if index+1 < show.cues.count { play(index+1,true) }
            else { stop(); render() }
        }
    }
    func editor() {
        let editing = mode == .edit && unlocked
        label(editing ? "Ablauf bearbeiten" : "Aufführung",22,80,360,26)
        button(editing ? "+ Szene" : "Startseite",820,75,195) {
            if editing { self.begin(true) }
            else { self.stop(); self.mode = .home; self.render() }
        }
        let first = max(0,min(index-2,show.cues.count-6))
        for i in show.cues.indices.dropFirst(first).prefix(6) {
            let cue = show.cues[i]
            button("\(i+1)   \(cue.name)   ·   \(Int(cue.seconds)) s"+(cue.audio == nil ? "" : "   ♫"),
                   22,130+CGFloat(i-first)*52,420,46,index == i) {
                self.stop()
                self.index = i
                self.page = i/6
                self.render()
            }
        }
        let cue = show.cues[index]
        label("Vorschau   ·   "+cue.name,470,128,530,18)
        stage(cue,NSRect(x:470,y:165,width:545,height:255),master/100)
        if editing {
            button("Szene ändern",22,465,170) { self.begin(false) }
            for (offset,title) in [(-1,"↑"),(1,"↓")] {
                button(title,offset < 0 ? 205 : 265,465,50) {
                    let j = self.index+offset
                    guard self.show.cues.indices.contains(j) else { return }
                    self.shows[self.project].cues.swapAt(self.index,j)
                    self.index = j
                    self.page = j/6
                    self.liveIndex = -1
                    self.save()
                    self.render()
                }
            }
            button("Zur Aufführung",470,465,210,44,true) { self.mode = .performance; self.render() }
            label("Reihenfolge mit ↑ ↓ ändern",22,520,380)
        } else {
            button("▶ Auswahl starten",22,465,198,48,true) { self.play(self.index,false) }
            button("Weiter  →",230,465,160,48) {
                if self.index+1 < self.show.cues.count { self.play(self.index+1,false) }
            }
            button("Automatisch",404,465,150,48) { self.play(self.index,true) }
            button("■ Ablauf & Ton stoppen",565,465,235,48) { self.stop(); self.render() }
            clock = label("",830,478,175)
            let value = label("Master \(Int(master)) %",22,535,160)
            slider(master,NSRect(x:175,y:530,width:400,height:32)) { v in
                self.master = v
                value.stringValue = "Master \(Int(v)) %"
                self.stages.first?.power = v/100
                self.stages.first?.needsDisplay = true
            }
        }
    }
    func begin(_ new:Bool) {
        guard unlocked else { return }
        creating = new
        draft = new ? Cue(name:"Neue Szene") : show.cues[index]
        mode = .wizard
        step = 0
        render()
    }
    func wizard() {
        let titles = ["Was soll beleuchtet werden?","Wie soll das Licht wirken?","Wie läuft die Szene ab?","Auf der Startseite anzeigen"]
        label("Szene einrichten    /    \(step+1) von 4",24,75,650)
        label(titles[step],24,112,980,28)
        let preview = stage(draft,NSRect(x:24,y:173,width:540,height:325))
        if step == 0 {
            for (i,title) in areas.enumerated() {
                button(title,600,185+CGFloat(i)*65,400,52,i == draft.zone) {
                    self.draft.zone = i
                    self.render()
                }
            }
        } else if step == 1 {
            for (i,title) in ["Warmweiß","Neutral","Blau","Violett","Rot"].enumerated() {
                button(title,600,175+CGFloat(i)*45,400,39,draft.tone == i) {
                    self.draft.tone = i
                    self.render()
                }
            }
            let brightness = label("Helligkeit   \(Int(draft.level)) %",600,418,400)
            slider(draft.level,NSRect(x:600,y:450,width:390,height:35)) { v in
                self.draft.level = v
                preview.cue = self.draft
                preview.needsDisplay = true
                brightness.stringValue = "Helligkeit   \(Int(v)) %"
            }
        } else if step == 2 {
            let duration = label("Dauer   \(Int(draft.seconds)) s",600,180,400)
            slider((draft.seconds-1)/5,NSRect(x:600,y:220,width:390,height:35)) { v in
                self.draft.seconds = (v*5).rounded()+1
                duration.stringValue = "Dauer   \(Int(self.draft.seconds)) s"
            }
            button(draft.motion ? "Schwenken aktiv" : "Schwenken einschalten",600,270,400,46,draft.motion) {
                self.draft.motion.toggle()
                self.render()
            }
            button("Musik auswählen …",600,335,400) {
                let panel = NSOpenPanel()
                panel.allowedContentTypes = [.audio]
                if panel.runModal() == .OK { self.draft.audio = panel.url?.path; self.render() }
            }
            if let file = draft.audio {
                label(URL(fileURLWithPath:file).lastPathComponent,600,390,400)
                button("Musik entfernen",600,430,200) { self.draft.audio = nil; self.render() }
            }
        }
        let name = NSTextField(string:draft.name)
        if step == 3 {
            label("Name der Szene",600,235,380)
            name.frame = NSRect(x:600,y:275,width:390,height:36)
            name.font = .systemFont(ofSize:21)
            view.addSubview(name)
            label("Die Szene erscheint als eigene Taste.",600,335,420)
        }
        button("Abbrechen",22,570,145) { self.mode = .edit; self.render() }
        if step > 0 {
            button("Zurück",635,570,140) { self.draft.name = name.stringValue; self.step -= 1; self.render() }
        }
        button(step == 3 ? "Speichern" : "Weiter",790,570,220,42,true) {
            guard self.unlocked else { return }
            if self.step < 3 { self.step += 1; self.render(); return }
            let title = name.stringValue.trimmingCharacters(in:.whitespacesAndNewlines)
            guard !title.isEmpty else { self.notice("Bitte einen Namen eingeben."); return }
            self.draft.name = title
            if self.creating {
                self.index = self.show.cues.count
                self.shows[self.project].cues.append(self.draft)
            } else {
                self.shows[self.project].cues[self.index] = self.draft
                self.liveIndex = -1
            }
            self.page = self.index/6
            self.save()
            self.mode = .edit
            self.render()
        }
    }
}

if CommandLine.arguments.contains("--check-engine") {
    checkEngine()
    exit(0)
}

let app = NSApplication.shared
let desk = Desk()
app.setActivationPolicy(.regular)
app.delegate = desk
app.run()
