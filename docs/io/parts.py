import urllib.parse, pathlib, re
def dk(q): return "https://www.digikey.com/en/products/result?keywords=" + urllib.parse.quote(q, safe="")
AF = lambda n: f"https://www.adafruit.com/product/{n}"
D = "https://www.digikey.com/en/products/detail/"
# (group, ref, part, qty, store, url, note)
P = [
 ("Synth case · both options", "J1, J2", "Adafruit USB-C breakout, downstream (#4090)", "2", "Adafruit", AF(4090), "Remove the two 5.1k CC resistors on the one used as J2"),
 ("Synth case · both options", "P1", "Short micro-B cable that carries data, cut to length", "1", "any", "", "Solder the cut end to J1's D+, D−, VBUS and GND"),
 ("Synth case · both options", "—", "USB host cable for Teensy 4.1 (SparkFun CAB-28389)", "1", "Digi-Key", D+"sparkfun-electronics/CAB-28389/26523939", "Use its 5-pin plug; cut off the USB-A end and wire D+, D−, GND to J2"),
 ("Synth case · both options", "U1", "Adafruit PowerBoost 1000C (#2465)", "1", "Adafruit", AF(2465), ""),
 ("Synth case · both options", "BT1", "Adafruit LiPo 3.7 V 2000 mAh (#2011)", "1", "Adafruit", AF(2011), "60 × 36 × 7 mm, JST-PH"),
 ("Synth case · both options", "U2", "Adafruit MAX17048 fuel gauge (#5580)", "1", "Digi-Key", D+"adafruit-industries-llc/5580/16719287", "Has two JST-PH ports, so it can sit inline between battery and U1"),
 ("Synth case · both options", "SW1", "C&K OS102011MA1QN1, SPDT slide, right-angle PC", "1", "Digi-Key", "https://www.digikey.com/en/products/detail/c-k/OS102011MA1QN1/1981430", "Switches the PowerBoost EN pin, so its 100 mA rating is fine"),
 ("Synth case · both options", "F1", "Littelfuse RXEF050 PTC, 0.5 A hold", "1", "Digi-Key", D+"littelfuse-inc/RXEF050/5015994", ""),
 ("Synth case · both options", "R3, R4", "Yageo MFR-25FBF52-56K, 56k 1%", "2", "Digi-Key", dk("MFR-25FBF52-56K"), ""),
 ("Capacitors · both options", "most caps", "SparkFun Capacitor Kit (KIT-13698), 10 pF–1000 µF", "1", "Digi-Key", D+"sparkfun-electronics/13698/17887656", "Covers 100 pF, 10 nF, 100 nF ×3, 10 µF ×4, 100 µF ×3 (one stands in for the 47 µF)"),
 ("IO board · both options", "J3, J4, J5", "Neutrik NMJ4HCD2, 1/4\" mono, horizontal PCB, switched", "3", "Digi-Key", dk("NMJ4HCD2"), "Right-angle; tip and sleeve switches closed with no plug. Check the datasheet for which pin is the tip switch"),
 ("IO board · both options", "U3", "Microchip MCP6022-I/P, dual op-amp, DIP-8", "1", "Digi-Key", dk("MCP6022-I/P"), ""),
 ("IO board · both options", "U4", "6N138 optocoupler, DIP-8", "1", "Digi-Key", dk("6N138"), ""),
 ("IO board · both options", "D1", "1N4148 diode", "1", "Digi-Key", dk("1N4148"), ""),
 ("Capacitors · both options", "C2", "WIMA MKS2C031001A00KF00, 100 nF film", "1", "Digi-Key", D+"wima/MKS2C031001A00KF00/19177490", "Guitar input coupling; not in the kit"),
 ("IO board · both options", "R2 (MIDI), R4", "Yageo MFR-25FBF52-10R, 10 Ω", "2", "Digi-Key", dk("MFR-25FBF52-10R"), ""),
 ("IO board · both options", "R1 (MIDI)", "Yageo MFR-25FBF52-33R, 33 Ω", "1", "Digi-Key", dk("MFR-25FBF52-33R"), ""),
 ("IO board · both options", "R3 (in), R30, R40", "Yageo MFR-25FBF52-100R, 100 Ω", "3", "Digi-Key", dk("MFR-25FBF52-100R"), ""),
 ("IO board · both options", "R3 (MIDI)", "Yageo MFR-25FBF52-220R, 220 Ω", "1", "Digi-Key", dk("MFR-25FBF52-220R"), ""),
 ("IO board · both options", "R4 (MIDI)", "Yageo MFR-25FBF52-2K2, 2.2k", "1", "Digi-Key", dk("MFR-25FBF52-2K2"), "Option B: fit at the synth end"),
 ("IO board · both options", "R1 (in)", "Yageo MFR-25FBF52-1K, 1k", "1", "Digi-Key", dk("MFR-25FBF52-1K"), ""),
 ("IO board · both options", "R42, R7", "Yageo MFR-25FBF52-10K, 10k", "2", "Digi-Key", dk("MFR-25FBF52-10K"), "R-jack detect; buffer feedback"),
 ("IO board · both options", "R8", "Yageo MFR-25FBF52-4K7, 4.7k", "1", "Digi-Key", dk("MFR-25FBF52-4K7"), "Guitar gain"),
 ("IO board · both options", "SW2", "E-Switch 100SP1T1B1M6QE, SPDT mini toggle, right-angle PC", "1", "Digi-Key", dk("100SP1T1B1M6QE"), "Guitar/Line; not normally stocked, Digi-Key lists C&K and TE equivalents"),
 ("IO board · both options", "R43", "Yageo CFR-25JB-52-2M2, 2.2M", "1", "Digi-Key", dk("CFR-25JB-52-2M2"), "R-jack detect pull-up"),
 ("IO board · both options", "R31, R41, R5, R6", "Yageo MFR-25FBF52-100K, 100k", "4", "Digi-Key", dk("MFR-25FBF52-100K"), ""),
 ("IO board · both options", "R2 (in)", "Yageo MFR-25FBF52-1M, 1M", "1", "Digi-Key", dk("MFR-25FBF52-1M"), ""),
 ("IO board · both options", "—", "Perfboard (e.g. Adafruit Perma-Proto)", "1–2", "Digi-Key", dk("Adafruit Perma-Proto"), ""),
 ("Option A only", "J6, J7", "Same Sky SJ1-3523N, 3.5 mm TRS jack", "2", "Digi-Key", D+"same-sky-formerly-cui-devices/SJ1-3523N/738689", "Right-angle PCB jack, mounted at the panel edge"),
 ("Option A only", "—", "Adafruit IDC breakout helper 2×8 (#2104)", "2", "Adafruit", AF(2104), "One per board"),
 ("Option A only", "—", "Samtec IDSD-08-D-06.00, 2×8 IDC ribbon cable, 6\"", "1", "Digi-Key", "https://www.digikey.com/en/products/detail/samtec-inc/IDSD-08-D-06-00/9720692", "Made to order (about 4 weeks); other lengths are IDSD-08-D-xx.xx"),
 ("Option A only", "—", "TRS-A to 5-pin DIN cable (e.g. Hosa TRMA-104.5)", "2", "music store", "https://www.zzounds.com/item--HOSTRMA1045", "Must say Type A"),
 ("Option B only", "J6, J7", "Same Sky SDS-50J, 5-pin DIN 180°, PCB right-angle", "2", "Digi-Key", D+"same-sky-formerly-cui-devices/SDS-50J/97033", ""),
 ("Option B only", "—", "SparkFun RJ45 breakout (BOB-00716)", "2", "Digi-Key", "https://www.digikey.com/en/products/detail/sparkfun-electronics/00716/5318739", "PCB only; fits 0.1\" perfboard"),
 ("Option B only", "—", "SparkFun RJ45 8-pin jack (PRT-00643)", "2", "Digi-Key", "https://www.digikey.com/en/products/detail/sparkfun-electronics/PRT-00643/14671650", "Right-angle, unshielded; made for the breakout"),
 ("Option B only", "—", "Slim Cat6 patch cable, 3 ft (e.g. Micro Connectors E08-003B-SLIM)", "1", "Digi-Key", dk("E08-003B-SLIM"), "Any straight-through Ethernet cable works"),
 ("Option B only", "U5", "Microchip MCP1700-3302E/TO, 3.3 V regulator", "1", "Digi-Key", dk("MCP1700-3302E/TO"), ""),
 ("Option B only", "—", "1 µF X7R ceramic, radial", "2", "Digi-Key", dk("1uF X7R radial 50V"), "MCP1700 needs ceramic here, not the kit's 1 µF electrolytic"),
 ("Option B only", "—", "Hammond 1590BB enclosure, 119 × 94 × 34 mm", "1", "Digi-Key", D+"hammond-manufacturing/1590BB/131016", "One option; lay out the panel before ordering"),
]
ORDER=["Synth case · both options","IO board · both options","Capacitors · both options","Option A only","Option B only"]
P.sort(key=lambda r: ORDER.index(r[0]))
rows=[]; cur=None
for g,ref,part,q,store,url,note in P:
    if g!=cur:
        rows.append(f'<tr class="grp"><td colspan="5">{g}</td></tr>'); cur=g
    link = f'<a href="{url}" target="_blank" rel="noopener">{store}</a>' if url else store
    rows.append(f'<tr><td class="ref">{ref}</td><td>{part}</td><td class="n">{q}</td><td>{link}</td><td class="muted">{note}</td></tr>')
html=f'''<section>
  <div class="sechead"><h2>Parts</h2><span class="chip">links open Digi-Key or Adafruit</span></div>
  <div class="tablewrap"><table class="parts">
    <thead><tr><th>Ref</th><th>Part</th><th>Qty</th><th>Buy</th><th>Notes</th></tr></thead>
    <tbody>
      {chr(10).join(rows)}
    </tbody>
  </table></div>
  <p class="muted">Links to Digi-Key searches go straight to the part when the number matches exactly. Stock and prices change; check before ordering.</p>
</section>'''
t=pathlib.Path('template.html'); h=t.read_text()
start=h.index('<section>\n  <div class="sechead"><h2>Parts</h2>')
end=h.index('</section>',start)+len('</section>')
h=h[:start]+html+h[end:]
h=h.replace('.callout {','tr.grp td { font-family: var(--f-mono); font-size: 11px; letter-spacing: 0.08em; text-transform: uppercase; color: var(--accent); background: var(--paper); font-weight: 600; }\ntd.ref { font-family: var(--f-mono); font-size: 12.5px; white-space: nowrap; }\n.muted { color: var(--muted); }\na { color: var(--accent); }\n.callout {',1)
t.write_text(h)
# markdown for chat
md=[]; cur=None
for g,ref,part,q,store,url,note in P:
    if g!=cur: md.append(f"\n**{g}**"); cur=g
    l=f"[{part}]({url})" if url else part
    md.append(f"- {q}× {l} — {ref}" + (f". {note}" if note else ""))
pathlib.Path('parts.md').write_text("\n".join(md))
