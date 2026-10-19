/*
  Retriever robot - Makeblock Ultimate 2.0 / MegaPi

  Challenge: start just outside one corner of a 1 m x 1 m taped area. A wooden
  cylinder (about 70 mm long, 15 mm diameter, standing on end) is placed at a
  random spot after the robot is set down. The robot must find it, pick it up,
  bring it back to the start point, stop, then drop it - all autonomously.

  Method (encoder-based, no external navigation):
    SCAN     spin 360 degrees in small steps, ultrasonic reading at each step
    AIM      turn to the bearing with the shortest valid distance
    CENTRE   fine sweep around that bearing, aim at the middle of the echo
    APPROACH drive in shrinking steps, re-measuring until the object is at the gripper
    GRAB     close the gripper servo, raise the arm
    RETURN   reverse the distance travelled, undo the net turn
    DROP     lower the arm, open the gripper

  Actuators: two encoder DC motors drive the robot, one encoder DC motor lifts the
  arm, one servo opens and closes the gripper. The motors are driven with the same
  calls as Makeblock's official MegaPi firmware (setMotorPwm and pulse counting
  through attachInterrupt); the servo uses the Servo class bundled with the Makeblock library (as in the Makeblock firmware).

  Language: Arduino C (the kit guide calls it "Arduino Programming (C Language)").
  Library: Makeblock-Libraries (MeMegaPi.h). Board: Arduino Mega or Mega 2560.
  Settings live in config.h.
*/

#include <MeMegaPi.h>
#include "config.h"

#define REFINE_POINTS (((2 * REFINE_HALF_DEG) / REFINE_STEP_DEG) + 1)

MeEncoderOnBoard enc[4];              /* index 0..3 = SLOT1..SLOT4 */
MeUltrasonicSensor ultra(ULTRA_PORT);
Servo gripServo;

/* Net rotation since the start, in encoder counts (left turn positive). Used to restore the start heading. */
long netTurnCounts = 0;

/* ---------- Encoder interrupts (same pattern as the Makeblock MegaPi firmware) ---------- */
void countPulse(int i) {
  if (digitalRead(enc[i].getPortB()) == 0) enc[i].pulsePosMinus();
  else enc[i].pulsePosPlus();
}
void isr0() { countPulse(0); }
void isr1() { countPulse(1); }
void isr2() { countPulse(2); }
void isr3() { countPulse(3); }
void (*isrTable[4])() = { isr0, isr1, isr2, isr3 };

long absLong(long v) {
  return (v < 0) ? -v : v;
}

/* ---------- Drive helpers ---------- */
void setDrive(int left, int right) {
  enc[LEFT_MOTOR].setMotorPwm(LEFT_SIGN * left);
  enc[RIGHT_MOTOR].setMotorPwm(RIGHT_SIGN * right);
}

void stopDrive() {
  setDrive(0, 0);
}

/* Run both sides until the average encoder count reaches `target`.
   dirL and dirR are +1 (forward) or -1 (backward) for each side.
   Returns the counts actually travelled. */
long runCounts(long target, int dirL, int dirR, int basePwm) {
  unsigned long t0, lastMove, now;
  long lastAvg = 0, a, b, avg, left;
  int pwm, corr;

  if (target <= 0) return 0;
  enc[LEFT_MOTOR].setPulsePos(0);
  enc[RIGHT_MOTOR].setPulsePos(0);
  t0 = millis();
  lastMove = t0;
  while (1) {
    a = absLong(enc[LEFT_MOTOR].getPulsePos());
    b = absLong(enc[RIGHT_MOTOR].getPulsePos());
    avg = (a + b) / 2;
    if (avg >= target) break;
    now = millis();
    if (avg != lastAvg) { lastAvg = avg; lastMove = now; }
    if (now - lastMove > STALL_MS || now - t0 > MOVE_TIMEOUT_MS) break;  /* stuck or motor unplugged */

    left = target - avg;
    pwm = basePwm;
    if (left < RAMP_COUNTS) pwm = max((long)MIN_PWM, (long)basePwm * left / RAMP_COUNTS);
    corr = constrain((int)(STRAIGHT_KP * (a - b)), -30, 30);
    setDrive(dirL * constrain(pwm - corr, 0, 255), dirR * constrain(pwm + corr, 0, 255));
  }
  stopDrive();
  delay(SETTLE_MS);
  return (absLong(enc[LEFT_MOTOR].getPulsePos()) + absLong(enc[RIGHT_MOTOR].getPulsePos())) / 2;
}

/* Drive straight; returns the counts actually travelled. */
long driveCounts(long counts, bool forward) {
  int d = forward ? 1 : -1;
  return runCounts(counts, d, d, DRIVE_PWM);
}

/* Turn on the spot. Positive degrees = left (counter-clockwise), negative = right. */
void turnDeg(int degrees) {
  long target, done;
  if (degrees == 0) return;
  target = (long)(abs(degrees) * COUNTS_PER_DEG);
  if (degrees > 0) {
    done = runCounts(target, -1, +1, TURN_PWM);
    netTurnCounts += done;
  } else {
    done = runCounts(target, +1, -1, TURN_PWM);
    netTurnCounts -= done;
  }
}

/* ---------- Ultrasonic ---------- */
/* Average of the valid readings, or -1 if none were inside the valid range. */
float readDistanceCm() {
  float sum = 0, d;
  int n = 0, i;
  for (i = 0; i < SAMPLES; i++) {
    d = ultra.distanceCm(MAX_VALID_CM + 10);
    if (d >= MIN_VALID_CM && d <= MAX_VALID_CM) { sum += d; n++; }
    delay(40);                        /* let the echo die away between pings */
  }
  return (n == 0) ? -1.0f : sum / n;
}

/* ---------- Arm and gripper ---------- */
/* Raise or lower the arm by counting encoder pulses. Assumes the arm starts fully lowered. */
void moveArm(bool up) {
  unsigned long t0 = millis();
  enc[ARM_MOTOR].setPulsePos(0);
  enc[ARM_MOTOR].setMotorPwm(ARM_SIGN * (up ? ARM_PWM : -ARM_PWM));
  while (absLong(enc[ARM_MOTOR].getPulsePos()) < ARM_TRAVEL_COUNTS && millis() - t0 < ARM_TIMEOUT_MS) { }
  /* light holding torque while the arm is up, motor off when it is down */
  enc[ARM_MOTOR].setMotorPwm(up ? ARM_SIGN * ARM_HOLD_PWM : 0);
  delay(SETTLE_MS);
}

void closeGripper() {
  gripServo.write(GRIP_CLOSE_DEG);
  delay(GRIP_SETTLE_MS);
}

void openGripper() {
  gripServo.write(GRIP_OPEN_DEG);
  delay(GRIP_SETTLE_MS);
}

/* ---------- Mission steps ---------- */
/* Spin one full turn; return the bearing (degrees left of the start heading) and distance of the nearest echo. */
bool scanForObject(int *bearingDeg, float *distCm) {
  float best = 9999, d;
  int bestAngle = -1, a;
  for (a = 0; a < 360; a += SCAN_STEP_DEG) {
    d = readDistanceCm();
    if (d > 0 && d < best) { best = d; bestAngle = a; }
    turnDeg(SCAN_STEP_DEG);
  }
  netTurnCounts -= (long)(360.0f * COUNTS_PER_DEG);   /* one full turn puts us back on the start heading */
  if (bestAngle < 0) return false;
  *bearingDeg = bestAngle;
  *distCm = best;
  return true;
}

/* Aim at the middle of the echo: sweep +/- REFINE_HALF_DEG, average the bearings that read near the minimum. */
void centreOnObject() {
  float dist[REFINE_POINTS];
  float minD = 9999, sumAngle = 0;
  int k, cnt = 0, targetOffset;

  turnDeg(-REFINE_HALF_DEG);
  for (k = 0; k < REFINE_POINTS; k++) {
    dist[k] = readDistanceCm();
    if (dist[k] > 0 && dist[k] < minD) minD = dist[k];
    if (k < REFINE_POINTS - 1) turnDeg(REFINE_STEP_DEG);
  }
  if (minD > 9000) { turnDeg(-REFINE_HALF_DEG); return; }   /* lost it; go back to the original bearing */
  for (k = 0; k < REFINE_POINTS; k++) {
    if (dist[k] > 0 && dist[k] <= minD + SAME_OBJECT_CM) { sumAngle += k * REFINE_STEP_DEG; cnt++; }
  }
  targetOffset = (int)(sumAngle / cnt);                      /* degrees from the start of the sweep */
  turnDeg(targetOffset - 2 * REFINE_HALF_DEG);               /* we are at the end of the sweep now */
}

/* Drive toward the object in shrinking steps until it sits at the gripper. Returns counts travelled. */
long approachObject() {
  long travelled = 0;
  int misses = 0, i;
  float d, remaining, step;
  for (i = 0; i < APPROACH_MAX_STEPS; i++) {
    d = readDistanceCm();
    if (d < 0) { misses++; if (misses >= 2) break; continue; }
    remaining = d - GRIP_OFFSET_CM;
    if (remaining <= STOP_TOL_CM) break;
    step = (remaining > NEAR_CM) ? remaining * APPROACH_FRACTION : remaining;
    travelled += driveCounts((long)(step * COUNTS_PER_CM), true);
  }
  return travelled;
}

void runMission() {
  int bearing = 0;
  float dist = 0;
  long travelled, undo;

  openGripper();
  netTurnCounts = 0;

  Serial.println(F("SCAN"));
  if (!scanForObject(&bearing, &dist)) {
    Serial.println(F("No object found"));
    return;
  }
  Serial.print(F("Nearest echo: ")); Serial.print(bearing);
  Serial.print(F(" deg, ")); Serial.print(dist); Serial.println(F(" cm"));

  Serial.println(F("AIM"));
  if (bearing <= 180) turnDeg(bearing); else turnDeg(bearing - 360);   /* shorter way round */
  centreOnObject();

  Serial.println(F("APPROACH"));
  travelled = approachObject();
  if (travelled == 0) { Serial.println(F("Object not reached")); return; }

  Serial.println(F("GRAB"));
  closeGripper();
  moveArm(true);

  Serial.println(F("RETURN"));
  driveCounts(travelled, false);                               /* retrace the path */
  undo = netTurnCounts;                                        /* restore the start heading */
  if (undo > 0) runCounts(undo, +1, -1, TURN_PWM);             /* was turned left, turn right */
  else if (undo < 0) runCounts(-undo, -1, +1, TURN_PWM);       /* was turned right, turn left */
  netTurnCounts = 0;

  Serial.println(F("DROP"));
  moveArm(false);
  openGripper();
  Serial.println(F("Done"));
}

/* ---------- Test menu (TEST_MODE 1) ---------- */
void printMenu() {
  Serial.println(F("--- Retriever test menu ---"));
  Serial.println(F("f/b  drive 2000 counts forward/back, prints counts (calibrates COUNTS_PER_CM)"));
  Serial.println(F("l/r  turn 2000 counts left/right (calibrates COUNTS_PER_DEG)"));
  Serial.println(F("u/d  arm up/down"));
  Serial.println(F("c/o  gripper close/open"));
  Serial.println(F("s    print distance"));
  Serial.println(F("m    run the mission"));
}

void runTestMenu() {
  char c;
  long done;
  if (!Serial.available()) return;
  c = Serial.read();
  switch (c) {
    case 'f': done = driveCounts(2000, true);  Serial.print(F("counts ")); Serial.println(done); break;
    case 'b': done = driveCounts(2000, false); Serial.print(F("counts ")); Serial.println(done); break;
    case 'l': done = runCounts(2000, -1, +1, TURN_PWM); Serial.print(F("counts ")); Serial.println(done); break;
    case 'r': done = runCounts(2000, +1, -1, TURN_PWM); Serial.print(F("counts ")); Serial.println(done); break;
    case 'u': moveArm(true); break;
    case 'd': moveArm(false); break;
    case 'c': closeGripper(); break;
    case 'o': openGripper(); break;
    case 's': Serial.print(F("cm ")); Serial.println(readDistanceCm()); break;
    case 'm': runMission(); break;
    default: printMenu(); break;
  }
}

void setup() {
  int i;
  Serial.begin(115200);
  for (i = 0; i < 4; i++) {
    enc[i].reset(i + 1);
    attachInterrupt(enc[i].getIntNum(), isrTable[i], RISING);
  }
  /* 970 Hz PWM on the timers the motor drivers use (as in the Makeblock MegaPi firmware) */
  TCCR1A = _BV(WGM10); TCCR1B = _BV(CS11) | _BV(CS10) | _BV(WGM12);
  TCCR2A = _BV(WGM21) | _BV(WGM20); TCCR2B = _BV(CS22);
  TCCR3A = _BV(WGM30); TCCR3B = _BV(CS31) | _BV(CS30) | _BV(WGM32);
  TCCR4A = _BV(WGM40); TCCR4B = _BV(CS41) | _BV(CS40) | _BV(WGM42);

  for (i = 0; i < 4; i++) enc[i].setMotorPwm(0);
  gripServo.attach(GRIP_SERVO_PIN);
  gripServo.write(GRIP_OPEN_DEG);

#if TEST_MODE
  printMenu();
#else
  delay(START_DELAY_MS);
  runMission();
#endif
}

void loop() {
#if TEST_MODE
  runTestMenu();
#endif
}
