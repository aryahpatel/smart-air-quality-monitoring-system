# smart-air-quality-monitoring-system
AVR-based air quality monitor using an MQ-135 sensor, DS1307 RTC and 16×2 LCD, written in Embedded C and simulated in Proteus.

Smart Air Quality Monitoring System

An AVR microcontroller project that reads an MQ-135 gas sensor and shows the reading with the current time on a 16×2 LCD.

Features
Gas sensing using the MQ-135 and the on-chip 10-bit ADC
Time from a DS1307 real-time clock over I²C
Live display on a 16×2 LCD

Simulation: stores readings in an SPI EEPROM and sends them to a serial terminal

Hardware: SD card logging is not attempted 

Components:
ATmega16/32 microcontroller (16 MHz)
MQ-135 gas sensor
DS1307 RTC
16×2 LCD
SPI EEPROM (simulation) / SD card module (hardware)
