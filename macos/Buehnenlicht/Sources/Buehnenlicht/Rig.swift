import AppKit

extension Desk {
    func openRig() {
        guard unlocked else { return }
        guard live == nil && started == nil else {
            notice("Bitte zuerst den Ablauf stoppen und „Licht aus“ wählen. Die Einrichtung braucht eine dunkle Bühne.")
            return
        }
        stop()
        mode = .rig
        setupStep = 0
        render()
    }
    func rig() {
        let engine = lighting
        let titles = ["Scheinwerfer","Gerät und Modus","Adresse am Gerät","Position und Name","Prüfen und speichern"]
        label(titles[setupStep],22,80,745,28)
        if setupStep == 0 {
            button("Fertig",845,75,170) {
                engine.clear()
                self.mode = .home
                self.render()
            }
            button("+ Scheinwerfer",22,135,210,43,true) {
                self.lamp = Lamp()
                self.editLamp = nil
                self.lamp.start = (engine.lamps.map { $0.end }.max() ?? 0)+1
                self.setupStep = 1
                self.render()
            }
            button(engine.enabled ? "Art-Net ausschalten" : "Art-Net verbinden …",248,135,210,43) {
                if engine.enabled { engine.disable(); self.render() }
                else { self.network() }
            }
            label(engine.enabled ? "Ziel  \(engine.target)   ·   Port-Adresse \(engine.portAddress)" :
                  "Offline · Die Bühne bleibt unverändert.",480,146,520)
            if engine.lamps.isEmpty {
                label("Beginne mit einem Scheinwerfer. Halte die Modellbezeichnung und das Handbuch bereit.",25,235,980,18)
                label("Für den ersten Versuch eignet sich auch ein Standard-Dimmer ohne angeschlossene Geräte.",25,280,980)
            }
            let last = max(0,(engine.lamps.count-1)/5)
            rigPage = min(last,rigPage)
            for i in engine.lamps.indices.dropFirst(5*rigPage).prefix(5) {
                let row = engine.lamps[i]
                let y = CGFloat(202+61*(i%5))
                label("\(row.name)    ·    \(areas[row.zone])",24,y,540,18)
                label("DMX \(row.start)–\(row.end)   ·   \(row.profile.description)",24,y+24,570,13).textColor = .secondaryLabelColor
                button("Ändern",610,y,105) {
                    engine.clear()
                    self.lamp = row
                    self.editLamp = i
                    self.setupStep = 1
                    self.render()
                }
                button(engine.enabled ? "Live testen" : "Simulieren",730,y,145) {
                    engine.clear()
                    if engine.enabled && !self.confirm("Nur „\(row.name)“ für drei Sekunden testen? Alle anderen Kanäle bleiben auf 0.", "Testen") { return }
                    engine.testing = i
                    engine.until = self.now+3
                }
                button("Entfernen",890,y,125) {
                    engine.clear()
                    if self.confirm("„\(row.name)“ aus allen Produktionen entfernen?", "Entfernen") {
                        engine.lamps.remove(at:i)
                        engine.save()
                        self.render()
                    }
                }
            }
            if rigPage > 0 { button("‹",22,520,55) { self.rigPage -= 1; self.render() } }
            if rigPage < last { button("›",88,520,55) { self.rigPage += 1; self.render() } }
            meter = label("",155,526,830,15)
            label("Test • 3 Sekunden bei 20 % Sollwert. Alle übrigen DMX-Kanäle stehen auf null.",22,585,790,15)
            button("Test stoppen",845,572,170) { engine.clear() }
            return
        }
        label("Schritt \(setupStep) von 4",830,85,180)
        let search = NSSearchField(frame:NSRect(x:24,y:189,width:625,height:34))
        let list = NSPopUpButton(frame:NSRect(x:22,y:253,width:980,height:34),pullsDown:false)
        let value = NSTextField(frame:NSRect(x:24,y:220,width:425,height:38))
        value.font = .systemFont(ofSize:21)
        let selection = NSSegmentedControl(labels:areas,trackingMode:.selectOne,target:nil,action:nil)
        selection.frame = NSRect(x:22,y:335,width:690,height:40)
        selection.selectedSegment = lamp.zone
        var results: [Profile] = []
        func filterProfiles() {
            list.removeAllItems()
            let term = search.stringValue.trimmingCharacters(in:.whitespacesAndNewlines)
            let matches = Profile.catalog.filter { term.isEmpty || $0.description.localizedCaseInsensitiveContains(term) }
            results = Array(matches.prefix(150))
            if term.isEmpty && !results.contains(self.lamp.profile) { results.insert(self.lamp.profile,at:0) }
            for (i,p) in results.enumerated() {
                list.menu?.addItem(withTitle:"\(i+1)   \(p.description)",action:nil,keyEquivalent:"")
            }
            if let i = results.firstIndex(of:self.lamp.profile) { list.selectItem(at:i) }
            else if !results.isEmpty { list.selectItem(at:0) }
            else { list.addItem(withTitle:"Keine Treffer. Prüfe die Schreibweise.") }
        }
        switch setupStep {
        case 1:
            label("Welche Bezeichnung steht auf dem Gehäuse?",24,141,940,20)
            search.placeholderString = "Hersteller oder Modell"
            view.addSubview(search)
            view.addSubview(list)
            button("Suchen",670,185,170) { filterProfiles() }
            if let trigger = view.subviews.last as? Tap {
                search.target = trigger
                search.action = #selector(Tap.fire)
            }
            filterProfiles()
            label("Wähle genau den Kanalmodus, der am Gerät eingestellt ist.",24,322,970)
            label("Die Kanalzahl allein reicht nicht aus. Vergleiche die Reihenfolge mit dem Handbuch.",24,362,980)
            label("\(Profile.catalog.count) Modi · erste 150 Treffer je Suche",24,406,950)
        case 2:
            label("Welche DMX-Startadresse zeigt das Display an?",24,145,960,20)
            value.stringValue = String(lamp.start)
            view.addSubview(value)
            label("Beispiel   d017 bedeutet Adresse 17. Trage hier 17 ein.",24,289,980)
            label("\(lamp.profile.description)",24,355,960)
            label("Die App prüft die Belegung. Die Adresse stellst du direkt am Scheinwerfer ein.",24,403,990)
        case 3:
            label("Wie möchtest du den Scheinwerfer nennen?",24,148,990,20)
            value.stringValue = lamp.name.isEmpty ? "Licht \(lamp.start)" : lamp.name
            view.addSubview(value)
            label("Welchen Bereich beleuchtet er?",24,291,970,18)
            view.addSubview(selection)
            label("„Ganze Bühne“ als Szene aktiviert alle Bereiche. Einzelbereiche verwenden nur ihre eigenen Geräte.",24,411,985,15)
        default:
            label(lamp.name+"   ·   "+areas[lamp.zone],24,147,965,22)
            label(lamp.profile.description,24,194,980)
            label("DMX \(lamp.start) bis \(lamp.end)",24,234,940,20)
            let channels = NSTextView(frame:NSRect(x:0,y:0,width:930,height:120))
            channels.isEditable = false
            channels.font = .monospacedSystemFont(ofSize:15,weight:.medium)
            channels.string = lamp.profile.roles.enumerated().map { "\(lamp.start+$0.offset) \($0.element)" }.joined(separator:"   ")
            let scroll = NSScrollView(frame:NSRect(x:24,y:273,width:967,height:119))
            scroll.hasVerticalScroller = true
            scroll.documentView = channels
            view.addSubview(scroll)
            label("D Dimmer   R Rot   G Grün   B Blau   W Weiß   A Amber   – bleibt auf 0",24,412,990)
            label("Prüfe die Belegung. Bewegung, Shutter und Sonderfunktionen werden nicht gesteuert.",24,451,980)
            label("Teste erst nach dem Speichern. Bei geschlossenem Shutter kann das Gerät dunkel bleiben.",24,488,990,15)
        }
        button("Abbrechen",22,570,150) { self.setupStep = 0; self.render() }
        if setupStep > 1 {
            button("Zurück",615,570,165) { self.setupStep -= 1; self.render() }
        }
        button(setupStep == 4 ? "Speichern" : "Weiter",800,570,210,42,true) {
            guard self.unlocked else { return }
            switch self.setupStep {
            case 1:
                guard results.indices.contains(list.indexOfSelectedItem) else { self.notice("Bitte ein Modell auswählen."); return }
                self.lamp.profile = results[list.indexOfSelectedItem]
            case 2:
                self.lamp.start = Int(value.stringValue) ?? 0
                var others = engine.lamps
                if let i = self.editLamp { others.remove(at:i) }
                if let problem = self.lamp.problem(others) { self.notice(problem); return }
            case 3:
                self.lamp.name = value.stringValue.trimmingCharacters(in:.whitespacesAndNewlines)
                self.lamp.zone = selection.selectedSegment
                guard !self.lamp.name.isEmpty && self.lamp.zone >= 0 else { self.notice("Bitte Namen und Bereich wählen."); return }
            default:
                if let i = self.editLamp { engine.lamps[i] = self.lamp }
                else { engine.lamps.append(self.lamp); self.rigPage = (engine.lamps.count-1)/5 }
                engine.save()
                self.setupStep = 0
                self.render()
                return
            }
            self.setupStep += 1
            self.render()
        }
    }

    func confirm(_ question:String,_ action:String) -> Bool {
        let a = NSAlert()
        a.messageText = question
        a.addButton(withTitle:"Abbrechen")
        a.addButton(withTitle:action)
        return a.runModal() == .alertSecondButtonReturn
    }

    func network() {
        guard lighting.ready, !lighting.lamps.isEmpty else { notice("Zuerst einen Scheinwerfer speichern und die Engine starten lassen."); return }
        let a = NSAlert()
        a.messageText = "Art-Net an einen Empfänger senden"
        a.informativeText = "IPv4-Adresse des Empfängers und Art-Net-Port-Adresse (0–32767). Die Ausgabe belegt alle 512 Kanäle. Nicht belegte Kanäle senden 0. Nur für ein eigenes, geprüftes Lichtuniversum verwenden."
        let host = NSTextField(string:UserDefaults.standard.string(forKey:"NodeIP") ?? "127.0.0.1")
        let port = NSTextField(string:String(UserDefaults.standard.integer(forKey:"NodePort")))
        let fields = NSStackView(views:[NSTextField(labelWithString:"IPv4"),host,NSTextField(labelWithString:"Universum"),port])
        fields.frame = NSRect(x:0,y:0,width:390,height:36)
        host.widthAnchor.constraint(equalToConstant:155).isActive = true
        port.widthAnchor.constraint(equalToConstant:75).isActive = true
        a.accessoryView = fields
        a.addButton(withTitle:"Abbrechen")
        a.addButton(withTitle:"Ausgabe aktivieren")
        guard a.runModal() == .alertSecondButtonReturn else { return }
        guard let n = Int(port.stringValue), lighting.enable(host.stringValue,n) else {
            notice("Ausgabe nicht möglich. Prüfe IPv4-Adresse, Universum und Netzwerk."); return
        }
        UserDefaults.standard.set(host.stringValue,forKey:"NodeIP")
        UserDefaults.standard.set(n,forKey:"NodePort")
        render()
    }
}
