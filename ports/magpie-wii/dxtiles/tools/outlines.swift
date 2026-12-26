// The outlines of the glyphs MAGPIEdx's board uses, out of its own font files, as text in font units (2048 an em, y up): one line a contour.
// swiftc -O outlines.swift -o OUT && OUT <MAGPIEdx's assets/fonts> > ../outlines.txt
import CoreText
import Foundation
let dir = CommandLine.arguments[1]
func n(_ v: CGFloat) -> String { let r = (v * 8).rounded() / 8; return r == r.rounded() ? String(Int(r)) : String(Double(r)) }
func dump(_ file: String, _ tag: String, _ chars: String) {
  let list = CTFontManagerCreateFontDescriptorsFromURL(URL(fileURLWithPath: dir + "/" + file) as CFURL) as! [CTFontDescriptor]
  let font = CTFontCreateWithFontDescriptor(list[0], 2048, nil)
  precondition(CTFontGetUnitsPerEm(font) == 2048)
  for ch in chars.utf16 {
    var c = [ch], g: [CGGlyph] = [0], a = CGSize()
    precondition(CTFontGetGlyphsForCharacters(font, &c, &g, 1), "no glyph")
    CTFontGetAdvancesForGlyphs(font, .horizontal, &g, &a, 1)
    print("G", tag, String(utf16CodeUnits: &c, count: 1), n(a.width))
    var line = ""
    CTFontCreatePathForGlyph(font, g[0], nil)!.applyWithBlock { e in
      let p = e.pointee.points
      func q(_ i: Int) -> String { n(p[i].x) + " " + n(p[i].y) }
      switch e.pointee.type {
      case .moveToPoint: line = "M " + q(0)
      case .addLineToPoint: line += " L " + q(0)
      case .addQuadCurveToPoint: line += " Q " + q(0) + " " + q(1)
      case .addCurveToPoint: fatalError("a cubic")
      default: print(line); line = ""
      }
    }
    if !line.isEmpty { print(line) }
  }
}
print("# Outlines of Inter (Copyright 2016 The Inter Project Authors, SIL Open Font License 1.1, see Inter-LICENSE.txt), from MAGPIEdx's inter-tiles-800, inter-values-600 and inter-labels-600.woff2 by tools/outlines.swift")
dump("inter-tiles-800.woff2", "8", "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz?")
dump("inter-values-600.woff2", "6", "0123456789")
dump("inter-labels-600.woff2", "6", "ABCDEFGHIJKLMNOTW")
