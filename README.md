# PID Line-Following Robot

**Five-sensor IR array, auto-calibration, weighted line position and a 500 Hz PID loop driving an L298N H-bridge.**

[![Compile firmware](https://github.com/GSKverse/ece-06-pid-line-follower-robot/actions/workflows/compile.yml/badge.svg)](https://github.com/GSKverse/ece-06-pid-line-follower-robot/actions/workflows/compile.yml) ![ECE](https://img.shields.io/badge/ECE-project-0f766e) ![Arduino](https://img.shields.io/badge/-Arduino-00979D) ![C++](https://img.shields.io/badge/-C%2B%2B-00599C) ![PID](https://img.shields.io/badge/-PID-7c3aed) ![L298N](https://img.shields.io/badge/-L298N-6b7280) ![License: MIT](https://img.shields.io/badge/license-MIT-green)

![System architecture](docs/architecture.svg)

## Overview

A competition-style line follower. Instead of bang-bang "left sensor sees black → turn left", it
computes a **continuous line position** (−2000…+2000) from five calibrated analogue IR sensors and
steers with a **PID controller** at 500 Hz. That gives smooth, fast tracking through curves. The robot
calibrates itself at start-up and recovers if it overshoots the line.

### Key features

- Self-calibration: spins 3 s to learn each sensor's min/max
- Weighted-average line position
- PID steering at 500 Hz with integral anti-windup
- Differential drive via L298N (PWM + direction)
- Lost-line recovery toward the last seen side
- 50 ms CSV telemetry for PID tuning

## Signals

![Animated signal view](docs/signals.svg)

## How it works

Each sensor *i* is normalised to 0–1000 and weighted by its position (−2000, −1000, 0, +1000, +2000):

$$x = \frac{\sum_i v_i\,w_i}{\sum_i v_i}$$

The controller drives the error *e = x* to zero:

$$u = K_p\,e + K_i \sum e + K_d\,(e_k - e_{k-1}), \qquad PWM_{L,R} = base \pm u$$

**Tuning order:** raise Kp until it oscillates, add Kd to damp the oscillation, then add a very small
Ki only if the robot rides consistently off-centre. The integral is clamped to prevent windup.

## Hardware

### Bill of materials

| Qty | Component | Purpose |
|---|---|---|
| 1 | Arduino Uno | Controller |
| 1 | 5-channel TCRT5000 IR array | Line sensing |
| 1 | L298N dual H-bridge | Motor driver |
| 2 | N20 / TT gear motors + wheels | Drive |
| 1 | 2S Li-ion pack (7.4 V) | Power |
| 1 | Push button | Start |

### Wiring

![Wiring diagram](docs/wiring.svg)

<details><summary>Pin map</summary>

| Arduino pin | Module | Module pin |
|---|---|---|
| `5V` | IR array | VCC |
| `GND` | IR array | GND |
| `A0` | IR array | S1 |
| `A1` | IR array | S2 |
| `A2` | IR array | S3 |
| `A3` | IR array | S4 |
| `A4` | IR array | S5 |
| `D5` | L298N | ENA |
| `D7` | L298N | IN1 |
| `D8` | L298N | IN2 |
| `D6` | L298N | ENB |
| `D9` | L298N | IN3 |
| `D10` | L298N | IN4 |
| `GND` | L298N | GND |
| `D2` | Start button | Pin A |
| `GND` | Start button | Pin B |

</details>

## Firmware


| Sketch | Target | Build size (avr-gcc -Os) |
|---|---|---|
| [`firmware/line_follower/line_follower.ino`](firmware/line_follower/line_follower.ino) | Arduino Uno (ATmega328P) | flash 6696 B (21%), RAM 254 B (12%) |

**Build**

```bash
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:uno firmware/line_follower
```

Every push is compiled automatically by GitHub Actions ([`compile.yml`](.github/workflows/compile.yml)).

### Serial output (115200 baud)

```text
time_ms,position,correction,left,right
4050,420,38.6,188,112
4100,-130,-21.9,128,172
```

## Verification plan

| Test | Method | Pass criterion |
|---|---|---|
| Calibration | Spin over line, print min/max | Every sensor range > 300 counts |
| Straight line | 2 m straight track | No visible oscillation |
| 90° curve | Tight curve at base speed | Stays on line; recovery < 0.5 s if lost |

## Roadmap

- [ ] Encoder feedback for speed control
- [ ] Bluetooth live PID tuning

## Repository layout

```text
.github/workflows/compile.yml
.gitignore
LICENSE
README.md
docs/architecture.svg
docs/signals.svg
docs/wiring.svg
firmware/line_follower/line_follower.ino
```

---

**ECE-06 · Electronics & Communication** — ⬅️ Previous: [Automatic Street Light Controller](https://github.com/GSKverse/ece-05-automatic-street-light) · 🏠 [All projects](https://github.com/GSKverse) · Next: [Bluetooth Home Automation Controller](https://github.com/GSKverse/ece-07-bluetooth-home-automation) ➡️


<sub>© 2026 Gudipudi Sravan Kumar · MIT License</sub>
