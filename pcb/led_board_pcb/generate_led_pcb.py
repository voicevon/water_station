"""
Generate a KiCad 7/8 PCB (.kicad_pcb) for the WST Water Station LED Display Board
(160.0 x 76.0 mm, 2-layer FR4):
  - Physical layout of 14x 8mm through-hole LEDs matches water_android_custom MonitorScreen.kt:
      * Top row (Y=14.0mm): CH1 (NaOCl), CH2 (Carbon), CH3 (FeCl3), STAT
      * Lower 3-level zig-zag polyline (Y=34 / 48 / 62 mm): S1..S10 with silkscreen polyline
  - Back/Top-left: J1 (6P 3.81mm), U1/U2 (74HCT595D SOIC-16), C1/C2 (100nF), R1..R14 (470R 0805)
"""

import os
import uuid


def uid() -> str:
    return str(uuid.uuid4())


class NetTable:
    def __init__(self):
        self.nets = [""]
        self.map = {"": 0}

    def id(self, name: str) -> int:
        if name not in self.map:
            self.map[name] = len(self.nets)
            self.nets.append(name)
        return self.map[name]

    def pad_net(self, name: str) -> str:
        return f'(net {self.id(name)} "{name}")'

    def render(self) -> str:
        return "\n".join(f'  (net {i} "{n}")' for i, n in enumerate(self.nets))


def smd_2pad(ref, val, pkg, x, y, pitch, pw, ph, n1, n2, nt: NetTable, layer="B.Cu"):
    mask = "B.Mask" if layer == "B.Cu" else "F.Mask"
    paste = "B.Paste" if layer == "B.Cu" else "F.Paste"
    silk = "B.SilkS" if layer == "B.Cu" else "F.SilkS"
    return f'''  (footprint "{pkg}" (layer "{layer}") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -1.6 0) (layer "{silk}") (uuid "{uid()}") (effects (font (size 0.8 0.8) (thickness 0.15))))
    (property "Value" "{val}" (at 0 1.6 0) (layer "B.Fab") (uuid "{uid()}") (effects (font (size 0.8 0.8) (thickness 0.15))))
    (pad "1" smd roundrect (at {-pitch/2:.2f} 0) (size {pw:.2f} {ph:.2f}) (layers "{layer}" "{paste}" "{mask}") {nt.pad_net(n1)})
    (pad "2" smd roundrect (at {pitch/2:.2f} 0) (size {pw:.2f} {ph:.2f}) (layers "{layer}" "{paste}" "{mask}") {nt.pad_net(n2)})
  )'''


def soic16(ref, val, x, y, pins, nt: NetTable, layer="B.Cu"):
    pads = []
    for i in range(8):
        py = -4.445 + i * 1.27
        pads.append(f'    (pad "{i+1}" smd roundrect (at -2.7 {py:.3f}) (size 1.55 0.6) (layers "{layer}" "B.Paste" "B.Mask") {nt.pad_net(pins[i])})')
    for i in range(8):
        py = 4.445 - i * 1.27
        pads.append(f'    (pad "{i+9}" smd roundrect (at 2.7 {py:.3f}) (size 1.55 0.6) (layers "{layer}" "B.Paste" "B.Mask") {nt.pad_net(pins[i+8])})')
    return f'''  (footprint "Package_SO:SOIC-16_3.9x9.9mm_P1.27mm" (layer "{layer}") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -6.2 0) (layer "B.SilkS") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (property "Value" "{val}" (at 0 6.2 0) (layer "B.Fab") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
{chr(10).join(pads)}
  )'''


def led_8mm(ref, val, label_txt, x, y, n_k, n_a, nt: NetTable):
    return f'''  (footprint "LED_THT:LED_D8.0mm" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -5.6 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (property "Value" "{val}" (at 0 5.6 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (fp_circle (center 0 0) (end 4.2 0) (stroke (width 0.15) (type default)) (fill none) (layer "F.SilkS"))
    (pad "1" thru_hole rect (at -1.27 0) (size 1.8 1.8) (drill 0.9) (layers "*.Cu" "*.Mask") {nt.pad_net(n_k)})
    (pad "2" thru_hole circle (at 1.27 0) (size 1.8 1.8) (drill 0.9) (layers "*.Cu" "*.Mask") {nt.pad_net(n_a)})
  )'''


def tht_conn6(ref, x, y, nets, nt: NetTable):
    pads = []
    pitch = 3.81
    start = -((len(nets) - 1) * pitch) / 2.0
    for i, net in enumerate(nets):
        px = start + i * pitch
        shape = "rect" if i == 0 else "circle"
        pads.append(f'    (pad "{i+1}" thru_hole {shape} (at {px:.2f} 0) (size 2.2 2.2) (drill 1.1) (layers "*.Cu" "*.Mask") {nt.pad_net(net)})')
    return f'''  (footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-6-G-3,81_1x06_P3.81mm_Horizontal" (layer "B.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -3.5 0) (layer "B.SilkS") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
    (property "Value" "LED_BUS_6P_3.81" (at 0 3.5 0) (layer "B.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
{chr(10).join(pads)}
  )'''


def m3_hole(ref, x, y):
    return f'''  (footprint "MountingHole:MountingHole_3.2mm_M3" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -3.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2) (layers "*.Cu" "*.Mask"))
  )'''


def main():
    W, H = 160.0, 76.0
    nt = NetTable()
    fps = []
    silk_lines = []

    for idx, (hx, hy) in enumerate([(4.5, 4.5), (W - 4.5, 4.5), (4.5, H - 4.5), (W - 4.5, H - 4.5)], 1):
        fps.append(m3_hole(f"H{idx}", hx, hy))

    # Top row: CH1, CH2, CH3, STAT (mirrors MonitorScreen.kt top 3 channel cards + status)
    top_leds = [
        ("D_CH1", "CH1_NaOCl",  28.0, 14.0, 10),
        ("D_CH2", "CH2_Carbon", 70.0, 14.0, 11),
        ("D_CH3", "CH3_FeCl3", 112.0, 14.0, 12),
        ("D_STAT","STAT",      144.0, 14.0, 13),
    ]
    for ref, val, lx, ly, qidx in top_leds:
        fps.append(led_8mm(ref, val, val, lx, ly, "GND", f"LED_A{qidx}", nt))
        fps.append(smd_2pad(f"R{qidx+1}", "470R", "Resistor_SMD:R_0805_2012Metric",
                            lx, ly + 6.5, 2.0, 1.1, 1.3, f"SR_Q{qidx}", f"LED_A{qidx}", nt, layer="B.Cu"))

    # Lower 3-level zig-zag polyline: S1..S10 (mirrors MonitorScreen.kt StepProgressBar yOffsets)
    y_levels = [62.0, 48.0, 34.0, 48.0, 34.0, 48.0, 34.0, 48.0, 34.0, 62.0]
    stage_vals = ["S1_IDLE", "S2_STAB", "S3_HEAD", "S4_WAIT2", "S5_MID",
                  "S6_WAIT3", "S7_TAIL", "S8_WAIT4", "S9_DRAIN", "S10_DONE"]
    pts = []
    for i in range(10):
        lx = 16.0 + i * 14.0
        ly = y_levels[i]
        pts.append((lx, ly))
        fps.append(led_8mm(f"D_S{i+1}", stage_vals[i], stage_vals[i], lx, ly, "GND", f"LED_A{i}", nt))
        fps.append(smd_2pad(f"R{i+1}", "470R", "Resistor_SMD:R_0805_2012Metric",
                            lx, ly + 6.5, 2.0, 1.1, 1.3, f"SR_Q{i}", f"LED_A{i}", nt, layer="B.Cu"))

    # Silkscreen polyline connecting S1 -> S10 on front panel
    for i in range(9):
        x1, y1 = pts[i]
        x2, y2 = pts[i + 1]
        silk_lines.append(
            f'  (gr_line (start {x1:.2f} {y1:.2f}) (end {x2:.2f} {y2:.2f}) '
            f'(stroke (width 0.35) (type default)) (layer "F.SilkS") (uuid "{uid()}"))'
        )

    # Back side: J1 (6P 3.81mm), U1, U2 (74HCT595D), C1, C2 in collision-free bottom-center zone
    fps.append(tht_conn6("J1", 80.0, 62.0, ["+5V_BUS", "+3V3", "SR_DATA", "SR_CLK", "SR_LATCH", "GND"], nt))
    fps.append(soic16("U1", "74HCT595D", 50.0, 62.0, [
        "SR_Q1", "SR_Q2", "SR_Q3", "SR_Q4", "SR_Q5", "SR_Q6", "SR_Q7", "GND",
        "SR_CHAIN", "+5V_BUS", "SR_CLK", "SR_LATCH", "GND", "SR_DATA", "SR_Q0", "+5V_BUS"
    ], nt, layer="B.Cu"))
    fps.append(soic16("U2", "74HCT595D", 110.0, 62.0, [
        "SR_Q9", "SR_Q10", "SR_Q11", "SR_Q12", "SR_Q13", "", "", "GND",
        "", "+5V_BUS", "SR_CLK", "SR_LATCH", "GND", "SR_CHAIN", "SR_Q8", "+5V_BUS"
    ], nt, layer="B.Cu"))
    fps.append(smd_2pad("C1", "100nF", "Capacitor_SMD:C_0805_2012Metric", 40.0, 62.0, 2.0, 1.1, 1.3, "+5V_BUS", "GND", nt, layer="B.Cu"))
    fps.append(smd_2pad("C2", "100nF", "Capacitor_SMD:C_0805_2012Metric", 100.0, 62.0, 2.0, 1.1, 1.3, "+5V_BUS", "GND", nt, layer="B.Cu"))

    pcb = f'''(kicad_pcb (version 20231014) (generator "water_station_gen")
  (general (thickness 1.6))
  (paper "A4")
  (layers
    (0 "F.Cu" signal)
    (31 "B.Cu" signal)
    (32 "B.Adhes" user "B.Adhesive")
    (33 "F.Adhes" user "F.Adhesive")
    (34 "B.Paste" user)
    (35 "F.Paste" user)
    (36 "B.SilkS" user "B.Silkscreen")
    (37 "F.SilkS" user "F.Silkscreen")
    (38 "B.Mask" user)
    (39 "F.Mask" user)
    (44 "Edge.Cuts" user)
    (46 "B.CrtYd" user "B.Courtyard")
    (47 "F.CrtYd" user "F.Courtyard")
    (48 "B.Fab" user)
    (49 "F.Fab" user)
  )
  (setup (pad_to_mask_clearance 0.05))
{nt.render()}

  (gr_rect (start 0 0) (end {W:.2f} {H:.2f}) (stroke (width 0.15) (type default)) (fill none) (layer "Edge.Cuts") (uuid "{uid()}"))
{chr(10).join(silk_lines)}
  (zone (net {nt.id("GND")}) (net_name "GND") (layer "B.Cu") (uuid "{uid()}")
    (hatch edge 0.5)
    (connect_pads (clearance 0.3))
    (fill yes (thermal_gap 0.3) (thermal_bridge_width 0.4))
    (polygon (pts (xy 0.5 0.5) (xy {W-0.5:.2f} 0.5) (xy {W-0.5:.2f} {H-0.5:.2f}) (xy 0.5 {H-0.5:.2f})))
  )

{chr(10).join(fps)}
)
'''
    out_dir = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(out_dir, "led_board_pcb.kicad_pcb"), "w", encoding="utf-8") as f:
        f.write(pcb)
    print(f"[led_board_pcb] Generated PCB ({W}x{H} mm) with {len(nt.nets)-1} nets.")


if __name__ == "__main__":
    main()
