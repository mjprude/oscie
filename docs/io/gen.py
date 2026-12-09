#!/usr/bin/env python3
"""Generates oscie-io.html: schematic sheets for the Oscie IO expansion."""
import pathlib

OUT = pathlib.Path(__file__).with_name("oscie-io.html")


# ---------- SVG primitives ----------
class S:
    def __init__(self):
        self.p = []

    def add(self, s):
        self.p.append(s)

    def W(self, *pts, k=""):
        pts_s = " ".join(f"{x},{y}" for x, y in pts)
        self.add(f'<polyline class="w {k}" points="{pts_s}"/>')

    def J(self, x, y, k=""):
        self.add(f'<circle class="jn {k}" cx="{x}" cy="{y}" r="3.4"/>')

    def T(self, x, y, s, c="t", a="start"):
        self.add(f'<text class="{c}" x="{x}" y="{y}" text-anchor="{a}">{s}</text>')

    def res_h(self, x, y, ref, val, k=""):
        self.W((x - 30, y), (x - 18, y), k=k)
        self.W((x + 18, y), (x + 30, y), k=k)
        self.add(f'<rect class="comp" x="{x-18}" y="{y-6}" width="36" height="12"/>')
        self.T(x, y - 12, ref, "ref", "middle")
        self.T(x, y + 22, val, "val", "middle")

    def res_v(self, x, y, ref, val, k="", side="r"):
        self.W((x, y - 30), (x, y - 18), k=k)
        self.W((x, y + 18), (x, y + 30), k=k)
        self.add(f'<rect class="comp" x="{x-6}" y="{y-18}" width="12" height="36"/>')
        if side == "r":
            self.T(x + 12, y - 2, ref, "ref")
            self.T(x + 12, y + 12, val, "val")
        else:
            self.T(x - 12, y - 2, ref, "ref", "end")
            self.T(x - 12, y + 12, val, "val", "end")

    def cap_h(self, x, y, ref, val, pol=False, k=""):
        self.W((x - 20, y), (x - 4, y), k=k)
        self.W((x + 4, y), (x + 20, y), k=k)
        self.add(f'<line class="plate" x1="{x-4}" y1="{y-11}" x2="{x-4}" y2="{y+11}"/>')
        self.add(f'<line class="plate" x1="{x+4}" y1="{y-11}" x2="{x+4}" y2="{y+11}"/>')
        if pol:
            self.T(x - 13, y - 6, "+", "pol", "middle")
        self.T(x, y - 17, ref, "ref", "middle")
        self.T(x, y + 27, val, "val", "middle")

    def cap_v(self, x, y, ref, val, pol=False, k="", side="r"):
        self.W((x, y - 20), (x, y - 4), k=k)
        self.W((x, y + 4), (x, y + 20), k=k)
        self.add(f'<line class="plate" x1="{x-11}" y1="{y-4}" x2="{x+11}" y2="{y-4}"/>')
        self.add(f'<line class="plate" x1="{x-11}" y1="{y+4}" x2="{x+11}" y2="{y+4}"/>')
        if pol:
            self.T(x - 15, y - 8, "+", "pol", "middle")
        if side == "r":
            self.T(x + 16, y - 2, ref, "ref")
            self.T(x + 16, y + 12, val, "val")
        else:
            self.T(x - 16, y - 2, ref, "ref", "end")
            self.T(x - 16, y + 12, val, "val", "end")

    def gnd(self, x, y):
        self.W((x, y), (x, y + 8))
        self.add(
            f'<path class="gnd" d="M{x-10},{y+8}H{x+10}M{x-6},{y+12}H{x+6}M{x-2},{y+16}H{x+2}"/>'
        )

    def net(self, x, y, text, kind, a="start"):
        self.add(f'<text class="net {kind}" x="{x}" y="{y+4}" text-anchor="{a}">{text}</text>')

    def nc(self, x, y):
        self.add(f'<path class="ncx" d="M{x-5},{y-5}L{x+5},{y+5}M{x-5},{y+5}L{x+5},{y-5}"/>')

    def box(self, x, y, w, h, title, sub=None, pins=(), k=""):
        self.add(f'<rect class="box {k}" x="{x}" y="{y}" width="{w}" height="{h}" rx="3"/>')
        if sub:
            self.T(x, y - 24, title, "btitle")
            self.T(x, y - 9, sub, "bsub")
        else:
            self.T(x, y - 10, title, "btitle")
        for side, pos, name in pins:
            if side == "l":
                self.T(x + 7, pos + 4, name, "pin")
                self.add(f'<circle class="pinpt" cx="{x}" cy="{pos}" r="2"/>')
            elif side == "r":
                self.T(x + w - 7, pos + 4, name, "pin", "end")
                self.add(f'<circle class="pinpt" cx="{x+w}" cy="{pos}" r="2"/>')
            elif side == "b":
                self.T(pos, y + h - 7, name, "pin", "middle")
                self.add(f'<circle class="pinpt" cx="{pos}" cy="{y+h}" r="2"/>')
            elif side == "t":
                self.T(pos, y + 15, name, "pin", "middle")
                self.add(f'<circle class="pinpt" cx="{pos}" cy="{y}" r="2"/>')

    def opamp(self, x, y, ref, val):
        # inputs at (x, y-20) [+] and (x, y+20) [-]; output at (x+90, y)
        self.add(f'<polygon class="comp" points="{x},{y-45} {x},{y+45} {x+90},{y}"/>')
        self.T(x + 9, y - 15, "+", "pol")
        self.T(x + 9, y + 25, "−", "pol")
        self.T(x + 22, y - 48, ref, "ref")
        self.T(x + 22, y + 60, val, "val")

    def diode_up(self, x, y1, y2, ref, val):
        # anode at y2 (bottom), cathode at y1 (top)
        m = (y1 + y2) / 2
        self.W((x, y1), (x, m - 8))
        self.W((x, m + 8), (x, y2))
        self.add(f'<polygon class="comp" points="{x-9},{m+8} {x+9},{m+8} {x},{m-8}"/>')
        self.add(f'<line class="plate" x1="{x-9}" y1="{m-8}" x2="{x+9}" y2="{m-8}"/>')
        self.T(x - 14, m - 2, ref, "ref", "end")
        self.T(x - 14, m + 12, val, "val", "end")

    def sw_v(self, x, y, ref, val, side="l"):
        # contacts at y and y+44
        self.W((x, y), (x, y + 10))
        self.add(f'<circle class="contact" cx="{x}" cy="{y+12}" r="2.6"/>')
        self.add(f'<line class="plate" x1="{x}" y1="{y+32}" x2="{x+12}" y2="{y+13}"/>')
        self.add(f'<circle class="contact" cx="{x}" cy="{y+32}" r="2.6"/>')
        self.W((x, y + 34), (x, y + 44))
        if side == "l":
            self.T(x - 10, y + 20, ref, "ref", "end")
            self.T(x - 10, y + 34, val, "val", "end")
        else:
            self.T(x + 18, y + 20, ref, "ref")
            self.T(x + 18, y + 34, val, "val")

    def svg(self, w, h, label):
        body = "\n".join(self.p)
        return (
            f'<div class="svgwrap"><svg viewBox="0 0 {w} {h}" width="{w}" role="img" '
            f'aria-label="{label}">{body}</svg></div>'
        )


# ---------- Overview ----------
def overview():
    s = S()
    s.add('<rect class="region" x="10" y="34" width="560" height="350" rx="6"/>')
    s.T(22, 26, "SYNTH CASE · same in both options", "rlabel")
    s.add('<rect class="region" x="690" y="34" width="300" height="350" rx="6"/>')
    s.T(702, 26, "IO BOARD · A: same case · B: desktop box", "rlabel")

    def blk(x, y, w, h, a, b=None, k=""):
        s.add(f'<rect class="blk {k}" x="{x}" y="{y}" width="{w}" height="{h}" rx="4"/>')
        if b:
            s.T(x + w / 2, y + h / 2 - 3, a, "bt", "middle")
            s.T(x + w / 2, y + h / 2 + 13, b, "bs", "middle")
        else:
            s.T(x + w / 2, y + h / 2 + 5, a, "bt", "middle")

    blk(30, 64, 130, 52, "USB-C · POWER", "to computer")
    blk(30, 150, 130, 52, "LiPo 2000 mAh", "Adafruit #2011")
    blk(210, 150, 150, 52, "PowerBoost 1000C", "charge + 5 V boost")
    blk(210, 236, 150, 46, "MAX17048", "battery gauge")
    blk(30, 300, 130, 52, "USB-C · HOST", "controllers in")
    blk(410, 64, 140, 300, "Teensy 4.1", "+ audio shield")

    s.W((160, 82), (410, 82), k="dat")
    s.T(285, 76, "D+ / D− (micro-B plug)", "lab", "middle")
    s.W((95, 116), (95, 132), (285, 132), (285, 150), k="pwr")
    s.T(190, 128, "VBUS", "lab", "middle")
    s.W((160, 176), (210, 176), k="pwr")
    s.W((95, 202), (95, 259), (210, 259), k="pwr")
    s.W((360, 259), (410, 259), k="dat")
    s.T(385, 252, "I²C", "lab", "middle")
    s.W((360, 176), (410, 176), k="pwr")
    s.T(385, 170, "5 V", "lab", "middle")
    s.W((330, 202), (330, 316), (160, 316), k="pwr")
    s.T(245, 310, "5 V via polyfuse", "lab", "middle")
    s.W((410, 340), (160, 340), k="dat")
    s.T(285, 356, "host D+ / D−", "lab", "middle")

    # link
    for y, k, t1 in ((120, "pwr", "5 V · 3V3 · GND"), (200, "aud", "audio × 3"), (280, "dat", "MIDI · R-detect")):
        s.W((550, y), (690, y), k=k)
        s.T(620, y - 8, t1, "lab", "middle")
    s.add('<rect class="linkbox" x="566" y="318" width="108" height="46" rx="4"/>')
    s.T(620, 337, "A: 2×8 ribbon", "bs", "middle")
    s.T(620, 354, "B: Ethernet cable", "bs", "middle")

    blk(710, 64, 260, 52, "Line / guitar in", "1 MΩ buffer · MCP6022")
    blk(710, 146, 260, 52, "Line out L / MONO · R", "R jack switch → mono")
    blk(710, 228, 260, 52, "MIDI in / out", "A: 3.5 mm TRS · B: 5-pin DIN")
    blk(710, 310, 260, 52, "Guitar / Line switch", "sets buffer gain, analog")
    return s.svg(1000, 400, "Block diagram of the synth case and IO board")


# ---------- Sheet 1: power & USB ----------
def sheet_power():
    s = S()
    # J1 USB-C power/computer
    s.box(30, 50, 120, 130, "J1 USB-C", "POWER / COMPUTER",
          pins=[("r", 80, "VBUS"), ("r", 108, "D+"), ("r", 132, "D−"), ("r", 158, "GND"),
                ("b", 62, "CC1"), ("b", 118, "CC2")])
    for x, ref in ((62, "R1"), (118, "R2")):
        s.W((x, 180), (x, 195))
        s.res_v(x, 225, ref, "5.1k", side="l" if x == 62 else "r")
        s.gnd(x, 255)
    # P1 micro-B plug
    s.box(330, 50, 130, 130, "P1 micro-B plug", "into Teensy USB socket",
          pins=[("l", 80, "VBUS"), ("l", 108, "D+"), ("l", 132, "D−"), ("l", 158, "GND")])
    s.W((150, 80), (330, 80), k="pwr")
    s.W((150, 108), (330, 108), k="dat")
    s.W((150, 132), (330, 132), k="dat")
    s.W((150, 158), (330, 158))
    s.T(262, 178, "twist D+/D−, &lt;10 cm", "note", "middle")
    s.W((460, 115), (610, 115), k="dat")
    s.T(535, 108, "USB device", "lab", "middle")
    # Teensy
    s.box(610, 50, 210, 230, "Teensy 4.1", "+ audio shield Rev D",
          pins=[("l", 115, "USB (micro-B)"), ("l", 240, "VIN"),
                ("r", 100, "HOST D+"), ("r", 128, "HOST D−"), ("r", 156, "HOST GND"), ("r", 184, "HOST 5V")])
    s.T(715, 205, "cut VUSB–VIN pads", "warn", "middle")
    s.T(715, 222, "18 SDA · 19 SCL (Wire)", "pin", "middle")
    s.nc(838, 184)
    s.W((820, 184), (832, 184))
    # J2 host
    s.box(940, 70, 140, 160, "J2 USB-C", "HOST",
          pins=[("l", 100, "D+"), ("l", 128, "D−"), ("l", 156, "GND"), ("l", 205, "VBUS"),
                ("b", 990, "CC1"), ("b", 1045, "CC2")])
    s.W((820, 100), (940, 100), k="dat")
    s.W((820, 128), (940, 128), k="dat")
    s.W((820, 156), (940, 156))
    # VBUS junction to PowerBoost
    s.J(300, 80, "pwr")
    s.W((300, 80), (300, 300), (380, 300), k="pwr")
    # Battery
    s.box(30, 310, 130, 80, "BT1 LiPo", "3.7 V 2000 mAh · #2011",
          pins=[("r", 340, "+"), ("r", 370, "−")])
    s.W((160, 370), (190, 370))
    s.gnd(190, 370)
    s.W((160, 340), (380, 340), k="pwr")
    s.J(290, 340, "pwr")
    # PowerBoost
    s.box(380, 270, 160, 140, "U1 PowerBoost 1000C", None,
          pins=[("l", 300, "USB"), ("l", 340, "BAT"), ("l", 380, "EN"),
                ("r", 300, "5V"), ("r", 345, "LBO"), ("b", 460, "GND")])
    s.gnd(460, 410)
    s.W((540, 345), (552, 345))
    s.nc(558, 345)
    # power switch on EN
    s.W((380, 380), (340, 380))
    s.sw_v(340, 380, "SW1", "", side="l")
    s.gnd(340, 424)
    s.T(340, 458, "power · closed = off", "val", "middle")
    # Gauge
    s.W((290, 340), (290, 500), k="pwr")
    s.box(260, 500, 150, 70, "U2 MAX17048", None,
          pins=[("t", 290, "BAT+"), ("b", 340, "GND"), ("r", 522, "SDA"), ("r", 548, "SCL")])
    s.gnd(340, 570)
    s.W((410, 522), (440, 522), k="dat")
    s.W((410, 548), (440, 548), k="dat")
    s.net(446, 522, "→ Teensy 18 SDA", "dat")
    s.net(446, 548, "→ Teensy 19 SCL", "dat")
    # 5V rail
    s.W((540, 300), (580, 300), k="pwr")
    s.J(580, 300, "pwr")
    s.W((580, 300), (580, 240), (610, 240), k="pwr")
    s.W((580, 300), (580, 380), (690, 380), k="pwr")
    s.net(592, 372, "+5V", "pwr")
    s.res_h(720, 380, "F1", "PTC 500 mA", k="pwr")
    s.W((750, 380), (1045, 380), k="pwr")
    s.J(870, 380, "pwr")
    s.cap_v(870, 420, "C1", "100 µF", pol=True, side="r")
    s.gnd(870, 440)
    s.J(920, 380, "pwr")
    s.W((920, 380), (920, 205), (940, 205), k="pwr")
    # CC pull-ups on host
    for x, ref in ((990, "R3"), (1045, "R4")):
        s.W((x, 230), (x, 270))
        s.res_v(x, 300, ref, "56k", side="l" if x == 990 else "r")
        s.W((x, 330), (x, 380), k="pwr")
    s.J(990, 380, "pwr")
    s.T(720, 445, "Host VBUS comes from the boost rail,", "note", "middle")
    s.T(720, 461, "so it stays live on battery.", "note", "middle")
    s.T(720, 477, "Teensy's own HOST 5V pin stays unconnected.", "note", "middle")
    return s.svg(1110, 600, "Sheet 1: power, battery and USB")


# ---------- Sheet 2: line outputs ----------
def sheet_out():
    s = S()
    s.box(30, 50, 170, 240, "Audio shield", "LINE OUT pads",
          pins=[("r", 90, "LINEOUT L"), ("r", 220, "LINEOUT R"), ("r", 270, "AGND")])
    s.W((200, 270), (225, 270))
    s.gnd(225, 270)
    s.add('<line class="link" x1="255" y1="40" x2="255" y2="320"/>')
    s.T(255, 30, "LINK", "rlabel", "middle")
    for y, jref, jt, extra in ((90, "J3", "1/4\" L / MONO", False), (220, "J4", "1/4\" R", True)):
        n = "3" if y == 90 else "4"
        s.W((200, y), (290, y), k="aud")
        s.cap_h(310, y, f"C{1 if y==90 else 2}0", "10 µF", pol=True, k="aud")
        s.W((330, y), (390, y), k="aud")
        s.res_h(420, y, f"R{n}0", "100 Ω", k="aud")
        s.W((450, y), (640, y), k="aud")
        s.J(530, y, "aud")
        s.res_v(530, y + 40, f"R{n}1", "100k", side="r")
        s.gnd(530, y + 70)
    s.box(640, 60, 170, 70, "J3 NMJ4HCD2", "L / MONO",
          pins=[("l", 90, "T"), ("l", 115, "S")])
    s.W((640, 115), (610, 115))
    s.gnd(610, 115)
    s.box(640, 190, 170, 80, "J4 NMJ4HCD2", "R · tip switch",
          pins=[("l", 220, "T"), ("l", 245, "S"), ("r", 230, "TN")])
    s.W((640, 245), (610, 245))
    s.gnd(610, 245)
    s.res_h(860, 230, "R42", "10k", k="dat")
    s.W((890, 230), (1000, 230), k="dat")
    s.J(930, 230, "dat")
    s.W((930, 230), (930, 212))
    s.res_v(930, 182, "R43", "2.2M", side="r")
    s.net(930, 140, "+3V3", "pwr", "middle")
    s.W((930, 152), (930, 146), k="pwr")
    s.J(970, 230, "dat")
    s.cap_v(970, 270, "C21", "10 nF", side="r")
    s.gnd(970, 290)
    s.net(1006, 230, "R_DET → 10", "dat")
    s.T(640, 318, "TN touches T when empty → pin 10 LOW → mono on J3", "note")
    return s.svg(1110, 340, "Sheet 2: line outputs with mono detect")


# ---------- Sheet 3: guitar/line input ----------
def sheet_in():
    s = S()
    s.box(30, 60, 130, 80, "J5 NMJ4HCD2", "IN · switched",
          pins=[("r", 90, "T"), ("r", 125, "S")])
    s.W((160, 125), (180, 125))
    s.gnd(180, 125)
    s.T(30, 162, "tip shorts to sleeve when empty", "note")
    s.W((160, 90), (200, 90), k="aud")
    s.res_h(230, 90, "R1", "1k", k="aud")
    s.W((260, 90), (300, 90), k="aud")
    s.J(290, 90, "aud")
    s.W((290, 90), (290, 125))
    s.cap_v(290, 145, "C1", "100 pF", side="l")
    s.gnd(290, 165)
    s.cap_h(320, 90, "C2", "100 nF film", k="aud")
    s.W((340, 90), (470, 90), k="aud")
    s.J(400, 90, "aud")
    s.W((400, 90), (400, 110))
    s.res_v(400, 140, "R2", "1M", side="r")
    s.W((400, 170), (400, 185))
    s.net(400, 198, "VBIAS", "pwr", "middle")
    s.opamp(470, 110, "U3A", "MCP6022")
    s.W((470, 130), (450, 130), (450, 200), (470, 200))
    s.res_h(500, 200, "R7", "10k")
    s.W((530, 200), (600, 200), (600, 110))
    s.J(450, 200)
    s.W((450, 200), (450, 210))
    s.res_v(450, 240, "R8", "4.7k", side="l")
    s.W((450, 270), (450, 280))
    s.cap_v(450, 300, "C7", "10 µF", side="l")
    s.sw_v(450, 320, "SW2", "GUITAR = closed", side="r")
    s.W((450, 364), (450, 372))
    s.net(450, 384, "VBIAS", "pwr", "middle")
    s.W((560, 110), (650, 110), k="aud")
    s.J(600, 110, "aud")
    s.cap_h(670, 110, "C3", "10 µF", pol=True, k="aud")
    s.W((690, 110), (730, 110), k="aud")
    s.res_h(760, 110, "R3", "100 Ω", k="aud")
    s.W((790, 110), (850, 110), k="aud")
    s.net(856, 110, "→ LINEIN L + R (tie both)", "aud")
    s.T(856, 132, "audio shield LINE IN pads", "note")

    # Supply row
    y = 430
    s.net(30, y, "+5V", "pwr")
    s.W((62, y), (110, y), k="pwr")
    s.res_h(140, y, "R4", "10 Ω", k="pwr")
    s.W((170, y), (480, y), k="pwr")
    s.net(225, y - 14, "+5VA", "pwr", "middle")
    s.J(230, y, "pwr")
    s.cap_v(230, y + 40, "C4", "100 µF", pol=True)
    s.gnd(230, y + 60)
    s.J(320, y, "pwr")
    s.cap_v(320, y + 40, "C5", "100 nF")
    s.gnd(320, y + 60)
    s.res_h(510, y, "R5", "100k", k="pwr")
    s.W((540, y), (700, y), k="pwr")
    s.J(580, y, "pwr")
    s.res_v(580, y + 40, "R6", "100k")
    s.gnd(580, y + 70)
    s.J(660, y, "pwr")
    s.cap_v(660, y + 40, "C6", "47 µF", pol=True)
    s.gnd(660, y + 60)
    s.net(706, y, "VBIAS ≈ 2.5 V", "pwr")
    s.T(30, 530, "U3 pin 8 ← +5VA · pin 4 → GND · U3B unused: +in to VBIAS, out tied to −in", "note")

    s.T(560, 300, "LINE: SW2 open, gain 1", "note")
    s.T(560, 316, "GUITAR: SW2 closed, gain 1 + 10k/4.7k ≈ 3.1", "note")
    return s.svg(1080, 550, "Sheet 3: guitar and line input buffer")


# ---------- Sheet 4: MIDI ----------
def sheet_midi():
    s = S()
    s.T(30, 14, "MIDI OUT", "rlabel")
    s.net(30, 80, "+3V3", "pwr")
    s.W((70, 80), (110, 80), k="pwr")
    s.res_h(140, 80, "R1", "33 Ω", k="pwr")
    s.W((170, 80), (260, 80), k="pwr")
    s.net(30, 160, "TX3 ← Teensy 14", "dat")
    s.W((150, 160), (180, 160), k="dat")
    s.res_h(210, 160, "R2", "10 Ω", k="dat")
    s.W((240, 160), (260, 160), k="dat")
    s.box(260, 60, 170, 160, "J6 MIDI OUT", "A: 3.5 mm TRS-A · B: DIN-5",
          pins=[("l", 80, "4 · Ring"), ("l", 160, "5 · Tip"), ("l", 195, "2 · Sleeve")])
    s.W((260, 195), (240, 195))
    s.gnd(240, 195)

    s.T(520, 14, "MIDI IN", "rlabel")
    s.box(520, 60, 170, 160, "J7 MIDI IN", "A: 3.5 mm TRS-A · B: DIN-5",
          pins=[("r", 80, "Ring · 4"), ("r", 160, "Tip · 5"), ("r", 195, "Sleeve · 2")])
    s.W((690, 195), (702, 195))
    s.nc(708, 195)
    s.W((690, 80), (710, 80))
    s.res_h(740, 80, "R3", "220 Ω")
    s.W((770, 80), (880, 80))
    s.J(820, 80)
    s.W((690, 160), (880, 160))
    s.J(820, 160)
    s.diode_up(820, 80, 160, "D1", "1N4148")
    s.box(880, 50, 160, 180, "U4 6N138", "optocoupler",
          pins=[("l", 80, "2 A"), ("l", 160, "3 K"), ("r", 70, "8 VCC"), ("r", 150, "6 OUT"),
                ("r", 205, "5 GND"), ("b", 920, "7")])
    s.W((920, 230), (920, 242))
    s.nc(920, 248)
    s.W((1040, 70), (1070, 70), k="pwr")
    s.net(1076, 70, "+3V3", "pwr")
    s.W((1170, 80), (1170, 66), k="pwr")
    s.net(1170, 54, "Teensy 3V3", "pwr", "middle")
    s.res_v(1170, 110, "R4", "2.2k", side="r")
    s.W((1170, 140), (1170, 150))
    s.W((1040, 150), (1250, 150), k="dat")
    s.J(1170, 150, "dat")
    s.net(1256, 150, "RX3 → Teensy 15", "dat")
    s.T(1110, 190, "Option B: R4 sits at the synth end", "note")
    s.W((1040, 205), (1060, 205))
    s.gnd(1060, 205)
    s.T(880, 275, "C 100 nF from pin 8 to pin 5, close to U4", "note")
    s.T(260, 255, "TRS-A: Ring = DIN 4 (source), Tip = DIN 5 (sink), Sleeve = DIN 2", "note")
    return s.svg(1400, 290, "Sheet 4: MIDI in and out")


html = pathlib.Path(__file__).with_name("template.html").read_text()
html = (html.replace("{{OVERVIEW}}", overview())
        .replace("{{POWER}}", sheet_power())
        .replace("{{OUT}}", sheet_out())
        .replace("{{IN}}", sheet_in())
        .replace("{{MIDI}}", sheet_midi()))
OUT.write_text(html)
print("wrote", OUT)
