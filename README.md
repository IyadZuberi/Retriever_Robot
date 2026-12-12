<h1 align="center">Retriever</h1>

<p align="center">
  <b>An autonomous search-and-retrieve robot: it finds a small wooden cylinder, picks it up and brings it home with no human input.</b>
</p>

<p align="center">
  <img alt="Arduino C" src="https://img.shields.io/badge/firmware-Arduino%20C-00979D?logo=arduino&logoColor=white">
  <img alt="MegaPi" src="https://img.shields.io/badge/controller-Makeblock%20MegaPi-orange">
  <img alt="Fusion 360" src="https://img.shields.io/badge/CAD-Fusion%20360-blue">
  <img alt="Licence MIT" src="https://img.shields.io/badge/licence-MIT-green">
</p>

<p align="center">
  <img src="media/images/cover.png" width="800" alt="Retriever robot CAD model">
</p>

---

## Table of contents
- [What it does](#what-it-does)
- [The challenge](#the-challenge)
- [Design drawings](#design-drawings)
- [How the robot works](#how-the-robot-works)
- [Architecture](#architecture)
- [Hardware](#hardware)
- [Getting started](#getting-started)
- [Project structure](#project-structure)
- [Tech stack](#tech-stack)
- [Known limitations](#known-limitations)
- [Roadmap](#roadmap)
- [Credits](#credits)
- [Licence](#licence)

---

## What it does

An autonomous robot built from a Makeblock Ultimate 2.0 kit (MegaPi controller). It searches a 1 m x 1 m area for a small wooden cylinder, picks it up, brings it back to its starting corner and drops it, with no human input after the start.

This was a first-year university engineering design challenge, built by a team of four. My own contribution was the robot design (Fusion 360 model and drawings in [`media/images`](media/images)) and the programming. The program is written in Arduino C.

## The challenge
- Start just outside one corner of a 1 m x 1 m square marked with tape.
- A wooden cylinder (about 70 mm long, 15 mm diameter, standing on end) is placed at a random spot after the robot is set down.
- The robot must find the cylinder, collect it, return to the start point, stop, then drop it, all autonomously.
- Build only with parts from the Makeblock Ultimate 2.0 kit.

## Design drawings

| Dimensioned drawing | Parts-used drawing | Kit parts list |
|---|---|---|
| ![Design 1](media/images/design_1.jpg) | ![Design 2](media/images/design_2.jpg) | ![Parts used](media/images/parts_used.png) |

## How the robot works
| Step | What the robot does |
|---|---|
| 1. Scan | Spins on the spot in 6-degree steps. At each step it takes an ultrasonic reading and remembers the shortest valid distance (4-140 cm). |
| 2. Aim | Turns to that bearing by the shorter way round. |
| 3. Centre | Sweeps +/-10 degrees in 2-degree steps and aims at the middle of the echo. |
| 4. Approach | Drives in shrinking steps, re-measuring each time, until the object is one gripper-length ahead of the sensor. |
| 5. Grab | Closes the gripper (servo) and raises the arm. |
| 6. Return | Reverses the same encoder distance, then undoes the net turn, so it ends where it started. |
| 7. Drop | Lowers the arm and opens the gripper. |

Distances and angles come from the motor encoders (not timers). The two drive sides are kept in step with a simple proportional correction. Each move has a stall and a timeout guard, so a stuck wheel stops the run instead of driving blind.

## Architecture

```mermaid
flowchart LR
  subgraph Sense
    U["Me Ultrasonic sensor<br/>3 to 400 cm"]
    EN["Motor encoders<br/>distance and angle"]
  end
  subgraph Brain["MegaPi (ATmega2560), retriever.ino"]
    SCAN["Scan<br/>6 degree steps,<br/>shortest valid echo"] --> AIM["Aim and centre"] --> APP["Approach<br/>shrinking steps"] --> GRAB["Grab"] --> RET["Return<br/>undo distance and turn"] --> DROP["Drop"]
  end
  subgraph Act
    DR["2 drive motors<br/>P-correction keeps sides in step"]
    ARM["Arm motor"]
    GR["Gripper servo"]
  end
  U --> SCAN
  U --> APP
  EN --> DR
  Brain --> DR
  Brain --> ARM
  Brain --> GR
```

Each move has a stall and a timeout guard, so a stuck wheel stops the run instead of driving blind. Settings live in `config.h`; values marked `CALIBRATE` must be measured for your robot.

## Hardware
Controller: Makeblock MegaPi (ATmega2560). Sensing: Me Ultrasonic Sensor (3 cm to 400 cm). Actuation: 25 mm 9 V encoder DC motors (two 185 RPM for driving, one 86 RPM for the arm) and a servo that opens and closes the Makeblock Robot Gripper. Power: the kit's 7.2 V rechargeable pack.

The full parts list is in [hardware/parts.md](hardware/parts.md).

## Getting started
1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and the [Makeblock-Libraries](https://github.com/Makeblock-official/Makeblock-Libraries) (Sketch > Include Library > Add .ZIP Library).
2. Open `firmware/retriever/retriever.ino` and select **Tools > Board > Arduino Mega or Mega 2560**.
3. Edit `firmware/retriever/config.h` to match your robot.
4. Set `TEST_MODE` to `1`, upload, and follow [docs/calibration.md](docs/calibration.md) to measure the `CALIBRATE` values.
5. Set `TEST_MODE` back to `0`, upload, put the robot at a corner of the arena, then place the cylinder after the 3 second start delay.

Command-line build (optional): `arduino-cli compile -b arduino:avr:mega firmware/retriever`

## Project structure
```
firmware/retriever/   Arduino sketch (retriever.ino) and settings (config.h)
docs/                 design notes and calibration guide
hardware/             parts list
media/                cover image, design drawings, kit parts list
```

## Design notes
See [docs/design.md](docs/design.md) for the mechanical layout, what we learned about the sensor and drive, and the limits of the approach.

## Build
The sketch builds for the Arduino Mega 2560 against the official Makeblock library. It is written in plain Arduino C: functions, variables and `#define` settings in `config.h`. Calibrate the values marked `CALIBRATE` for your robot first (see [docs/calibration.md](docs/calibration.md)).

## Known limitations
- A 15 mm cylinder gives a weak ultrasonic echo, and the sensor has a wide beam, so the search is the weakest part.
- The robot keeps no map. It trusts its encoders, so wheel slip causes drift.
- It does one run, then stops.

## Tech stack

| Layer | Choice |
|---|---|
| Firmware | Arduino C (`retriever.ino`, `config.h`), Arduino Mega 2560 target |
| Controller | Makeblock MegaPi (ATmega2560) |
| Sensing and actuation | Ultrasonic sensor, encoder DC motors, servo gripper |
| Library | Makeblock-Libraries (not included here) |
| CAD | Fusion 360 |

## Roadmap

- [x] Scan, aim, approach, grab, return and drop, driven by encoders
- [x] Stall and timeout guards on every move
- [x] Calibration guide and settings in one `config.h`
- [ ] Better search: the wide ultrasonic beam and weak echo from a 15 mm cylinder are the weakest part
- [ ] Reduce drift from wheel slip (no map is kept today)
- [ ] Add a demo video to `media/video`

## Credits
Built on the Makeblock Ultimate 2.0 kit and the Makeblock-Libraries (MIT licensed, not included here). Team project of four; robot design and programming by [@IyadZuberi](https://github.com/IyadZuberi).

## Licence
MIT. See [LICENSE](LICENSE).
