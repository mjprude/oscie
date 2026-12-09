
**Synth case · both options**
- 2× [Adafruit USB-C breakout, downstream (#4090)](https://www.adafruit.com/product/4090) — J1, J2. Remove the two 5.1k CC resistors on the one used as J2
- 1× Short micro-B cable that carries data, cut to length — P1. Solder the cut end to J1's D+, D−, VBUS and GND
- 1× [USB host cable for Teensy 4.1 (SparkFun CAB-28389)](https://www.digikey.com/en/products/detail/sparkfun-electronics/CAB-28389/26523939) — —. Use its 5-pin plug; cut off the USB-A end and wire D+, D−, GND to J2
- 1× [Adafruit PowerBoost 1000C (#2465)](https://www.adafruit.com/product/2465) — U1
- 1× [Adafruit LiPo 3.7 V 2000 mAh (#2011)](https://www.adafruit.com/product/2011) — BT1. 60 × 36 × 7 mm, JST-PH
- 1× [Adafruit MAX17048 fuel gauge (#5580)](https://www.digikey.com/en/products/detail/adafruit-industries-llc/5580/16719287) — U2. Has two JST-PH ports, so it can sit inline between battery and U1
- 1× [C&K OS102011MA1QN1, SPDT slide, right-angle PC](https://www.digikey.com/en/products/detail/c-k/OS102011MA1QN1/1981430) — SW1. Switches the PowerBoost EN pin, so its 100 mA rating is fine
- 1× [Littelfuse RXEF050 PTC, 0.5 A hold](https://www.digikey.com/en/products/detail/littelfuse-inc/RXEF050/5015994) — F1
- 2× [Yageo MFR-25FBF52-56K, 56k 1%](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-56K) — R3, R4

**IO board · both options**
- 3× [Neutrik NMJ4HCD2, 1/4" mono, horizontal PCB, switched](https://www.digikey.com/en/products/result?keywords=NMJ4HCD2) — J3, J4, J5. Right-angle; tip and sleeve switches closed with no plug. Check the datasheet for which pin is the tip switch
- 1× [Microchip MCP6022-I/P, dual op-amp, DIP-8](https://www.digikey.com/en/products/result?keywords=MCP6022-I%2FP) — U3
- 1× [6N138 optocoupler, DIP-8](https://www.digikey.com/en/products/result?keywords=6N138) — U4
- 1× [1N4148 diode](https://www.digikey.com/en/products/result?keywords=1N4148) — D1
- 2× [Yageo MFR-25FBF52-10R, 10 Ω](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-10R) — R2 (MIDI), R4
- 1× [Yageo MFR-25FBF52-33R, 33 Ω](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-33R) — R1 (MIDI)
- 3× [Yageo MFR-25FBF52-100R, 100 Ω](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-100R) — R3 (in), R30, R40
- 1× [Yageo MFR-25FBF52-220R, 220 Ω](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-220R) — R3 (MIDI)
- 1× [Yageo MFR-25FBF52-2K2, 2.2k](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-2K2) — R4 (MIDI). Option B: fit at the synth end
- 1× [Yageo MFR-25FBF52-1K, 1k](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-1K) — R1 (in)
- 2× [Yageo MFR-25FBF52-10K, 10k](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-10K) — R42, R7. R-jack detect; buffer feedback
- 1× [Yageo MFR-25FBF52-4K7, 4.7k](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-4K7) — R8. Guitar gain
- 1× [E-Switch 100SP1T1B1M6QE, SPDT mini toggle, right-angle PC](https://www.digikey.com/en/products/result?keywords=100SP1T1B1M6QE) — SW2. Guitar/Line; not normally stocked, Digi-Key lists C&K and TE equivalents
- 1× [Yageo CFR-25JB-52-2M2, 2.2M](https://www.digikey.com/en/products/result?keywords=CFR-25JB-52-2M2) — R43. R-jack detect pull-up
- 4× [Yageo MFR-25FBF52-100K, 100k](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-100K) — R31, R41, R5, R6
- 1× [Yageo MFR-25FBF52-1M, 1M](https://www.digikey.com/en/products/result?keywords=MFR-25FBF52-1M) — R2 (in)
- 1–2× [Perfboard (e.g. Adafruit Perma-Proto)](https://www.digikey.com/en/products/result?keywords=Adafruit%20Perma-Proto) — —

**Capacitors · both options**
- 1× [SparkFun Capacitor Kit (KIT-13698), 10 pF–1000 µF](https://www.digikey.com/en/products/detail/sparkfun-electronics/13698/17887656) — most caps. Covers 100 pF, 10 nF, 100 nF ×3, 10 µF ×4, 100 µF ×3 (one stands in for the 47 µF)
- 1× [WIMA MKS2C031001A00KF00, 100 nF film](https://www.digikey.com/en/products/detail/wima/MKS2C031001A00KF00/19177490) — C2. Guitar input coupling; not in the kit

**Option A only**
- 2× [Same Sky SJ1-3523N, 3.5 mm TRS jack](https://www.digikey.com/en/products/detail/same-sky-formerly-cui-devices/SJ1-3523N/738689) — J6, J7. Right-angle PCB jack, mounted at the panel edge
- 2× [Adafruit IDC breakout helper 2×8 (#2104)](https://www.adafruit.com/product/2104) — —. One per board
- 1× [Samtec IDSD-08-D-06.00, 2×8 IDC ribbon cable, 6"](https://www.digikey.com/en/products/detail/samtec-inc/IDSD-08-D-06-00/9720692) — —. Made to order (about 4 weeks); other lengths are IDSD-08-D-xx.xx
- 2× [TRS-A to 5-pin DIN cable (e.g. Hosa TRMA-104.5)](https://www.zzounds.com/item--HOSTRMA1045) — —. Must say Type A

**Option B only**
- 2× [Same Sky SDS-50J, 5-pin DIN 180°, PCB right-angle](https://www.digikey.com/en/products/detail/same-sky-formerly-cui-devices/SDS-50J/97033) — J6, J7
- 2× [SparkFun RJ45 breakout (BOB-00716)](https://www.digikey.com/en/products/detail/sparkfun-electronics/00716/5318739) — —. PCB only; fits 0.1" perfboard
- 2× [SparkFun RJ45 8-pin jack (PRT-00643)](https://www.digikey.com/en/products/detail/sparkfun-electronics/PRT-00643/14671650) — —. Right-angle, unshielded; made for the breakout
- 1× [Slim Cat6 patch cable, 3 ft (e.g. Micro Connectors E08-003B-SLIM)](https://www.digikey.com/en/products/result?keywords=E08-003B-SLIM) — —. Any straight-through Ethernet cable works
- 1× [Microchip MCP1700-3302E/TO, 3.3 V regulator](https://www.digikey.com/en/products/result?keywords=MCP1700-3302E%2FTO) — U5
- 2× [1 µF X7R ceramic, radial](https://www.digikey.com/en/products/result?keywords=1uF%20X7R%20radial%2050V) — —. MCP1700 needs ceramic here, not the kit's 1 µF electrolytic
- 1× [Hammond 1590BB enclosure, 119 × 94 × 34 mm](https://www.digikey.com/en/products/detail/hammond-manufacturing/1590BB/131016) — —. One option; lay out the panel before ordering