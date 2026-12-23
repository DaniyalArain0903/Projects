
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// LCD: I2C address 0x27, 20 columns, 4 rows
LiquidCrystal_I2C lcd(0x27, 20, 4);

// DHT11 sensor
#define DHTPIN 2
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  dht.begin();

  lcd.setCursor(0, 0);
  lcd.print("Temperature Monitor");

  lcd.setCursor(0, 1);
  lcd.print("DHT11 Sensor Ready");

  delay(2000);
  lcd.clear();
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  lcd.clear();

  if (isnan(humidity) || isnan(temperature)) {
    lcd.setCursor(0, 0);
    lcd.print("Sensor read error");

    lcd.setCursor(0, 1);
    lcd.print("Check DHT11 wiring");

    Serial.println("DHT11 reading failed!");
  } else {
    // Row 1: Temperature
    lcd.setCursor(0, 0);
    lcd.print("Temperature: ");
    lcd.print(temperature, 1);
    lcd.print((char)223);
    lcd.print("C");

    // Row 2: Humidity
    lcd.setCursor(0, 1);
    lcd.print("Humidity:    ");
    lcd.print(humidity, 1);
    lcd.print("%");

    // Row 3: Status
    lcd.setCursor(0, 2);
    lcd.print("Sensor: DHT11");

    // Row 4: Serial monitor status
    lcd.setCursor(0, 3);
    lcd.print("Reading updated!");

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  }

  delay(2000);
}
