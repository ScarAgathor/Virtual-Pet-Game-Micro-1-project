## Radar-Controlled Virtual Pet Simulator
Overview

The Radar-Controlled Virtual Pet Simulator is an embedded systems project built around a PIC16F1829 microcontroller and an Arduino UNO. The system simulates a digital pet that responds to user input and environmental signals in real time, with all visual feedback displayed on a TFT LCD screen.

## Features

Two-Microcontroller Communication:
The PIC16F1829 handles game logic and state management, while the Arduino UNO manages the graphical display. Data is exchanged via UART serial communication at 9600 bps.

Pet State System:
Implements multiple behavioral states—idle, hungry, happy, sleeping, playing, and dead—each with timing, transitions, and visual cues. Hunger decreases periodically and triggers different emotional states until the pet dies if unfed.

User Interaction:
A joystick module controls menu navigation and actions (Feed, Play, Sleep, Quit). A start button (RB7) initiates gameplay and restarts the system after game over.

Dynamic Display System:
The Arduino reads BMP images from an SD card and renders pet sprites and UI icons using the Adafruit ST7735 library. The interface includes a live hunger meter and visual feedback for menu selections.

## Game Flow:

Start screen waits for user input.

Active gameplay loop updates hunger and pet state.

Game-over screen appears when the pet dies or the user exits.

## Hardware Summary

Microcontrollers: PIC16F1829 (4 MHz) and Arduino UNO

Display: 1.8" ST7735 TFT (SPI) with SD card module

Input: Joystick (Y-axis ADC + button), push button on RB7

Communication: UART (RC6 → Arduino RX)

## Skills Demonstrated

Embedded C programming and peripheral configuration (ADC, UART, Timer1)

Real-time state management and inter-MCU communication

SPI-based display handling and SD file I/O on Arduino

Structured firmware design with modular code organization