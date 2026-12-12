# Smart Air Quality Monitoring System

An AVR microcontroller project that reads an MQ-135 gas sensor and shows the reading with the current time on a 16×2 LCD.

## Features
- Gas sensing using the MQ-135 and the on-chip 10-bit ADC
- Time from a DS1307 real-time clock over I²C
- Live display on a 16×2 LCD
- Simulation: stores readings in an SPI EEPROM and shows them on a serial terminal
- Hardware: SD card logging is attempted but not yet complete

## Components
- ATmega16/32 microcontroller (16 MHz)
- MQ-135 gas sensor
- DS1307 RTC
- 16×2 LCD
- SPI EEPROM (simulation) / SD card module (hardware)

## Repository structure
- `simulation/` – Proteus code and circuit screensho
- `hardware/` – hardware code and prototype photo

## Simulation
![Proteus simulation](simulation/simulation.png)

## Hardware prototype
![Hardware prototype](hardware/prototype.jpg)

## Tools
Embedded C, Proteus

## My contribution
This was a group project. I arranged components, worked on the Proteus simulation and assisted with hardware assembly.

## Limitations
- Readings are raw ADC values, not calibrated PPM.
- SD card initialisation and block writing need to be implemented.
