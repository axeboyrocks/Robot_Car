/*

Aug 19th, 2025
By: Daman Chauhan

Arduino Drift Car – Sliding Like a Racer

Why drive straight when you can drift?

This project takes a standard Arduino robot car and gives it racing-game style drifting. By controlling each wheel with PWM signals, the car doesn’t just move forward — it difts!~

Custom drift mode makes the rear wheels spin harder, forcing the car into a slide.

Simple commands (driftLeft() / driftRight()) let you pick the drift direction.

Tweakable settings control speed and drift angle for different effects.

Built on top of the SoftPWM library for smooth and precise motor control.

It’s part robotics, part math, part fun — and the end result is a little robot that doesn’t just move, it drifts with style.

Hold a constant forward vector + rotation for continuous drift
*/

#include <Arduino.h>
#include <SoftPWM.h>

/*
 *  [0]--|||--[1]
 *   |         |
 *   |         |
 *   |         |
 *   |         |
 *  [3]-------[2]
 */
#define MOTOR_PINS       (uint8_t[8]){3, 4, 5, 6, A3, A2, A1, A0}
#define MOTOR_DIRECTIONS (uint8_t[4]){1, 0, 0, 1}

// If your wheels “tick” or stall at low duty, bump this up (28→32/36/40)
#define MOTOR_POWER_MIN 32

int8_t power = 80;   // 0–100 overall drive power
int8_t driftRot = 45; // + for right drift, - for left drift (0–90 works well)

void carBegin();
void carSetMotors(int8_t p0, int8_t p1, int8_t p2, int8_t p3);
void carMove(int16_t angle, int8_t power, int8_t rot, bool drift);

// ---- Optional convenience helpers ----
inline void driftRight(int8_t p=80, int8_t rot=45) { carMove(0, p,  rot, true); } // forward + rotate right
inline void driftLeft (int8_t p=80, int8_t rot=45) { carMove(0, p, -rot, true); } // forward + rotate left

void setup() {
  Serial.begin(115200);
  Serial.println("Zeus Car - drift only");
  SoftPWMBegin();
  carBegin();
}

void loop() {
  // DRIFT ONLY — pick one:
  // 1) Constant right drift:
  driftRight(power, driftRot);

  // 2) Or constant left drift:
  // driftLeft(power, driftRot);

  // 3) Or alternate smoothly every 2 seconds:
  // static uint32_t t0 = millis();
  // if ((millis() - t0) < 2000) driftRight(power, driftRot);
  // else if ((millis() - t0) < 4000) driftLeft(power, driftRot);
  // else t0 = millis();

  delay(20); // short delay to avoid hammering PWM, keeps motion smooth
}

void carBegin() {
  for (uint8_t i = 0; i < 8; i++) {
    SoftPWMSet(MOTOR_PINS[i], 0);
    SoftPWMSetFadeTime(MOTOR_PINS[i], 100, 100);
  }
}

void carSetMotors(int8_t power0, int8_t power1, int8_t power2, int8_t power3) {
  bool dir[4];
  int8_t power[4] = {power0, power1, power2, power3};
  int8_t newPower[4];

  for (uint8_t i = 0; i < 4; i++) {
    dir[i] = power[i] > 0;
    if (MOTOR_DIRECTIONS[i]) dir[i] = !dir[i];

    if (power[i] == 0) newPower[i] = 0;
    else               newPower[i] = map(abs(power[i]), 0, 100, MOTOR_POWER_MIN, 255);

    SoftPWMSet(MOTOR_PINS[i*2],     dir[i] ? newPower[i] : 0);
    SoftPWMSet(MOTOR_PINS[i*2 + 1], dir[i] ? 0 : newPower[i]);
  }
}

/**
  * angle:  move direction in degrees (0=forward after the +90 shift below)
  * power:  0..100
  * rot:    rotation amount (-90..+90 is a good range)
  * drift:  true = drift math, false = normal holonomic math
  */
void carMove(int16_t angle, int8_t power, int8_t rot, bool drift) {
  int8_t p0, p1, p2, p3;
  float speed;

  // Make forward = 0°
  angle += 90;
  float rad = angle * PI / 180.0f;

  // Keep full speed even while rotating so drift doesn’t “slow/jerk”
  speed = 1.0f;

  // Normalize so components don’t exceed range
  power /= sqrt(2.0f);

  if (drift) {
    // “Drift” mode: more rotation on rear wheels for a slide effect
    p0 = (power * sin(rad) - power * cos(rad)) * speed;
    p1 = (power * sin(rad) + power * cos(rad)) * speed;
    p2 = (power * sin(rad) - power * cos(rad)) * speed + rot * speed * 2.0f;
    p3 = (power * sin(rad) + power * cos(rad)) * speed - rot * speed * 2.0f;
  } else {
    // Normal mecanum kinematics
    p0 = (power * sin(rad) - power * cos(rad)) * speed - rot * speed;
    p1 = (power * sin(rad) + power * cos(rad)) * speed + rot * speed;
    p2 = (power * sin(rad) - power * cos(rad)) * speed + rot * speed;
    p3 = (power * sin(rad) + power * cos(rad)) * speed - rot * speed;
  }

  // Clamp just in case (avoid >100 due to math)
  p0 = constrain(p0, -100, 100);
  p1 = constrain(p1, -100, 100);
  p2 = constrain(p2, -100, 100);
  p3 = constrain(p3, -100, 100);

  carSetMotors(p0, p1, p2, p3);
}
