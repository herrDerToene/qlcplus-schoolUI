import AppKit

struct Cue: Codable {
    var name: String
    var tone = 0
    var zone = 0
    var level = 85.0
    var seconds = 10.0
    var motion = false
    var audio: String?
}
struct Show: Codable {
    var name: String
    var cues: [Cue]
}
let tones: [NSColor] = [.systemOrange, .white, .systemBlue, .systemPurple, .systemRed]
let areas = ["Ganze Bühne","Links","Flügel","Rechts"]

final class Stage: NSView {
    var cue = Cue(name: "")
    var power = 1.0
    override func hitTest(_ point: NSPoint) -> NSView? { nil }
    override func draw(_ dirtyRect: NSRect) {
        let w = bounds.width, h = bounds.height
        NSBezierPath(roundedRect: bounds, xRadius: 10, yRadius: 10).addClip()
        NSColor.black.setFill()
        bounds.fill()
        let color = tones[cue.tone]
        let intensity = CGFloat(power * cue.level / 100)
        color.withAlphaComponent(0.14 * intensity).setFill()
        NSRect(x: 0,y: 0,width: w,height: h*0.25).fill()
        for i in 0..<7 {
            let x = w * CGFloat(i+1) / 8
            let focus: CGFloat = [0,0.22,0.5,0.78][cue.zone]
            if focus > 0 && abs(x/w-focus) > 0.19 { continue }
            let swing = cue.motion ? CGFloat(sin(ProcessInfo.processInfo.systemUptime))*0.11 : 0
            let end = (focus == 0 ? x : focus*w) + swing*w
            let beam = NSBezierPath()
            beam.move(to: NSPoint(x:x-4,y:h*0.92))
            beam.line(to: NSPoint(x:x+4,y:h*0.92))
            beam.line(to: NSPoint(x:end+w*0.15,y:h*0.18))
            beam.line(to: NSPoint(x:end-w*0.15,y:h*0.18))
            beam.close()
            NSGradient(starting:color.withAlphaComponent(0.08*intensity),
                       ending:color.withAlphaComponent(0.9*intensity))?.draw(in:beam,angle:90)
            color.withAlphaComponent(0.45*intensity).setFill()
            NSBezierPath(ovalIn:NSRect(x:end-w*0.15,y:h*0.13,width:w*0.3,height:h*0.1)).fill()
        }
        if cue.name == "Film" {
            color.withAlphaComponent(intensity).setFill()
            NSRect(x:w*0.25,y:h*0.36,width:w*0.5,height:h*0.45).fill()
        }
    }
}
