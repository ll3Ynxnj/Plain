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

    // MARK: - Helpers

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
