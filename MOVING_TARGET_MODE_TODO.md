# Tomorrow's Reminder: Moving Target Game Mode

## Goal
Add a second game mode (**Moving Target Mode**) where the **DC motor continuously sweeps the target carriage back and forth** across all 7 lanes instead of stopping at one fixed tunnel.

The player pre-aims the launcher into an upcoming lane with the potentiometer and times the **"SHOOT"** button so the rolling ball hits the moving target.

---

## Tomorrow's Checklist

1. **Mode Selection (Web UI & Firmware)**
   - Add a mode toggle on the web interface: **Classic Calibration Mode** (default) vs. **Moving Target Mode** (plus configurable hit count and optional sweep speed).

2. **Continuous DC Motor Sweep (Target Positioning)**
   - Sweep the DC motor smoothly back and forth between Tunnel 1 and Tunnel 7 using the ultrasonic sensor bounds.
   - Always follow the safe soft-reversal rule: set PWM to `0` and wait `1 ms` before reversing direction.

3. **Launcher Alignment Rule (`launcher.c`)**
   - In Moving Target Mode, allow **"SHOOT"** when aimed at *any* valid lane (`1..7`) instead of locking only to one fixed `D1` tunnel angle, so the player can lead/pre-aim ahead of the moving target.

4. **Hit Sensor Check While Motor Is Running**
   - In Classic Calibration Mode the DC motor is stopped during a shot, so the piezo only sees quiet idle noise.
   - In Moving Target Mode the DC motor is **running during shots**, so test `test_piezo.uf2` **while the carriage is sweeping** first to confirm that 16 mm steel ball impacts stay cleanly above motor/rail vibration.
   - If motor/rail noise is too close to ball impacts, fall back to the **`KY-008` laser** or **`Kit Photo Encoder`** as a vibration-proof backup.
