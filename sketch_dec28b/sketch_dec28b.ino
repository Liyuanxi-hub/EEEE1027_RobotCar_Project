#include <LiquidCrystal.h>


LiquidCrystal lcd(8, 9, 4, 5, 6, 7);


#define IR_LEFT_DO A1
#define IR_RIGHT_DO A2


#define ENCODER_PIN 2 


#define ENA_PIN 3
#define ENB_PIN 11
#define IN1_PIN 12
#define IN2_PIN 13
#define IN3_PIN A4  
#define IN4_PIN A3


#define BASE_PWM 70
#define TURN_FORWARD_PWM 200
#define REVERSE_PWM 180


volatile long pulseCount = 0;
const int PPR = 20;           
const float WHEEL_DIAMETER = 6.5; 
const long TARGET_PULSES = 626;  


enum CarState { RUNNING, FINISHED };
CarState currentState = RUNNING;


void countPulse() {
    pulseCount++;
}

void setup() {
    
    pinMode(IR_LEFT_DO, INPUT);
    pinMode(IR_RIGHT_DO, INPUT);
    pinMode(ENCODER_PIN, INPUT_PULLUP);
    
    
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN), countPulse, FALLING);

    
    pinMode(ENA_PIN, OUTPUT); pinMode(ENB_PIN, OUTPUT);
    pinMode(IN1_PIN, OUTPUT); pinMode(IN2_PIN, OUTPUT);
    pinMode(IN3_PIN, OUTPUT); pinMode(IN4_PIN, OUTPUT);

    lcd.begin(16, 2);
    lcd.print("System Ready");
    delay(1000);
    lcd.clear();
}

void loop() {
    switch (currentState) {
        case RUNNING:
            if (pulseCount >= TARGET_PULSES) {
                currentState = FINISHED;
                stopCar();
            } else {
                lineFollowing(); 
                displayLivePulses();
            }
            break;

        case FINISHED:
            stopCar();
            displayFinalDistance(); 
            break;
    }
}


void lineFollowing() {
    int L = digitalRead(IR_LEFT_DO);
    int R = digitalRead(IR_RIGHT_DO);

    if (L == HIGH && R == HIGH) { 
        leftMotor(-REVERSE_PWM);
        rightMotor(TURN_FORWARD_PWM);
    } else if (L == LOW && R == LOW) { 
        leftMotor(TURN_FORWARD_PWM);
        rightMotor(-REVERSE_PWM);
    } else { 
        leftMotor(BASE_PWM);
        rightMotor(BASE_PWM);
    }
}


void displayLivePulses() {
    lcd.setCursor(0, 0);
    lcd.print("Running...");
    lcd.setCursor(0, 1);
    lcd.print("Pulses: ");
    lcd.print(pulseCount);
}

void displayFinalDistance() {
    
    float distance = (float(pulseCount) / PPR) * (3.14159 * WHEEL_DIAMETER);

    lcd.setCursor(0, 0);
    lcd.print("---FINISHED---");
    lcd.setCursor(0, 1);
    lcd.print("Dist: ");
    lcd.print(distance, 2); 
    lcd.print(" cm");
}


void leftMotor(int pwm) {
    if (pwm >= 0) {
        digitalWrite(IN1_PIN, HIGH); digitalWrite(IN2_PIN, LOW);
        analogWrite(ENA_PIN, pwm);
    } else {
        digitalWrite(IN1_PIN, LOW); digitalWrite(IN2_PIN, HIGH);
        analogWrite(ENA_PIN, abs(pwm));
    }
}

void rightMotor(int pwm) {
    if (pwm >= 0) {
        digitalWrite(IN3_PIN, HIGH); digitalWrite(IN4_PIN, LOW);
        analogWrite(ENB_PIN, pwm);
    } else {
        digitalWrite(IN3_PIN, LOW); digitalWrite(IN4_PIN, HIGH);
        analogWrite(ENB_PIN, abs(pwm));
    }
}

void stopCar() {
    leftMotor(0);
    rightMotor(0);
}