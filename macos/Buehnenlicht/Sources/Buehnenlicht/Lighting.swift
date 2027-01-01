import Foundation
import Darwin

struct Profile: Codable, Hashable {
    let model: String
    let mode: String
    let roles: String
    var description: String { "\(model) • \(mode) • \(roles.count) Kanäle" }
    static let basic = [
        Profile(model:"Standard", mode:"Dimmer", roles:"D"),
        Profile(model:"Standard", mode:"RGB", roles:"RGB"),
        Profile(model:"Standard", mode:"RGBW", roles:"RGBW"),
        Profile(model:"Standard", mode:"Dimmer + RGB", roles:"DRGB")
    ]
    static let catalog: [Profile] = {
        guard let url = Bundle.main.url(forResource:"modes",withExtension:"json"),
              let data = try? Data(contentsOf:url),
              let rows = try? JSONDecoder().decode([Profile].self,from:data) else { return basic }
        return basic + Set(rows).sorted { $0.description < $1.description }
    }()
}

struct Lamp: Codable {
    var name = ""
    var profile = Profile.basic[0]
    var start = 1
    var zone = 0
    var end: Int { start + profile.roles.count - 1 }
    func problem(_ others:[Lamp]) -> String? {
        guard (1...512).contains(start), !profile.roles.isEmpty, end <= 512 else {
            return "Die Kanäle müssen zwischen 1 und 512 liegen."
        }
        if let other = others.first(where:{ start <= $0.end && end >= $0.start }) {
            return "\(other.name) belegt bereits \(other.start)–\(other.end)."
        }
        guard profile.roles.contains(where: { $0 != "-" }) else {
            return "Dieser Modus hat keine unterstützten Lichtkanäle. Wähle einen einfachen Dimmer- oder RGB-Modus."
        }
        return nil
    }
}

final class Lighting {
    var lamps: [Lamp] = []
    let process = Process()
    private let input = Pipe(), output = Pipe()
    private var busy = false
    private var request = Data()
    private var requestedAt = 0.0
    private var result = Data(repeating:0,count:512)
    private var generation = 0
    private var fd: Int32 = -1
    private var destination = sockaddr_in()
    private(set) var portAddress = 0
    var target = ""
    var enabled: Bool { fd >= 0 }
    var fault = ""
    var ready = false
    var lastFrame: Data { result }
    var testing: Int?
    var until = 0.0
    var status: String {
        if !fault.isEmpty { return fault }
        if !ready { return "Engine startet …" }
        if testing != nil { return enabled ? "Art-Net · Test" : "Vorschau · Test" }
        return enabled ? "Art-Net · U \(portAddress)" : "QLC+ · Offline"
    }
    init() {
        if let data = UserDefaults.standard.data(forKey:"SchoolRig1"),
           let rows = try? JSONDecoder().decode([Lamp].self,from:data) {
            for l in rows where l.problem(lamps) == nil && (0...3).contains(l.zone) { lamps.append(l) }
        }
        signal(SIGPIPE, SIG_IGN)
        process.executableURL = Bundle.main.bundleURL.appendingPathComponent("Contents/Helpers/SchoolEngine.app/Contents/MacOS/SchoolEngine")
        process.standardInput = input
        process.standardOutput = output
        do { try process.run() } catch { fault = "Engine fehlt" }
    }
    func save() {
        UserDefaults.standard.set(try? JSONEncoder().encode(lamps),forKey:"SchoolRig1")
    }
    static func frame(_ lamps:[Lamp],_ cue:Cue?,_ master:Double,_ test:Int?) -> Data {
        var bytes = Data(repeating:0,count:513)
        bytes[0] = test == nil ? UInt8(clamping:Int((master*255/100).rounded())) : 255
        let colors = [[255,180,95,80,100],[255,255,255,255,0],[25,70,255,0,0],
                      [155,35,255,0,0],[255,0,0,0,0]]
        for (i,lamp) in lamps.enumerated() {
            if let t = test { if i != t { continue } }
            else {
                guard let cue = cue, cue.zone == 0 || cue.zone == lamp.zone else { continue }
            }
            let rgb = colors[test == nil ? (cue?.tone ?? 1) : 1]
            let level = test == nil ? (cue?.level ?? 0)/100 : 0.20
            let roles = lamp.profile.roles
            for (offset, role) in roles.enumerated() {
                let v: Double
                switch role {
                case "D": v = 255 * level
                case "R","G","B","W","A":
                    let idx = Array("RGBWA").firstIndex(of:role)!
                    let color = test != nil ? 255 : rgb[idx]
                    v = Double(color) * (roles.contains("D") ? 1 : level)
                default: continue
                }
                bytes[lamp.start+offset] = UInt8(clamping:Int(v.rounded()))
            }
        }
        return bytes
    }
    func enable(_ host:String,_ universe:Int) -> Bool {
        guard ready, !enabled, (0...32767).contains(universe),
              inet_pton(AF_INET,host,&destination.sin_addr) == 1 else { return false }
        let ip = UInt32(bigEndian:destination.sin_addr.s_addr)
        guard ip >> 24 > 0, ip >> 24 < 224, ip & 255 != 255 else { return false }
        destination.sin_len = UInt8(MemoryLayout<sockaddr_in>.size)
        destination.sin_family = sa_family_t(AF_INET)
        destination.sin_port = UInt16(6454).bigEndian
        fd = socket(AF_INET, SOCK_DGRAM, 0)
        guard enabled else { return false }
        portAddress = universe
        target = host
        fault = ""
        clear()
        return enabled
    }
    static func packet(_ frame:Data,_ address:Int) -> Data {
        Data([65,114,116,45,78,101,116,0,0,80,0,14,0,0,UInt8(address & 255),UInt8(address >> 8),2,0]) + frame
    }
    private func send() {
        guard enabled else { return }
        let packet = Self.packet(result,portAddress)
        var dest = destination
        let sent = withUnsafePointer(to:&dest) { ptr in
            ptr.withMemoryRebound(to:sockaddr.self,capacity:1) { address in
                packet.withUnsafeBytes { bytes in
                    sendto(fd,bytes.baseAddress,bytes.count,MSG_DONTWAIT,address,socklen_t(MemoryLayout<sockaddr_in>.size))
                }
            }
        }
        if sent != packet.count { close(fd); fd = -1; fault = "Art-Net Fehler" }
    }
    func clear() {
        generation += 1
        testing = nil
        request = Data()
        result = Data(repeating:0,count:512)
        send()
    }
    func disable() {
        clear()
        if enabled { close(fd); fd = -1 }
    }
    func tick(_ cue:Cue?,_ master:Double) {
        if testing != nil && ProcessInfo.processInfo.systemUptime >= until { clear() }
        guard process.isRunning else {
            if ready { disable(); ready = false; fault = "Engine gestoppt" }
            return
        }
        let bytes = Self.frame(lamps,cue,master,testing)
        if busy && ProcessInfo.processInfo.systemUptime - requestedAt > 2 {
            disable()
            ready = false
            fault = "Engine antwortet nicht"
            process.terminate()
            return
        }
        if bytes != request && !busy {
            requestedAt = ProcessInfo.processInfo.systemUptime
            busy = true
            request = bytes
            // Fixtures with a separate dimmer should dim once, not again on RGB.
            var fixedColors = [Int]()
            for lamp in lamps where lamp.profile.roles.contains("D") {
                for (offset, role) in lamp.profile.roles.enumerated() where "RGBWA".contains(role) {
                    fixedColors.append(lamp.start-1+offset)
                }
            }
            let colors = fixedColors
            let token = generation
            DispatchQueue.global(qos:.userInitiated).async {
                do {
                    try self.input.fileHandleForWriting.write(contentsOf:bytes)
                    var reply = Data()
                    while reply.count < 512 {
                        let chunk = self.output.fileHandleForReading.readData(ofLength:512-reply.count)
                        if chunk.isEmpty { throw CocoaError(.fileReadUnknown) }
                        reply.append(chunk)
                    }
                    if bytes[0] != 0 {
                        for i in colors { reply[i] = bytes[i+1] }
                    }
                    let received = reply
                    DispatchQueue.main.async {
                        self.busy = false
                        guard token == self.generation else { return }
                        self.ready = true
                        self.result = received
                    }
                } catch {
                    DispatchQueue.main.async {
                        self.disable()
                        self.ready = false
                        self.fault = "Engine Fehler"
                    }
                }
            }
        }
        send()
    }
}
