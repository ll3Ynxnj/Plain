import Foundation
import PlainIOS

/// Stands in for a drawing library: owns an RGBA image, draws strokes one pixel
/// wide into it and keeps track of what changed.
final class DemoDocument {
    static let size = 64
    private let count = DemoDocument.size * DemoDocument.size * 4
    private let pixels: UnsafeMutablePointer<UInt8>
    private var backup: [UInt8] = []
    private var last: (x: Int, y: Int)?
    private var changed = PLACanvasRect(x: 0, y: 0, width: 64, height: 64)

    init() {
        pixels = .allocate(capacity: count)
        pixels.initialize(repeating: 0, count: count)
        // Corners to tell the orientation: red, green / blue, half-clear black
        let corners: [(Int, Int, [UInt8])] = [
            (0, 0, [255, 0, 0, 255]), (56, 0, [0, 255, 0, 255]),
            (0, 56, [0, 0, 255, 255]), (56, 56, [0, 0, 0, 128]),
        ]
        for (left, top, color) in corners {
            for y in top..<top + 8 {
                for x in left..<left + 8 { set(x, y, color) }
            }
        }
    }

    deinit { pixels.deallocate() }

    /// Lends the image and starts a new changed rectangle.
    func image() -> PLACanvasImage {
        defer { changed = PLACanvasRect() }
        return PLACanvasImage(
            pixels: pixels, width: UInt32(Self.size), height: UInt32(Self.size),
            stride: Self.size * 4, changed: changed)
    }

    func begin(_ points: UnsafeBufferPointer<PLACanvasPoint>) {
        backup = Array(UnsafeBufferPointer(start: pixels, count: count))
        last = nil
        move(points)
    }

    func move(_ points: UnsafeBufferPointer<PLACanvasPoint>) {
        for point in points {
            let to = (x: Int(point.x.rounded(.down)), y: Int(point.y.rounded(.down)))
            let from = last ?? to
            let steps = max(abs(to.x - from.x), abs(to.y - from.y), 1)
            for step in 0...steps {
                plot(from.x + (to.x - from.x) * step / steps,
                     from.y + (to.y - from.y) * step / steps)
            }
            last = to
        }
    }

    func end() { backup = [] }

    func cancel() {
        guard !backup.isEmpty else { return }
        pixels.update(from: backup, count: count)
        backup = []
        changed = PLACanvasRect(x: 0, y: 0, width: 64, height: 64)
    }

    private func set(_ x: Int, _ y: Int, _ color: [UInt8]) {
        for i in 0..<4 { pixels[(y * Self.size + x) * 4 + i] = color[i] }
    }

    private func plot(_ x: Int, _ y: Int) {
        guard (0..<Self.size).contains(x), (0..<Self.size).contains(y) else { return }
        set(x, y, [255, 0, 255, 255])
        guard changed.width > 0 else {
            changed = PLACanvasRect(x: UInt32(x), y: UInt32(y), width: 1, height: 1)
            return
        }
        let left = min(Int(changed.x), x), top = min(Int(changed.y), y)
        let right = max(Int(changed.x + changed.width), x + 1)
        let bottom = max(Int(changed.y + changed.height), y + 1)
        changed = PLACanvasRect(
            x: UInt32(left), y: UInt32(top),
            width: UInt32(right - left), height: UInt32(bottom - top))
    }
}
