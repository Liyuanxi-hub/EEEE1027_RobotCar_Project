#include <LiquidCrystal.h>
#include <Wire.h>
#include <MPU6050_light.h>

MPU6050 mpu(Wire);

const float ASCEND_ANGLE_THRESHOLD = 20.0;
const float LEVEL_ANGLE_MAX = 2.0;
const float DOWNING_ANGLE_THRESHOLD = -2.0;

LiquidCrystal lcd(8,9,4,5,6,7);


#define ENA_PIN 3
#define ENB_PIN 11
#define IN1_PIN 12
#define IN2_PIN 13
#define IN3_PIN 2
#define IN4_PIN A3


#define BASE_PWM 100
#define CLIMB_PWM 200
#define TURN_FORWARD_PWM 220
#define REVERSE_PWM 220
#define MIN_START_PWM 10
#define STOP_PWM 0
#define DOWNING_PWM 80
const float TARGET_TURN_ANGLE = 360.0;
#define TURN_IN_PLACE_PWM 200
const unsigned long STOP_AFTER_CLIMB_DURATION = 4000;

const unsigned long FINAL_RUN_TIME_S = 32;
float speed_cm_per_s = 20.0;

unsigned long startTime;
unsigned long cumulativeRunTime_ms = 0;
unsigned long lastMPUUpdateTime = 0;
unsigned long actionStartTime = 0;

float currentPitchAngle = 0.0;
float currentYawAngle = 0.0;
float startYawAngle = 0.0;

float maxClimbAngle = -999;   
float minDownAngle = 999;     

float finalAngle = 0.0;

enum CarState { RUNNING, ASCENDING, STOP_AFTER_CLIMB, TURNING, AFTER_TURNING, DOWNING, FINISHED };
CarState currentState = RUNNING;


// ===========================================================
// MPU SETUP
// ===========================================================
void setupMPU() {
    Wire.begin();
    byte status = mpu.begin();
    if(status != 0){
        lcd.setCursor(0,0);
        lcd.print("MPU Error: ");
        lcd.print(status);
        while(1);
    }

    lcd.setCursor(0,0);
    lcd.print("Calibrating MPU");
    lcd.setCursor(0,1);
    lcd.print("DO NOT MOVE!");
    delay(2000);

    mpu.calcOffsets(true, true);
    lcd.clear();
    lcd.print("MPU Ready!");
}

void updateMPU() {
    if(millis() - lastMPUUpdateTime >= 20) {
        mpu.update();
        currentPitchAngle = mpu.getAngleY();
        currentYawAngle = mpu.getAngleZ();
        lastMPUUpdateTime = millis();
    }
}


// ===========================================================
// MOTOR FUNCTIONS
// ===========================================================
void leftMotor(int pwm){
    if(pwm == 0){
        digitalWrite(IN1_PIN, LOW);
        digitalWrite(IN2_PIN, LOW);
        analogWrite(ENA_PIN, 0);
    } else if(pwm > 0){
        digitalWrite(IN1_PIN, HIGH);
        digitalWrite(IN2_PIN, LOW);
        analogWrite(ENA_PIN, constrain(pwm, MIN_START_PWM, 255));
    } else {
        digitalWrite(IN1_PIN, LOW);
        digitalWrite(IN2_PIN, HIGH);
        analogWrite(ENA_PIN, constrain(abs(pwm), MIN_START_PWM, 255));
    }
}

void rightMotor(int pwm){
    if(pwm == 0){
        digitalWrite(IN3_PIN, LOW);
        digitalWrite(IN4_PIN, LOW);
        analogWrite(ENB_PIN, 0);
    } else if(pwm > 0){
        digitalWrite(IN3_PIN, HIGH);
        digitalWrite(IN4_PIN, LOW);
        analogWrite(ENB_PIN, constrain(pwm, MIN_START_PWM, 255));
    } else {
        digitalWrite(IN3_PIN, LOW);
        digitalWrite(IN4_PIN, HIGH);
        analogWrite(ENB_PIN, constrain(abs(pwm), MIN_START_PWM, 255));
    }
}

void stopCar() {
    leftMotor(0);
    rightMotor(0);
}

void turnInPlace(){
    leftMotor(-TURN_IN_PLACE_PWM);
    rightMotor(TURN_IN_PLACE_PWM);
}


// ===========================================================
// SETUP
// ===========================================================
void setup(){
    pinMode(ENA_PIN, OUTPUT);
    pinMode(ENB_PIN, OUTPUT);
    pinMode(IN1_PIN, OUTPUT);
    pinMode(IN2_PIN, OUTPUT);
    pinMode(IN3_PIN, OUTPUT);
    pinMode(IN4_PIN, OUTPUT);

    lcd.begin(16,2);
    lcd.print("Ramp Climber");
    delay(500);

    setupMPU();
    delay(500);
    lcd.clear();

    startTime = millis();
}


// ===========================================================
// LOOP
// ===========================================================
void loop(){
    updateMPU();

    unsigned long currentTime = millis();
    cumulativeRunTime_ms = currentTime - startTime;

    float distance_cm = (cumulativeRunTime_ms / 1000.0) * speed_cm_per_s;


    switch(currentState){

// ===========================================================
// 1. RUNNING FORWARD
// ===========================================================
        case RUNNING:
            lcd.setCursor(0,0); lcd.print("RUNNING     ");
            lcd.setCursor(0,1); lcd.print("Pitch:"); lcd.print(currentPitchAngle,1);

            leftMotor(BASE_PWM);
            rightMotor(BASE_PWM);

            if(currentPitchAngle > ASCEND_ANGLE_THRESHOLD){
                currentState = ASCENDING;
                lcd.clear();
            }
            break;


// ===========================================================
// 2. ASCENDING – record max climb angle
// ===========================================================
        case ASCENDING:
            lcd.setCursor(0,0); lcd.print("ASCENDING   ");
            lcd.setCursor(0,1); lcd.print("Pitch:"); lcd.print(currentPitchAngle,1);

            leftMotor(CLIMB_PWM);
            rightMotor(CLIMB_PWM);

            if(currentPitchAngle > maxClimbAngle)
                maxClimbAngle = currentPitchAngle;   // NEW: record max

            if(currentPitchAngle <= LEVEL_ANGLE_MAX){
                currentState = STOP_AFTER_CLIMB;
                stopCar();
                actionStartTime = currentTime;
                lcd.clear();
            }
            break;


// ===========================================================
// 3. STOP AFTER CLIMB – show max climb angle
// ===========================================================
        case STOP_AFTER_CLIMB:
            lcd.setCursor(0,0); lcd.print("TOP STOP    ");
            lcd.setCursor(0,1); 
            lcd.print("MAX:");
            lcd.print(maxClimbAngle,1);

            stopCar();

            if(currentTime - actionStartTime >= STOP_AFTER_CLIMB_DURATION){
                currentState = TURNING;
                startYawAngle = currentYawAngle;
                lcd.clear();
            }
            break;


// ===========================================================
// 4. TURNING
// ===========================================================
        case TURNING:
            lcd.setCursor(0,0); lcd.print("TURNING     ");
            lcd.setCursor(0,1); 
            lcd.print(abs(currentYawAngle - startYawAngle),1);

            turnInPlace();

            if(abs(currentYawAngle - startYawAngle) >= TARGET_TURN_ANGLE){
                stopCar();
                currentState = AFTER_TURNING;
                startTime = millis();
                lcd.clear();
            }
            break;


// ===========================================================
// 5. AFTER TURNING – move forward until downward slope
// ===========================================================
        case AFTER_TURNING:
            lcd.setCursor(0,0); lcd.print("STRAIGHT    ");
            lcd.setCursor(0,1); lcd.print("Pitch:"); lcd.print(currentPitchAngle,1);

            leftMotor(BASE_PWM);
            rightMotor(BASE_PWM);

            if(currentPitchAngle < -10){
                currentState = DOWNING;
                lcd.clear();
            }
            break;


// ===========================================================
// 6. DOWNING – record minimum pitch angle
// ===========================================================
        case DOWNING:
            lcd.setCursor(0,0); lcd.print("DOWNING     ");
            lcd.setCursor(0,1); lcd.print("Pitch:"); lcd.print(currentPitchAngle,1);

            leftMotor(DOWNING_PWM);
            rightMotor(DOWNING_PWM);

            if(currentPitchAngle < minDownAngle)
                minDownAngle = currentPitchAngle;   // NEW: record min

            if(currentPitchAngle > -5){
                stopCar();
                finalAngle = currentPitchAngle;
                currentState = FINISHED;
                lcd.clear();
            }
            break;


// ===========================================================
// 7. FINISHED – show smallest downing angle
// ===========================================================
        case FINISHED:
            stopCar();
            lcd.setCursor(0,0); lcd.print("FINISHED");
            lcd.setCursor(0,1);
            lcd.print("MinDown:");
            lcd.print(minDownAngle,1);
            break;
    }
}