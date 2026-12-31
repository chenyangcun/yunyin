import AppKit

let out = CommandLine.arguments[1]
let side: CGFloat = 1024
let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: 1024, pixelsHigh: 1024, bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)

func rgb(_ hex: Int, _ alpha: CGFloat = 1.0) -> NSColor {
    NSColor(deviceRed: CGFloat((hex >> 16) & 255) / 255, green: CGFloat((hex >> 8) & 255) / 255, blue: CGFloat(hex & 255) / 255, alpha: alpha)
}

// Background rounded square
let tile = NSBezierPath(roundedRect: NSRect(x: 96, y: 96, width: 832, height: 832), xRadius: 192, yRadius: 192)
NSGradient(starting: rgb(0x4a0b16), ending: rgb(0x0a0708))!.draw(in: tile, angle: -90)

// Outer subtle glow ring
let outerRing = NSBezierPath(ovalIn: NSRect(x: 202, y: 202, width: 620, height: 620))
NSGradient(starting: rgb(0xff3550), ending: rgb(0xb80d28))!.draw(in: outerRing, angle: -90)

// Inner dark vinyl disc
let disc = NSBezierPath(ovalIn: NSRect(x: 264, y: 264, width: 496, height: 496))
rgb(0x160a0d).set()
disc.fill()

// Subtle groove rings
for r in [195.0, 165.0] {
    let groove = NSBezierPath(ovalIn: NSRect(x: 512 - r, y: 512 - r, width: r * 2, height: r * 2))
    groove.lineWidth = 5
    rgb(0xffffff, 0.10).set()
    groove.stroke()
}

// Crisp white play triangle
let play = NSBezierPath()
play.move(to: NSPoint(x: 452, y: 404))
play.line(to: NSPoint(x: 452, y: 620))
play.line(to: NSPoint(x: 624, y: 512))
play.close()
play.lineJoinStyle = .round
play.lineWidth = 22
NSColor.white.set()
play.fill()
play.stroke()

try! rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: out))
