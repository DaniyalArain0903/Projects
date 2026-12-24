
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// LCD configuration
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Ultrasonic sensor pins
const int trigPin = 2;
const int echoPin = 3;

// Relay pin
const int relayPin = 8;

// Bottle calibration
const float EMPTY_DISTANCE_CM = 15.0;
const float FULL_DISTANCE_CM  = 7.0;

// Pump control percentages
const int PUMP_START_LEVEL = 65;
const int PUMP_STOP_LEVEL  = 98;

// Relay configuration (Active LOW)
const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

bool pumpState = false;


// Measure ultrasonic distance
float getDistance() {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}


// Setup
void setup() {

  Serial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(relayPin, OUTPUT);

  digitalWrite(relayPin, RELAY_OFF);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("WATER TANK");
  lcd.setCursor(0, 1);
  lcd.print("SYSTEM STARTING");

  delay(2000);
  lcd.clear();
}


// Main program
void loop() {

  float distance = getDistance();

  // Sensor error protection
  if (distance < 0) {

    pumpState = false;
    digitalWrite(relayPin, RELAY_OFF);

    lcd.setCursor(0, 0);
    lcd.print("SENSOR ERROR    ");

    lcd.setCursor(0, 1);
    lcd.print("PUMP: OFF       ");

    Serial.println("Sensor Error - Pump OFF");

    delay(500);
    return;
  }


  // Calculate water percentage
  float levelPercent =
    ((EMPTY_DISTANCE_CM - distance) /
    (EMPTY_DISTANCE_CM - FULL_DISTANCE_CM)) * 100.0;

  // Limit percentage from 0 to 100
  levelPercent = constrain(levelPercent, 0.0, 100.0);

  int percentage = round(levelPercent);


  // Pump control
  if (percentage <= PUMP_START_LEVEL) {

    pumpState = true;
  }

  else if (percentage >= PUMP_STOP_LEVEL) {

    pumpState = false;
  }


  // Relay control
  digitalWrite(relayPin,
    pumpState ? RELAY_ON : RELAY_OFF);


  // LCD first row: Water percentage
  lcd.setCursor(0, 0);

  lcd.print("LEVEL: ");
  lcd.print(percentage);
  lcd.print("%       ");


  // LCD second row: Tank status
  lcd.setCursor(0, 1);

  if (percentage >= PUMP_STOP_LEVEL) {

    lcd.print("TANK: FULL      ");
  }

  else if (pumpState) {

    lcd.print("TANK: FILLING   ");
  }

  else {

    lcd.print("TANK: WAITING   ");
  }


  // Serial Monitor
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.print(" cm | Level: ");
  Serial.print(percentage);
  Serial.print("% | Pump: ");

  Serial.println(pumpState ? "ON" : "OFF");

  delay(500);
}
