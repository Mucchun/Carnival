import AppKit
import CoreImage
import Foundation

guard CommandLine.arguments.count >= 3 else {
    fputs("usage: generate_qr.swift <payload> <output>\n", stderr)
    exit(1)
}

let payload = CommandLine.arguments[1]
let outputPath = CommandLine.arguments[2]

guard let messageData = payload.data(using: .utf8) else {
    fputs("failed to encode payload\n", stderr)
    exit(1)
}

guard let filter = CIFilter(name: "CIQRCodeGenerator") else {
    fputs("failed to create qr filter\n", stderr)
    exit(1)
}

filter.setValue(messageData, forKey: "inputMessage")
filter.setValue("M", forKey: "inputCorrectionLevel")

guard let outputImage = filter.outputImage?.transformed(by: CGAffineTransform(scaleX: 14, y: 14)) else {
    fputs("failed to generate qr image\n", stderr)
    exit(1)
}

let imageRep = NSCIImageRep(ciImage: outputImage)
let image = NSImage(size: imageRep.size)
image.addRepresentation(imageRep)

guard
    let tiffData = image.tiffRepresentation,
    let bitmap = NSBitmapImageRep(data: tiffData),
    let pngData = bitmap.representation(using: NSBitmapImageRep.FileType.png, properties: [:])
else {
    fputs("failed to encode png\n", stderr)
    exit(1)
}

try pngData.write(to: URL(fileURLWithPath: outputPath))
