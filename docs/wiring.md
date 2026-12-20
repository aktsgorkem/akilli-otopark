# Wiring (Arduino Mega 2560)

| Part | Pin |
|---|---|
| Entry: before-barrier sensor / after-barrier sensor | D2 / D3 |
| Entry: ticket button (to GND) | D4 |
| Entry servo | D5 |
| Exit servo | D6 |
| Exit: before / after-barrier sensor | D7 / D8 |
| Buzzer | D9 |
| Green / red LED (with 220 Ω) | D10 / D11 |
| Keypad rows R1–R4 | D22, D24, D26, D28 |
| Keypad columns C1–C3 | D30, D32, D34 |
| I2C LCDs SDA / SCL | D20 / D21 (both LCDs on the same bus) |
| RC522 shared: SCK / MISO / MOSI | D52 / D50 / D51 |
| RC522 shared RST | D49 |
| RC522 entry SDA (SS) | D53 |
| RC522 exit SDA (SS) | D48 |
| RC522 VCC | **3.3 V** (don't connect it to 5 V!) |

## Notes

- **Sensors:** IR obstacle sensors output LOW when they see a car. Place them 30–50 cm in front of and behind
  the barrier arm, at bumper height.
- **Two LCDs:** short one of the A0/A1/A2 solder jumpers on the back of the second I2C module to change its
  address to 0x26. Run the "I2C Scanner" example to find the address.
- **Two RC522s:** they share the SPI bus; only the SDA (SS) pins are separate.
- **Servos:** power them from a separate 5 V supply and connect the grounds together.
