# Smart Helmet for Blind Users: Obstacle and Drop-off Warning System

A helmet that helps blind and visually impaired people notice two dangers a white cane misses: **obstacles at head height** (signs, branches, open doors) and **sudden drop-offs** (curbs, stair edges). Two ultrasonic sensors scan ahead and toward the ground, and a buzzer warns with distinct sound patterns, so no screen or voice is needed.

Team project (Team FAMS, five students) for the **Sensor Engineering (ISE3231)** course at **Inha University**, Prof. Gyutae Kim.

**My role:** Mukhammed Yusupov, **3D helmet model and documentation**. I designed the 3D-printed helmet that holds one sensor facing forward and one angled down, and prepared the project documentation.

![Prototype](images/prototype.jpg)

## How it works

![System overview](images/system_overview.jpg)

| Part | Pin | Job |
|---|---|---|
| Arduino UNO R4 WiFi | - | calibrate, decide, alert |
| HC-SR04 forward sensor | 2 / 3 | obstacles ahead at head height |
| HC-SR04 downward sensor (angled) | 4 / 5 | ground ahead, detects drop-offs |
| Buzzer | 8 | sound patterns |
| LED | 9 | visual check |

Distance from the echo time: L = v * t / 2, so L (cm) = t (us) / 58. No echo within 30 ms (about 5 m) means nothing in range. The loop (measure, decide, warn) repeats about every 60 ms.

1. **Startup calibration:** the down sensor averages 10 readings of the normal ground distance; a short beep means ready.
2. **Border check first:** ground 30 cm or more farther than calibrated = drop-off, alternating high-low alarm (highest priority).
3. **Obstacle check:**

| Forward distance | Warning |
|---|---|
| < 20 cm | continuous tone |
| 20 - 150 cm | short beeps, faster as it gets closer (`map(d, 20, 150, 120, 1000)` ms, 8x faster at 20 cm than at 150 cm) |
| > 150 cm | silent |

![Alert modes](images/alert_modes.jpg)

## From simulation to prototype

Simulated first in Tinkercad, then built on a breadboard with the same pins and code: Arduino UNO R4 WiFi, 2 x HC-SR04, buzzer and LED, mounted on a 3D-printed helmet.

![Wiring](images/wiring.jpg)

## Firmware

`firmware/Smart_Helmet/Smart_Helmet.ino` (Arduino UNO R4 WiFi):

- non-blocking loop: each sensor is read at most every 60 ms, sound patterns are timed with `millis()`
- startup calibration of the floor distance (10 readings), then a ready beep
- modes `IDLE`, `FRONT_BEEP`, `FRONT_CONTINUOUS`, `DOWN_ALARM` (drop-off has highest priority)
- Serial Monitor (115200 baud) prints front distance, down distance, baseline and current mode every 250 ms

To run: open the sketch in Arduino IDE, select the UNO R4 WiFi board, upload, and keep the helmet level for the first second while it calibrates.

## 3D model

`3d-model/Smart_Helmet_3D_Viewer.html` is an interactive 3D model of the helmet (three.js). Download it and open it in a browser: drag to rotate, scroll to zoom, and use the buttons for side, front, rear and inside views.

## Testing

A test passes when the buzzer pattern and the Serial Monitor mode match the expected values (front 10 cm, front 100 cm to 25 cm, no echo, drop-off +30 cm, boundary values at 20 and 150 cm).

![Test cases](images/test_cases.jpg)

## Limitations and next steps

- Measures distance only, does not recognise objects; narrow beam misses objects at the side; soft or angled surfaces reflect poorly; street noise can mask the buzzer; not yet tested with blind users.
- Next: vibration or bone-conduction feedback, side sensors and upward-stair detection, automatic recalibration while walking, user testing.

## Team

Khudaynazarov Sunnatbek (requirements, sensor circuit), Madrakhimov Feruzbek (alert logic, sound patterns), **Yusupov Mukhammed (3D helmet model, documentation)**, Adilbekov Adilbek (border detection, calibration), Tohirov Komronbek (testing, threshold tuning).

## Files

- `firmware/Smart_Helmet/Smart_Helmet.ino` - Arduino code
- `3d-model/Smart_Helmet_3D_Viewer.html` - interactive 3D model of the helmet
- `docs/Smart_Helmet_presentation.pdf` - final presentation
- `docs/Smart_Helmet_project_plan.pdf` - project plan (overview, alert behaviour, 6-week schedule, key process)
- `images/` - key slides and prototype photo
