"""
Generate a KiCad 7/8 PCB (.kicad_pcb) for the WST Water Station Main Carrier Board
(160.0 x 72.0 mm, 2-layer FR4, DC 12V + 3x DRV8871 H-Bridge, Top-Bottom Layout):
  - Top edge: M1 (ESP32 DevKit V1) -> J1 (2P 5.08mm DC 12V) -> J8 (6P 3.81mm LED Bus)
  - Bottom edge:
      * Left:  3x 4P 3.81mm Thermal Probe Terminals (J2~J4) + P-MOS/1-Wire drivers
      * Right: 3x 2P 3.81mm 12V Pump Outputs (J5~J7) + 3x DRV8871DDAR (HSOP-8-1EP)
  - Left & Right edges: NO connectors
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


def smd_2pad(ref, val, pkg, x, y, pitch, pw, ph, n1, n2, nt: NetTable, rot=0):
    return f'''  (footprint "{pkg}" (layer "F.Cu") (at {x:.2f} {y:.2f} {rot}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -1.8 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (property "Value" "{val}" (at 0 1.8 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (pad "1" smd roundrect (at {-pitch/2:.2f} 0 {rot}) (size {pw:.2f} {ph:.2f}) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(n1)})
    (pad "2" smd roundrect (at {pitch/2:.2f} 0 {rot}) (size {pw:.2f} {ph:.2f}) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(n2)})
  )'''


def sot23_5(ref, val, x, y, n1, n2, n3, n4, n5, nt: NetTable):
    return f'''  (footprint "Package_TO_SOT_SMD:SOT-23-5" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -2.4 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (property "Value" "{val}" (at 0 2.4 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (pad "1" smd roundrect (at -0.95 1.1) (size 0.6 0.7) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(n1)})
    (pad "2" smd roundrect (at 0.00 1.1) (size 0.6 0.7) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(n2)})
    (pad "3" smd roundrect (at 0.95 1.1) (size 0.6 0.7) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(n3)})
    (pad "4" smd roundrect (at 0.95 -1.1) (size 0.6 0.7) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(n4)})
    (pad "5" smd roundrect (at -0.95 -1.1) (size 0.6 0.7) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(n5)})
  )'''


def soic8(ref, val, x, y, pins, nt: NetTable):
    pads = []
    for i in range(4):
        py = -1.905 + i * 1.27
        pads.append(f'    (pad "{i+1}" smd roundrect (at -2.45 {py:.3f}) (size 1.55 0.6) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(pins[i])})')
    for i in range(4):
        py = 1.905 - i * 1.27
        pads.append(f'    (pad "{i+5}" smd roundrect (at 2.45 {py:.3f}) (size 1.55 0.6) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(pins[i+4])})')
    return f'''  (footprint "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -3.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
    (property "Value" "{val}" (at 0 3.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
{chr(10).join(pads)}
  )'''


def hsop8_drv8871(ref, x, y, pins, nt: NetTable):
    pads = []
    for i in range(4):
        py = -1.905 + i * 1.27
        pads.append(f'    (pad "{i+1}" smd roundrect (at -2.45 {py:.3f}) (size 1.55 0.6) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(pins[i])})')
    for i in range(4):
        py = 1.905 - i * 1.27
        pads.append(f'    (pad "{i+5}" smd roundrect (at 2.45 {py:.3f}) (size 1.55 0.6) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net(pins[i+4])})')
    pads.append(f'    (pad "9" smd rect (at 0 0) (size 2.41 3.1) (layers "F.Cu" "F.Paste" "F.Mask") {nt.pad_net("GND")})')
    return f'''  (footprint "Package_SO:HSOP-8-1EP_3.9x4.9mm_P1.27mm_EP2.41x3.1mm" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -3.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
    (property "Value" "DRV8871DDAR" (at 0 3.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
{chr(10).join(pads)}
  )'''


def tht_conn(ref, val, fp, x, y, pitch, nets, nt: NetTable):
    pads = []
    n = len(nets)
    start = -((n - 1) * pitch) / 2.0
    for i, net in enumerate(nets):
        px = start + i * pitch
        shape = "rect" if i == 0 else "circle"
        pads.append(f'    (pad "{i+1}" thru_hole {shape} (at {px:.2f} 0) (size 2.2 2.2) (drill 1.1) (layers "*.Cu" "*.Mask") {nt.pad_net(net)})')
    return f'''  (footprint "{fp}" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -3.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
    (property "Value" "{val}" (at 0 3.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
{chr(10).join(pads)}
  )'''


def m3_hole(ref, x, y):
    return f'''  (footprint "MountingHole:MountingHole_3.2mm_M3" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "{ref}" (at 0 -3.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 0.9 0.9) (thickness 0.15))))
    (pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2) (layers "*.Cu" "*.Mask"))
  )'''


def esp32_30p(x, y, left_nets, right_nets, nt: NetTable):
    pads = []
    for i, net in enumerate(left_nets):
        py = -17.78 + i * 2.54
        pads.append(f'    (pad "L{i+1}" thru_hole circle (at -12.70 {py:.2f}) (size 1.7 1.7) (drill 1.0) (layers "*.Cu" "*.Mask") {nt.pad_net(net)})')
    for i, net in enumerate(right_nets):
        py = -17.78 + i * 2.54
        pads.append(f'    (pad "R{i+1}" thru_hole circle (at 12.70 {py:.2f}) (size 1.7 1.7) (drill 1.0) (layers "*.Cu" "*.Mask") {nt.pad_net(net)})')
    return f'''  (footprint "Package_DIP:DIP-30_W25.4mm" (layer "F.Cu") (at {x:.2f} {y:.2f}) (uuid "{uid()}")
    (property "Reference" "M1" (at 0 -22.0 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.18))))
    (property "Value" "ESP32_DevKit_V1_30P" (at 0 22.0 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
{chr(10).join(pads)}
  )'''


def main():
    W, H = 160.0, 72.0
    nt = NetTable()
    fps = []

    for idx, (hx, hy) in enumerate([(4.5, 4.5), (W - 4.5, 4.5), (4.5, H - 4.5), (W - 4.5, H - 4.5)], 1):
        fps.append(m3_hole(f"H{idx}", hx, hy))

    # TOP EDGE: M1 (ESP32) -> J1 (DC 12V Power) -> J8 (6P LED Bus)
    left_nets = [
        "", "", "", "ADC_5V_MON", "", "M2_IN2", "M3_IN1",
        "DQ_CH1", "DQ_CH2", "DQ_CH3", "SR_CLK", "", "SR_DATA", "GND", "+5V_BUS"
    ]
    right_nets = [
        "SR_LATCH", "M2_IN1", "", "", "M1_IN2", "M1_IN1",
        "HEAT_EN3", "", "HEAT_EN2", "HEAT_EN1", "M3_IN2", "", "", "GND", "+3V3"
    ]
    fps.append(esp32_30p(28.0, 27.5, left_nets, right_nets, nt))

    fps.append(tht_conn("J1", "PWR_24V_2P_5.08",
                        "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal",
                        72.0, 6.5, 5.08, ["+24V_IN", "GND"], nt))
    fps.append(smd_2pad("F1", "PTC_4A", "Fuse:Fuse_1812_4532Metric", 62.0, 15.0, 3.8, 1.5, 2.5, "+24V_IN", "VIN_FUSED", nt))
    fps.append(smd_2pad("D1", "SS54", "Diode_SMD:D_SMC", 72.0, 15.0, 5.2, 2.2, 3.0, "+24V_VM", "VIN_FUSED", nt))
    fps.append(smd_2pad("D2", "SMBJ28A", "Diode_SMD:D_SMB", 82.0, 15.0, 4.2, 1.8, 2.4, "+24V_VM", "GND", nt))
    fps.append(smd_2pad("C1", "100uF/35V", "Capacitor_SMD:CP_Elec_6.3x7.7", 56.0, 24.0, 4.5, 2.2, 2.2, "+24V_VM", "GND", nt))
    fps.append(smd_2pad("C2", "100nF", "Capacitor_SMD:C_0805_2012Metric", 64.0, 22.0, 2.0, 1.1, 1.3, "+24V_VM", "GND", nt))
    fps.append(soic8("U1", "XL1509-5.0E1", 72.0, 25.0,
                     ["+24V_VM", "SW_5V", "+5V_BUS", "GND", "GND", "GND", "GND", "GND"], nt))
    fps.append(smd_2pad("D3", "SS34", "Diode_SMD:D_SMA", 72.0, 34.0, 4.0, 1.8, 2.2, "SW_5V", "GND", nt))
    fps.append(smd_2pad("L1", "47uH_3A", "Inductor_SMD:L_12x12mm_H4.5mm", 84.0, 26.0, 8.0, 3.5, 4.0, "SW_5V", "+5V_BUS", nt))
    fps.append(smd_2pad("C3", "220uF/16V", "Capacitor_SMD:CP_Elec_6.3x7.7", 84.0, 35.0, 4.5, 2.2, 2.2, "+5V_BUS", "GND", nt))
    fps.append(smd_2pad("C4", "10uF", "Capacitor_SMD:C_0805_2012Metric", 92.0, 35.0, 2.0, 1.1, 1.3, "+5V_BUS", "GND", nt))
    fps.append(smd_2pad("R_MON1", "20k", "Resistor_SMD:R_0805_2012Metric", 54.0, 34.0, 2.0, 1.1, 1.3, "+5V_BUS", "ADC_5V_MON", nt))
    fps.append(smd_2pad("R_MON2", "10k", "Resistor_SMD:R_0805_2012Metric", 60.0, 34.0, 2.0, 1.1, 1.3, "ADC_5V_MON", "GND", nt))
    fps.append(smd_2pad("C_MON", "100nF", "Capacitor_SMD:C_0805_2012Metric", 60.0, 39.0, 2.0, 1.1, 1.3, "ADC_5V_MON", "GND", nt))

    fps.append(tht_conn("J8", "LED_BUS_6P_3.81",
                        "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-6-G-3,81_1x06_P3.81mm_Horizontal",
                        128.0, 6.5, 3.81, ["+5V_BUS", "+3V3", "SR_DATA", "SR_CLK", "SR_LATCH", "GND"], nt))

    # BOTTOM-LEFT: 3x Thermal Probe Drivers (SY6280AAC) + J2~J4 (4P 3.81mm)
    for i in range(1, 4):
        cx = 18.0 + (i - 1) * 24.0
        fps.append(smd_2pad(f"R_PD{i}", "10k", "Resistor_SMD:R_0805_2012Metric", cx - 6.0, 50.0, 2.0, 1.1, 1.3, f"HEAT_EN{i}", "GND", nt))
        fps.append(smd_2pad(f"R_SET{i}", "6.8k", "Resistor_SMD:R_0805_2012Metric", cx + 6.0, 50.0, 2.0, 1.1, 1.3, f"ISET{i}", "GND", nt))
        fps.append(sot23_5(f"U_H{i}", "SY6280AAC", cx, 50.0, f"HEAT_OUT{i}", "GND", f"ISET{i}", f"HEAT_EN{i}", "+5V_BUS", nt))
        fps.append(smd_2pad(f"R_V{i}", "10R", "Resistor_SMD:R_0805_2012Metric", cx - 7.0, 58.0, 2.0, 1.1, 1.3, "+3V3", f"VDD_OW{i}", nt))
        fps.append(smd_2pad(f"R_OW{i}", "4.7k", "Resistor_SMD:R_0805_2012Metric", cx - 1.5, 58.0, 2.0, 1.1, 1.3, f"VDD_OW{i}", f"DQ_CH{i}", nt))
        fps.append(smd_2pad(f"R_SR{i}", "100R", "Resistor_SMD:R_0805_2012Metric", cx + 4.0, 58.0, 2.0, 1.1, 1.3, f"DQ_CH{i}", f"DQ_EXT{i}", nt))
        fps.append(smd_2pad(f"ESD{i}", "PESD3V3", "Diode_SMD:D_SOD-323", cx + 9.0, 58.0, 2.1, 0.8, 0.9, f"DQ_EXT{i}", "GND", nt))
        fps.append(tht_conn(f"J{i+1}", f"PROBE_CH{i}_4P_3.81",
                            "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-4-G-3,81_1x04_P3.81mm_Horizontal",
                            cx, 65.5, 3.81, [f"HEAT_OUT{i}", f"VDD_OW{i}", f"DQ_EXT{i}", "GND"], nt))

    # BOTTOM-RIGHT: 3x DRV8871DDAR + J5~J7 (2P 3.81mm)
    for i in range(1, 4):
        rx = 104.0 + (i - 1) * 20.0
        fps.append(smd_2pad(f"C_M{i}", "100uF/35V", "Capacitor_SMD:CP_Elec_6.3x7.7", rx - 4.0, 42.0, 4.5, 2.2, 2.2, "+24V_VM", "GND", nt))
        fps.append(smd_2pad(f"C_MF{i}", "100nF", "Capacitor_SMD:C_0805_2012Metric", rx + 4.0, 42.0, 2.0, 1.1, 1.3, "+24V_VM", "GND", nt))
        fps.append(hsop8_drv8871(f"U_M{i}", rx, 51.0, [
            "GND", f"M{i}_IN2", f"M{i}_IN1", f"ILIM{i}",
            "+24V_VM", f"M{i}_OUT1", "GND", f"M{i}_OUT2"
        ], nt))
        fps.append(smd_2pad(f"R_ILIM{i}", "20k", "Resistor_SMD:R_0805_2012Metric", rx - 6.0, 58.0, 2.0, 1.1, 1.3, f"ILIM{i}", "GND", nt))
        fps.append(tht_conn(f"J{i+4}", f"PUMP_CH{i}_2P_3.81",
                            "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-2-G-3,81_1x02_P3.81mm_Horizontal",
                            rx, 65.5, 3.81, [f"M{i}_OUT1", f"M{i}_OUT2"], nt))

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
  (gr_text "BLE ANTENNA KEEPOUT" (at 28.0 4.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.1 1.1) (thickness 0.2))))
  (zone (net 0) (net_name "") (layer "B.Cu") (uuid "{uid()}") (name "ANT_KEEPOUT")
    (keepout (tracks not_allowed) (vias not_allowed) (pads not_allowed) (copperpour not_allowed) (footprints allowed))
    (polygon (pts (xy 13.0 0.0) (xy 43.0 0.0) (xy 43.0 7.8) (xy 13.0 7.8)))
  )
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
    with open(os.path.join(out_dir, "main_board_pcb.kicad_pcb"), "w", encoding="utf-8") as f:
        f.write(pcb)
    print(f"[main_board_pcb] Generated PCB ({W}x{H} mm) with {len(nt.nets)-1} nets.")


if __name__ == "__main__":
    main()
