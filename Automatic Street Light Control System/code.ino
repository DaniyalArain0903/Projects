#include <Servo.h>

Servo myServo;

const int trigPin = 10;
const int echoPin = 11;
const int buzzer = 8;

long duration;
int distance;

void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzer, OUTPUT);

  myServo.attach(9);
  Serial.begin(9600);
}

void loop() {
  for (int angle = 0; angle <= 180; angle++) {
    myServo.write(angle);
    delay(20);

    distance = getDistance();

    Serial.print(angle);
    Serial.print(",");
    Serial.print(distance);
    Serial.println(".");

    if (distance > 0 && distance <= 30) {
      tone(buzzer, 1000);
    } else {
      noTone(buzzer);
    }
  }

  for (int angle = 180; angle >= 0; angle--) {
    myServo.write(angle);
    delay(20);

    distance = getDistance();

    Serial.print(angle);
    Serial.print(",");
    Serial.print(distance);
    Serial.println(".");

    if (distance > 0 && distance <= 30) {
      tone(buzzer, 1000);
    } else {
      noTone(buzzer);
    }
  }
}

int getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 30000);

  distance = duration * 0.034 / 2;

  return distance;
}