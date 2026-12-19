"""
Generate a modular, cleanly wired KiCad 7/8 Schematic (.kicad_sch + .kicad_pro)
for the WST Water Station LED Display Board:
  - Real (wire ...) & (junction ...) connections inside every module
  - Dashed module bounding boxes & titles on A3 sheet
  - J1 wired directly to cascaded U1/U2 (74HCT595D) + C1/C2
  - 14x 470R wired directly to 14x 8mm LEDs + shared GND bus
"""

import json
import os
import uuid


def uid() -> str:
    return str(uuid.uuid4())


LIB_SYMBOLS = r'''
    (symbol "Custom:R" (pin_numbers hide) (pin_names (offset 0)) (in_bom yes) (on_board yes)
      (property "Reference" "R" (at 2.032 0 90) (effects (font (size 1.27 1.27))))
      (property "Value" "R" (at -2.032 0 90) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "R_0_1" (rectangle (start -1.016 -2.54) (end 1.016 2.54) (stroke (width 0.254) (type default)) (fill (type none))))
      (symbol "R_1_1"
        (pin passive line (at 0 5.08 270) (length 2.54) (name "~" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
        (pin passive line (at 0 -5.08 90) (length 2.54) (name "~" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
      )
    )
    (symbol "Custom:C" (pin_numbers hide) (pin_names (offset 0.254)) (in_bom yes) (on_board yes)
      (property "Reference" "C" (at 2.54 1.27 0) (effects (font (size 1.27 1.27)) (justify left)))
      (property "Value" "C" (at 2.54 -1.27 0) (effects (font (size 1.27 1.27)) (justify left)))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "C_0_1"
        (polyline (pts (xy -2.032 0.762) (xy 2.032 0.762)) (stroke (width 0.508) (type default)) (fill (type none)))
        (polyline (pts (xy -2.032 -0.762) (xy 2.032 -0.762)) (stroke (width 0.508) (type default)) (fill (type none)))
      )
      (symbol "C_1_1"
        (pin passive line (at 0 5.08 270) (length 4.318) (name "~" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
        (pin passive line (at 0 -5.08 90) (length 4.318) (name "~" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
      )
    )
    (symbol "Custom:LED" (pin_numbers hide) (pin_names (offset 0.254)) (in_bom yes) (on_board yes)
      (property "Reference" "D" (at 0 2.54 0) (effects (font (size 1.27 1.27))))
      (property "Value" "LED_8mm" (at 0 -2.54 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "LED_0_1"
        (polyline (pts (xy -1.27 1.27) (xy -1.27 -1.27)) (stroke (width 0.254) (type default)) (fill (type none)))
        (polyline (pts (xy 1.27 1.27) (xy 1.27 -1.27) (xy -1.27 0) (xy 1.27 1.27)) (stroke (width 0.254) (type default)) (fill (type none)))
      )
      (symbol "LED_1_1"
        (pin passive line (at 5.08 0 180) (length 3.81) (name "A" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
        (pin passive line (at -5.08 0 0) (length 3.81) (name "K" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
      )
    )
    (symbol "Custom:74HCT595" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "U" (at 0 13.97 0) (effects (font (size 1.27 1.27))))
      (property "Value" "74HCT595D" (at 0 -13.97 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "74HCT595_0_1" (rectangle (start -7.62 -11.43) (end 7.62 11.43) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "74HCT595_1_1"
        (pin output line (at 10.16 8.89 180) (length 2.54) (name "QB" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin output line (at 10.16 6.35 180) (length 2.54) (name "QC" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
        (pin output line (at 10.16 3.81 180) (length 2.54) (name "QD" (effects (font (size 1.0 1.0)))) (number "3" (effects (font (size 1.0 1.0)))))
        (pin output line (at 10.16 1.27 180) (length 2.54) (name "QE" (effects (font (size 1.0 1.0)))) (number "4" (effects (font (size 1.0 1.0)))))
        (pin output line (at 10.16 -1.27 180) (length 2.54) (name "QF" (effects (font (size 1.0 1.0)))) (number "5" (effects (font (size 1.0 1.0)))))
        (pin output line (at 10.16 -3.81 180) (length 2.54) (name "QG" (effects (font (size 1.0 1.0)))) (number "6" (effects (font (size 1.0 1.0)))))
        (pin output line (at 10.16 -6.35 180) (length 2.54) (name "QH" (effects (font (size 1.0 1.0)))) (number "7" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 -8.89 0) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)))) (number "8" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 -8.89 180) (length 2.54) (name "QH'" (effects (font (size 1.0 1.0)))) (number "9" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 -6.35 0) (length 2.54) (name "~SRCLR" (effects (font (size 1.0 1.0)))) (number "10" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 -3.81 0) (length 2.54) (name "SRCLK" (effects (font (size 1.0 1.0)))) (number "11" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 -1.27 0) (length 2.54) (name "RCLK" (effects (font (size 1.0 1.0)))) (number "12" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 1.27 0) (length 2.54) (name "~OE" (effects (font (size 1.0 1.0)))) (number "13" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 3.81 0) (length 2.54) (name "SER" (effects (font (size 1.0 1.0)))) (number "14" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 10.16 180) (length 2.54) (name "QA" (effects (font (size 1.0 1.0)))) (number "15" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 8.89 0) (length 2.54) (name "VCC" (effects (font (size 1.0 1.0)))) (number "16" (effects (font (size 1.0 1.0)))))
      )
    )
    (symbol "Custom:Conn_6" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "J" (at 0 8.89 0) (effects (font (size 1.27 1.27))))
      (property "Value" "Conn_6" (at 0 -8.89 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "Conn_6_0_1" (rectangle (start -2.54 -7.62) (end 2.54 7.62) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "Conn_6_1_1"
        (pin passive line (at 5.08 6.35 180) (length 2.54) (name "1" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 5.08 3.81 180) (length 2.54) (name "2" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 5.08 1.27 180) (length 2.54) (name "3" (effects (font (size 1.0 1.0)))) (number "3" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 5.08 -1.27 180) (length 2.54) (name "4" (effects (font (size 1.0 1.0)))) (number "4" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 5.08 -3.81 180) (length 2.54) (name "5" (effects (font (size 1.0 1.0)))) (number "5" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 5.08 -6.35 180) (length 2.54) (name "6" (effects (font (size 1.0 1.0)))) (number "6" (effects (font (size 1.0 1.0)))))
      )
    )
'''


class SchBuilder:
    def __init__(self):
        self.items = []
        self.pins = {}

    def box(self, title: str, x1: float, y1: float, x2: float, y2: float):
        self.items.append(
            f'  (polyline (pts (xy {x1:.2f} {y1:.2f}) (xy {x2:.2f} {y1:.2f}) (xy {x2:.2f} {y2:.2f}) '
            f'(xy {x1:.2f} {y2:.2f}) (xy {x1:.2f} {y1:.2f})) '
            f'(stroke (width 0.2) (type dash)) (uuid "{uid()}"))'
        )
        self.items.append(
            f'  (text "{title}" (at {x1+3.0:.2f} {y1+4.0:.2f} 0) (effects (font (size 2.0 2.0) bold) (justify left)) (uuid "{uid()}"))'
        )

    def label(self, name: str, x: float, y: float, angle: int = 0):
        self.items.append(
            f'  (global_label "{name}" (shape passive) (at {x:.2f} {y:.2f} {angle}) '
            f'(fields_autoplaced yes) (effects (font (size 1.0 1.0))) (uuid "{uid()}"))'
        )

    def stub_label(self, name: str, p, dx: float, dy: float, angle: int):
        tx, ty = p[0] + dx, p[1] + dy
        self.wire(p, (tx, ty))
        self.label(name, tx, ty, angle)

    def wire(self, p1, p2):
        if abs(p1[0] - p2[0]) < 1e-3 and abs(p1[1] - p2[1]) < 1e-3:
            return
        self.items.append(
            f'  (wire (pts (xy {p1[0]:.2f} {p1[1]:.2f}) (xy {p2[0]:.2f} {p2[1]:.2f})) (stroke (width 0) (type default)) (uuid "{uid()}"))'
        )

    def ortho(self, p1, p2):
        if abs(p1[0] - p2[0]) > 1e-3 and abs(p1[1] - p2[1]) > 1e-3:
            self.wire(p1, (p2[0], p1[1]))
            self.wire((p2[0], p1[1]), p2)
        else:
            self.wire(p1, p2)

    def junc(self, p):
        self.items.append(f'  (junction (at {p[0]:.2f} {p[1]:.2f}) (diameter 0) (color 0 0 0 0) (uuid "{uid()}"))')

    def nc(self, p):
        self.items.append(f'  (no_connect (at {p[0]:.2f} {p[1]:.2f}) (uuid "{uid()}"))')

    def sym(self, lib_id: str, ref: str, val: str, fp: str, x: float, y: float, pin_local: dict, rot: int = 0):
        self.items.append(
            f'  (symbol (lib_id "{lib_id}") (at {x:.2f} {y:.2f} {rot}) (unit 1) '
            f'(in_bom yes) (on_board yes) (dnp no) (uuid "{uid()}")\n'
            f'    (property "Reference" "{ref}" (at {x:.2f} {y-3.5:.2f} 0) (effects (font (size 1.1 1.1))))\n'
            f'    (property "Value" "{val}" (at {x:.2f} {y+3.5:.2f} 0) (effects (font (size 1.1 1.1))))\n'
            f'    (property "Footprint" "{fp}" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.0 1.0)) hide))\n'
            f'  )'
        )
        for pnum, (lx, ly) in pin_local.items():
            if rot == 90:
                sx, sy = x - ly, y - lx
            elif rot == 180:
                sx, sy = x - lx, y + ly
            else:
                sx, sy = x + lx, y - ly
            self.pins[f"{ref}.{pnum}"] = (round(sx, 2), round(sy, 2))

    def render(self):
        pro_json = json.dumps({
            "board": {"3dviewports": [], "design_settings": {}},
            "meta": {"filename": "led_board_pcb.kicad_pro", "version": 1},
            "schematic": {"meta": {"version": 1}}
        }, indent=2)
        sch = (
            '(kicad_sch (version 20231120) (generator "water_station_gen")\n'
            f'  (uuid "{uid()}")\n'
            '  (paper "A3")\n'
            '  (title_block (title "WST Water Station LED Display Board (Modular Wired)") (rev "v2.0"))\n'
            f'  (lib_symbols\n{LIB_SYMBOLS}  )\n'
            + "\n".join(self.items) + "\n"
            ')\n'
        )
        return sch, pro_json


def main():
    sb = SchBuilder()

    # [1] 6P Bus + Cascaded 74HCT595D
    sb.box("[1] 6P 3.81mm 总线与 74HCT595D 级联驱动", 15, 15, 185, 155)
    sb.sym("Custom:Conn_6", "J1", "LED_BUS_6P_3.81",
           "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-6-G-3,81_1x06_P3.81mm_Horizontal",
           32, 65, {"1": (5.08, 6.35), "2": (5.08, 3.81), "3": (5.08, 1.27), "4": (5.08, -1.27), "5": (5.08, -3.81), "6": (5.08, -6.35)})
    hc_pins = {
        "15": (10.16, 10.16), "1": (10.16, 8.89), "2": (10.16, 6.35), "3": (10.16, 3.81),
        "4": (10.16, 1.27), "5": (10.16, -1.27), "6": (10.16, -3.81), "7": (10.16, -6.35),
        "9": (10.16, -8.89),
        "16": (-10.16, 8.89), "14": (-10.16, 3.81), "13": (-10.16, 1.27),
        "12": (-10.16, -1.27), "11": (-10.16, -3.81), "10": (-10.16, -6.35), "8": (-10.16, -8.89),
    }
    sb.sym("Custom:74HCT595", "U1", "74HCT595D", "Package_SO:SOIC-16_3.9x9.9mm_P1.27mm", 82, 70, hc_pins)
    sb.sym("Custom:74HCT595", "U2", "74HCT595D", "Package_SO:SOIC-16_3.9x9.9mm_P1.27mm", 142, 70, hc_pins)
    sb.sym("Custom:C", "C1", "100nF", "Capacitor_SMD:C_0805_2012Metric", 60, 120, {"1": (0, 5.08), "2": (0, -5.08)})
    sb.sym("Custom:C", "C2", "100nF", "Capacitor_SMD:C_0805_2012Metric", 120, 120, {"1": (0, 5.08), "2": (0, -5.08)})

    # Wire J1 -> U1 -> U2 directly!
    vcc_y = 35.0
    sb.wire(sb.pins["J1.1"], (sb.pins["J1.1"][0], vcc_y))
    sb.wire((sb.pins["J1.1"][0], vcc_y), (sb.pins["U2.16"][0], vcc_y))
    sb.wire(sb.pins["U1.16"], (sb.pins["U1.16"][0], vcc_y))
    sb.junc((sb.pins["U1.16"][0], vcc_y))
    sb.wire(sb.pins["U2.16"], (sb.pins["U2.16"][0], vcc_y))
    sb.wire(sb.pins["C1.1"], (sb.pins["C1.1"][0], vcc_y))
    sb.junc((sb.pins["C1.1"][0], vcc_y))
    sb.wire(sb.pins["C2.1"], (sb.pins["C2.1"][0], vcc_y))
    sb.junc((sb.pins["C2.1"][0], vcc_y))

    sb.ortho(sb.pins["J1.3"], sb.pins["U1.14"])  # SR_DATA
    sb.ortho(sb.pins["J1.4"], sb.pins["U1.11"])  # SR_CLK
    sb.ortho(sb.pins["J1.5"], sb.pins["U1.12"])  # SR_LATCH
    sb.nc(sb.pins["J1.2"])                       # +3V3 unused on LED board

    # Shared CLK, LATCH, ~SRCLR, ~OE, GND, and U1.QH' -> U2.SER
    sb.ortho(sb.pins["U1.9"], sb.pins["U2.14"])
    for u in ["U1", "U2"]:
        sb.wire(sb.pins[f"{u}.10"], (sb.pins[f"{u}.10"][0] - 5, sb.pins[f"{u}.10"][1]))
        sb.wire((sb.pins[f"{u}.10"][0] - 5, sb.pins[f"{u}.10"][1]), (sb.pins[f"{u}.10"][0] - 5, vcc_y))
        sb.junc((sb.pins[f"{u}.10"][0] - 5, vcc_y))
        sb.wire(sb.pins[f"{u}.13"], (sb.pins[f"{u}.13"][0] - 3, sb.pins[f"{u}.13"][1]))
        sb.wire((sb.pins[f"{u}.13"][0] - 3, sb.pins[f"{u}.13"][1]), (sb.pins[f"{u}.13"][0] - 3, sb.pins[f"{u}.8"][1]))
        sb.wire((sb.pins[f"{u}.13"][0] - 3, sb.pins[f"{u}.8"][1]), sb.pins[f"{u}.8"])
    sb.wire(sb.pins["U1.11"], (sb.pins["U1.11"][0] - 8, 100))
    sb.wire((sb.pins["U1.11"][0] - 8, 100), (sb.pins["U2.11"][0] - 8, 100))
    sb.ortho((sb.pins["U2.11"][0] - 8, 100), sb.pins["U2.11"])
    sb.junc(sb.pins["U1.11"])
    sb.wire(sb.pins["U1.12"], (sb.pins["U1.12"][0] - 10, 104))
    sb.wire((sb.pins["U1.12"][0] - 10, 104), (sb.pins["U2.12"][0] - 10, 104))
    sb.ortho((sb.pins["U2.12"][0] - 10, 104), sb.pins["U2.12"])
    sb.junc(sb.pins["U1.12"])

    gnd_y = 135.0
    sb.wire(sb.pins["J1.6"], (sb.pins["J1.6"][0], gnd_y))
    sb.wire(sb.pins["U1.8"], (sb.pins["U1.8"][0], gnd_y))
    sb.wire(sb.pins["U2.8"], (sb.pins["U2.8"][0], gnd_y))
    sb.wire(sb.pins["C1.2"], (sb.pins["C1.2"][0], gnd_y))
    sb.wire(sb.pins["C2.2"], (sb.pins["C2.2"][0], gnd_y))
    sb.wire((sb.pins["J1.6"][0], gnd_y), (sb.pins["U2.8"][0], gnd_y))
    sb.junc((sb.pins["U1.8"][0], gnd_y))
    sb.junc((sb.pins["C1.2"][0], gnd_y))
    sb.junc((sb.pins["C2.2"][0], gnd_y))
    sb.label("GND", sb.pins["U2.8"][0], gnd_y)
    for nc_pin in ["U2.6", "U2.7", "U2.9"]:
        sb.nc(sb.pins[nc_pin])

    u1_outs = ["15", "1", "2", "3", "4", "5", "6", "7"]
    for idx, p in enumerate(u1_outs):
        sb.stub_label(f"SR_Q{idx}", sb.pins[f"U1.{p}"], 5.08, 0, 0)
    u2_outs = ["15", "1", "2", "3", "4", "5"]
    for idx, p in enumerate(u2_outs):
        sb.stub_label(f"SR_Q{idx+8}", sb.pins[f"U2.{p}"], 5.08, 0, 0)

    # [2] 10x Stage LEDs (S1~S10) + [3] 4x Channel/Status LEDs
    sb.box("[2] 10步阶段指示灯 (S1~S10)", 200, 15, 405, 195)
    sb.box("[3] 3路通道与状态指示灯 (CH1~CH3 + STAT)", 200, 205, 405, 285)
    led_names = [
        ("D_S1", "S1_IDLE"), ("D_S2", "S2_STAB"), ("D_S3", "S3_HEAD"), ("D_S4", "S4_WAIT2"),
        ("D_S5", "S5_MID"),  ("D_S6", "S6_WAIT3"),("D_S7", "S7_TAIL"), ("D_S8", "S8_WAIT4"),
        ("D_S9", "S9_DRAIN"),("D_S10","S10_DONE"),
        ("D_CH1","CH1_NAOCL"),("D_CH2","CH2_CARBON"),("D_CH3","CH3_FECL3"),("D_STAT","STAT_RUN")
    ]
    for idx, (ref, val) in enumerate(led_names):
        if idx < 10:
            col = idx // 5
            row = idx % 5
            lx = 225.0 + col * 95.0
            ly = 42.0 + row * 30.0
        else:
            col = (idx - 10) // 2
            row = (idx - 10) % 2
            lx = 225.0 + col * 95.0
            ly = 232.0 + row * 30.0
        sb.sym("Custom:R", f"R{idx+1}", "470R", "Resistor_SMD:R_0805_2012Metric", lx, ly, {"1": (0, 5.08), "2": (0, -5.08)}, rot=90)
        sb.sym("Custom:LED", ref, val, "LED_THT:LED_D8.0mm", lx + 30.0, ly, {"2": (5.08, 0), "1": (-5.08, 0)}, rot=180)
        sb.stub_label(f"SR_Q{idx}", sb.pins[f"R{idx+1}.1"], -5.08, 0, 180)
        sb.wire(sb.pins[f"R{idx+1}.2"], sb.pins[f"{ref}.2"])
        sb.stub_label("GND", sb.pins[f"{ref}.1"], 5.08, 0, 0)

    sch, pro = sb.render()
    out_dir = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(out_dir, "led_board_pcb.kicad_sch"), "w", encoding="utf-8") as f:
        f.write(sch)
    with open(os.path.join(out_dir, "led_board_pcb.kicad_pro"), "w", encoding="utf-8") as f:
        f.write(pro)
    print("[led_board_sch] Generated modular wired schematic.")


if __name__ == "__main__":
    main()
