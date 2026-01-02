#include <Arduino.h>
#include <SD.h>
#include <RTCZero.h>
#include <DHT.h>

// Pin definitions
#define DHTPIN 1
#define AUDIO_PIN 0
#define SD_CS_PIN 28
#define LED_PIN LED_BUILTIN

// Sensor configuration
#define DHTTYPE DHT11
#define DEBOUNCE_DELAY 500
#define LOG_INTERVAL 2000

// Global objects
DHT dht(DHTPIN, DHTTYPE);
RTCZero rtc;
File dataFile;

// State variables
bool isLogging = false;
bool lastAudioState = LOW;
unsigned long lastDebounceTime = 0;
unsigned long lastLogTime = 0;
const char* fileName = "datalog.csv";

// Function prototypes
void logEvent(const char* event);
void logData();
String getDate();
String getTime();

void setup() {
  Serial.begin(9600);
  while (!Serial && millis() < 5000);
  
  pinMode(AUDIO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  Serial.println("\n=== Arduino MKR Zero Data Logger ===\n");
  
  // Initialize DHT11
  Serial.print("Initializing DHT11...");
  dht.begin();
  delay(100);
  Serial.println(" OK");
  
  // Initialize RTC
  Serial.print("Initializing RTC...");
  rtc.begin();
  rtc.setTime(7, 14, 0);      // Set time: HH:MM:SS
  rtc.setDate(1, 2, 26);      // Set date: DD:MM:YY (1 Jan 2026)
  Serial.println(" OK");
  
  // Initialize SD card
  Serial.print("Initializing SD card...");
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println(" FAILED!");
    while (1) {
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      delay(200);
    }
  }
  Serial.println(" OK");
  
  // Create file with header
  if (!SD.exists(fileName)) {
    dataFile = SD.open(fileName, FILE_WRITE);
    if (dataFile) {
      dataFile.println("TYPE,DATE,TIME,TEMP_C,HUMIDITY");
      dataFile.close();
      Serial.println("Created new file: datalog.csv");
    }
  }
  
  Serial.println("\n=== READY ===");
  Serial.println("CLAP to start/stop logging\n");
}

void loop() {
  // Check audio trigger
  bool audioState = digitalRead(AUDIO_PIN);
  if (audioState == HIGH && lastAudioState == LOW) {
    if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
      isLogging = !isLogging;
      lastDebounceTime = millis();
      
      if (isLogging) {
        // Log START event
        logEvent("START");
        Serial.println("\n>>> LOGGING STARTED <<<");
        Serial.println("TYPE\tDATE\t\tTIME\t\tTEMP_C\tHUMIDITY");
        Serial.println("-----------------------------------------------------------");
        digitalWrite(LED_PIN, HIGH);
      } else {
        // Log STOP event
        logEvent("STOP");
        Serial.println("\n>>> LOGGING STOPPED <<<\n");
        digitalWrite(LED_PIN, LOW);
      }
    }
  }
  lastAudioState = audioState;
  
  // Log data if active
  if (isLogging && (millis() - lastLogTime >= LOG_INTERVAL)) {
    lastLogTime = millis();
    logData();
  }
  
  delay(50);
}

void logEvent(const char* event) {
  String date = getDate();
  String time = getTime();
  
  dataFile = SD.open(fileName, FILE_WRITE);
  if (dataFile) {
    dataFile.print("EVENT,");
    dataFile.print(date);
    dataFile.print(",");
    dataFile.print(event);
    dataFile.println(",,");
    dataFile.close();
  }
}

void logData() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("ERROR: Sensor read failed!");
    return;
  }
  
  String date = getDate();
  String time = getTime();
  
  // Write to SD card
  dataFile = SD.open(fileName, FILE_WRITE);
  if (dataFile) {
    dataFile.print("DATA,");
    dataFile.print(date);
    dataFile.print(",");
    dataFile.print(time);
    dataFile.print(",");
    dataFile.print(temperature, 1);
    dataFile.print(",");
    dataFile.println(humidity, 1);
    dataFile.close();
    
    // Print to Serial Monitor
    Serial.print("DATA\t");
    Serial.print(date);
    Serial.print("\t");
    Serial.print(time);
    Serial.print("\t");
    Serial.print(temperature, 1);
    Serial.print("\t");
    Serial.println(humidity, 1);
  }
}

String getDate() {
  char buffer[12];
  sprintf(buffer, "%d/%d/20%02d", 
          rtc.getMonth(), 
          rtc.getDay(), 
          rtc.getYear());
  return String(buffer);
}

String getTime() {
  char buffer[10];
  sprintf(buffer, "%d:%02d:%02d",
          rtc.getHours(), 
          rtc.getMinutes(), 
          rtc.getSeconds());
  return String(buffer);
}