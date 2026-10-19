// config.h - every setting you may need to change for your own build.
// Values marked CALIBRATE are placeholders: measure them on your robot (see docs/calibration.md).
#ifndef CONFIG_H
#define CONFIG_H

// ---------- Run mode ----------
// 0 = run the full Retriever mission once after a start delay.
// 1 = test menu over the serial monitor (115200 baud) for calibrating and testing each part.
#define TEST_MODE 0
#define START_DELAY_MS 3000          // time to step away; the object is placed after the robot is set down

// ---------- Hardware map ----------
// MegaPi on-board motor slots are numbered SLOT1..SLOT4; array index = slot - 1. Set these to match your robot.
#define LEFT_MOTOR   0               // SLOT1, left drive motor (185 RPM)
#define RIGHT_MOTOR  1               // SLOT2, right drive motor (185 RPM)
#define ARM_MOTOR    2               // SLOT3, motor that lifts the arm (86 RPM)
#define ULTRA_PORT   PORT_6          // RJ25 port the ultrasonic sensor is plugged into (check your adapter label)
#define GRIP_SERVO_PIN A10           // signal pin of the gripper servo (A10 = MegaPi RJ25 PORT_7, first signal pin)

// +1 or -1 so that a positive PWM drives that side FORWARD. Motors face opposite ways, so one is usually -1.
#define LEFT_SIGN    (+1)
#define RIGHT_SIGN   (-1)
#define ARM_SIGN     (+1)            // +1: positive PWM raises the arm

// ---------- Drive ----------
#define DRIVE_PWM        150         // 0-255 cruising speed
#define TURN_PWM         110         // slower, so the sensor gets stable readings during the scan
#define MIN_PWM          60          // lowest PWM that still moves the robot (CALIBRATE)
#define RAMP_COUNTS      150L        // start slowing down this many encoder counts before the target
#define STRAIGHT_KP      0.4f        // keeps both sides at the same count (straight line)
#define SETTLE_MS        150         // pause after each move so the chassis stops rocking
#define STALL_MS         1200        // abort a move if the encoders do not change for this long
#define MOVE_TIMEOUT_MS  12000UL     // absolute limit for any single move

#define COUNTS_PER_CM    30.0f       // CALIBRATE: encoder counts per cm of travel (average of both sides)
#define COUNTS_PER_DEG   6.0f        // CALIBRATE: encoder counts per degree of turn on the spot (average of both sides)

// ---------- Search ----------
#define SCAN_STEP_DEG    6           // coarse sweep resolution
#define REFINE_HALF_DEG  10          // fine sweep covers +/- this many degrees around the best bearing
#define REFINE_STEP_DEG  2
#define SAMPLES          3           // ultrasonic readings averaged per position
#define MIN_VALID_CM     4           // sensor minimum is 3 cm; ignore closer readings
#define MAX_VALID_CM     140         // search area is 1 m x 1 m, so the farthest point is about 141 cm
#define SAME_OBJECT_CM   1.5f        // readings within this of the minimum count as "the object" when centring

// ---------- Approach and pick-up ----------
#define GRIP_OFFSET_CM   9.0f        // gripper jaws sit about this far ahead of the sensor face (measure on your robot)
#define STOP_TOL_CM      1.0f        // good enough when the gap is within this of GRIP_OFFSET_CM
#define APPROACH_FRACTION 0.6f       // each approach step covers this fraction of the remaining distance
#define APPROACH_MAX_STEPS 8
#define NEAR_CM          15.0f       // closer than this, take the whole remaining distance in one step

// ---------- Arm (DC motor with encoder) ----------
#define ARM_PWM          120
#define ARM_TRAVEL_COUNTS 900L       // CALIBRATE: encoder counts from fully lowered to fully raised
#define ARM_TIMEOUT_MS   4000UL
#define ARM_HOLD_PWM     0           // raise (for example to 30) if the arm sags while carrying the object

// ---------- Gripper (positional servo, angles in degrees 0-180) ----------
#define GRIP_OPEN_DEG    30          // CALIBRATE: servo angle with the jaws open
#define GRIP_CLOSE_DEG   110         // CALIBRATE: servo angle with the jaws closed on the cylinder
#define GRIP_SETTLE_MS   600UL       // CALIBRATE: time for the servo to finish moving

#endif
