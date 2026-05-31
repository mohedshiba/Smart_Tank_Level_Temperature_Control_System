#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Initialize the upgraded 20x4 LCD (Address 0x27, 20 Columns, 4 Rows)
LiquidCrystal_I2C lcd(0x27, 20, 4);

#define DHTPIN 15
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

const int BUZZER_PIN = 16;
const float TEMP_THRESHOLD = 50.0; // Critical Temperature in Celsius
const int TRIG_PIN = 7;
const int ECHO_PIN = 6;
const float TANK_EMPTY = 400.0;
const float TANK_FULL = 20.0;
const int PUMP_PIN = 48; // Control signal to Relay
const int ESTOP_PIN = 45;

float currentLevel = 0.0;
float currentTemp = 0.0;

void setup() {
  Serial.begin(115200);
  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(ESTOP_PIN, INPUT_PULLUP); 
  pinMode(BUZZER_PIN, OUTPUT);

  dht.begin();
  
  // Initialize LCD on your current pins (GPIO 1 and 2)
  Wire.begin(1, 2); 
  lcd.init();
  lcd.backlight();
  
  // Professional Boot Screen Sequence
  lcd.setCursor(0, 0); lcd.print("====================");
  lcd.setCursor(0, 1); lcd.print("SAUDI PROCESS CONTRO");
  lcd.setCursor(0, 2); lcd.print(" TANK MONITOR V2.0 ");
  lcd.setCursor(0, 3); lcd.print("====================");
  delay(2000);
  lcd.clear();
}

void loop() {
  // 1. Process Level Sensor Logic
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH);
  float distance = duration * 0.034 / 2;
  
  currentLevel = (distance - TANK_EMPTY) * (100.0) / (TANK_FULL - TANK_EMPTY);
  currentLevel = constrain(currentLevel, 0.0, 100.0);

  // 2. Read Temperature 
  currentTemp = dht.readTemperature();
  if (isnan(currentTemp)) currentTemp = 0.0; 

  // 3. E-Stop Protection Check (Highest Priority Interlock)
  bool eStopActive = (digitalRead(ESTOP_PIN) == LOW);
  if (eStopActive) {
    digitalWrite(PUMP_PIN, LOW); 
    noTone(BUZZER_PIN);
    lcd.clear();
    while(digitalRead(ESTOP_PIN) == LOW) {
      lcd.setCursor(0, 0); lcd.print("!!!!!!!!!!!!!!!!!!!!");
      lcd.setCursor(0, 1); lcd.print("   EMERGENCY STOP   ");
      lcd.setCursor(0, 2); lcd.print("  SYSTEM MAN LOCK   ");
      lcd.setCursor(0, 3); lcd.print("!!!!!!!!!!!!!!!!!!!!");
      delay(500);
    }
    lcd.clear();
  }

  // 4. Safety Interlock & Thermal Alarm Logic
  bool criticalTemp = (currentTemp > TEMP_THRESHOLD);
  if (criticalTemp) {
    digitalWrite(PUMP_PIN, LOW); // Emergency Shutdown (ESD) Interlock
    tone(BUZZER_PIN, 1000);      
  } else {
    noTone(BUZZER_PIN);          
    // AUTOMATIC PUMP CONTROL (Hysteresis Logic)
    if (currentLevel < 20.0) {       
      digitalWrite(PUMP_PIN, HIGH);
    } 
    else if (currentLevel > 80.0) {  
      digitalWrite(PUMP_PIN, LOW);
    }
  }

  // 5. Clean, Segmented Visual 20x4 HMI Screen Layout
  // Row 0: Header Info
  lcd.setCursor(0, 0);
  lcd.print("--- TANK METRICS ---");

  // Row 1: Primary Process Level Variable
  lcd.setCursor(0, 1);
  lcd.print("LEVEL: "); lcd.print(currentLevel, 1); lcd.print("%   "); 

  // Row 2: Secondary Temperature Variable
  lcd.setCursor(0, 2);
  lcd.print("TEMP : "); lcd.print(currentTemp, 1); lcd.print(" C  ");

  // Row 3: Device State & System Alarms
  lcd.setCursor(0, 3);
  if (criticalTemp) {
    lcd.print("ALARM: TRIPPED (HI)");
  } else {
    lcd.print(currentLevel < 20.0 ? "LO ALM" : (currentLevel > 80.0 ? "HI ALM" : "NORMAL"));
    lcd.print(" | PUMP:");
    lcd.print(digitalRead(PUMP_PIN) ? "RUN " : "STOP");
  }

  // 6. SCADA Telemetry Output via Serial Link
  Serial.print("Level_Percent:"); Serial.print(currentLevel); Serial.print(",");
  Serial.print("Temperature_C:"); Serial.print(currentTemp); Serial.print(",");
  Serial.print("Pump_Status:"); Serial.println(digitalRead(PUMP_PIN) * 50); 
  
  delay(200); 
}
