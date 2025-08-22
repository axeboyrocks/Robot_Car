/*
Aug 21stth, 2025
By: Daman Chauhan

Arduino Omni Car — Line Tracking with SunFounder 8‑way Grayscale

Why wander when you can lock onto a line?

This sketch uses the SunFounder omni grayscale (8 sensors) to follow a track.
Instead of “point car where line goes,” we keep a *fixed heading* and slide/rotate
field‑centric — so movement feels smooth and intentional.

What it does (plain English):
- Reads the grayscale array and converts it into:
  • a coarse heading angle (-45, 0, 45, 90) that points along the line
  • a small lateral “offset” telling us if we’re left/right of center (-1, 0, 1)
- Keeps the car’s current facing sane (prevents wild 180° flips) with some angle math
- Nudges the command angle by a tiny offset to re‑center over the line
- Sends one clean “move” command to the omni drive using field‑centric control

Tweakables:
- LINE_TRACK_POWER        → overall drive power (speed)
- LINE_TRACK_OFFSET_ANGLE → how aggressively we steer back to center for offset -1 / +1

Built on top of your existing car framework:
- carBegin(), carMoveFieldCentric(...) from car_control.h
- gsBegin(), gsGetAngleOffset() from grayscale.h

It’s part sensors, part geometry — and the result is a little robot that doesn’t just
chase the line, it *glides* along it.
*/

#include <Arduino.h>
#include "car_control.h"
#include "grayscale.h"

/* ====== Tune me ====== */
// Overall forward/slide power (0–100). Go higher if the line is clean and traction is good.
#define LINE_TRACK_POWER        30
// How much to “steer” (degrees) when we detect left/right offset from the line (-1 or +1).
#define LINE_TRACK_OFFSET_ANGLE 20

// We remember our last commanded angle so we don’t suddenly flip the robot 180°.
int16_t currentAngle = 0;

void setup() {
  Serial.begin(115200);

  // Spin up motor control + grayscale array.
  carBegin();
  gsBegin();

  // Tip: manually trim the grayscale module’s potentiometers before first use
  // so each sensor gives a crisp transition over the black line.
}

void loop() {
  line_track();
  // A tiny delay can lower bus spam if you’re printing a lot.
  // delay(2);
}

/*
Line tracking brain:
- Ask grayscale module for a packed result (angleType in high byte, offsetType in low byte).
- Convert those types into real angle (degrees) and small offset (-1, 0, +1).
- Keep direction consistent (avoid instant 180° flip) by comparing to currentAngle.
- Apply offset correction → small left/right bias to re-center on the line.
- Drive field‑centric at the chosen angle with constant power.
*/
void line_track() {
  // Read sensor interpretation from grayscale module.
  // High byte: ANGLE_*     Low byte: OFFSET_*
  uint16_t result    = gsGetAngleOffset();
  uint8_t angleType  = (result >> 8) & 0xFF;
  uint8_t offsetType =  result       & 0xFF;

  int16_t angle = 0;  // target travel direction (degrees)
  int8_t  offset = 0; // -1 = line to left, 0 = centered, +1 = line to right

  // Map the coarse angle classification to actual degrees.
  switch (angleType) {
    case ANGLE_N45:   angle = -45; break;
    case ANGLE_0:     angle =   0; break;
    case ANGLE_45:    angle =  45; break;
    case ANGLE_90:    angle =  90; break;
    case ANGLE_ERROR: angle = currentAngle; break; // keep going as we were
  }

  // Map the lateral offset classification.
  switch (offsetType) {
    case OFFSET_N1:    offset = -1; break; // we’re left of center → bias right
    case OFFSET_0:     offset =  0; break; // nicely centered
    case OFFSET_1:     offset =  1; break; // we’re right of center → bias left
    case OFFSET_ERROR: offset =  0; break; // unknown → play it safe
  }

  // --- Keep heading stable: avoid sudden 180° flips ---
  // Compute shortest signed difference between where we are and new angle.
  int16_t deltaAngle = currentAngle - angle;
  if (deltaAngle > 180) {
    deltaAngle -= 360;
  } else if (deltaAngle < -180) {
    deltaAngle += 360;
  }

  // If the new angle would force a >90° swing, flip the angle 180°
  // and mirror the offset. This preserves “intent” without snapping.
  if (deltaAngle > 90) {
    angle  -= 180;
    offset *= -1;
  } else if (deltaAngle < -90) {
    angle  += 180;
    offset *= -1;
  }

  // Apply a tiny steering correction based on offset.
  // Example: offset = -1 → angle - LINE_TRACK_OFFSET_ANGLE (nudge right)
  currentAngle = angle + (offset * LINE_TRACK_OFFSET_ANGLE);

  // Field‑centric move:
  //   moveAngle = currentAngle (degrees)
  //   power     = LINE_TRACK_POWER (0–100)
  //   rotation  = 0 (we’re not spinning in place during tracking)
  //   brake     = false (smooth glide)
  carMoveFieldCentric(currentAngle, LINE_TRACK_POWER, 0, false);

  // --- Optional debug: uncomment to see decisions in Serial Monitor ---
  // Serial.print("angleType=");  Serial.print(angleType);
  // Serial.print(" offsetType=");Serial.print(offsetType);
  // Serial.print(" angle=");     Serial.print(angle);
  // Serial.print(" offset=");    Serial.print(offset);
  // Serial.print(" cmdAngle=");  Serial.println(currentAngle);
}