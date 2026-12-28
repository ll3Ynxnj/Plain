import PlainIOS
import SwiftUI
import os

/// Readable from a computer (Console, `log stream`) while trying a real device.
private func report(_ text: String) {
    os_log("%{public}@", log: osLog, type: .default, text)
}
private let osLog = OSLog(subsystem: "jp.co.claywork.plain.example", category: "canvas")

@main
struct ExampleApp: App {
    var body: some Scene {
        WindowGroup { ContentView() }
    }
}

/// What the view reported, shown on the screen and read by the UI test.
final class CanvasLog: ObservableObject {
    @Published var begun = 0
    @Published var moved = 0
    @Published var ended = 0
    @Published var cancelled = 0
    @Published var tap = 0
    @Published var scale = 0.0
    @Published var rotation = 0.0
    @Published var pencil = "-"
    @Published var hover = "-"
    @Published var action = "-"

    var summary: String {
        String(format: "begin %d end %d cancel %d tap %d scale %.2f rotation %.2f",
               begun, ended, cancelled, tap, scale, rotation)
    }
}

struct ContentView: View {
    @StateObject private var log = CanvasLog()
    @State private var drawsWithFingers = false
    @State private var showsPixelGrid = false
    @State private var showsTileGrid = false
    @State private var fit = 0

    var body: some View {
        VStack(spacing: 0) {
            HStack {
                Toggle("Draw with fingers", isOn: $drawsWithFingers)
                    .fixedSize()
                    .accessibilityIdentifier("fingers")
                Toggle("Pixel grid", isOn: $showsPixelGrid)
                    .fixedSize()
                    .accessibilityIdentifier("pixelGrid")
                Toggle("Tile grid", isOn: $showsTileGrid)
                    .fixedSize()
                    .accessibilityIdentifier("tileGrid")
                Button("Fit") { fit += 1 }.accessibilityIdentifier("fit")
                Spacer()
                VStack(alignment: .trailing) {
                    Text(log.summary).accessibilityIdentifier("summary")
                    Text("points \(log.moved)  pencil \(log.pencil)")
                    Text("hover \(log.hover)  action \(log.action)")
                }
                .font(.footnote.monospaced())
            }
            .padding()
            CanvasView(log: log, drawsWithFingers: drawsWithFingers,
                       showsPixelGrid: showsPixelGrid, showsTileGrid: showsTileGrid, fit: fit)
                .ignoresSafeArea(edges: .bottom)
        }
    }
}

struct CanvasView: UIViewRepresentable {
    let log: CanvasLog
    let drawsWithFingers: Bool
    let showsPixelGrid: Bool
    let showsTileGrid: Bool
    let fit: Int

    func makeCoordinator() -> Coordinator { Coordinator(log: log) }

    func makeUIView(context: Context) -> PLAIOSCanvasView {
        let view = PLAIOSCanvasView()
        view.dataSource = context.coordinator
        view.delegate = context.coordinator
        view.isAccessibilityElement = true
        view.accessibilityIdentifier = "canvas"
        view.tileWidth = 16
        view.tileHeight = 8
        return view
    }

    func updateUIView(_ view: PLAIOSCanvasView, context: Context) {
        view.drawsWithFingers = drawsWithFingers
        view.showsPixelGrid = showsPixelGrid
        view.showsTileGrid = showsTileGrid
        if context.coordinator.fit != fit {
            context.coordinator.fit = fit
            DispatchQueue.main.async { view.fitCanvas() }
        }
    }

    final class Coordinator: NSObject, PLAIOSCanvasViewDataSource, PLAIOSCanvasViewDelegate {
        let log: CanvasLog
        let document = DemoDocument()
        var fit = 0
        private var tool = PLAIOSCanvasTool.finger
        private var stroke: [PLACanvasPoint] = []

        init(log: CanvasLog) { self.log = log }

        func canvasView(_ canvasView: PLAIOSCanvasView,
                        getImage image: UnsafeMutablePointer<PLACanvasImage>) -> Bool {
            image.pointee = document.image()
            return true
        }

        func canvasView(_ canvasView: PLAIOSCanvasView,
                        didBeginStrokeWith tool: PLAIOSCanvasTool,
                        points: UnsafePointer<PLACanvasPoint>, count: Int) {
            self.tool = tool
            let points = UnsafeBufferPointer(start: points, count: count)
            document.begin(points)
            stroke = Array(points)
            log.begun += 1
            log.moved = count
            show(points)
        }

        func canvasView(_ canvasView: PLAIOSCanvasView,
                        didMoveStrokeWithPoints points: UnsafePointer<PLACanvasPoint>, count: Int) {
            let points = UnsafeBufferPointer(start: points, count: count)
            document.move(points)
            stroke += points
            log.moved += count
            show(points)
        }

        func canvasViewDidEndStroke(_ canvasView: PLAIOSCanvasView) {
            document.end()
            logStroke("end")
            log.ended += 1
        }

        func canvasViewDidCancelStroke(_ canvasView: PLAIOSCanvasView) {
            document.cancel()
            logStroke("cancel")
            log.cancelled += 1
        }

        func canvasView(_ canvasView: PLAIOSCanvasView, didTapWithFingers numberOfFingers: Int) {
            log.tap = numberOfFingers
            report("tap \(numberOfFingers)")
        }

        func canvasViewDidChangeTransform(_ canvasView: PLAIOSCanvasView) {
            // Can come during a SwiftUI layout, when state must not change
            let scale = canvasView.canvasScale, rotation = canvasView.canvasRotation
            DispatchQueue.main.async { [log] in
                log.scale = scale
                log.rotation = rotation
                report("scale \(scale) rotation \(rotation)")
            }
        }

        func canvasView(_ canvasView: PLAIOSCanvasView,
                        didHoverAt point: PLACanvasPoint, height: CGFloat) {
            log.hover = String(format: "(%.1f, %.1f) height %.2f", point.x, point.y, height)
            report("hover \(self.log.hover)")
        }

        func canvasViewDidEndHover(_ canvasView: PLAIOSCanvasView) { log.hover = "-" }
        func canvasViewDidDoubleTapPencil(_ canvasView: PLAIOSCanvasView) { act("double tap") }
        func canvasViewDidSqueezePencil(_ canvasView: PLAIOSCanvasView) { act("squeeze") }

        private func act(_ action: String) {
            log.action = action
            report("action \(action)")
        }

        private func logStroke(_ result: String) {
            guard let first = stroke.first, let last = stroke.last else { return }
            let range = { (key: KeyPath<PLACanvasPoint, Float>) -> String in
                let values = self.stroke.map { $0[keyPath: key] }
                return String(format: "%.2f-%.2f", values.min()!, values.max()!)
            }
            let time = last.time - first.time
            let text = "\(result) \(tool == .pencil ? "pencil" : "finger")"
                + String(format: " points %d in %.2f s (%.1f, %.1f)-(%.1f, %.1f)", stroke.count,
                         time, first.x, first.y, last.x, last.y)
                + " pressure \(range(\.pressure)) altitude \(range(\.altitude))"
                + " azimuth \(range(\.azimuth))"
            report(text)
        }

        private func show(_ points: UnsafeBufferPointer<PLACanvasPoint>) {
            guard tool == .pencil, let p = points.last else { return }
            log.pencil = String(format: "(%.1f, %.1f) pressure %.2f altitude %.2f azimuth %.2f",
                                p.x, p.y, p.pressure, p.altitude, p.azimuth)
        }
    }
}
