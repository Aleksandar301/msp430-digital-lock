# MSP430 Digital Lock

Interrupt-driven two-digit digital lock implemented on the MSP430F5529 microcontroller.

## 📌 Project Overview

This project implements a simple password-based digital lock system using a potentiometer for digit selection and a push button for confirmation. The system verifies a predefined 2-digit password and provides visual feedback using LEDs.

The architecture is fully interrupt-driven and demonstrates practical usage of ADC, multiple timers, GPIO, and state-machine logic in embedded systems.

---

## ⚙️ Features

- ADC12-based potentiometer digit selection (0–9)
- Dual 7-segment display with timer-driven multiplexing
- Hardware timer-based button debouncing
- 3-second result display timeout using TimerA
- Password verification with LED indication
- Fully interrupt-driven design (no polling in main loop)

---

## 🧠 System Behavior

1. User selects first digit via potentiometer  
2. Presses button to confirm  
3. Selects second digit  
4. Presses button again to verify  
5. Green LED → Correct password  
6. Red LED → Incorrect password  
7. System resets after 3 seconds  

---

## 🛠 Hardware Used

- MSP430F5529
- Potentiometer (ADC input – P6.0 / A0)
- Push button (P1.4)
- Two 7-segment displays
- Two status LEDs

---

## 🔧 Peripherals Used

- **ADC12** – Analog digit selection  
- **TimerA0** – 3-second timeout  
- **TimerA1** – 7-segment multiplexing  
- **TimerA2** – Button debouncing  
- **TimerB0** – ADC triggering  
- **GPIO** – Displays and LEDs  
