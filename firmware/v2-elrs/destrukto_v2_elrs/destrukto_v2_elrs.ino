#include <AlfredoCRSF.h>
#include <HardwareSerial.h>
#include <Arduino.h>
#include <ESP32Servo.h>

#define PIN_RX 25 //here TX from reciver
#define PIN_TX 32 //here RX from reciver
#define PWMA_PIN 22
#define AIN1_PIN 18
#define AIN2_PIN 5
#define PWMB_PIN 23
#define BIN1_PIN 19
#define BIN2_PIN 21
#define LED 17

//Controler 
int rX;
int rY;
int lY;
bool lButton = 0;
bool rButton = 0;
int lSwitch = 0;
int rSwitch = 0;
bool reset = 0;

//BLDC MOTOR
Servo esc;
int throttleValue = 0;
int throttleValueBoost = 0;
const int throttlePin = 33; // Pin do sterowania gazem (PWM)
const int minThrottle = 1400; // Minimalna wartość PWM
const int maxThrottle = 2000; // Maksymalna wartość PWM

//MOTOR wheel
const int motorFreq = 800;
const int motorResolution = 8;
const int motorAChannel = 3;
const int motorBChannel = 4;
int motorAPWM = 0;
int motorBPWM = 0;
bool motorDir = true; //Kierunek obrotu kół, jak true to do przodu jak false do tyłu 

//Watch dog
bool connect = 0; 

HardwareSerial crsfSerial(1);
AlfredoCRSF crsf;

void setup(){
  Serial.begin(115200);

  crsfSerial.begin(CRSF_BAUDRATE, SERIAL_8N1, PIN_RX, PIN_TX);
  if (!crsfSerial) while (1) Serial.println("Invalid crsfSerial configuration");
  crsf.begin(crsfSerial);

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

void loop(){
  crsf.update();
  Mapping();
  watch_dog();
  if(crsf.isLinkUp()){
    Steering();
    reset_esp();
    //printChannels(); //zakomentować jeżeli nie ma wypisywać wszystkich kanałów
    printOutput();    //zakomentować jeżeli nie ma wypisywać wszystkich wyjść
  }
}

void Mapping(){
  //Right stick
  rX = map(crsf.getChannel(1), 990, 2011, -255, 255);
  rY = map(crsf.getChannel(2), 990, 2011, -255, 255);
  
  //Left stick
  lY = map(crsf.getChannel(3), 990, 2011, 0, 100);
  
  //Buttons
  rButton = map(crsf.getChannel(8), 1000, 2000, 0, 1);
  lButton = map(crsf.getChannel(5), 1000, 2000, 0, 1);
  
  //Switchs
  if(crsf.getChannel(7)==1000)
     rSwitch = 0;
  else if (crsf.getChannel(7)==1503)
     rSwitch = 1;
  else
     rSwitch = 2;

  if(crsf.getChannel(6)==1000)
     lSwitch = 0;
  else if (crsf.getChannel(6)==1503)
     lSwitch = 1;
  else
     lSwitch = 2;
}

void Steering(){
  //Zmiana sterowania na odwrócone
  if (rButton) 
    rY *= -1;
    rX *= -1;

  //Kierunek kół 
  if (rY < 1) 
    motorDir = true;
  else if (rY > 1) 
    motorDir = false;
  
  int speedX = abs(rX); //Wartość bezwględna
  int speedY = abs(rY);

  //Sterowanie kierunkami jazdy
  if (rX < -8) {
    motorAPWM = speedY - speedX;
    motorBPWM = speedY + speedX;
  } else if (rX > 8) {
    motorAPWM = speedY + speedX;
    motorBPWM = speedY - speedX;
  } else {
    motorAPWM = speedY;
    motorBPWM = speedY;
  }

  motorAPWM = constrain(motorAPWM, 0, 255); //Sprawdzenie czy na pewno są w zakresie 0-255
  motorBPWM = constrain(motorBPWM, 0, 255);

  moveMotors(motorAPWM, motorBPWM, motorDir);

  //BLDC STEROWANIE 
  if (lButton && (lY > 10)){
    throttleValueBoost = map(66+lY, 76, 165, throttleValue, maxThrottle);
    esc.write(throttleValueBoost); // Ustaw wartość PWM dla ESC
    //Serial.println("Wartość gazu ustawiona na: " + String(throttleValueBoost));
  }
  else if(lButton){
    throttleValue = map(66, 0, 255, minThrottle, maxThrottle); // Ustaw prędkość na 30%
    esc.write(throttleValue); // Włącz silnik na 30% prędkości
    //Serial.println("Wartość gazu ustawiona na 30%: " + String(throttleValue));
  }
  else{
    esc.write(minThrottle); // Wyłącz silnik
    //Serial.println("Silnik został wyłączony.");
  }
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
  if(!crsf.isLinkUp() && connect){
    Serial.println("Fuck up");
    digitalWrite(AIN1_PIN, LOW);
    digitalWrite(AIN2_PIN, LOW);
    digitalWrite(BIN1_PIN, LOW);
    digitalWrite(BIN2_PIN, LOW);
    esc.write(minThrottle);
    digitalWrite(LED,HIGH);
  }
  else if (!crsf.isLinkUp()){
    Serial.println("Not connected");
  }
  else{
    //Serial.println("Connected");
    digitalWrite(LED,LOW);
    connect = 1;
  }
}

void reset_esp(){
  if (lSwitch==2 && rSwitch==2){
    Serial.println("Reset");
    digitalWrite(AIN1_PIN, LOW);
    digitalWrite(AIN2_PIN, LOW);
    digitalWrite(BIN1_PIN, LOW);
    digitalWrite(BIN2_PIN, LOW);
    esc.write(minThrottle);
    digitalWrite(LED,LOW);
    ESP.restart();
    delay (2000);
  }
}

void printChannels(){
 /* for (int ChannelNum = 1; ChannelNum <= 10; ChannelNum++)
  {
    Serial.print("H");
    Serial.print(ChannelNum);
    Serial.print(":");
    Serial.print(crsf.getChannel(ChannelNum));
    Serial.print(", ");
  }
  */
  Serial.println(" ");
  Serial.print("rX:");  Serial.print(rX);
  Serial.print(", rY:");  Serial.print(rY);
  Serial.print(", LY:");  Serial.print(lY);
  Serial.print(", rButton:"); Serial.print(rButton);
  Serial.print(", LButton:"); Serial.print(lButton);
  Serial.print(", rSwitch:"); Serial.print(rSwitch);
  Serial.print(", LSwitch:"); Serial.print(lSwitch);
  Serial.println(" ");
}

void printOutput(){
  Serial.print("APWM: ");
  Serial.print(motorAPWM);
  Serial.print(", BPWM: ");
  Serial.print(motorBPWM);
  Serial.print(", Kierunek: ");
  Serial.print(motorDir);
  Serial.print(", BLDCBoost: ");
  Serial.print(throttleValueBoost);
  Serial.println(" ");
}
  







