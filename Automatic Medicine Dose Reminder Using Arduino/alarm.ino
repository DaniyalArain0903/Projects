
#include <Wire.h>
#include <EEPROM.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>

// ---------- I2C MODULES ----------
LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS3231 rtc;

// If your LCD does not work, try address 0x3F instead of 0x27.

// ---------- PUSH BUTTONS ----------
const byte BTN_NEXT = A0;
const byte BTN_INC  = A1;
const byte BTN_SET  = A2;

// ---------- LEDs AND BUZZER ----------
const byte LED_RED    = 10;
const byte LED_YELLOW = 11;
const byte LED_GREEN  = 12;
const byte BUZZER     = 9;

// ---------- EEPROM STORAGE ----------
// Dose 1: addresses 0 (hour), 1 (minute)
// Dose 2: addresses 2 (hour), 3 (minute)
// Dose 3: addresses 4 (hour), 5 (minute)

long lastFiredDate[3] = {0, 0, 0};

// ---------- HELPER FUNCTIONS ----------

void printTwoDigits(int value) {
  if (value < 10) {
    lcd.print('0');
  }
  lcd.print(value);
}

void waitForRelease(byte pin) {
  while (digitalRead(pin) == LOW) {
    delay(10);
  }
  delay(30);  // Button debounce
}

bool readSchedule(byte dose, byte &hour, byte &minute) {
  int address = dose * 2;

  hour = EEPROM.read(address);
  minute = EEPROM.read(address + 1);

  // Unset or invalid times are ignored.
  return (hour < 24 && minute < 60);
}

// ---------- DISPLAY CURRENT TIME ----------

void displayClock(const DateTime &now) {
  lcd.setCursor(0, 0);
  lcd.print("Time: ");

  printTwoDigits(now.hour());
  lcd.print(':');
  printTwoDigits(now.minute());
  lcd.print(':');
  printTwoDigits(now.second());
  lcd.print("  ");

  lcd.setCursor(0, 1);
  lcd.print("Date: ");

  printTwoDigits(now.day());
  lcd.print('/');
  printTwoDigits(now.month());
  lcd.print('/');
  lcd.print(now.year());
}

// ---------- SET ONE HOUR OR MINUTE ----------

int editValue(byte dose, const char *field,
              int value, int limit) {
  lcd.clear();

  while (true) {
    lcd.setCursor(0, 0);
    lcd.print("Dose ");
    lcd.print(dose);
    lcd.print(' ');
    lcd.print(field);

    lcd.setCursor(0, 1);
    lcd.print("Value: ");
    printTwoDigits(value);
    lcd.print("       ");

    // INC increases the selected value.
    if (digitalRead(BTN_INC) == LOW) {
      value++;

      if (value >= limit) {
        value = 0;
      }

      waitForRelease(BTN_INC);
    }

    // NEXT confirms the selected value.
    else if (digitalRead(BTN_NEXT) == LOW) {
      waitForRelease(BTN_NEXT);
      return value;
    }

    delay(20);
  }
}

// ---------- SET THREE MEDICINE TIMES ----------

void setMedicineTimes() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Set Medicine");
  lcd.setCursor(0, 1);
  lcd.print("Reminder Times");
  delay(1500);

  for (byte dose = 0; dose < 3; dose++) {
    DateTime now = rtc.now();

    byte hour;
    byte minute;

    // Reuse the previous setting when it is valid.
    if (!readSchedule(dose, hour, minute)) {
      hour = now.hour();
      minute = now.minute();
    }

    hour = editValue(dose + 1, "Hour", hour, 24);
    minute = editValue(dose + 1, "Minute", minute, 60);

    int address = dose * 2;
    EEPROM.update(address, hour);
    EEPROM.update(address + 1, minute);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Dose ");
    lcd.print(dose + 1);
    lcd.print(" Saved");

    lcd.setCursor(0, 1);
    printTwoDigits(hour);
    lcd.print(':');
    printTwoDigits(minute);

    delay(1000);
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("All Times Saved");
  delay(1500);
  lcd.clear();
}

// ---------- MEDICINE ALARM ----------

void triggerAlarm(byte dose) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("TAKE MEDICINE");

  lcd.setCursor(0, 1);
  lcd.print("Dose ");
  lcd.print(dose);
  lcd.print(" NOW!");

  // Each dose has its own LED.
  digitalWrite(LED_RED, dose == 1 ? HIGH : LOW);
  digitalWrite(LED_YELLOW, dose == 2 ? HIGH : LOW);
  digitalWrite(LED_GREEN, dose == 3 ? HIGH : LOW);

  // This output is suitable for an active buzzer.
  digitalWrite(BUZZER, HIGH);

  delay(5000);  // Alarm duration: 5 seconds

  digitalWrite(BUZZER, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_GREEN, LOW);

  lcd.clear();
}

// ---------- CHECK MEDICINE TIMES ----------

void checkAlarms(const DateTime &now) {
  long today = (long)now.year() * 10000L
             + (long)now.month() * 100L
             + now.day();

  for (byte dose = 0; dose < 3; dose++) {
    byte hour;
    byte minute;

    if (!readSchedule(dose, hour, minute)) {
      continue;
    }

    if (now.hour() == hour &&
        now.minute() == minute &&
        lastFiredDate[dose] != today) {

      // Prevent this dose from repeating today.
      lastFiredDate[dose] = today;

      triggerAlarm(dose + 1);
    }
  }
}

// ---------- SETUP ----------

void setup() {
  Wire.begin();

  lcd.init();
  lcd.backlight();

  pinMode(BTN_NEXT, INPUT_PULLUP);
  pinMode(BTN_INC, INPUT_PULLUP);
  pinMode(BTN_SET, INPUT_PULLUP);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(BUZZER, LOW);

  lcd.setCursor(0, 0);
  lcd.print("Medicine Reminder");
  lcd.setCursor(0, 1);
  lcd.print("Arduino Nano");
  delay(2000);
  lcd.clear();

  if (!rtc.begin()) {
    lcd.setCursor(0, 0);
    lcd.print("RTC Not Found!");
    while (true) {
      delay(100);
    }
  }

  // Set RTC from computer compile time only if power was lost.
  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  lcd.setCursor(0, 0);
  lcd.print("Press SET to");
  lcd.setCursor(0, 1);
  lcd.print("set medicine");
  delay(1500);
  lcd.clear();
}

// ---------- MAIN LOOP ----------

void loop() {
  // Open the medicine-time setting menu.
  if (digitalRead(BTN_SET) == LOW) {
    waitForRelease(BTN_SET);
    setMedicineTimes();
  }

  DateTime now = rtc.now();

  displayClock(now);
  checkAlarms(now);

  delay(100);
}
