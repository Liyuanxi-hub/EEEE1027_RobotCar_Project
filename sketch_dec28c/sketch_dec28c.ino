#include <LiquidCrystal.h>


LiquidCrystal lcd(8, 9, 4, 5, 6, 7);


const int PIN_ENA = 3, PIN_ENB = 11;
const int PIN_IN1 = 12, PIN_IN2 = 13;
const int PIN_IN3 = A3, PIN_IN4 = 2;
const int PIN_TRIG = A2, PIN_ECHO = A1;


long current_range;          
const int SAFE_DIST = 35;     
const int DRIVE_POWER = 120;  
const int MANEUVER_MS = 1000; 

void setup() {

  int outPins[] = {PIN_ENA, PIN_ENB, PIN_IN1, PIN_IN2, PIN_IN3, PIN_IN4, PIN_TRIG};
  for(int i=0; i<7; i++) pinMode(outPins[i], OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  lcd.begin(16, 2);
  lcd.print("Scanning..."); 
  

  analogWrite(PIN_ENA, DRIVE_POWER);
  analogWrite(PIN_ENB, DRIVE_POWER);
}

void loop() {
  current_range = getPingDistance(); 
  refreshDisplay();                 

  
  if (current_range > SAFE_DIST) {
    executeForward(); 
  } else {
    executeEvasion();  
  }
}

long getPingDistance() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(3);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  
  
  return pulseIn(PIN_ECHO, HIGH) * 0.034 / 2;
}


void executeEvasion() {
  performReverse(300);     
  performPivotTurn(MANEUVER_MS); 
}


void refreshDisplay() {
  lcd.setCursor(0, 0);
  lcd.print("Range Monitor  "); 
  lcd.setCursor(0, 1);
  lcd.print("Dist: ");
  lcd.print(current_range);
  lcd.print(" cm    "); 
}



void executeForward() {
  digitalWrite(PIN_IN1, HIGH); digitalWrite(PIN_IN2, LOW);
  digitalWrite(PIN_IN3, LOW);  digitalWrite(PIN_IN4, HIGH);
}

void performReverse(int duration) {
  digitalWrite(PIN_IN1, LOW);  digitalWrite(PIN_IN2, HIGH);
  digitalWrite(PIN_IN3, HIGH); digitalWrite(PIN_IN4, LOW);
  delay(duration);
}

void performPivotTurn(int duration) {
  
  digitalWrite(PIN_IN1, HIGH); digitalWrite(PIN_IN2, LOW);
  digitalWrite(PIN_IN3, HIGH); digitalWrite(PIN_IN4, LOW);
  delay(duration);
}