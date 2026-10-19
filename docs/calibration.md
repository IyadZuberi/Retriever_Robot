# Calibration

Set `TEST_MODE` to `1` in `firmware/retriever/config.h`, upload, open the serial monitor at **115200 baud** and type a letter (any other key shows the menu). Put the robot on the same kind of floor you will run on, with a fully charged battery.

| Key | Action |
|---|---|
| `f` / `b` | Drive 2000 encoder counts forward / backward and print the counts reached |
| `l` / `r` | Turn left / right on the spot for 2000 counts |
| `u` / `d` | Arm up / down |
| `c` / `o` | Gripper close / open |
| `s` | Print the ultrasonic distance in cm |
| `m` | Run the whole mission |

## 1. Motor directions (`LEFT_SIGN`, `RIGHT_SIGN`, `ARM_SIGN`)
Lift the robot's drive off the floor. Press `f`: both sides must turn forward. If one turns backward, flip its sign in `config.h`. Press `u`: the arm must rise. Flip the signs until all three are right. If the left and right motors are swapped, swap `LEFT_MOTOR` and `RIGHT_MOTOR`.

## 2. Encoder counts per cm (`COUNTS_PER_CM`)
1. Put the robot on a ruler line, press `f`.
2. Measure how far it moved, in cm.
3. `COUNTS_PER_CM = counts printed / distance in cm`.
4. Repeat 3 times and average. Check `b` gives the same value.

## 3. Encoder counts per degree (`COUNTS_PER_DEG`)
1. Mark the robot's heading with tape, press `l`.
2. Measure the angle turned (a printed protractor under the robot works).
3. `COUNTS_PER_DEG = counts printed / angle turned in degrees`.
4. Check `r` agrees.

## 4. Arm travel (`ARM_TRAVEL_COUNTS`)
Start with the arm fully down. Press `u`, note where the arm stops lifting. Change `ARM_TRAVEL_COUNTS` until `u` lifts the object clear of the floor and `d` brings it back to the bottom without grinding. Always start a run with the arm down.

## 5. Gripper servo (`GRIP_OPEN_DEG`, `GRIP_CLOSE_DEG`, `GRIP_SETTLE_MS`)
Press `o`, then `c`. Change `GRIP_OPEN_DEG` until the jaws open wide enough to pass the 15 mm cylinder with room to spare, and `GRIP_CLOSE_DEG` until they close firmly on the standing cylinder without crushing it or stalling the servo. Set `GRIP_SETTLE_MS` to the time the servo needs to finish moving.

If the arm sags while carrying the cylinder, raise `ARM_HOLD_PWM` (for example to 30).

## 6. Sensor (`GRIP_OFFSET_CM`, range)
Press `s` with a flat card at 10, 30, 60 and 100 cm and compare to a ruler. Then measure the distance from the sensor face to the gripper jaws; that value is `GRIP_OFFSET_CM`. Test with the real cylinder standing on its end at 30 and 60 cm. If `s` does not see it, see [design.md](design.md#sensing-the-cylinder).

## 7. First full runs
