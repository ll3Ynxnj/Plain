import XCTest

final class CanvasUITests: XCTestCase {
    private let app = XCUIApplication()
    private var canvas: XCUIElement { app.descendants(matching: .any)["canvas"] }
    private var summary: String { app.staticTexts["summary"].label }

    override func setUp() {
        continueAfterFailure = false
        app.launch()
        XCTAssertTrue(canvas.waitForExistence(timeout: 20))
        XCTAssertTrue(waitFor { self.value("scale") > 1 })
    }

    func testShowsImageUpright() {
        attachScreenshot("launch")
        assertColor(4, 4, [255, 0, 0])
        assertColor(60, 4, [0, 255, 0])
        assertColor(4, 60, [0, 0, 255])
        // Half-clear black over a checker of 255 and 204
        let color = colorAt(60, 60)
        XCTAssertTrue(color.allSatisfy { (98...130).contains($0) }, "\(color)")
    }

    func testFingerDrawsOnlyWhenAllowed() {
        drag(from: (20, 32), to: (44, 32))
        XCTAssertEqual(value("begin"), 0)
        app.buttons["fit"].tap()

        app.switches["fingers"].switches.firstMatch.tap()
        drag(from: (20, 32), to: (44, 32))
        XCTAssertTrue(waitFor { self.value("end") == 1 }, summary)
        attachScreenshot("stroke")
        assertColor(32, 32, [255, 0, 255])
        XCTAssertNotEqual(colorAt(32, 34), [255, 0, 255])
    }

    func testPinchZoomsAndCancelsStroke() {
        app.switches["fingers"].switches.firstMatch.tap()
        let before = value("scale")
        // The fingers start 5 points apart, closer than real ones, and most of a
        // small pinch would go to telling it from a tap
        canvas.pinch(withScale: 12, velocity: 12)
        XCTAssertTrue(waitFor { self.value("scale") > before * 1.5 }, summary)
        XCTAssertEqual(value("end"), 0)
        XCTAssertEqual(value("begin"), value("cancel"))
        attachScreenshot("pinch")
    }

    func testRotates() {
        canvas.rotate(0.8, withVelocity: 1)
        XCTAssertTrue(waitFor { abs(self.value("rotation")) > 0.4 }, summary)
        attachScreenshot("rotation")
        app.buttons["fit"].tap()
        XCTAssertTrue(waitFor { self.value("rotation") == 0 }, summary)
    }

    func testTwoFingerTap() {
        canvas.twoFingerTap()
        XCTAssertTrue(waitFor { self.value("tap") == 2 }, summary)
    }

    func testGridLinesAreOneScreenPixelWide() {
        XCTAssertEqual(gridLines(from: (20, 36), to: (40, 36)), [])
        turnOn("pixelGrid")
        XCTAssertEqual(gridLines(from: (20, 36), to: (40, 36)), (21...40).map { .pixel($0) })

        turnOn("tileGrid") // 16 x 8
        attachScreenshot("grid")
        XCTAssertEqual(gridLines(from: (20, 36), to: (40, 36)),
                       (21...40).map { $0 == 32 ? .tile($0) : .pixel($0) })
        XCTAssertEqual(gridLines(from: (36, 20), to: (36, 40)),
                       (21...40).map { $0 % 8 == 0 ? .tile($0) : .pixel($0) })
        // The outline, half of which is outside the image
        XCTAssertEqual(gridLines(from: (0, 36), to: (1, 36), margin: 8),
                       [.tile(0), .pixel(1), .pixel(2)])
        XCTAssertEqual(gridLines(from: (62, 36), to: (63, 36), margin: 8),
                       [.pixel(62), .pixel(63), .tile(64)])
    }

    func testPixelGridHidesWhenZoomedOut() {
        turnOn("pixelGrid")
        turnOn("tileGrid")
        canvas.pinch(withScale: 0.3, velocity: -1)
        XCTAssertTrue(waitFor { self.value("scale") < 7 }, summary)
        XCTAssertGreaterThan(value("scale"), 1, summary)
        attachScreenshot("grid zoomed out")
        let center = CGPoint(x: canvas.frame.midX, y: canvas.frame.midY)
        let row = screenPixels(from: CGPoint(x: center.x - 50, y: center.y),
                               to: CGPoint(x: center.x + 50, y: center.y)).map(kind)
        XCTAssertFalse(row.contains(.pixel(0)))
        XCTAssertTrue(row.contains(.tile(0)))
    }

    func testRotatedGrid() {
        turnOn("pixelGrid")
        turnOn("tileGrid")
        canvas.rotate(0.5, withVelocity: 1)
        XCTAssertTrue(waitFor { abs(self.value("rotation")) > 0.2 }, summary)
        attachScreenshot("grid rotated")
    }

    // MARK: - Helpers

    private enum Line: Equatable { case none, pixel(Int), tile(Int) }

    private func turnOn(_ name: String) {
        app.switches[name].switches.firstMatch.tap()
        XCTAssertTrue(waitFor { self.app.switches[name].value as? String == "1" })
    }

    /// The line a screen pixel over the empty part of the canvas belongs to.
    private func kind(_ color: [Int]) -> Line {
        // Blue, also where a pinch has turned the canvas a little and the line
        // is blended with what is under it
        if color[2] - color[0] > 40 { return .tile(0) }
        return color[0] < 197 && color[2] - color[0] < 8 ? .pixel(0) : .none
    }

    /// Lines crossed between the middles of two canvas pixels, plus a margin in
    /// view points, while the canvas is fitted. Fails unless each is one screen
    /// pixel wide and in its place.
    private func gridLines(from: (Double, Double), to: (Double, Double), margin: Double = 0,
                           line: UInt = #line) -> [Line] {
        let isRow = from.1 == to.1
        let first = isRow ? from.0 : from.1
        var start = offset(from.0, from.1), end = offset(to.0, to.1)
        if isRow { start.dx -= margin; end.dx += margin } else { start.dy -= margin; end.dy += margin }
        let frame = canvas.frame
        let row = screenPixels(from: CGPoint(x: frame.minX + start.dx, y: frame.minY + start.dy),
                               to: CGPoint(x: frame.minX + end.dx, y: frame.minY + end.dy)).map(kind)
        let screenScale = Double(XCUIScreen.main.screenshot().image.scale)
        let scale = min(frame.width - 48, frame.height - 48) / 64 * screenScale
        var lines: [Line] = []
        for (i, kind) in row.enumerated() where kind != .none {
            // Around the canvas is the background, darker than its checker
            let position = first + 0.5 + (Double(i) + 0.5 - margin * screenScale) / scale
            let number = Int(position.rounded())
            if kind == .pixel(0) && (position < -1 / scale || position > 64 + 1 / scale) { continue }
            XCTAssertEqual(position, Double(number), accuracy: 1.5 / scale, line: line)
            lines.append(kind == .tile(0) ? .tile(number) : .pixel(number))
        }
        return lines
    }

    /// The pixels of the screen, at its own resolution, along a row or a column.
    private func screenPixels(from: CGPoint, to: CGPoint) -> [[Int]] {
        let image = XCUIScreen.main.screenshot().image
        let scale = image.scale
        let left = Int((from.x * scale).rounded()), top = Int((from.y * scale).rounded())
        let width = max(Int((to.x * scale).rounded()) - left, 1)
        let height = max(Int((to.y * scale).rounded()) - top, 1)
        var bytes = [UInt8](repeating: 0, count: width * height * 4)
        let context = CGContext(
            data: &bytes, width: width, height: height, bitsPerComponent: 8,
            bytesPerRow: width * 4, space: CGColorSpace(name: CGColorSpace.sRGB)!,
            bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
        context.interpolationQuality = .none
        UIGraphicsPushContext(context)
        context.translateBy(x: 0, y: CGFloat(height))
        context.scaleBy(x: scale, y: -scale)
        image.draw(at: CGPoint(x: -CGFloat(left) / scale, y: -CGFloat(top) / scale))
        UIGraphicsPopContext()
        return (0..<width * height).map { i in bytes[i * 4..<i * 4 + 3].map(Int.init) }
    }

    private func value(_ name: String) -> Double {
        let words = summary.split(separator: " ")
        guard let index = words.firstIndex(of: Substring(name)) else { return .nan }
        return Double(words[index + 1]) ?? .nan
    }

    private func waitFor(_ condition: @escaping () -> Bool) -> Bool {
        let expectation = XCTNSPredicateExpectation(
            predicate: NSPredicate { _, _ in condition() }, object: nil)
        return XCTWaiter().wait(for: [expectation], timeout: 5) == .completed
    }

    /// Where a canvas pixel is in the view while the canvas is fitted.
    private func offset(_ x: Double, _ y: Double) -> CGVector {
        let size = canvas.frame.size
        let scale = min(size.width - 48, size.height - 48) / 64
        return CGVector(dx: size.width / 2 + (x + 0.5 - 32) * scale,
                        dy: size.height / 2 + (y + 0.5 - 32) * scale)
    }

    private func drag(from: (Double, Double), to: (Double, Double)) {
        let origin = canvas.coordinate(withNormalizedOffset: .zero)
        origin.withOffset(offset(from.0, from.1)).press(
            forDuration: 0.05, thenDragTo: origin.withOffset(offset(to.0, to.1)))
    }

    private func colorAt(_ x: Double, _ y: Double) -> [Int] {
        let image = XCUIScreen.main.screenshot().image
        let point = offset(x, y), frame = canvas.frame
        var pixel = [UInt8](repeating: 0, count: 4)
        let context = CGContext(
            data: &pixel, width: 1, height: 1, bitsPerComponent: 8, bytesPerRow: 4,
            space: CGColorSpace(name: CGColorSpace.sRGB)!,
            bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
        UIGraphicsPushContext(context)
        context.translateBy(x: 0, y: 1)
        context.scaleBy(x: 1, y: -1)
        image.draw(at: CGPoint(x: -(frame.minX + point.dx).rounded(),
                               y: -(frame.minY + point.dy).rounded()))
        UIGraphicsPopContext()
        return pixel[0..<3].map(Int.init)
    }

    private func assertColor(_ x: Double, _ y: Double, _ expected: [Int],
                             line: UInt = #line) {
        let color = colorAt(x, y)
        XCTAssertTrue(zip(color, expected).allSatisfy { abs($0 - $1) <= 12 },
                      "\(color) at (\(x), \(y)), expected \(expected)", line: line)
    }

    private func attachScreenshot(_ name: String) {
        let attachment = XCTAttachment(screenshot: XCUIScreen.main.screenshot())
        attachment.name = name
        attachment.lifetime = .keepAlways
        add(attachment)
    }
}
