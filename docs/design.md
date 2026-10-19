# Design notes

## Requirements
| Requirement | Consequence |
|---|---|
| Find an object placed at random in 1 m x 1 m | Needs a search, not a fixed route. A 360 degree sweep from the corner covers every direction. |
| Object is 70 mm x 15 mm | Small and thin, so sensing it is the hard part. |
| Return to the start point | Dead reckoning with encoders: remember the distance driven and the net turn, then reverse them. |
| Drop it at the end | The arm and gripper are driven from the same controller as the drive. |
| Only Makeblock Ultimate 2.0 parts | One MegaPi, the kit's encoder motors, the Me Ultrasonic Sensor. |

## Mechanical design (CAD)
Shown in [`media/images/cover.png`](../media/images/cover.png), [`design_1.jpg`](../media/images/design_1.jpg) (dimensioned views) and [`design_2.jpg`](../media/images/design_2.jpg) (parts used).
- Four wheels with two 185 RPM drive motors. The motors are placed on opposite corners so the centre of rotation is the centre of the robot.
- The gripper and the ultrasonic sensor are at the front, so the robot looks at the object it is about to grab. The sensor sits below the arm, between the front wheels.
- The MegaPi sits in the middle of the frame and the battery holder is mounted on top at the back, to keep the weight central and the arm lift even.
- An 86 RPM motor lifts the arm through a gear train (8T and 56T plastic gears in the parts list).
- A servo opens and closes the gripper. The robot therefore has three encoder DC motors (two for driving, one for the arm) and one servo.
- The overall length in the dimensioned drawing is 317.65 mm.

## How the built robot differs from the model
The team's working robot differed from the drawn model in two ways, and both were driven by testing:
- **Tracks instead of four wheels.** On wheels, the robot turned too slowly and often got stuck. Tracks let it turn like a tank, one side forward and the other back, which was faster and smoother.
- **Arm fixed straight onto the motor shaft** with a shaft collar, instead of through the gear train. That made the arm angle easy to control and removed the need to calculate the gear angle.

## Control design
- **Encoders, not timers.** Every move runs until the encoder count reaches a target.
- **Straight line.** The two sides are compared every cycle and the faster side is slowed a little (`STRAIGHT_KP`).
- **Ramp-down.** Motors slow in the last `RAMP_COUNTS` so the robot stops where intended.
- **Gripper.** The servo is positional, so the firmware only needs an open angle and a closed angle (`GRIP_OPEN_DEG`, `GRIP_CLOSE_DEG`); the servo holds the angle by itself.
- **Safety.** A move ends if the encoders stop changing for `STALL_MS` or the move exceeds `MOVE_TIMEOUT_MS`.
- **Shrinking approach.** Each approach step covers 60% of the remaining gap, then the robot measures again.
- **Return path.** The robot reverses the total encoder distance it drove, then undoes its net turn, which restores position and heading.
- **Battery.** The kit's 7.2 V pack feeds 9 V motors, so they run at about 70% of rated speed. Set the PWM values in `config.h` with that in mind.

## Sensing the cylinder
The ultrasonic sensor has a wide beam. On the built robot, the team found it could report the object before the robot was pointing at it, which made aiming unreliable. That is why this firmware does a second, finer sweep (**2 degree** steps over +/-10 degrees) and aims at the middle of the echo, rather than stopping at the first reading.
- The coarse search uses a **6 degree** step and averages **3 readings** per position.
- Readings below 4 cm and above 140 cm are ignored (the arena diagonal is about 141 cm).
- The gripper jaws sit about 9 cm ahead of the sensor face in the team's robot, which is the `GRIP_OFFSET_CM` default.

## Limits and next steps
- No map and no sense of the arena edge, so a wrong object can be chosen as the target.
- The kit's gyro could replace encoder-based turning for better heading.
- The kit's line follower could detect the tape boundary to reject out-of-area echoes.
- A start button and a loop would allow repeated trials.
