// Draw 24x80 terminal screens (JSON: [[["c",reverse],...],...]) as PNG. No window is opened.
// usage: swift render.swift IN.json OUT.png
import AppKit
let a=CommandLine.arguments
let s=try! JSONSerialization.jsonObject(with: Data(contentsOf: URL(fileURLWithPath:a[1]))) as! [[[Any]]]
let cw=10, ch=20, m=16, R=s.count, C=s[0].count
let rep=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:C*cw+2*m,pixelsHigh:R*ch+2*m,bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
NSGraphicsContext.saveGraphicsState(); NSGraphicsContext.current=NSGraphicsContext(bitmapImageRep:rep)
let bg=NSColor(deviceRed:0.05,green:0.06,blue:0.05,alpha:1), fg=NSColor(deviceRed:0.80,green:0.92,blue:0.80,alpha:1)
bg.setFill(); NSRect(x:0,y:0,width:C*cw+2*m,height:R*ch+2*m).fill()
let f=NSFont(name:"Menlo-Regular",size:16)!
for (y,row) in s.enumerated(){ for (x,cell) in row.enumerated(){
  let c=cell[0] as! String, rv=cell[1] as! Bool
  let px=m+x*cw, py=(R-1-y)*ch+m
  if rv { fg.setFill(); NSRect(x:px,y:py,width:cw,height:ch).fill() }
  if c != " " { (c as NSString).draw(at:NSPoint(x:px,y:py+1),withAttributes:[.font:f,.foregroundColor: rv ? bg : fg]) }
}}
NSGraphicsContext.restoreGraphicsState()
try! rep.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:a[2]))
