# Project 6: The Remote Ballistic Calibrator

## Overview
Press start to show the Pico W's IP address on the LCD, then enter a 4-digit calibration code on the web keypad. The code selects a target tunnel (distance) and the required number of hits. A DC motor moves the target plate, and the Agent aims a gravity-fed ball launcher with a local potentiometer while the web page mirrors the aim angle in real time. Pressing the web "SHOOT" button releases a ball. After the required number of successful hits, a servo opens the reward box.

### Starting Clue
The Guardian gives the team a 4-digit calibration code (e.g., `4592`). Only the first two digits are used:
- **Target Tunnel Index ($D_1$):** `1`–`7`
- **Required Successful Hits ($D_2$):** `1`–`9`

---

## Subsystems

1. **Network Access & Input (Sequential):** Hosts a web server and receives the 4-digit clue and fire commands.
2. **Target Positioning (Sequential):** A DC motor moves the target plate to the required distance at the end of the correct guided tunnel.
3. **Aim Control Synchronization (Parallel):** Reads the physical potentiometer and sends the current angle via WebSockets to the client.
4. **Launcher Actuation & Feedback (Sequential):** Servo 2 acts as a mechanical gate for the gravity launch; a limit switch detects a successful hit.
5. **Reward Release (Sequential):** After the required number of hits, Servo 3 opens the reward box.

---

## Feature Details

### Inputs
- **Pico W Web Server:** HTTP POST, Wi-Fi
- **Potentiometer:** Analog input for aiming control
- **Limit Switch:** Target hit sensor
- **Ultrasonic Sensor:** Target distance verification

### Outputs
- **Servo Motor 1:** Launcher rotation / aim
- **Servo Motor 2:** Ball release gate
- **Servo Motor 3:** Reward box mechanism
- **DC Motor:** Linear stage / target distance adjustment
- **16x2 LCD:** Status display & IP address indicator
- **WebSockets:** Real-time angle synchronization
- **Buzzer:** Audio cues & hit/victory chimes
- **RGB LED:** Status / victory indicator

### AI Twist: Web-Synchronized Analog Position Control
The physical potentiometer directly sets the angle of Servo Motor 1. This actual angle is read by the Pico W and pushed to the web interface via WebSockets to visually synchronize the aiming arrow, giving the Agent critical remote feedback for the firing decision.

---

## Overall Logic & Workflow

### 1. Physical Setup
- The ball launcher platform is mounted on an incline.
- **Servo Motor 1 (Aim):** Controls the horizontal angle of the launcher using the potentiometer for direct positional input.
- **Servo Motor 2 (Gate):** Holds the ball at 0° and releases it at 90°.

### 2. System Activation & Clue Entry
- The Agent presses the **Start** button.
- The LCD displays the Pico W's IP address and a prompt: `"ACCESS WEB SERVER"`.
- The Agent connects to the web interface, enters the 4-digit code (e.g., `4592`) on the digital keypad, and presses **"ENTER CLUE"**.

### 3. Target Setup & Positioning
- The system extracts the values:
  - **Tunnel Index ($D_1$):** e.g., `4`
  - **Required Hits ($D_2$):** e.g., `5`
- **Tunnel Position Mapping:** The system converts the index to the corresponding distance (e.g., Tunnel 1 = 15 cm, Tunnel 4 = 40 cm, Tunnel 7 = 75 cm).
- The DC motor drives the linear stage until the ultrasonic sensor reads this target position within tolerance ($\pm 1\text{ cm}$), and then stops.
- The LCD updates: `"TUNNEL SET: 4 (40 cm). HITS REQ: 5"`. The web interface reflects this and becomes ready for aiming.

### 4. Aiming Synchronization (Real-Time Servo Control)
- The potentiometer's analog value is read by the Pico W, mapped to the $0^\circ \text{--} 180^\circ$ range, and sent as the command to **Servo Motor 1**.
- The servo moves continuously as the Agent adjusts the potentiometer.
- The Pico W simultaneously sends the current servo angle (e.g., `45.2°`) via WebSockets.
- The web interface displays an arrow that rotates in real time, mirroring the physical launcher angle.
- The Agent adjusts the potentiometer until the arrow aligns with the target tunnel.

### 5. Shooting & Verification (Gravity Launch)
- The Agent presses the **"SHOOT"** button on the web interface.
- The system checks the current angle of **Servo Motor 1**:
  - **If aligned with the target tunnel ($\pm 1^\circ$):** Servo Motor 2 moves to 90° (open), releasing the ball, and then returns to 0° (closed) to block the next ball.
  - **If not aligned:** Ball is not released.
- **Hit Detection:** If the ball hits the target, the limit switch is momentarily pressed. The buzzer emits a short chime, and the hit count increments on the web interface only.

### 6. Reward Logic
- The Agent must hit the target $D_2$ times (e.g., 5 times).
- Upon the final successful hit:
  - The RGB LED turns **Blue**.
  - The buzzer plays a triumphant jingle.
  - The web interface displays `"TARGET CALIBRATED"`.
  - **Servo Motor 3** rotates 90° for two seconds to open the reward box.

### 7. Reset
- A reset button returns the target plate and launcher to their home positions.
- Closes the ball gate and reward box.
- Clears the hit counter and resets system state.

