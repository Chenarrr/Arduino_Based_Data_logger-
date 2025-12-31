#include <Arduino.h>
#include <SD.h>
#include <RTCZero.h>
#include <DHT.h>

#define DHTPIN 2
#define AUDIO_PIN 3
#define SD_CS_PIN 28
#define LED_PIN LED_BUILTIN
#define DHTTYPE DHT11
#define DEBOUNCE_DELAY 500
#define LOG_INTERVAL 2000

DHT dht(DHTPIN, DHTTYPE);
RTCZero rtc;
File dataFile;

bool isLogging = false;
bool lastAudioState = LOW;
unsigned long lastDebounceTime = 0;
unsigned long lastLogTime = 0;
const char* fileName = "datalog.csv";

void initializeSerial();
void initializeDHT();
void initializeRTC();
void initializeSDCard();
void setupDataFile();
void logData();
String getTimestamp();
void checkAudioTrigger();
void printWelcomeMessage();
void printReadyMessage();

void setup() {
  initializeSerial();
  printWelcomeMessage();
  
  pinMode(AUDIO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  initializeDHT();
  initializeRTC();
  initializeSDCard();
  setupDataFile();
  
  printReadyMessage();
}

void loop() {
  checkAudioTrigger();
  
  if (isLogging && (millis() - lastLogTime >= LOG_INTERVAL)) {
    lastLogTime = millis();
    logData();
  }
  
  delay(50);
}

void initializeSerial() {
  Serial.begin(9600);
  unsigned long startTime = millis();
  while (!Serial && (millis() - startTime < 5000)) {
    delay(10);
  }
}

void printWelcomeMessage() {
  Serial.println();
  Serial.println("╔═══════════════════════════════════════════════════════╗");
  Serial.println("║        Arduino MKR Zero - DHT11 Data Logger           ║");
  Serial.println("║                 PlatformIO Version                    ║");
  Serial.println("╚═══════════════════════════════════════════════════════╝");
  Serial.println();
}

void initializeDHT() {
  Serial.print("[1/4] Initializing DHT11 sensor...");
  dht.begin();
  delay(100);
  Serial.println(" ✓ DONE");
}

void initializeRTC() {
  Serial.print("[2/4] Initializing Real-Time Clock...");
  rtc.begin();
  
  rtc.setTime(14, 50, 0);
  rtc.setDate(24, 12, 24);
  
  Serial.println(" ✓ DONE");
  Serial.print("      Current time: ");
  Serial.println(getTimestamp());
}

void initializeSDCard() {
  Serial.print("[3/4] Initializing SD card...");
  
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println(" ✗ FAILED!");
    Serial.println();
    Serial.println("ERROR: SD card initialization failed!");
    Serial.println("Please check:");
    Serial.println("  • SD card is inserted properly");
    Serial.println("  • SD card is formatted as FAT32");
    Serial.println("  • SD card is not write-protected");
    Serial.println("  • SD card is not corrupted");
    Serial.println();
    Serial.println("System halted. Fix the issue and press RESET button.");
    
    while (1) {
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      delay(200);
    }
  }
  
  Serial.println(" ✓ DONE");
}

void setupDataFile() {
  Serial.print("[4/4] Setting up data file...");
  
  if (!SD.exists(fileName)) {
    dataFile = SD.open(fileName, FILE_WRITE);
    if (dataFile) {
      dataFile.println("Timestamp,Temperature(C),Humidity(%),Heat_Index(C)");
      dataFile.close();
      Serial.println(" ✓ DONE");
      Serial.println("      Created new file: datalog.csv");
    } else {
      Serial.println(" ✗ FAILED");
      Serial.println("      ERROR: Could not create log file!");
    }
  } else {
    Serial.println(" ✓ DONE");
    Serial.println("      Using existing file: datalog.csv");
  }
}

void printReadyMessage() {
  Serial.println();
  Serial.println("╔═══════════════════════════════════════════════════════╗");
  Serial.println("║                   SYSTEM READY!                       ║");
  Serial.println("╚═══════════════════════════════════════════════════════╝");
  Serial.println();
  Serial.println("📋 INSTRUCTIONS:");
  Serial.println("   • CLAP or make a LOUD SOUND to START logging");
  Serial.println("   • CLAP again to STOP logging");
  Serial.println("   • LED ON  = Logging active");
  Serial.println("   • LED OFF = Logging stopped");
  Serial.println();
  Serial.println("⏳ Waiting for audio trigger...");
  Serial.println("─────────────────────────────────────────────────────────");
  Serial.println();
}

void checkAudioTrigger() {
  bool audioState = digitalRead(AUDIO_PIN);
  
  if (audioState == HIGH && lastAudioState == LOW) {
    if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
      isLogging = !isLogging;
      lastDebounceTime = millis();
      
      if (isLogging) {
        Serial.println();
        Serial.println("╔═══════════════════════════════════════════════════════╗");
        Serial.println("║  ► LOGGING STARTED                                    ║");
        Serial.println("╚═══════════════════════════════════════════════════════╝");
        Serial.println();
        Serial.println("┌──────────────────────┬──────────┬──────────┬──────────────┐");
        Serial.println("│ Timestamp            │ Temp(°C) │ Humid(%) │ Heat Idx(°C) │");
        Serial.println("├──────────────────────┼──────────┼──────────┼──────────────┤");
        
        digitalWrite(LED_PIN, HIGH);
        
      } else {
        Serial.println("└──────────────────────┴──────────┴──────────┴──────────────┘");
        Serial.println();
        Serial.println("╔═══════════════════════════════════════════════════════╗");
        Serial.println("║  ■ LOGGING STOPPED                                    ║");
        Serial.println("╚═══════════════════════════════════════════════════════╝");
        Serial.println();
        Serial.println("✓ Data saved to SD card: datalog.csv");
        Serial.println();
        Serial.println("⏳ Waiting for audio trigger...");
        Serial.println("─────────────────────────────────────────────────────────");
        Serial.println();
        
        digitalWrite(LED_PIN, LOW);
      }
    }
  }
  
  lastAudioState = audioState;
}

void logData() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("│ ERROR: DHT sensor read failed!                              │");
    return;
  }
  
  float heatIndex = dht.computeHeatIndex(temperature, humidity, false);
  String timestamp = getTimestamp();
  
  String dataString = timestamp + "," + 
                     String(temperature, 2) + "," + 
                     String(humidity, 2) + "," + 
                     String(heatIndex, 2);
  
  dataFile = SD.open(fileName, FILE_WRITE);
  if (dataFile) {
    dataFile.println(dataString);
    dataFile.close();
    
    Serial.print("│ ");
    Serial.print(timestamp);
    Serial.print(" │ ");
    
    if (temperature < 10) Serial.print(" ");
    Serial.print(temperature, 1);
    Serial.print("    │ ");
    
    if (humidity < 10) Serial.print(" ");
    Serial.print(humidity, 1);
    Serial.print("    │ ");
    
    if (heatIndex < 10) Serial.print(" ");
    Serial.print(heatIndex, 1);
    Serial.println("       │");
    
  } else {
    Serial.println("│ ERROR: Could not write to SD card!                          │");
  }
}

/// @brief 
/// @return 
String getTimestamp() {
  char buffer[20];
  sprintf(buffer, "20%02d-%02d-%02d %02d:%02d:%02d",
          rtc.getYear(), 
          rtc.getMonth(), 
          rtc.getDay(),
          rtc.getHours(), 
          rtc.getMinutes(), 
          rtc.getSeconds());
  return String(buffer);
}