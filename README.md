# SafeStep: Smart Adaptive Pedestrian Crossing System

A smart pedestrian crossing designed to help **blind and visually impaired people** cross the road more safely, especially at night. Instead of a traffic light that only changes colors, SafeStep takes the pedestrian's request, checks that the crossing is clear, guides the user with sound, and adapts to the ambient light.

Built on an **Arduino Uno** and simulated on [BenchTwin](https://benchtwin.com/).

> **Note:** SafeStep is an educational prototype and simulation. It is not approved for use on real roads, which require far more reliable sensing and safety testing.

---

## The Problem

A standard crossing signal depends on sight. A blind person cannot see the signal, cannot confirm the crossing is free of obstacles, and faces extra risk at night. SafeStep addresses these gaps with audio feedback, obstacle detection, and automatic lighting.

## Features

| # | Feature | Component |
|---|---|---|
| 1 | Smart pedestrian button to request a crossing | Push button |
| 2 | Obstacle detection in the crossing area (`CROSSING BLOCKED`) | HC-SR04 ultrasonic sensor |
| 3 | Automatic traffic control for cars and pedestrians | LEDs + state machine |
| 4 | Audio guidance (accepted, slow beeps, fast beeps near the end) | Buzzer |
| 5 | Night assistance: extra light when it gets dark | BH1750 light sensor + white LED |
| 6 | Smart display: signal state, road state, time left, light level | OLED display |

## How It Works

```
        SYSTEM START
              |
        Cars GREEN / People RED
              |
     Pedestrian presses button
              |
         Cars YELLOW
              |
          Cars RED
              |
        Check the road
         |         |
      Blocked     Clear
         |         |
       Wait    People GREEN
                   |
             Audio guidance
                   |
              Countdown
                   |
             People RED
                   |
              Cars GREEN
```

In the background, the light sensor monitors ambient light and controls the crossing light.

## Components

Arduino Uno, HC-SR04, BH1750, OLED display, push button, 3 LEDs for cars (red, yellow, green), 2 LEDs for pedestrians (red, green), buzzer, white LED, and resistors (220 Ω for each LED).

---

## Traffic Light Module (`traffic_light/`)

The core signal logic, written as a **non-blocking state machine** using `millis()` instead of `delay()`, so the Arduino can keep reading the button and sensors while the signals run.

### States

| State | Cars | Pedestrians | Leaves the state when |
|---|---|---|---|
| `CARS_GREEN` | Green | Red | A crossing was requested **and** at least 5 s have passed |
| `CARS_YELLOW` | Yellow | Red | 2 s have passed |
| `CARS_RED` | Red | Red | Immediately (a road-clear check will be added here) |
| `PEOPLE_GREEN` | Red | Green | 8 s have passed, then the request is cleared |

### Timing

| Constant | Value | Meaning |
|---|---|---|
| `MIN_GREEN_TIME` | 5000 ms | Minimum time cars keep green after the system starts a cycle |
| `YELLOW_TIME` | 2000 ms | Yellow phase for cars |
| `PED_WALK_TIME` | 8000 ms | Time pedestrians have to cross |

### Pin Map (Arduino Uno)

| Signal | Pin |
|---|---|
| `CAR_RED` | D8 |
| `CAR_YELLOW` | D9 |
| `CAR_GREEN` | D10 |
| `PED_RED` | D11 |
| `PED_GREEN` | D12 |

Each LED is wired as: `Arduino pin → 220 Ω resistor → LED anode (A)`, and `LED cathode (K) → GND`.

### Integration Points for Other Modules

| Name | Used by | Description |
|---|---|---|
| `requestCrossing()` | Button module | Call it when the pedestrian presses the button. Sets `crossingRequested = true`. |
| `roadClear` (planned `bool`) | Ultrasonic module | `CARS_RED` should move to `PEOPLE_GREEN` only when this is `true`. |
| `PED_WALK_TIME - (millis() - stateStart)` | Buzzer / OLED | Remaining crossing time, for the countdown and beep speed. |

### Verified in Simulation

Tested on BenchTwin with the pin timeline: the cycle runs in the correct order (cars green → yellow → red with pedestrians green → back), and the pin states match the table above.

---

## Running the Simulation on BenchTwin

1. Open [benchtwin.com](https://benchtwin.com/) and start a new bench (or open the **Traffic light** example project).
2. Add an Arduino Uno, 5 LEDs, and 5 resistors, and wire them using the pin map above.
3. Open the **Code** step and paste the sketch from `traffic_light/traffic_light.ino`.
4. Press **Run** and watch the LEDs and the **Pins** timeline.
5. Until the button module is connected, call `requestCrossing()` manually (for example, add a temporary line in `loop()` that calls it after 6 s).

The BenchTwin project file is in `benchtwin/` and can be opened from **File → Share / Import**.

## Repository Structure

```
SafeStep/
├── traffic_light/
│   └── traffic_light.ino
├── benchtwin/
│   └── SafeStep.btw
├── images/
│   └── (wiring diagrams and screenshots)
└── README.md
```

## Team Workflow

Each member works on their own branch and merges through a Pull Request.

```bash
git checkout -b <your-branch>
git add .
git commit -m "Describe what you changed"
git push -u origin <your-branch>
```

| Part | Branch |
|---|---|
| Traffic light | `traffic-light` |
| Button + obstacle detection | _to be assigned_ |
| OLED + light sensor | _to be assigned_ |

Run `git pull` before starting new work to avoid conflicts.

## Project Status

- [x] Traffic light state machine (cars + pedestrians)
- [x] Wiring and simulation of the LEDs on BenchTwin
- [ ] Push button (`requestCrossing()`)
- [ ] Ultrasonic obstacle detection (`roadClear`)
- [ ] Buzzer audio guidance
- [ ] Light sensor and crossing light
- [ ] OLED display
- [ ] 3D road model (zebra crossing, poles, sensor and display mounts)
- [ ] Full integration and testing

## Future Improvements

- Pedestrian counter
- Logging the number of users
- Linking several crossings together

## Team

| Name | Responsibility |
|---|---|
| Mohaned Mohamed | Traffic light |
| _Add name_ | _Add role_ |
| _Add name_ | _Add role_ |
