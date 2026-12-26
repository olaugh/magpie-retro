"""The 40x32 picture of the Monty LCD, and its translation to text.

40 columns are 8 characters of 5 (the driver draws a gap after every fifth
column). That a text line is 8 pixel rows high, so 4 lines, is an ASSUMPTION
until the firmware has been seen; it is the parameter `pitch`/`top`.
No font is built in: Ritam's letter shapes are in the ROM. They are learned
once from the running machine (Monty.learn) and kept in a JSON file.
"""
import json, os

W, H, CW = 40, 32, 5


def rows(hexpic):
    if len(hexpic) != H * 10:
        raise ValueError("picture has %d digits, not %d" % (len(hexpic), H * 10))
    return [int(hexpic[i * 10:i * 10 + 10], 16) & ((1 << W) - 1) for i in range(H)]


def ascii_art(pic):
    return "\n".join("".join("#" if r >> x & 1 else "." for x in range(W)) for r in pic)


class Font:
    def __init__(self, path=None, pitch=8, top=0):
        self.path, self.pitch, self.top, self.glyphs = path, pitch, top, {}
        if path and os.path.exists(path):
            with open(path) as f:
                d = json.load(f)
            self.pitch, self.top, self.glyphs = d["pitch"], d["top"], d["glyphs"]

    def save(self):
        with open(self.path, "w") as f:
            json.dump({"pitch": self.pitch, "top": self.top, "glyphs": self.glyphs}, f, indent=1, sort_keys=True)

    def cells(self, pic):
        """One key per tile: the 5-bit slices of its rows, as hex pairs."""
        out = []
        for y in range(self.top, H - self.pitch + 1, self.pitch):
            out.append(["".join("%02x" % (pic[y + k] >> x & 31) for k in range(self.pitch))
                        for x in range(0, W, CW)])
        return out

    def text(self, pic, unknown="?"):
        blank = "00" * self.pitch
        return ["".join(" " if c == blank else self.glyphs.get(c, unknown) for c in line)
                for line in self.cells(pic)]

    def unknown(self, pic):
        blank = "00" * self.pitch
        return sorted({c for l in self.cells(pic) for c in l if c != blank and c not in self.glyphs})
