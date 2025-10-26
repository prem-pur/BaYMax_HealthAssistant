#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "HX711.h"  // HX711 library for the weight sensor
#include <RTClib.h> // RTC library for DS3231
#include <DHT.h>    // DHT sensor library

// Initialize the I2C LCD
LiquidCrystal_I2C lcd(0x27, 16, 2); // 16x2 display

// Initialize HX711 with DT on pin 2 and SCK on pin 3
#define LOADCELL_DOUT_PIN  2
#define LOADCELL_SCK_PIN   3
HX711 scale;

// Initialize RTC (Real-Time Clock)
RTC_DS3231 rtc;

// Define buzzer pin
#define BUZZER_PIN 8

// Define DHT sensor pin and type
#define DHTPIN 4
#define DHTTYPE DHT11  // You can also use DHT11
DHT dht(DHTPIN, DHTTYPE);

// Define ultrasonic sensor pins
#define TRIG_PIN 11
#define ECHO_PIN 12

// Threshold for weight change (40 grams)
const float weightChangeThreshold = 40.0;

// Variables for user-set trigger time
int triggerHour = 0;
int triggerMinute = 0;
bool triggerTimeSet = false;  // Check if trigger time has been set

// Variables for tracking door status
bool doorOpened = false;
bool alarmTriggered = false;
unsigned long alarmStartTime = 0;  // Track when the alarm was triggered
const unsigned long doorOpenTimeout = 10000; // Timeout for 10 seconds to open the door

// Variables to track previous weight and time
float lastWeight = 0;
unsigned long lastWeightTime = 0;  // Store the last time weight was checked

void setup() {
  Serial.begin(9600);

  // Initialize the LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(4, 0);
  lcd.print("BaY Max");
  lcd.setCursor(0, 1);
  lcd.print("Health Assistant");
  pinMode(BUZZER_PIN, OUTPUT);
  delay(2000);
  lcd.clear();
  
  // Initialize the HX711 scale
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.tare();

  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC");
    while (1);
  }
  
  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  // Initialize DHT sensor
  dht.begin();
  
  // Initialize ultrasonic sensor
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  Serial.println("Enter the alarm trigger time (HHMM format):");
}

void loop() {
  // Read time from the RTC
  DateTime now = rtc.now();
  int currentHour = now.hour();
  int currentMinute = now.minute();
  
  // Read Serial input for trigger time
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n'); // Read until newline
    input.trim();  // Remove any extra spaces or newlines
    
    // If input is "reset", reset the system
    if (input.equalsIgnoreCase("reset")) {
      // Reset system to original state
      triggerHour = 0;
      triggerMinute = 0;
      triggerTimeSet = false;
      doorOpened = false;
      alarmTriggered = false;
      scale.tare();  // Reset weight scale

      // Display resetting message
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("System Resetting");
      delay(2000);  // Display resetting message for 2 seconds
      lcd.clear();
      lcd.setCursor(4, 0);
      lcd.print("BaY Max");
      lcd.setCursor(0, 1);
      lcd.print("Health Assistant");

      Serial.println("System has been reset.");
      delay(2000);  // Delay for system reset to show
    }
    // Otherwise, handle trigger time input
    else if (input.length() == 4 && !triggerTimeSet) {  // Ensure we got HHMM format
      triggerHour = input.substring(0, 2).toInt();
      triggerMinute = input.substring(2, 4).toInt();
      triggerTimeSet = true;
      Serial.println("Alarm time set to: " + String(triggerHour) + ":" + String(triggerMinute));
    } else {
      Serial.println("Invalid time format. Enter time in HHMM format or type 'reset' to reset.");
    }
  }
  // Calculate distance from ultrasonic sensor
  long duration, distance;
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH);
  distance = duration * 0.034 / 2;  // Convert duration to distance in cm
  // Check if it's the set trigger time
  if (triggerTimeSet && currentHour == triggerHour && currentMinute == triggerMinute && !doorOpened) {
    if (!alarmTriggered) {
      // Start alarm pattern if it's the first time
      for (int i = 0; i < 5; i++) {
        digitalWrite(BUZZER_PIN, HIGH);
        delay(500);
        digitalWrite(BUZZER_PIN, LOW);
        delay(500);
      }
      alarmTriggered = true;
      alarmStartTime = millis();  // Record when the alarm started
    } else {
      // Continuous buzzer if door isn't opened after the first pattern
      digitalWrite(BUZZER_PIN, HIGH);
      
      // Check if door hasn't been opened within the timeout period
      if (millis() - alarmStartTime > doorOpenTimeout && alarmTriggered && distance < 10) {
        digitalWrite(BUZZER_PIN, LOW);  // Stop buzzer
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Dispense Failed");
        alarmTriggered = false;
        doorOpened = true;  // Mark door as "closed", so the alarm doesn't retrigger
        delay(60000);  
        return;
      }
    }
  }



  // If the user opens the door, stop the alarm and display "Dispense Success"
  if (distance > 10 && alarmTriggered) {
    digitalWrite(BUZZER_PIN, LOW);  // Stop buzzer
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Dispense Success");
    alarmTriggered = false;
    delay(60000);  // Delay to show the message
    return;
      // Reset the alarm state
  }

  // Normal LCD display for weight, temperature, humidity, and door status
  float weight = scale.get_units(5);  // Read weight from scale
  float weightInGrams = (weight / 1000);
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("W:");
  lcd.print(weightInGrams, 2);  // Display weight with 2 decimal places
  lcd.print("g");

  lcd.setCursor(9, 0);
  lcd.print("T:");
  lcd.print(temperature, 1);
  lcd.print("C");

  lcd.setCursor(0, 1);
  lcd.print("H:");
  lcd.print(humidity, 1);
  lcd.print("%");

  // Add leading zeros when printing time
  lcd.setCursor(9, 1);
  if (currentHour < 10) {
    lcd.print("0");
  }
  lcd.print(currentHour);
  lcd.print(":");
  if (currentMinute < 10) {
    lcd.print("0");
  }
  lcd.print(currentMinute);
  
  lcd.setCursor(15, 1);
  if (distance > 10) {
    lcd.print("O");
  } else {
    lcd.print("C");
  }

  // Debugging output to Serial Monitor
  Serial.print("Weight: ");
  Serial.print(weightInGrams, 2);
  Serial.print(" g, Temp: ");
  Serial.print(temperature);
  Serial.print(" C, Hum: ");
  Serial.print(humidity);
  Serial.print(" %, Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
  Serial.print("Trigger Hour: " + String(triggerHour) + " Trigger Minute: " + String(triggerMinute));

  delay(1000);
}
