import AppKit
import Carbon
import SwiftStormKitCpp

class View: NSView {
    var bitmap: CGImage?
    var rect: CGRect
    var id: WindowID
    override var acceptsFirstResponder: Bool { return true }

    init(frame frameRect: NSRect, id init_id: WindowID) {
        id = init_id
        rect = CGRect(x: 0, y: 0, width: 0, height: 0)
        super.init(frame: frameRect)
    }

    required init?(coder aCoder: NSCoder) {
        assertUnreachable("Unreachable")
    }

    func updateID(id new_id: WindowID) {
        id = new_id
    }

    override func updateTrackingAreas() {
        super.updateTrackingAreas()

        let opts: NSTrackingArea.Options = [.mouseEnteredAndExited, .activeInActiveApp, .mouseMoved, .enabledDuringMouseDrag]
        let trackingArea = NSTrackingArea(rect: bounds, options: opts, owner: self)
        addTrackingArea(trackingArea)
    }

    override func mouseDown(with event: NSEvent) {
        swiftMouseDownEvent(id, event.buttonNumber.c, event.locationInWindow.x.ci, frame.height.ci - event.locationInWindow.y.ci)
    }

    override func mouseUp(with event: NSEvent) {
        swiftMouseUpEvent(id, event.buttonNumber.c, event.locationInWindow.x.ci, frame.height.ci - event.locationInWindow.y.ci)
    }

    override func rightMouseDown(with event: NSEvent) {
        swiftMouseDownEvent(id, event.buttonNumber.c, event.locationInWindow.x.ci, frame.height.ci - event.locationInWindow.y.ci)
    }

    override func rightMouseUp(with event: NSEvent) {
        swiftMouseUpEvent(id, event.buttonNumber.c, event.locationInWindow.x.ci, frame.height.ci - event.locationInWindow.y.ci)
    }

    override func otherMouseDown(with event: NSEvent) {
        swiftMouseDownEvent(id, event.buttonNumber.c, event.locationInWindow.x.ci, frame.height.ci - event.locationInWindow.y.ci)
    }

    override func otherMouseUp(with event: NSEvent) {
        swiftMouseUpEvent(id, event.buttonNumber.c, event.locationInWindow.x.ci, frame.height.ci - event.locationInWindow.y.ci)
    }

    override func mouseMoved(with event: NSEvent) {
        swiftMouseMovedEvent(id, event.locationInWindow.x.ci, event.locationInWindow.x.ci)
    }

    override func keyDown(with event: NSEvent) {
        var c = CChar()
        if let string = event.characters, !string.isEmpty {
            c = string.utf8CString[0]
        }
        swiftKeyDownEvent(id, event.keyCode, c)
    }

    override func keyUp(with event: NSEvent) {
        var c = CChar()
        if let string = event.characters, !string.isEmpty {
            c = string.utf8CString[0]
        }
        swiftKeyUpEvent(id, event.keyCode, c)
    }

    func drawBitmap(data: UnsafeMutablePointer<CUnsignedChar>, width: Int, height: Int) -> Bool {
        guard !wantsLayer,
            let context = CGContext(
                data: data, width: width, height: height, bitsPerComponent: 8,
                bytesPerRow: 4 * width, space: CGColorSpaceCreateDeviceRGB(),
                bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue
            ),
            let image = context.makeImage()
        else { return false }
        bitmap = image
        rect = CGRect(x: 0, y: 0, width: width, height: height)
        needsDisplay = true
        return true
    }

    override func draw(_ dirtyRect: NSRect) {
        guard !wantsLayer, let bitmap else { return }
        NSGraphicsContext.current?.cgContext.draw(bitmap, in: rect)
    }
}
