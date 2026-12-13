# Pill Dispenser

## Overview

The Pill Dispenser is an embedded systems project developed using C and the Raspberry Pi Pico SDK. It uses a stepper motor to rotate a dispenser wheel with eight compartments: seven for pills and one for calibration.

The project uses bare-metal programming and a state machine to manage dispensing operations. EEPROM is used to preserve the system state across power interruptions.

The dispenser consists of three main parts:

- **Controller PCB:** Controls the dispenser and handles communication.
- **Dispenser base:** Contains the stepper motor, piezoelectric sensor for detecting dispensed pills, and optical sensor for wheel calibration.
- **Dispenser wheel:** Contains seven pill compartments and one calibration opening, which is detected by the optical sensor.

<img width="606" height="603" alt="Pill dispenser hardware" src="https://github.com/user-attachments/assets/3c9ebd96-1146-4486-a28d-b75e1cd07b0c" />

## Technologies

- **Programming language:** C
- **Development framework:** Raspberry Pi Pico SDK
- **Programming approach:** Bare-metal programming and state machine
- **Non-volatile memory:** EEPROM via I2C
- **Motor control:** Stepper motor
- **Communication:** UART, LoRaWAN

## Key Features

- **Automatic calibration:** Rotates the dispenser wheel at least one full turn to locate the calibration opening before dispensing.
- **Scheduled dispensing:** Dispenses pills every 30 seconds after the user starts the dispensing cycle.
- **Pill detection:** Uses a piezoelectric sensor to detect whether a pill has been dispensed. An LED provides visual feedback if dispensing fails.
- **State persistence:** Stores system information in EEPROM to retain the device state across reboots and power interruptions.
- **Power-loss recovery:** Detects interruptions during motor movement and automatically recalibrates the wheel without dispensing the remaining pills.
- **LoRaWAN communication:** Reports device status changes, including startup, successful or unsuccessful dispensing, empty dispenser and power interruption during motor operation.

## Implementation

- Controlled the stepper motor and read the optical and piezoelectric sensors through GPIO.
- Implemented EEPROM read/write operations using I2C.
- Communicated with the LoRaWAN module through UART.
- Used state-based control logic to coordinate calibration and dispensing operations.
- Implemented state recovery to handle unexpected power interruptions.

Check [Project Documentation](https://github.com/anh-tq-huynh/Pill-Dispenser/blob/main/Pill_Dispenser_Group04_Documentation.pdf) for more details, flow chart and software implementation

## Contributors

This project was developed collaboratively by:

- **[Tram Nguyen](https://github.com/TramNguyenICT)** – Implementing stepper motor control and wheel calibration, and developing the initial state machine for dispensing operations before EEPROM integration.
- **[Anh Tran](https://github.com/anhlt13)** – Implementing UART communication with the LoRaWAN module.
- **[Anh Huynh](https://github.com/anh-tq-huynh)** – Implementing EEPROM-based state storage, integrating UART communication for reporting device status to the server, and extending the state machine to support state persistence and recovery.

## Project Status

Developed as a collaborative project as part of the IoT & Embedded Systems studies at Metropolia University of Applied Sciences.
