#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>
#include <ESP32Servo.h>

Servo servos[4];
const int pins[4] = {18, 19, 21, 22};   // Base, Shoulder, Elbow, Claw
const int minA[4] = {0,   30,  30,  30};
const int maxA[4] = {180, 150, 150, 120};
int pos[4] = {90, 90, 90, 90};

unsigned long last = 0;
int interval = 25;   // ms per step: higher = slower

void move(int j, int d) {
  pos[j] = constrain(pos[j] + d, minA[j], maxA[j]);
  servos[j].write(pos[j]);
}

void setup() {
  Dabble.begin("RobotArm");   // Bluetooth name shown on your phone
  for (int i = 0; i < 4; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(pins[i], 500, 2400);
    servos[i].write(90);
  }
}

void loop() {
  Dabble.processInput();

  if (millis() - last < interval) return;
  last = millis();

  // Joystick: X = base, Y = shoulder
  int x = GamePad.getXaxisData();
  int y = GamePad.getYaxisData();
  if (abs(x) >= 2) move(0, x > 0 ? 1 : -1);
  if (abs(y) >= 2) move(1, y > 0 ? 1 : -1);

  // D-pad
  if (GamePad.isLeftPressed())  move(0, -1);
  if (GamePad.isRightPressed()) move(0,  1);
  if (GamePad.isUpPressed())    move(1,  1);
  if (GamePad.isDownPressed())  move(1, -1);

  // Elbow and claw
  if (GamePad.isTrianglePressed()) move(2,  1);
  if (GamePad.isCrossPressed())    move(2, -1);
  if (GamePad.isCirclePressed())   move(3,  1);   // claw close
  if (GamePad.isSquarePressed())   move(3, -1);   // claw open

  // Start = home
  if (GamePad.isStartPressed()) {
    for (int i = 0; i < 4; i++) { pos[i] = 90; servos[i].write(90); }
  }
}