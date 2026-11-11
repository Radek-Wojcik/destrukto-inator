#include <Ps3Controller.h>
#include <Arduino.h>
#include <ESP32Servo.h>

#define PWMA_PIN 22
#define AIN1_PIN 18
#define AIN2_PIN 5
#define PWMB_PIN 23
#define BIN1_PIN 19
#define BIN2_PIN 21
#define LED 2

//BLDC MOTOR
Servo esc;
const int throttlePin = 5; // Pin do sterowania gazem (PWM)
const int minThrottle = 1500; // Minimalna wartość PWM
const int maxThrottle = 2000; // Maksymalna wartość PWM
bool motorEnabled = false;

//WATCHDOG
int warning = 20000; //ostrzerzenie przed rozłączeniem 
int disconnect = 30000; //rozłączenie 
unsigned long lastEventTime = 0; //czas od odtatniego sygnału z kontrolera

//PS3 CONTROLLER
int battery = 0;
int player = 1;

//MOTOR KOŁA
const int motorFreq = 800;
const int motorResolution = 8;
const int motorAChannel = 3;
const int motorBChannel = 4;
int motorAPWM = 0;
int motorBPWM = 0;
bool motorDir = true;
int rightX = 0;
int rightY = 0;
bool invertRightY = false;

void notify() {
  if (Ps3.event.button_down.select) {
    // Zmiana stanu flagi odwrócenia rightY
    invertRightY = !invertRightY;
    Serial.println("Zmieniono stan odwrócenia rightY.");
  }
  
  rightX = Ps3.data.analog.stick.rx;
  rightY = Ps3.data.analog.stick.ry;

  if (invertRightY) {
    rightY *= -1;
    rightX *= -1;
  }

  if (rightY < 20) {
    motorDir = true;
  } else if (rightY > 20) {
    motorDir = false;
  }

  int speedX = abs(rightX) * 2;
  int speedY = abs(rightY) * 2;

  if (rightX < -25) {
    motorAPWM =  0.7 * speedY - 0.7 * speedX;
    motorBPWM =  0.7 * speedY + 0.7 * speedX;
  } else if (rightX > 25) {
    motorAPWM =  0.7 * speedY + 0.7 * speedX;
    motorBPWM =  0.7 * speedY - 0.7 * speedX;
  } else {
    motorAPWM = speedY;
    motorBPWM = speedY;
  }

  motorAPWM = constrain(motorAPWM - 110, 0, 255);
  motorBPWM = constrain(motorBPWM - 110, 0, 255);

  if (Ps3.event.button_down.start) {
    if (motorEnabled) {
      motorEnabled = false;
      esc.writeMicroseconds(minThrottle); // Wyłącz silnik
      Serial.println("Silnik został wyłączony.");
    } else {
      motorEnabled = true;
      int throttleValue = map(76, 0, 255, minThrottle, maxThrottle); // Ustaw prędkość na 30%
      esc.writeMicroseconds(throttleValue); // Włącz silnik na 30% prędkości
      Serial.println("Silnik został włączony na 30% prędkości.");
    }
  }
  if (motorEnabled && Ps3.event.analog_changed.button.l2) {
    int val = Ps3.data.analog.button.l2; // Odczytaj wartość analogowa z przycisku L2
    if(val>=76){
    int throttleValue = map(val, 0, 255, minThrottle, maxThrottle); // Przekształć na zakres PWM
    esc.writeMicroseconds(throttleValue); // Ustaw wartość PWM dla ESC
    Serial.println("Wartość gazu ustawiona na: " + String(throttleValue));
    }
  }

  moveMotors(motorAPWM, motorBPWM, motorDir);
/*
  if (rightX > 5 || rightX < 5) {
    Serial.print("X value = ");
    Serial.print(rightX);
  }
  if (rightY > 5 || rightY < 5) {
    Serial.print(" - Y value = ");
    Serial.print(rightY);
  }
  if (motorAPWM > 5 || motorAPWM < 5) {
    Serial.print(" - Motor A = ");
    Serial.print(motorAPWM);
  }
  if (motorBPWM > 5 || motorBPWM < 5) {
    Serial.print(" - Motor B = ");
    Serial.println(motorBPWM);
  }
  if (abs(Ps3.event.analog_changed.button.l2)) {
    Serial.print("Pressing the left trigger button: ");
    Serial.println(Ps3.data.analog.button.l2, DEC);
  }
*/
  watch_dog();
}

void onConnect() {
  Serial.println("Connected.");
  lastEventTime = millis();
  if (battery == ps3_status_battery_charging) Serial.println("charging");
    else if (battery == ps3_status_battery_full) Serial.println("FULL");
    else if (battery == ps3_status_battery_high) Serial.println("HIGH");
    else if (battery == ps3_status_battery_low) Serial.println("LOW");
    else if (battery == ps3_status_battery_dying) Serial.println("DYING");
    else if (battery == ps3_status_battery_shutdown) Serial.println("SHUTDOWN");
}

void moveMotors(int mtrAspeed, int mtrBspeed, bool mtrdir) {
  if (!mtrdir) {
    digitalWrite(AIN1_PIN, HIGH);
    digitalWrite(AIN2_PIN, LOW);
    digitalWrite(BIN1_PIN, HIGH);
    digitalWrite(BIN2_PIN, LOW);
  } else {
    digitalWrite(AIN1_PIN, LOW);
    digitalWrite(AIN2_PIN, HIGH);
    digitalWrite(BIN1_PIN, LOW);
    digitalWrite(BIN2_PIN, HIGH);
  }

  ledcWrite(motorAChannel, mtrAspeed);
  ledcWrite(motorBChannel, mtrBspeed);
}

void watch_dog(){

 // Serial.println(millis() - lastEventTime);
  if(Ps3.data.analog.stick.rx > 10 or Ps3.data.analog.stick.rx < -10 or 
    Ps3.data.analog.stick.ry > 10 or Ps3.data.analog.stick.ry < -10 or 
    Ps3.data.analog.stick.lx > 10 or Ps3.data.analog.stick.lx < -10 or 
    Ps3.data.analog.stick.ly > 10 or Ps3.data.analog.stick.ly < -10 or 
    Ps3.data.analog.button.l2 > 3 or Ps3.data.analog.button.r2 > 3 or 
    Ps3.data.analog.button.l1 > 3 or Ps3.data.analog.button.r1 > 3 or
    Ps3.event.analog_changed.button.triangle or Ps3.event.analog_changed.button.circle or 
    Ps3.event.analog_changed.button.cross or Ps3.event.analog_changed.button.square){
      lastEventTime = millis();
      digitalWrite(LED,LOW);
  }
  
  if (millis() - lastEventTime > warning){  
    Serial.println("BBRRRRRRRRRRRRRR");  
    digitalWrite(LED,HIGH);
  }

  if (millis() - lastEventTime > disconnect) { // Ostatnie zdarzenie było zbyt dawno, więc uznajemy, że kontroler jest rozłączony
    Serial.println("Kontroler PS3 został rozłączony.");

    digitalWrite(AIN1_PIN, LOW);
    digitalWrite(AIN2_PIN, LOW);
    digitalWrite(BIN1_PIN, LOW);
    digitalWrite(BIN2_PIN, LOW);
    esc.writeMicroseconds(minThrottle);
    digitalWrite(LED,LOW);

    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);

  Ps3.attach(notify);
  Ps3.attachOnConnect(onConnect);
  Ps3.begin("00:00:00:00:00:00");

  pinMode(PWMA_PIN, OUTPUT);
  pinMode(PWMB_PIN, OUTPUT);
  pinMode(AIN1_PIN, OUTPUT);
  pinMode(AIN2_PIN, OUTPUT);
  pinMode(BIN1_PIN, OUTPUT);
  pinMode(BIN2_PIN, OUTPUT);
  pinMode(LED,OUTPUT);

  ledcSetup(motorAChannel, motorFreq, motorResolution);
  ledcSetup(motorBChannel, motorFreq, motorResolution);

  ledcAttachPin(PWMA_PIN, motorAChannel);
  ledcAttachPin(PWMB_PIN, motorBChannel);

  // Inicjalizacja ESC
  esc.attach(throttlePin, minThrottle, maxThrottle);
  esc.writeMicroseconds(minThrottle); // Wyłącz silnik na początku

  Serial.println("Ready.");
}

void loop() {
  if (!Ps3.isConnected()){
    return;
  }
 
  Ps3.setPlayer(player);

  player += 1;
  if (player > 10) player = 0;

  delay(500);
  
}
