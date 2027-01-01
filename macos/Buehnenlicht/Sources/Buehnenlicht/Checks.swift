import Foundation

// Run from the extracted app in CI. Only loopback traffic is used.
func checkEngine() {
    precondition(Profile.catalog.count > 100)
    let fixture = Lamp(name:"RGB",profile:Profile.basic[1],start:510,zone:2)
    precondition(fixture.problem([]) == nil)
    precondition(fixture.problem([fixture]) != nil)
    var bad = fixture
    bad.start = 511
    precondition(bad.problem([]) != nil)
    let cue = Cue(name:"Rot",tone:4,zone:2,level:100)
    let engine = Lighting()
    engine.lamps = [fixture]
    precondition(!engine.enabled)
    func waitFor(_ expected:UInt8,_ scene:Cue?) {
        for _ in 0..<150 {
            engine.tick(scene,50)
            RunLoop.current.run(until:Date(timeIntervalSinceNow:0.02))
            if engine.ready && engine.lastFrame[509] == expected { return }
        }
        fatalError("QLC+ reply failed: \(engine.fault)")
    }
    waitFor(128,cue)
    precondition(engine.lastFrame[510] == 0 && engine.lastFrame[511] == 0)
    let data = Lighting.packet(engine.lastFrame,0x1234)
    precondition(data.count == 530 && data[14] == 52 && data[15] == 18 && data[527] == 128)
    waitFor(0,Cue(name:"Links",zone:1))
    precondition(engine.lastFrame.allSatisfy { $0 == 0 })
    precondition(engine.enable("127.0.0.1",0))
    waitFor(128,cue)
    engine.tick(cue,50)
    engine.disable()
    engine.process.terminate()
    print("SchoolEngine OK: \(Profile.catalog.count) modes, address bounds, overlap, zones, master and ArtDMX")
}