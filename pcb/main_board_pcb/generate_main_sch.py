"""
Generate a modular, cleanly wired KiCad 7/8 Schematic (.kicad_sch + .kicad_pro)
for the WST Water Station Main Carrier Board (DC 12V + 3x DRV8871 H-Bridge):
  - Real (wire ...) & (junction ...) connections inside every module
  - Dashed module bounding boxes & titles on A2 sheet
  - J1 (DC 12V) -> +12V_VM (3x DRV8871) & XL1509-5.0E1 -> +5V_BUS
  - 3x DRV8871DDAR (HSOP-8) with R_ILIM=33k (1.94A), 100uF+100nF decoupling, 2P 3.81mm (J5~J7)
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
    (symbol "Custom:D" (pin_numbers hide) (pin_names (offset 0.254)) (in_bom yes) (on_board yes)
      (property "Reference" "D" (at 0 2.54 0) (effects (font (size 1.27 1.27))))
      (property "Value" "D" (at 0 -2.54 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "D_0_1"
        (polyline (pts (xy -1.27 1.27) (xy -1.27 -1.27)) (stroke (width 0.254) (type default)) (fill (type none)))
        (polyline (pts (xy 1.27 1.27) (xy 1.27 -1.27) (xy -1.27 0) (xy 1.27 1.27)) (stroke (width 0.254) (type default)) (fill (type none)))
      )
      (symbol "D_1_1"
        (pin passive line (at 5.08 0 180) (length 3.81) (name "A" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
        (pin passive line (at -5.08 0 0) (length 3.81) (name "K" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
      )
    )
    (symbol "Custom:L" (pin_numbers hide) (pin_names (offset 0.254)) (in_bom yes) (on_board yes)
      (property "Reference" "L" (at 0 2.54 0) (effects (font (size 1.27 1.27))))
      (property "Value" "L" (at 0 -2.54 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "L_0_1" (rectangle (start -2.54 -1.016) (end 2.54 1.016) (stroke (width 0.254) (type default)) (fill (type none))))
      (symbol "L_1_1"
        (pin passive line (at -5.08 0 0) (length 2.54) (name "1" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
        (pin passive line (at 5.08 0 180) (length 2.54) (name "2" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
      )
    )
    (symbol "Custom:FUSE" (pin_numbers hide) (pin_names (offset 0.254)) (in_bom yes) (on_board yes)
      (property "Reference" "F" (at 0 2.54 0) (effects (font (size 1.27 1.27))))
      (property "Value" "Fuse" (at 0 -2.54 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "FUSE_0_1" (rectangle (start -2.54 -1.016) (end 2.54 1.016) (stroke (width 0.254) (type default)) (fill (type none))))
      (symbol "FUSE_1_1"
        (pin passive line (at -5.08 0 0) (length 2.54) (name "1" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
        (pin passive line (at 5.08 0 180) (length 2.54) (name "2" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
      )
    )
    (symbol "Custom:SY6280" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "U" (at 0 7.62 0) (effects (font (size 1.27 1.27))))
      (property "Value" "SY6280AAC" (at 0 -7.62 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "SY6280_0_1" (rectangle (start -5.08 -5.08) (end 5.08 5.08) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "SY6280_1_1"
        (pin passive line (at -7.62 2.54 0) (length 2.54) (name "IN" (effects (font (size 1.0 1.0)))) (number "5" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -7.62 0.00 0) (length 2.54) (name "EN" (effects (font (size 1.0 1.0)))) (number "4" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -7.62 -2.54 0) (length 2.54) (name "ISET" (effects (font (size 1.0 1.0)))) (number "3" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 7.62 2.54 180) (length 2.54) (name "OUT" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 7.62 -2.54 180) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
      )
    )
    (symbol "Custom:DRV8871" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "U" (at 0 10.16 0) (effects (font (size 1.27 1.27))))
      (property "Value" "DRV8871DDAR" (at 0 -10.16 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "DRV8871_0_1" (rectangle (start -7.62 -7.62) (end 7.62 7.62) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "DRV8871_1_1"
        (pin passive line (at -10.16 -5.08 0) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 0.00 0) (length 2.54) (name "IN2" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 2.54 0) (length 2.54) (name "IN1" (effects (font (size 1.0 1.0)))) (number "3" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 -2.54 0) (length 2.54) (name "ILIM" (effects (font (size 1.0 1.0)))) (number "4" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 5.08 180) (length 2.54) (name "VM" (effects (font (size 1.0 1.0)))) (number "5" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 2.54 180) (length 2.54) (name "OUT1" (effects (font (size 1.0 1.0)))) (number "6" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 -5.08 180) (length 2.54) (name "PGND" (effects (font (size 1.0 1.0)))) (number "7" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 -2.54 180) (length 2.54) (name "OUT2" (effects (font (size 1.0 1.0)))) (number "8" (effects (font (size 1.0 1.0)))))
      )
    )
    (symbol "Custom:XL1509" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "U" (at 0 10.16 0) (effects (font (size 1.27 1.27))))
      (property "Value" "XL1509-5.0E1" (at 0 -10.16 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "XL1509_0_1" (rectangle (start -7.62 -8.89) (end 7.62 8.89) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "XL1509_1_1"
        (pin passive line (at -10.16 5.08 0) (length 2.54) (name "VIN" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 5.08 180) (length 2.54) (name "OUT" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 10.16 0 180) (length 2.54) (name "FB" (effects (font (size 1.0 1.0)))) (number "3" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 0 0) (length 2.54) (name "EN" (effects (font (size 1.0 1.0)))) (number "4" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 -5.08 0) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)))) (number "5" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -10.16 -5.08 0) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)) hide)) (number "6" (effects (font (size 1.0 1.0)) hide)))
        (pin passive line (at -10.16 -5.08 0) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)) hide)) (number "7" (effects (font (size 1.0 1.0)) hide)))
        (pin passive line (at -10.16 -5.08 0) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)) hide)) (number "8" (effects (font (size 1.0 1.0)) hide)))
      )
    )
    (symbol "Custom:ESP32_DEVKIT_30P" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "M" (at 0 22.86 0) (effects (font (size 1.27 1.27))))
      (property "Value" "ESP32_DevKit_V1_30P" (at 0 -22.86 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "ESP32_DEVKIT_30P_0_1" (rectangle (start -12.7 -20.32) (end 12.7 20.32) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "ESP32_DEVKIT_30P_1_1"
        (pin input line (at -15.24 17.78 0) (length 2.54) (name "EN" (effects (font (size 1.0 1.0)))) (number "L1" (effects (font (size 1.0 1.0)))))
        (pin input line (at -15.24 15.24 0) (length 2.54) (name "VP/36" (effects (font (size 1.0 1.0)))) (number "L2" (effects (font (size 1.0 1.0)))))
        (pin input line (at -15.24 12.70 0) (length 2.54) (name "VN/39" (effects (font (size 1.0 1.0)))) (number "L3" (effects (font (size 1.0 1.0)))))
        (pin input line (at -15.24 10.16 0) (length 2.54) (name "D34" (effects (font (size 1.0 1.0)))) (number "L4" (effects (font (size 1.0 1.0)))))
        (pin input line (at -15.24 7.62 0) (length 2.54) (name "D35" (effects (font (size 1.0 1.0)))) (number "L5" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 5.08 0) (length 2.54) (name "D32" (effects (font (size 1.0 1.0)))) (number "L6" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 2.54 0) (length 2.54) (name "D33" (effects (font (size 1.0 1.0)))) (number "L7" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 0.00 0) (length 2.54) (name "D25" (effects (font (size 1.0 1.0)))) (number "L8" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 -2.54 0) (length 2.54) (name "D26" (effects (font (size 1.0 1.0)))) (number "L9" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 -5.08 0) (length 2.54) (name "D27" (effects (font (size 1.0 1.0)))) (number "L10" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 -7.62 0) (length 2.54) (name "D14" (effects (font (size 1.0 1.0)))) (number "L11" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 -10.16 0) (length 2.54) (name "D12" (effects (font (size 1.0 1.0)))) (number "L12" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at -15.24 -12.70 0) (length 2.54) (name "D13" (effects (font (size 1.0 1.0)))) (number "L13" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -15.24 -15.24 0) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)))) (number "L14" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -15.24 -17.78 0) (length 2.54) (name "VIN" (effects (font (size 1.0 1.0)))) (number "L15" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 17.78 180) (length 2.54) (name "D23" (effects (font (size 1.0 1.0)))) (number "R1" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 15.24 180) (length 2.54) (name "D22" (effects (font (size 1.0 1.0)))) (number "R2" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 12.70 180) (length 2.54) (name "TX0" (effects (font (size 1.0 1.0)))) (number "R3" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 10.16 180) (length 2.54) (name "RX0" (effects (font (size 1.0 1.0)))) (number "R4" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 7.62 180) (length 2.54) (name "D21" (effects (font (size 1.0 1.0)))) (number "R5" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 5.08 180) (length 2.54) (name "D19" (effects (font (size 1.0 1.0)))) (number "R6" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 2.54 180) (length 2.54) (name "D18" (effects (font (size 1.0 1.0)))) (number "R7" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 0.00 180) (length 2.54) (name "D5" (effects (font (size 1.0 1.0)))) (number "R8" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 -2.54 180) (length 2.54) (name "TX2/17" (effects (font (size 1.0 1.0)))) (number "R9" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 -5.08 180) (length 2.54) (name "RX2/16" (effects (font (size 1.0 1.0)))) (number "R10" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 -7.62 180) (length 2.54) (name "D4" (effects (font (size 1.0 1.0)))) (number "R11" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 -10.16 180) (length 2.54) (name "D2" (effects (font (size 1.0 1.0)))) (number "R12" (effects (font (size 1.0 1.0)))))
        (pin bidirectional line (at 15.24 -12.70 180) (length 2.54) (name "D15" (effects (font (size 1.0 1.0)))) (number "R13" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 15.24 -15.24 180) (length 2.54) (name "GND" (effects (font (size 1.0 1.0)))) (number "R14" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 15.24 -17.78 180) (length 2.54) (name "3V3" (effects (font (size 1.0 1.0)))) (number "R15" (effects (font (size 1.0 1.0)))))
      )
    )
    (symbol "Custom:Conn_2" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "J" (at 0 3.81 0) (effects (font (size 1.27 1.27))))
      (property "Value" "Conn_2" (at 0 -3.81 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "Conn_2_0_1" (rectangle (start -2.54 -2.54) (end 2.54 2.54) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "Conn_2_1_1"
        (pin passive line (at 5.08 1.27 180) (length 2.54) (name "1" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin passive line (at 5.08 -1.27 180) (length 2.54) (name "2" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
      )
    )
    (symbol "Custom:Conn_4" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "J" (at 0 6.35 0) (effects (font (size 1.27 1.27))))
      (property "Value" "Conn_4" (at 0 -6.35 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "Conn_4_0_1" (rectangle (start -2.54 -5.08) (end 2.54 5.08) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "Conn_4_1_1"
        (pin passive line (at -5.08 3.81 0) (length 2.54) (name "1" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 1.27 0) (length 2.54) (name "2" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 -1.27 0) (length 2.54) (name "3" (effects (font (size 1.0 1.0)))) (number "3" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 -3.81 0) (length 2.54) (name "4" (effects (font (size 1.0 1.0)))) (number "4" (effects (font (size 1.0 1.0)))))
      )
    )
    (symbol "Custom:Conn_6" (pin_names (offset 1.016)) (in_bom yes) (on_board yes)
      (property "Reference" "J" (at 0 8.89 0) (effects (font (size 1.27 1.27))))
      (property "Value" "Conn_6" (at 0 -8.89 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "Conn_6_0_1" (rectangle (start -2.54 -7.62) (end 2.54 7.62) (stroke (width 0.254) (type default)) (fill (type background))))
      (symbol "Conn_6_1_1"
        (pin passive line (at -5.08 6.35 0) (length 2.54) (name "1" (effects (font (size 1.0 1.0)))) (number "1" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 3.81 0) (length 2.54) (name "2" (effects (font (size 1.0 1.0)))) (number "2" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 1.27 0) (length 2.54) (name "3" (effects (font (size 1.0 1.0)))) (number "3" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 -1.27 0) (length 2.54) (name "4" (effects (font (size 1.0 1.0)))) (number "4" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 -3.81 0) (length 2.54) (name "5" (effects (font (size 1.0 1.0)))) (number "5" (effects (font (size 1.0 1.0)))))
        (pin passive line (at -5.08 -6.35 0) (length 2.54) (name "6" (effects (font (size 1.0 1.0)))) (number "6" (effects (font (size 1.0 1.0)))))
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

    def sym(self, lib_id: str, ref: str, val: str, fp: str, x: float, y: float, pin_local: dict, rot: int = 0, ref_dy: float = -3.5, val_dy: float = 3.5):
        self.items.append(
            f'  (symbol (lib_id "{lib_id}") (at {x:.2f} {y:.2f} {rot}) (unit 1) '
            f'(in_bom yes) (on_board yes) (dnp no) (uuid "{uid()}")\n'
            f'    (property "Reference" "{ref}" (at {x:.2f} {y+ref_dy:.2f} 0) (effects (font (size 1.1 1.1))))\n'
            f'    (property "Value" "{val}" (at {x:.2f} {y+val_dy:.2f} 0) (effects (font (size 1.1 1.1))))\n'
            f'    (property "Footprint" "{fp}" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.0 1.0)) hide))\n'
            f'  )'
        )
        for pnum, (lx, ly) in pin_local.items():
            if rot == 90:
                sx, sy = x - ly, y - lx
            elif rot == 180:
                sx, sy = x - lx, y + ly
            elif rot == 270:
                sx, sy = x + ly, y + lx
            else:
                sx, sy = x + lx, y - ly
            self.pins[f"{ref}.{pnum}"] = (round(sx, 2), round(sy, 2))

    def render(self):
        pro_json = json.dumps({
            "board": {"3dviewports": [], "design_settings": {}},
            "meta": {"filename": "main_board_pcb.kicad_pro", "version": 1},
            "schematic": {"meta": {"version": 1}}
        }, indent=2)
        sch = (
            '(kicad_sch (version 20231120) (generator "water_station_gen")\n'
            f'  (uuid "{uid()}")\n'
            '  (paper "A2")\n'
            '  (title_block (title "WST Water Station Main Carrier Board (DC12V + 3x DRV8871)") (rev "v3.0"))\n'
            f'  (lib_symbols\n{LIB_SYMBOLS}  )\n'
            + "\n".join(self.items) + "\n"
            ')\n'
        )
        return sch, pro_json


def main():
    sb = SchBuilder()

    # [1] DC 12V -> +12V_VM & +5V_BUS Power & ADC Monitor (Top-Left)
    sb.box("[1] DC 24V -> +24V_VM / +5V_BUS 电源与监测模块", 15, 15, 195, 140)
    sb.sym("Custom:Conn_2", "J1", "PWR_24V_2P_5.08", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal",
           30, 42.19, {"1": (5.08, 1.27), "2": (5.08, -1.27)})
    sb.sym("Custom:FUSE", "F1", "PTC_4A", "Fuse:Fuse_1812_4532Metric",
           50, 40.92, {"1": (-5.08, 0), "2": (5.08, 0)})
    sb.sym("Custom:D", "D1", "SS54", "Diode_SMD:D_SMC",
           70, 40.92, {"1": (-5.08, 0), "2": (5.08, 0)}, rot=180)
    sb.sym("Custom:D", "D2", "SMBJ28A", "Diode_SMD:D_SMB",
           85, 58, {"1": (-5.08, 0), "2": (5.08, 0)}, rot=270)
    sb.sym("Custom:C", "C1", "100uF/35V", "Capacitor_SMD:CP_Elec_6.3x7.7",
           98, 58, {"1": (0, 5.08), "2": (0, -5.08)})
    sb.sym("Custom:C", "C2", "100nF", "Capacitor_SMD:C_0805_2012Metric",
           110, 58, {"1": (0, 5.08), "2": (0, -5.08)})
    sb.sym("Custom:XL1509", "U1", "XL1509-5.0E1", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm",
           130, 46, {"1": (-10.16, 5.08), "2": (10.16, 5.08), "3": (10.16, 0), "4": (-10.16, 0), "5": (-10.16, -5.08)})
    sb.sym("Custom:D", "D3", "SS34", "Diode_SMD:D_SMA",
           148, 58, {"1": (-5.08, 0), "2": (5.08, 0)}, rot=270)
    sb.sym("Custom:L", "L1", "47uH_3A", "Inductor_SMD:L_12x12mm_H4.5mm",
           160, 40.92, {"1": (-5.08, 0), "2": (5.08, 0)})
    sb.sym("Custom:C", "C3", "220uF/16V", "Capacitor_SMD:CP_Elec_6.3x7.7",
           175, 58, {"1": (0, 5.08), "2": (0, -5.08)})
    sb.sym("Custom:C", "C4", "10uF", "Capacitor_SMD:C_0805_2012Metric",
           185, 58, {"1": (0, 5.08), "2": (0, -5.08)})

    sb.wire(sb.pins["J1.1"], sb.pins["F1.1"])
    sb.wire(sb.pins["F1.2"], sb.pins["D1.2"])
    sb.wire(sb.pins["D1.1"], sb.pins["U1.1"])
    sb.label("+24V_VM", 110, sb.pins["U1.1"][1])
    for cpin in ["D2.1", "C1.1", "C2.1"]:
        p = sb.pins[cpin]
        sb.wire(p, (p[0], sb.pins["U1.1"][1]))
        sb.junc((p[0], sb.pins["U1.1"][1]))
    sb.wire(sb.pins["U1.2"], sb.pins["L1.1"])
    sb.wire(sb.pins["D3.1"], (sb.pins["D3.1"][0], sb.pins["U1.2"][1]))
    sb.junc((sb.pins["D3.1"][0], sb.pins["U1.2"][1]))
    sb.wire(sb.pins["L1.2"], (185, sb.pins["L1.2"][1]))
    for cpin in ["C3.1", "C4.1"]:
        sb.wire(sb.pins[cpin], (sb.pins[cpin][0], sb.pins["L1.2"][1]))
    sb.junc((sb.pins["C3.1"][0], sb.pins["L1.2"][1]))
    sb.ortho(sb.pins["U1.3"], (sb.pins["C3.1"][0], sb.pins["L1.2"][1]))
    sb.label("+5V_BUS", 185, sb.pins["L1.2"][1])

    gnd_y = 70.0
    for gpin in ["D2.2", "C1.2", "C2.2", "D3.2", "C3.2", "C4.2"]:
        sb.wire(sb.pins[gpin], (sb.pins[gpin][0], gnd_y))
        if gpin != "C4.2":
            sb.junc((sb.pins[gpin][0], gnd_y))
    sb.wire(sb.pins["J1.2"], (sb.pins["J1.2"][0], gnd_y))
    sb.wire((sb.pins["J1.2"][0], gnd_y), (185, gnd_y))
    sb.ortho(sb.pins["U1.4"], (116, sb.pins["U1.5"][1]))
    sb.ortho(sb.pins["U1.5"], (116, gnd_y))
    sb.label("GND", 185, gnd_y)

    sb.sym("Custom:R", "R_MON1", "20k", "Resistor_SMD:R_0805_2012Metric", 50, 100, {"1": (0, 5.08), "2": (0, -5.08)})
    sb.sym("Custom:R", "R_MON2", "10k", "Resistor_SMD:R_0805_2012Metric", 50, 118, {"1": (0, 5.08), "2": (0, -5.08)})
    sb.sym("Custom:C", "C_MON", "100nF", "Capacitor_SMD:C_0805_2012Metric", 70, 118, {"1": (0, 5.08), "2": (0, -5.08)})
    sb.label("+5V_BUS", sb.pins["R_MON1.1"][0], sb.pins["R_MON1.1"][1])
    sb.wire(sb.pins["R_MON1.2"], sb.pins["R_MON2.1"])
    sb.ortho(sb.pins["C_MON.1"], (sb.pins["R_MON1.2"][0], 109.0))
    sb.junc((sb.pins["R_MON1.2"][0], 109.0))
    sb.label("ADC_5V_MON", 85, 109.0)
    sb.wire((sb.pins["R_MON1.2"][0], 109.0), (85, 109.0))
    sb.wire(sb.pins["R_MON2.2"], (sb.pins["R_MON2.2"][0], 128.0))
    sb.wire(sb.pins["C_MON.2"], (sb.pins["C_MON.2"][0], 128.0))
    sb.wire((sb.pins["R_MON2.2"][0], 128.0), (sb.pins["C_MON.2"][0], 128.0))
    sb.label("GND", sb.pins["C_MON.2"][0], 128.0)

    # [2] ESP32 DevKit V1 (30P) (Center-Left)
    sb.box("[2] ESP32 DevKit V1 (30-Pin) 主控模块", 15, 150, 195, 255)
    mx, my = 105.0, 205.0
    sb.sym("Custom:ESP32_DEVKIT_30P", "M1", "ESP32_DevKit_V1_30P", "Package_DIP:DIP-30_W25.4mm", mx, my, {
        "L1": (-15.24, 17.78), "L2": (-15.24, 15.24), "L3": (-15.24, 12.70), "L4": (-15.24, 10.16),
        "L5": (-15.24, 7.62), "L6": (-15.24, 5.08), "L7": (-15.24, 2.54),
        "L8": (-15.24, 0), "L9": (-15.24, -2.54), "L10": (-15.24, -5.08),
        "L11": (-15.24, -7.62), "L12": (-15.24, -10.16), "L13": (-15.24, -12.70), "L14": (-15.24, -15.24), "L15": (-15.24, -17.78),
        "R1": (15.24, 17.78), "R2": (15.24, 15.24), "R3": (15.24, 12.70), "R4": (15.24, 10.16),
        "R5": (15.24, 7.62), "R6": (15.24, 5.08), "R7": (15.24, 2.54), "R8": (15.24, 0.00),
        "R9": (15.24, -2.54), "R10": (15.24, -5.08), "R11": (15.24, -7.62),
        "R12": (15.24, -10.16), "R13": (15.24, -12.70), "R14": (15.24, -15.24), "R15": (15.24, -17.78),
    }, ref_dy=-22.5, val_dy=22.5)
    for u_pin in ["L1", "L2", "L3", "L5", "L12", "R3", "R4", "R8", "R12", "R13"]:
        sb.nc(sb.pins[f"M1.{u_pin}"])
    esp_labels = {
        "L4": "ADC_5V_MON", "L6": "M2_IN2", "L7": "M3_IN1",
        "L8": "DQ_CH1", "L9": "DQ_CH2", "L10": "DQ_CH3",
        "L11": "SR_CLK", "L13": "SR_DATA", "L14": "GND", "L15": "+5V_BUS",
        "R1": "SR_LATCH", "R2": "M2_IN1", "R5": "M1_IN2", "R6": "M1_IN1",
        "R7": "HEAT_EN3", "R9": "HEAT_EN2", "R10": "HEAT_EN1", "R11": "M3_IN2",
        "R14": "GND", "R15": "+3V3",
    }
    for p, net in esp_labels.items():
        if p.startswith("L"):
            sb.stub_label(net, sb.pins[f"M1.{p}"], -5.08, 0, 180)
        else:
            sb.stub_label(net, sb.pins[f"M1.{p}"], 5.08, 0, 0)

    # [3] 6P 3.81mm LED Bus Connector (Bottom-Left)
    sb.box("[3] 显示面板 6P 3.81mm 总线接口", 15, 265, 195, 325)
    sb.sym("Custom:Conn_6", "J8", "LED_BUS_6P_3.81", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-6-G-3,81_1x06_P3.81mm_Horizontal",
           105, 295, {"1": (-5.08, 6.35), "2": (-5.08, 3.81), "3": (-5.08, 1.27), "4": (-5.08, -1.27), "5": (-5.08, -3.81), "6": (-5.08, -6.35)}, ref_dy=-10.0, val_dy=10.0)
    for p, net in [("1", "+5V_BUS"), ("2", "+3V3"), ("3", "SR_DATA"), ("4", "SR_CLK"), ("5", "SR_LATCH"), ("6", "GND")]:
        sb.stub_label(net, sb.pins[f"J8.{p}"], -5.08, 0, 180)

    # [4] 3x Thermal Probe Channels (SY6280AAC High-Side Switch + 1-Wire)
    sb.box("[4] 3路热脉冲探头 (SY6280AAC 5V高边开关 + 1-Wire) (CH1~CH3)", 210, 15, 575, 195)
    for i in range(1, 4):
        bx = 235.0
        by = 48.0 + (i - 1) * 52.0
        sb.sym("Custom:R", f"R_PD{i}", "10k", "Resistor_SMD:R_0805_2012Metric", bx + 20, by + 10, {"1": (0, 5.08), "2": (0, -5.08)})
        sb.sym("Custom:R", f"R_SET{i}", "6.8k", "Resistor_SMD:R_0805_2012Metric", bx + 35, by + 14, {"1": (0, 5.08), "2": (0, -5.08)})
        sb.sym("Custom:SY6280", f"U_H{i}", "SY6280AAC", "Package_TO_SOT_SMD:SOT-23-5", bx + 65, by,
               {"5": (-7.62, 2.54), "4": (-7.62, 0), "3": (-7.62, -2.54), "1": (7.62, 2.54), "2": (7.62, -2.54)}, ref_dy=-7.5, val_dy=7.5)

        sb.stub_label("+5V_BUS", sb.pins[f"U_H{i}.5"], -5.08, 0, 180)
        en_junc = (sb.pins[f"R_PD{i}.1"][0], sb.pins[f"U_H{i}.4"][1])
        sb.wire(sb.pins[f"U_H{i}.4"], en_junc)
        sb.wire(sb.pins[f"R_PD{i}.1"], en_junc)
        sb.junc(en_junc)
        sb.stub_label(f"HEAT_EN{i}", en_junc, -5.08, 0, 180)
        sb.label("GND", sb.pins[f"R_PD{i}.2"][0], sb.pins[f"R_PD{i}.2"][1])
        sb.ortho(sb.pins[f"U_H{i}.3"], sb.pins[f"R_SET{i}.1"])
        sb.label("GND", sb.pins[f"R_SET{i}.2"][0], sb.pins[f"R_SET{i}.2"][1])
        sb.label("GND", sb.pins[f"U_H{i}.2"][0], sb.pins[f"U_H{i}.2"][1])

        sb.sym("Custom:R", f"R_V{i}", "10R", "Resistor_SMD:R_0805_2012Metric", bx + 140, by - 4, {"1": (0, 5.08), "2": (0, -5.08)}, rot=90)
        sb.sym("Custom:R", f"R_OW{i}", "4.7k", "Resistor_SMD:R_0805_2012Metric", bx + 160, by + 6, {"1": (0, 5.08), "2": (0, -5.08)})
        sb.sym("Custom:R", f"R_SR{i}", "100R", "Resistor_SMD:R_0805_2012Metric", bx + 175, by + 16, {"1": (0, 5.08), "2": (0, -5.08)}, rot=90)
        sb.sym("Custom:D", f"ESD{i}", "PESD3V3", "Diode_SMD:D_SOD-323", bx + 195, by + 22, {"1": (-5.08, 0), "2": (5.08, 0)}, rot=270)
        sb.sym("Custom:Conn_4", f"J{i+1}", f"PROBE_CH{i}_4P_3.81", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-4-G-3,81_1x04_P3.81mm_Horizontal",
               bx + 220, by + 6, {"1": (-5.08, 3.81), "2": (-5.08, 1.27), "3": (-5.08, -1.27), "4": (-5.08, -3.81)})

        sb.label("+3V3", sb.pins[f"R_V{i}.1"][0], sb.pins[f"R_V{i}.1"][1])
        sb.wire(sb.pins[f"R_V{i}.2"], (sb.pins[f"R_V{i}.2"][0], sb.pins[f"J{i+1}.2"][1]))
        sb.wire((sb.pins[f"R_V{i}.2"][0], sb.pins[f"J{i+1}.2"][1]), sb.pins[f"J{i+1}.2"])
        sb.wire(sb.pins[f"R_OW{i}.1"], (sb.pins[f"R_OW{i}.1"][0], sb.pins[f"J{i+1}.2"][1]))
        sb.junc((sb.pins[f"R_OW{i}.1"][0], sb.pins[f"J{i+1}.2"][1]))
        sb.ortho(sb.pins[f"R_OW{i}.2"], sb.pins[f"R_SR{i}.1"])
        sb.label(f"DQ_CH{i}", sb.pins[f"R_OW{i}.2"][0], sb.pins[f"R_OW{i}.2"][1])
        sb.wire(sb.pins[f"R_SR{i}.2"], (sb.pins[f"R_SR{i}.2"][0], sb.pins[f"J{i+1}.3"][1]))
        sb.wire((sb.pins[f"R_SR{i}.2"][0], sb.pins[f"J{i+1}.3"][1]), sb.pins[f"J{i+1}.3"])
        sb.wire(sb.pins[f"ESD{i}.1"], (sb.pins[f"ESD{i}.1"][0], sb.pins[f"J{i+1}.3"][1]))
        sb.junc((sb.pins[f"ESD{i}.1"][0], sb.pins[f"J{i+1}.3"][1]))
        sb.label("GND", sb.pins[f"ESD{i}.2"][0], sb.pins[f"ESD{i}.2"][1])
        sb.ortho(sb.pins[f"U_H{i}.1"], sb.pins[f"J{i+1}.1"])
        sb.label("GND", sb.pins[f"J{i+1}.4"][0], sb.pins[f"J{i+1}.4"][1])

    # [5] 3x DRV8871 24V DC Pump H-Bridge Drivers (Bottom-Right)
    sb.box("[5] 3路 24V 直流蠕动泵 DRV8871 H桥驱动模块 (M1~M3)", 210, 205, 575, 385)
    for i in range(1, 4):
        rx = 240.0
        ry = 238.0 + (i - 1) * 52.0
        sb.sym("Custom:R", f"R_ILIM{i}", "20k", "Resistor_SMD:R_0805_2012Metric", rx, ry + 12, {"1": (0, 5.08), "2": (0, -5.08)})
        sb.sym("Custom:DRV8871", f"U_M{i}", "DRV8871DDAR", "Package_SO:HSOP-8-1EP_3.9x4.9mm_P1.27mm_EP2.41x3.1mm", rx + 35, ry,
               {"1": (-10.16, -5.08), "2": (-10.16, 0), "3": (-10.16, 2.54), "4": (-10.16, -2.54),
                "5": (10.16, 5.08), "6": (10.16, 2.54), "7": (10.16, -5.08), "8": (10.16, -2.54)})
        sb.sym("Custom:C", f"C_M{i}", "100uF/35V", "Capacitor_SMD:CP_Elec_6.3x7.7", rx + 65, ry - 8, {"1": (0, 5.08), "2": (0, -5.08)})
        sb.sym("Custom:C", f"C_MF{i}", "100nF", "Capacitor_SMD:C_0805_2012Metric", rx + 78, ry - 8, {"1": (0, 5.08), "2": (0, -5.08)})
        sb.sym("Custom:Conn_2", f"J{i+4}", f"PUMP_CH{i}_2P_3.81", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MC-1,5-2-G-3,81_1x02_P3.81mm_Horizontal",
               rx + 120, ry, {"1": (5.08, 1.27), "2": (5.08, -1.27)}, rot=180)

        sb.stub_label(f"M{i}_IN1", sb.pins[f"U_M{i}.3"], -5.08, 0, 180)
        sb.stub_label(f"M{i}_IN2", sb.pins[f"U_M{i}.2"], -5.08, 0, 180)
        sb.ortho(sb.pins[f"U_M{i}.4"], sb.pins[f"R_ILIM{i}.1"])
        sb.label("GND", sb.pins[f"R_ILIM{i}.2"][0], sb.pins[f"R_ILIM{i}.2"][1])
        sb.label("GND", sb.pins[f"U_M{i}.1"][0], sb.pins[f"U_M{i}.1"][1])
        sb.label("GND", sb.pins[f"U_M{i}.7"][0], sb.pins[f"U_M{i}.7"][1])

        sb.label("+24V_VM", sb.pins[f"U_M{i}.5"][0], sb.pins[f"U_M{i}.5"][1])
        sb.wire(sb.pins[f"C_M{i}.1"], (sb.pins[f"C_M{i}.1"][0], sb.pins[f"U_M{i}.5"][1]))
        sb.wire((sb.pins[f"C_M{i}.1"][0], sb.pins[f"U_M{i}.5"][1]), sb.pins[f"U_M{i}.5"])
        sb.wire(sb.pins[f"C_MF{i}.1"], (sb.pins[f"C_MF{i}.1"][0], sb.pins[f"U_M{i}.5"][1]))
        sb.wire((sb.pins[f"C_MF{i}.1"][0], sb.pins[f"U_M{i}.5"][1]), (sb.pins[f"C_M{i}.1"][0], sb.pins[f"U_M{i}.5"][1]))
        sb.junc((sb.pins[f"C_M{i}.1"][0], sb.pins[f"U_M{i}.5"][1]))
        sb.wire(sb.pins[f"C_M{i}.2"], sb.pins[f"C_MF{i}.2"])
        sb.label("GND", sb.pins[f"C_MF{i}.2"][0], sb.pins[f"C_MF{i}.2"][1])

        sb.ortho(sb.pins[f"U_M{i}.6"], sb.pins[f"J{i+4}.1"])
        sb.ortho(sb.pins[f"U_M{i}.8"], sb.pins[f"J{i+4}.2"])

    sch, pro = sb.render()
    out_dir = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(out_dir, "main_board_pcb.kicad_sch"), "w", encoding="utf-8") as f:
        f.write(sch)
    with open(os.path.join(out_dir, "main_board_pcb.kicad_pro"), "w", encoding="utf-8") as f:
        f.write(pro)
    print("[main_board_sch] Generated DRV8871 modular wired schematic.")


if __name__ == "__main__":
    main()
