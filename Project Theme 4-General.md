**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

# Project 1: The Sun Dial Lock 

## **Overview** 

A dormant ancient room is activated by voice. The Agent speaks the opening statement "Open sesame"; if it is recognized, a DC motor rotates 90° to open a small panel and reveal an LCD. The Agent must then hold a flashlight toward an LDR and place an artifact at a precise distance from an ultrasonic sensor. When both the light level and the distance are in their target windows, the room is solved, the LCD congratulates the Agent, and a servo opens the reward box. 

**Starting clue** : The Guardian gives the team a scroll with the opening statement. 

## **Subsystems** 

**1. Enabling Mechanism (Sequential/AI):** The microphone listens for the target keyword ("Open sesame") to activate the remaining subsystems. 

**2. Light Alignment Chamber (Parallel):** Monitors the light intensity via the LDR. 

**3. Acoustic Chamber (Parallel):** The ultrasonic sensor measures the distance to the placed artifact. 

**4. Relay Lock Mechanism (Sequential):** Waits for the two parallel alignment flags and then releases the reward. 

|**Feature**|**Details**|
|---|---|
|**Inputs**|LDR (Analog), Ultrasonic Sensor, Microphone|
|**Outputs**|<sup>DC Motor (panel), LCD, Buzzer, Servo Motor (reward box)</sup>|
|**AI Twist**|**Voice Recognition**recognizes the opening statement and enables all other<br>subsystems.|



## **Overall Logic** 

- **System Activation:** The room is initially dormant. The Agent speaks the opening statement “Open sesame”. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

1/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

- **If Incorrect:** The ML model fails to recognize the phrase and the buzzer emits three short error beeps. 

- **If Correct:** The model recognizes the phrase and the buzzer emits a long success tone. The DC motor rotates 90° to open the panel, revealing the LCD. The LCD writes: "The room has been activated successfully, start playing." 

- The Agent then manipulates the environment: holding a flashlight toward the LDR and adjusting the distance of an object from the ultrasonic sensor. 

- The system waits for two parallel flags: 

   - **Light_Aligned:** the LDR reading is in the target window (e.g., 100 lux ± 5). 

   - **Acoustic_Aligned:** the ultrasonic reading is in the target window (e.g., 70 cm ± 2 cm). 

- **Reward Logic:** When both flags are TRUE, the LCD immediately writes: "Congratulations! You solved the room." The buzzer plays a success tone and the servo motor of the reward box rotates 90° for two seconds to release the reward. 

- **Reset:** A reset button closes the panel and the reward box, clears the flags, and returns the room to its dormant state. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

2/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

# Project 2: The Verification Echo 

## **Overview** 

A sarcophagus is sealed by a spectral ward. A PIR sensor detects the Agent, who must keep a hand on a tactile orb while presenting an ArUco marker to a camera. The marker must be shown with the correct ID, orientation and distance for 5 seconds. On success, a DC motor lifts a heavy stone block to reveal the reward. 

**Starting clue:** The Guardian gives the team an ArUco marker card (the Seal). 

## Subsystems 

**1. Presence Detection (Parallel):** The PIR sensor detects the Agent's presence and sets the initial ready state. 

**2. Scanning Activation (Sequential):** The tactile sensor/pad (the Orb) must be continuously pressed to enable the camera/AI subsystem. 

**3. Visual Verification (Parallel/AI):** The camera module recognizes the ArUco marker ID and checks its orientation and distance/size in the frame. 

**4. Motorized Access Mechanism (Sequential):** A DC motor controls the physical lock securing the reward by lifting a heavy stone block. 

|**Feature**|**Details**|
|---|---|
|**Inputs**|Small Camera Module, PIR Motion Sensor, Tactile Sensor/Pad (the Orb)|
|**Outputs**|<sup>DC Motor (stone block lift), 16x2 LCD, RGB Status LED (integrated into the</sup><br>Orb), Piezo Buzzer|
|**AI Twist**|**Computer Vision (ArUco Marker Detection):**The camera detects a specific<br>ArUco marker ID and measures its real-time spatial properties (orientation,<br>distance, scale) to ensure it is presented correctly.|



## **Overall Logic** 

- **System Activation:** The PIR detects the Agent and the system awakens. The LCD prompts: "Place Hand on the Orb and Present the Seal." 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

3/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

- **Hand on Orb Check (continuous):** The system continuously monitors the tactile sensor/pad. 

   - If a hand is detected, the RGB LED (Orb) glows Blue and the camera begins searching for the marker. 

   - If the hand is removed, the RGB LED flashes Red and the buzzer sounds an error alarm. The visual verification halts until the hand is returned. 

- **While the hand is on the Orb (Blue status):** The Agent holds the ArUco marker in front of the camera and rotates it until the required position is detected. 

   - **If Visual Check SUCCESS:** If the computer vision model detects the correct marker ID and confirms its orientation (e.g., 0° ± 5° tilt) and distance (e.g., 15 cm ± 2 cm) for 5 seconds, the RGB LED turns solid Green. The DC motor rotates 90° to unlock and lift the stone block smoothly, revealing the reward. 

   - **If Visual Check FAILURE (incorrect position/marker):** The buzzer emits a harsh denial tone while the Agent adjusts the marker. The LCD displays: "Verification Failed. Adjust Seal and Realign." 

- **Reward Logic:** The raised stone block reveals the reward (e.g., a token or lab access card). 

- **Reset:** A reset button lowers the stone block, turns the LED off, and returns the system to waiting for the PIR. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

4/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

# Project 3: The Abyssal Balance 

## **Overview** 

The Agent must stabilize a miniature ballast tank to the target water level stored on an RFID card. A potentiometer controls an electric pump that fills or drains the tank, and an analog water level sensor measures the level. After pressing Submit, a level within tolerance lights a UV LED that reveals a hidden text, which a camera reads with OCR and shows on the LCD. 

**Starting clue** : The Guardian gives the team an RFID card containing the target level (e.g., 750). 

## Subsystems 

**1. RFID Read & Target Setting (Sequential):** The RFID reader verifies the card and loads the target level into memory. 

**2. Level Control Actuation (Parallel):** The potentiometer input drives the pump speed and direction. 

**3. Hydrostatic Monitoring (Parallel):** The analog water level sensor measures the fluid height in real time. 

**4. Reward Display & OCR (Sequential/AI):** Activates the UV LED and uses the camera to read the revealed text. 

|**Feature**|**Details**|
|---|---|
|**Inputs**|RFID Reader, Analog Water Level Sensor (Analog), Potentiometer (valve<br>handle), Push Button (Submit/Confirm), Small Camera Module (OCR<br>scanner)|
|**Outputs**|<sup>Electrical Pump (water level), Small LCD Display, UV LED (reward activation)</sup>|
|**AI Twist**|**Computer Vision (Optical Character Recognition):**Once the correct water<br>level is achieved, the UV LED lights up a hidden text area. The camera<br>captures the UV-revealed text and uses OCR to read it, displaying the result<br>on the LCD.|



**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

5/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

## **Overall Logic** 

- **System Activation:** The Agent scans the RFID card. On success, the LCD displays "Target Level: 750 units." and then constantly updates with the current reading from the water level sensor. 

- **Level Control:** The Agent turns the potentiometer. Its position is mapped to the pump's speed and direction: clockwise pumps water IN (level rises) and counter-clockwise pumps water OUT (level drops), giving precise bidirectional control. The Agent tries to stabilize the level near 750. 

- The Agent presses the Submit button to check the state. The water level reading is displayed on the LCD once Submit is pressed. 

- **If case of SUCCESS:** The water level sensor reading is within the target tolerance (e.g., 750 ± 3 units): 

   - The UV LED lights up, revealing a hidden text (e.g., "MIX 9:5:2"). 

   - The camera module (OCR scanner) automatically reads the revealed text. 

   - The LCD displays the captured text: "Code Captured: MIX 9:5:2". 

- **If case of FAILURE:** The electrical pump quickly cycles water out, forcing the Agent to restart the fine-tuning. 

- **Reward Logic:** The UV-revealed text (the completion code) captured by the OCR is the reward. 

- **Reset:** A reset button drains the tank, turns the UV LED off, and returns the system to waiting for an RFID card. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

6/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

# Project 4: Smart Mirror 

## **Overview** 

The Agent calculates the next term of a geometric sequence and enters the resulting 3-digit number on a keypad. A smart mirror then displays three facial gestures one after another (one per digit), and the Agent must perform each one. A camera and AI model verify each gesture in real time before the next appears. On success, a stepper motor rotates the mirror to reveal the reward. 

**Starting clue:** The Guardian gives the team a card with a geometric sequence (e.g., 2, 6, 18, 54, ?). The next term (162) is the key. 

## Subsystems 

**1. Numeric Input & Gesture Mapping (Sequential):** The keypad/touchscreen validates the calculated number and maps its 3 digits to 3 target gestures. 

**2. Real-time Facial Recognition (Parallel/AI):** The camera module uses computer vision to verify the user's expression against the target. 

**3. Smart Mirror Feedback (Parallel):** The integrated display provides instruction, countdown, and confirmation messages. 

**4. Reward Release (Sequential):** A stepper motor rotates the mirror panel to reveal the reward. 

|**Feature**|**Details**|
|---|---|
|**Inputs**|4x4 Keypad/Touchscreen (number input), Small Camera Module (facial<br>recognition), Push Button (start sequence)|
|**Outputs**|<sup>Stepper Motor (mirror rotation), LCD/Integrated Display (smart mirror text</sup><br>feedback), RGB Status LED|
|**AI Twist**|**Computer Vision (Facial Gesture Recognition)**: A model trained on facial<br>landmarks recognizes specific, discrete expressions (mapped 0-9) in real<br>time. It must classify the user's face as the target gesture (e.g., 'Smiling') for a<br>sustained period.|



**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

7/ **20** 

**Faculty of Media Engineering and Technology** 

**Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

## **<u>Gesture Mappings:</u>** 

|**Digit**|**Gesture**|**LCD Prompt Example**|
|---|---|---|
|0|Neutral/Relaxed Face|Hold a calm, centered expression.|
|1|Smile/Laughing|Show the Chronos your joy and keep smiling.|
|2|Right Eye Blink/Wink|A secret signal. Blink your right eye once.|
|3|Sad/Frown|Express the weight of time.|
|4|Raise Left Eyebrow|Question the timeline. Lift your left brow.|
|5|Open Mouth (O-Shape)|The shape of the original void.|



## **Overall Logic** 

- **System Activation:** The Agent calculates and enters the 3-digit number (e.g., 162) on the keypad/touchscreen. 

- **If Correct Code:** The RGB LED turns Blue. The integrated display (mirror) prompts: "Sequence Unlocked. Stand before the Mirror and press START." 

- The Agent presses the Start button and the RGB LED turns Red (active scan). 

- **Gesture Sequence (3 stages):** The system cycles through the three digits one by one. 

   - **Stage 1 (Digit 1):** The mirror displays the first target gesture (e.g., Digit 1 → Smile) and starts a 10-second countdown. The camera continuously monitors the face. 

   - **Real-time feedback:** If the AI model recognizes the correct gesture, the display shows "Gesture Recognized. Hold it!" If incorrect, it shows coaching text from the table above (e.g., "Keep smiling!"). 

   - **For SUCCESS state:** The correct gesture is held for 10 consecutive seconds and the system moves to the next stage. 

   - **For FAILURE state:** If time runs out, the RGB LED flashes Red, and the sequence resets to Stage 1 with an error message. 

   - **Stage 2 (Digit 2) and Stage 3 (Digit 3):** The same logic applies for the second and third digits (e.g., Digit 6 → Surprise, Digit 2 → Right Eye Blink). 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

8/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



<!-- Start of picture text -->
¢ German University in Cairo<br><!-- End of picture text -->

### **_General Theme Project Description_** 

- **Reward Logic:** If all 3 stages are successful, the RGB LED turns Green. The stepper motor rotates the mirror 180°, revealing the reward compartment. The display shows: "Reflection Verified. Chronos Opens." 

- **Reset:** A reset button rotates the mirror back to its initial position, clears the stored number, and returns the system to the keypad entry. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

9/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 

**_General Theme Project Description_** 



# Project 5: The Musical Orientation 

## **Overview** 

The Agent first taps a melody pattern on four capacitive touch keys, with correct pitch and timing. Once activated, a wearable sensor gauntlet (MPU-6050) controls a 3-axis gimbal carrying an ArUco-marked cube, which must be aligned to a specific 3D orientation. The LCD continuously shows the required angles while a camera verifies the cube's pose. On success, a DC motor performs a timed safe-key sequence and an electromagnet releases the reward. 

**Starting clue:** The Guardian gives the team a card with the melody pattern (e.g., C4, G4, A4, F4...). 

## Subsystems 

**1. Melody Activation (Sequential):** The capacitive touch keys are arranged on a stone panel. The system listens for the correct sequence of inputs, validating both the key (pitch) and the timing between key strikes. 

**2. Inertial Controller (Parallel):** The MPU-6050 accelerometer/gyroscope in the gauntlet translates the hand's 3D tilt/rotation (yaw, pitch, roll) into real-time angular commands. 

**3. Physical Alignment Actuator (Parallel):** Three servo motors (3-axis gimbal) receive the MPU-6050 data and mirror the hand motion, positioning the ArUco-marked cube in three dimensions. 

**4. Visual Verification (Parallel/AI)** : The camera continuously scans the ArUco marker on the cube and determines its real-time 3D pose relative to the target. 

**5. Reward Release (Sequential)** : A DC motor executes a predefined, timed sequence acting as a safe key, which, upon completion, disengages the magnetic lock. 

**Feature Details** 

MPU-6050 Accelerometer/Gyroscope (Analog), 4x Capacitive Touch Keys, **Inputs** Small Camera Module (ArUco pose) **Outputs**<sup>3x Servo Motors (yaw, pitch, roll gimbal), DC Motor (safe key),</sup> 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

10/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

||Electromagnet (door lock), 16x2 LCD (target and live angles), Status LEDs,<br>Piezo Buzzer|
|---|---|
|**AI Twist**|**Computer Vision (ArUco Pose Verification):**The model detects the specific<br>ArUco marker ID and must verify its exact 3D pose (position, rotation, and<br>scale) within tight, multi-axis tolerances for 2 consecutive seconds before the<br>unlock sequence.|



## **Overall Logic** 

- **Initial State:** The system is dormant. The status LEDs are Red, the LCD is blank, and the electromagnet is ON, locking the reward door. 

- **Melody Activation:** The Agent taps the touch keys in the precise sequence and timing (C4, G4, A4, F4...). 

   - If correct, the status LEDs turn solid Green and the LCD displays: "Celestial Lock Active. Align Cube. Yaw: 90 Pitch: 90 Roll: 90." (the target angles). 

   - If incorrect, the buzzer emits a distorted error tone and the input attempt timer resets. 

- **Control Phase:** The Agent uses the gauntlet to tilt and rotate the hand sequentially (yaw, then pitch, then roll). 

   - **Physical mirroring:** The MPU-6050 orientation drives the three servo motors that move the cube's gimbal. 

   - **Local feedback:** The LCD continuously displays the real-time orientation (e.g., "Yaw: 95 Pitch: 88 Roll: 91"). 

- **Vision Check Loop:** The camera constantly checks the ArUco marker on the cube against the target pose (e.g., Yaw 90°, Pitch 90°, Roll 90°). 

- **If Vision Check SUCCESS:** If the model confirms the pose for 2 consecutive seconds, the system locks the success state, the status LEDs flash Blue rapidly, and the LCD displays: "Target Locked: Initiating Key Sequence." 

- **Reward Logic (safe key sequence and magnetic release):** The DC motor executes the sequence: 

   - CW rotation, fast (PWM 255) for 1.5 seconds. 

   - Pause for 0.5 seconds. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

11/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

   - CCW rotation, half speed (PWM 128) for 2.5 seconds. 

   - Stop. The electromagnet is then de-energized, the magnetic seal breaks, and the reward (a scroll or token) is released (e.g., a spring-loaded door opens). 

- **If Vision Check FAILURE (pose lost)** : The LCD displays "Align Cube: Error" and the Agent must re-acquire the target pose. 

- **Reset:** A reset button re-energizes the electromagnet, returns the gimbal to its neutral position, and returns the LEDs to Red. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

12/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

# Project 6: The Remote Ballistic Calibrator 

## **Overview** 

Press start to show the Pico W's IP address on the LCD, then enter a 4-digit calibration code on the web keypad. The code selects a target tunnel (distance) and the required number of hits. A DC motor moves the target plate, and the Agent aims a gravity-fed ball launcher with a local potentiometer while the web page mirrors the aim angle in real time. Pressing the web "SHOOT" button releases a ball. After the required number of successful hits, a servo opens the reward box. 

**Starting clue** : The Guardian gives the team a 4-digit calibration code (e.g., 4592). Only the first two digits are used: the Target Tunnel Index D1 (1-7) and the Required Successful Hits D2 (1-9). 

## Subsystems 

**1. Network Access & Input (Sequential):** Hosts a web server and receives the 4-digit clue and fire commands. 

**2. Target Positioning (Sequential):** A DC motor moves the target plate to the required distance at the end of the correct guided tunnel. 

**3. Aim Control Synchronization (Parallel):** Reads the physical potentiometer and sends the current angle via WebSockets to the client. 

**4. Launcher Actuation & Feedback (Sequential):** Servo 2 acts as a mechanical gate for the gravity launch; a limit switch detects a successful hit. 

**5. Reward Release (Sequential):** After the required number of hits, Servo 3 opens the reward box. 

|**Feature**|**Details**|
|---|---|
|**Inputs**|Pico W Web Server (HTTP POST, Wi-Fi), Potentiometer (Analog, aiming<br>control), Limit Switch (target hit sensor), Ultrasonic Sensor (target distance<br>verification)|
|**Outputs**|<sup>Servo Motor 1 (launcher rotation/aim), Servo Motor 2 (ball release gate),</sup><br>Servo Motor 3 (reward box), DC Motor (linear stage/target distance), 16x2|



**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

13/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

||LCD, WebSockets (real-time angle sync), Buzzer, RGB LED|
|---|---|
||**Web-Synchronized Analog Position Control:**The physical potentiometer<br>directly sets the angle of Servo Motor 1. This actual angle is read by the Pico|
|**AI Twist**|W and pushed to the web interface via WebSockets to visually synchronize<br>the aiming arrow, giving the Agent critical remote feedback for the firing<br>decision.|



## **Overall Logic** 

- **Physical Setup:** The ball launcher platform is mounted on an incline. Servo Motor 1 (aim) controls the horizontal angle of the launcher using the potentiometer for direct positional input. Servo Motor 2 (gate) holds the ball at 0° and releases it at 90°. 

- **System Activation & Clue Entry:** 

   - The Agent presses the Start button. The LCD displays the Pico W's IP address and a prompt: "ACCESS WEB SERVER." 

   - The Agent connects to the web interface, enters the 4-digit code (e.g., 4592) on the digital keypad, and presses "ENTER CLUE". 

- **Target Setup & Positioning:** 

   - The system extracts the values: Tunnel Index 4 (D1) and Required Hits 5 (D2). 

   - Tunnel position: The system converts Index 4 to the corresponding distance (e.g., Tunnel 1 = 15 cm, Tunnel 4 = 40 cm, Tunnel 7 = 75 cm). The DC motor drives the linear stage until the ultrasonic sensor reads this position, within tolerance (± 1 cm), and then stops. 

   - The LCD updates: "TUNNEL SET: 4 (40 cm). HITS REQ: 5." The web interface reflects this and is ready for aiming. 

- **Aiming Synchronization (real-time servo control):** 

   - The potentiometer's analog value is read by the Pico W, mapped to the 0°-180° range, and sent as the command to Servo Motor 1. The servo moves continuously as the Agent adjusts the potentiometer. 

   - The Pico W simultaneously sends the current servo angle (e.g., 45.2°) via WebSockets. The web interface displays an arrow that rotates in real time, 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

14/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



<!-- Start of picture text -->
¢ German University in Cairo<br><!-- End of picture text -->

### **_General Theme Project Description_** 

mirroring the physical launcher angle. The Agent adjusts the potentiometer until the arrow aligns with the target tunnel. 

- **Shooting & Verification (gravity launch):** 

   - The Agent presses the "SHOOT" button on the web interface. The system checks the current angle of Servo Motor 1. 

   - If the angle is aligned with the target tunnel (± 1°), Servo Motor 2 moves to 90° (open), releasing the ball, and returns to 0° (closed) to block the next ball. 

   - If the ball hits the target, the limit switch is momentarily pressed. The buzzer emits a short chime and the hit count increases on the web interface only. 

- **Reward Logic** : The Agent must hit the target 5 times (the value of D2). Upon the 5th successful hit, the RGB LED turns Blue, the buzzer plays a triumphant jingle, and the web interface shows "TARGET CALIBRATED". Servo Motor 3 rotates 90° for two seconds to open the reward box. 

- **Reset:** A reset button returns the target plate and the launcher to their home positions, closes the gate and the reward box, and clears the hit counter. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

15/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

# Project 7: Voice of the Garden 

## **Overview** 

Vocal verification is required, and the wake word must be spoken with a specific emotional tone. The Agent enters a 4-digit code on a keypad to look up the required keyword, the required emotion, and the minimum confidence threshold. With a hand on a capacitive orb, the Agent speaks the word with the emotion into the microphone. If two embedded models confirm both the word and the tone above the threshold, a DC motor releases the reward. 

**Starting clue:** The Guardian gives the team a 4-digit code card (e.g., 1285): D1 is the Word Index, D2 is the Emotion Index, and D3D4 is the Confidence Threshold in percent. Example: 1285 gives "Amazed", "Excitement", and 85%. 

## Subsystems 

**1. TFLite Keyword Spotting & Tone Classifier (AI/Parallel):** Samples audio from the microphone and runs a two-stage embedded model: one for keyword classification and one for emotion/tone classification. 

**2. Arming & Volume Monitoring (Parallel):** The capacitive orb arms or disarms the microphone, and the potentiometer (analog) sets a pre-detection volume floor. 

**3. Authentication & Actuation (Sequential):** If the keyword and the required emotional tone both exceed the confidence threshold, the DC motor is triggered. 

|**Feature**|**Details**|
|---|---|
|**Inputs**|Capacitive Orb (Analog), Potentiometer (volume floor), 4x4 Keypad,<br>Microphone|
|**Outputs**|<sup>DC Motor (dispenser clamp), LCD, RGB LED, Speaker/Buzzer</sup>|
|**AI Twist**|**TFLite Keyword + Emotion/Tone Classification**: The system verifies both the<br>content of the speech (the word) and the user's emotional delivery (the tone)<br>simultaneously using embedded machine learning models.|



**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

16/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

## **Keyword and Emotion Index Tables** 

|**Index (D1)**|**Keyword**|**Index (D2)**|**Emotion**|
|---|---|---|---|
|0|Evolve|0|Calmness|
|1|Amazed|1|Joy|
|2|Symbion|2|Excitement|
|3|Initiate|3|Anxiety|
|4|Core|4|Sadness|
|5|Catalyst|5|Confusion|
|6|Seed|6|Determination|
|7|Bloom|7|Surprise|
|8|Harvest|8|Disgust|
|9|Nexus|9|Boredom|



## **Overall Logic** 

- **Code Entry & Display:** The Agent enters the 4-digit code on the keypad. The system translates D1 and D2 using the index tables. The LCD displays the target word, the required emotion, and the minimum confidence threshold (e.g., 85%). 

- **System Arming (hand gating):** The Agent must place a hand on the capacitive orb. 

   - If the hand is present, the RGB LED turns Green and the microphone is armed. 

   - If the hand is removed, the RGB LED turns Red, the buzzer emits a warning tone, and the microphone is disarmed. 

- **Vocal Input:** The Agent speaks the required word with the specified emotional tone into the microphone. Sound below the volume floor set by the potentiometer is ignored. 

- **AI Processing & Authentication:** The TFLite classifier processes the audio for a brief duration (e.g., 2 seconds max). 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

17/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



<!-- Start of picture text -->
¢ German University in Cairo<br><!-- End of picture text -->

### **_General Theme Project Description_** 

   - It measures the confidence score for the target keyword and for the target emotion. 

   - The system takes the lower of the two confidence scores (Confidence_min). 

- **Feedback & Gating:** 

   - **Success:** If Confidence_min exceeds the threshold (D3D4), the LCD displays: "SUCCESS! Confidence: Score%." 

   - **Failure:** If Confidence_min is below the threshold, the LCD displays: "FAILURE! Confidence: Score% - Try Again." 

- **Reward Logic:** Upon success, the DC motor (dispenser clamp) is activated to unclamp the reward token, which drops by gravity into the collection tray. The RGB LED remains Green, signifying the completion of the project. 

- **Reset:** A reset button re-clamps the reward token, disarms the microphone, and returns the system to the keypad entry. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

18/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

# Project 8: Bio-signal Decryptor 

## **Overview** 

The Agent enters a 4-digit clue on a web interface keypad and then uses three physical potentiometers to tune the amplitude, frequency and phase of a signal. The puzzle is gated by the Agent wearing a hat equipped with a proximity sensor (simulating an EEG headset). The Agent must tune the generated waveform, displayed in real time on the web interface, until it matches the target waveform for 3 seconds, which releases the reward box. 

**Starting clue:** The Guardian gives the team a 4-digit code card (e.g., 7361): D1 is the Target Amplitude, D2D3 is the Target Frequency, and D4 is the Target Phase Shift (digit 0-9 scaled to 0°-360°, e.g., 40° per digit). 

## Subsystems 

**1. Clue Parsing and Target Generation (Sequential Setup):** Takes the 4-digit input from the web keypad, calculates the Target Wave parameters (amplitude, frequency, phase), and initializes the display of the target waveform. 

**2. Input Acquisition and Mapping (Parallel):** Continuously reads the three potentiometers and the digital state of the proximity sensor, and maps the readings to the live current amplitude, frequency and phase values. 

**3. Real-time Waveform Display (Parallel):** The Pico W web interface continuously renders two waveforms: the static Target Wave and the dynamic Current Wave. 

**4. Decryption and Reward Engine (Sequential Check):** Continuously compares the current parameters with the target parameters (± 2% tolerance) and, if they match, monitors the 3-second continuous match timer and triggers the reward release. 

|**Feature**|**Details**|
|---|---|
|**Inputs**|Web keypad (4-digit code via UI), 3x Potentiometers, Proximity Sensor,<br>Network Interface (Pico W web server, HTTP POST, Wi-Fi)|
|**Outputs**|<sup>Web Interface (waveform visualization via Pico W HTTP), DC Motor (linear</sup><br>stage actuator), Electromagnet/Solenoid Lock|
|**AI Twist**|**Web Server Interface with Real-Time Data Visualization:**The Pico W hosts|



**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

19/ **20** 

**Faculty of Media Engineering and Technology Embedded Systems Architecture – CSEN701** 



### **_General Theme Project Description_** 

a web page that renders the target waveform and the Agent's current waveform superimposed in real time, giving continuous feedback for tuning. 

## **Overall Logic** 

- **Clue Entry & Target Initialization:** The Agent enters the 4-digit clue on the web interface keypad and clicks "Start." The system verifies the code. The UI then displays the calculated Target Wave and the instruction: "Please wear the EEG Headset (Proximity Sensor Active)." The physical potentiometers are initially disregarded. 

- **Headset Gating & Tuning Activation:** The Agent must wear the hat to trigger the proximity sensor (input gating). 

   - If the proximity sensor is active, the input acquisition enables reading the three potentiometers and begins displaying the Current Wave on the web interface in real time. 

   - The Agent must continue wearing the headset throughout the tuning process. 

- **Manual Modulation & Feedback:** 

   - The Agent adjusts the three potentiometers to modulate the Current Wave parameters (amplitude, frequency, phase). 

   - The web interface updates in real time, showing the Current Wave superimposed over the static Target Wave. 

- **Success Condition:** The Pico W logic enters a permanent success state when all three current parameters fall within a tight tolerance (e.g., ± 2%) of the target parameters for 3 continuous seconds. The UI displays "SIGNAL DECRYPTED." 

   - The DC motor (linear stage actuator) engages, driving the reward box from its secured position into the Agent's reach. 

   - Once the stage is fully extended (limit switch confirmation), the electromagnet/solenoid lock on the box is de-energized, allowing the Agent to retrieve the reward. 

- **Failure:** If the Agent removes the hat (deactivates the proximity sensor) during the success timer, the timer resets and the tuning must restart. 

- **Reset:** A reset button returns the linear stage to its secured position, re-energizes the lock, and returns the web interface to the clue entry screen. 

**_©Catherine Elias, Bassant Elnaggar, Yaseen Abdulmajeed, Farah Khaled, Omar Riad_** 

20/ **20** 

