# Pico W Component Wiring (MS_02)

| Component | Signal | Pico W GPIO | Header / Notes |
| --- | --- | --- | --- |
| Aim Servo (Servo 1) | PWM Signal | **GP0** (Pin 1) | `main.c` (`AIM_SERVO_PIN`, PWM Slice 0A; 5 V / VBUS power, shared GND) |
| Gate Servo (Servo 2) | PWM Signal | **GP1** (Pin 2) | `main.c` (`GATE_SERVO_PIN`, PWM Slice 0B; 5 V / VBUS power, shared GND) |
| 16x2 I2C LCD | SDA | **GP4** (Pin 6) | `lcd_i2c/lcd_i2c.h` (`i2c0`, addr `0x27`, fallback `0x3F`) |
| 16x2 I2C LCD | SCL | **GP5** (Pin 7) | `lcd_i2c/lcd_i2c.h` |
| Push Button 1 (Start) | Contact | **GP6** (Pin 9) | `push_button/push_button.h` (other side to GND; internal pull-up) |
| Push Button 2 (Reset) | Contact | **GP2** (Pin 4) | `push_button/push_button.h` (other side to GND; internal pull-up) |
| Limit Switch (Target) | NO | **GP8** (Pin 11) | `limit_switch/limit_switch.h` (COM to GND; internal pull-up) |
| RGB LED | Red | **GP10** (Pin 14) | `rgb_led/rgb_led.h` (220 Ω resistor per color; common anode to `3V3(OUT)`) |
| RGB LED | Green | **GP11** (Pin 15) | `rgb_led/rgb_led.h` |
| RGB LED | Blue | **GP12** (Pin 16) | `rgb_led/rgb_led.h` |
| Reward Servo (Servo 3) | PWM Signal | **GP13** (Pin 17) | `reward/reward.h` (`REWARD_SERVO_PIN`, PWM Slice 6B; 5 V / VBUS power, shared GND) |
| Passive Buzzer | Signal | **GP14** (Pin 19) | `passive_buzzer/passive_buzzer.h` (PWM Slice 7A; other lead to GND) |
| Ultrasonic (HC-SR04) | TRIG | **GP16** (Pin 21) | `ultrasonic/ultrasonic.h` (VCC 5 V, shared GND) |
| Ultrasonic (HC-SR04) | ECHO | **GP17** (Pin 22) | `ultrasonic/ultrasonic.h` (use voltage divider if 5 V echo) |
| DC Motor (L298N) | ENA (PWM) | **GP18** (Pin 24) | `dc_motor/dc_motor.h` (PWM Slice 1A; remove ENA jumper; 12 V to L298, shared GND) |
| DC Motor (L298N) | IN1 | **GP22** (Pin 29) | `dc_motor/dc_motor.h` |
| DC Motor (L298N) | IN2 | **GP20** (Pin 26) | `dc_motor/dc_motor.h` |
| Potentiometer | Wiper (ADC0) | **GP26** (Pin 31) | `potentiometer/potentiometer.h` (outer pins to `3V3(OUT)` Pin 36 and `AGND` Pin 33) |
