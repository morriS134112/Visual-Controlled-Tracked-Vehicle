#include "BluetoothSerial.h"
#include <ESP32Servo.h>

BluetoothSerial SerialBT;  //藍芽參數

char cmd;                  //接收序列埠值的變數

boolean Car_run = false;  //設定車輛馬達啟動開關，一開始先設定成「停止」
boolean Arm_run = false;  //設定手臂馬達啟動開關，一開始先設定成「停止」

const byte LEFT1 = 14;    //車輛左馬達接腳
const byte LEFT2 = 27;    //車輛左馬達接腳
const byte LEFT_PWM = 26; //車輛左馬達接腳

const byte RIGHT1 = 25;    //車輛右馬達接腳
const byte RIGHT2 = 33;    //車輛右馬達接腳
const byte RIGHT_PWM = 32; //車輛右馬達接腳

const byte ARM1 = 17;    //手臂馬達接腳
const byte ARM2 = 16;    //手臂馬達接腳
const byte ARM_PWM = 4;  //手臂馬達接腳

byte Car_motorSpeed = 254;  //設定車輛PWM輸出值
byte Arm_motorSpeed = 215;  //設定手臂PWM輸出值

//////////////////////////////////////////////////////////

//緩衝
void Buffer() {
  ledcWrite(1, 0);
  ledcWrite(2, 0);
  ledcWrite(3, 0);
}

//馬達轉向：車子前進
void Forward() {  
  digitalWrite(LEFT1, HIGH);
  digitalWrite(LEFT2, LOW);
  digitalWrite(RIGHT1, HIGH);
  digitalWrite(RIGHT2, LOW);
}

//馬達轉向：車子後退
void Backward() { 
  digitalWrite(LEFT1, LOW);
  digitalWrite(LEFT2, HIGH);
  digitalWrite(RIGHT1, LOW);
  digitalWrite(RIGHT2, HIGH);
}

//馬達轉向：車子左轉
void TurnLeft() { 
  digitalWrite(LEFT1, HIGH);
  digitalWrite(LEFT2, LOW);
  digitalWrite(RIGHT1, LOW);
  digitalWrite(RIGHT2, HIGH);
}

//馬達轉向：車子右轉
void TurnRight() {  
  digitalWrite(LEFT1, LOW);
  digitalWrite(LEFT2, HIGH);
  digitalWrite(RIGHT1, HIGH);
  digitalWrite(RIGHT2, LOW);
}

//車子停止
void Car_stop() {  
  digitalWrite(LEFT1, LOW);
  digitalWrite(LEFT2, LOW);
  digitalWrite(RIGHT1, LOW);
  digitalWrite(RIGHT2, LOW);
}

//////////////////////////////////////////////////////////

//手臂馬達向下
void Down() {  
  digitalWrite(ARM1, HIGH);
  digitalWrite(ARM2, LOW);
}

//手臂馬達向上
void Up() { 
  digitalWrite(ARM1, LOW);
  digitalWrite(ARM2, HIGH);
}

//手臂馬達停止
void Arm_stop() { 
  digitalWrite(ARM1, LOW);
  digitalWrite(ARM2, LOW);
}

void setup() {
  
  Serial.begin(115200);      //設置藍芽鮑率
  SerialBT.begin("ESP32");   //藍芽裝置名稱

  pinMode(2, OUTPUT);  //切換模式燈
  
  pinMode(LEFT1, OUTPUT);    //車體左馬達PinMode設定
  pinMode(LEFT2, OUTPUT);    
  pinMode(LEFT_PWM, OUTPUT); 
  
  pinMode(RIGHT1, OUTPUT);    //車體右馬達PinMode設定
  pinMode(RIGHT2, OUTPUT);    
  pinMode(RIGHT_PWM, OUTPUT); 
  
  pinMode(ARM1, OUTPUT);    //手臂馬達PinMode設定
  pinMode(ARM2, OUTPUT);    
  pinMode(ARM_PWM, OUTPUT); 
  
  //PWM設定
  ledcSetup(1, 5000, 8);
  ledcSetup(2, 5000, 8);
  ledcSetup(3, 5000, 8);
  ledcAttachPin(LEFT_PWM, 1);
  ledcAttachPin(RIGHT_PWM, 2);
  ledcAttachPin(ARM_PWM, 3);
}

void loop() {
  if (SerialBT.available()) {
    cmd = SerialBT.read();
    //Buffer();
    switch (cmd) {
      case 'W':   //接收到'W'，車體前進。
        Forward();
        Car_run = true; //啟動馬達
        break;
        
      case 'S':   //接收到'S'，車體後退。
        Backward();
        Car_run = true; //啟動馬達
        break;
        
      case 'A':   //接收到'A'，車體左轉。
        TurnLeft();
        Car_run = true; //啟動馬達
        break;
        
      case 'D':   //接收到'D'，車體右轉。
        TurnRight();
        Car_run = true; //啟動馬達
        break;

      case 'P':   //接收到'P'，車體停止。
        Car_stop();
        Car_run = false;
        break;
////////////////////////////////////////////////////////// 
      case 'Z':   //接收到'Z'，手臂向下。
        Down();
        Arm_run = true; //啟動馬達
        break;
        
      case 'X':   //接收到'X'，手臂向上。
        Up();
        Arm_run = true; //啟動馬達
        break;
        
      case 'I':   //接收到'I'，手臂停止。
        Arm_stop();
        Arm_run = false;
        break;
//////////////////////////////////////////////////////////
      case 'M':  //接收到'M'，切換燈亮。
        digitalWrite(2, HIGH);
        break;
        
      case 'N':  //接收到'N'，切換燈滅。
        digitalWrite(2, LOW);
        break;
/////////////////////////////////////////////////////////
      case 'B':
      Down();
      ledcWrite(3, Arm_motorSpeed);
      Forward();
      ledcWrite(1, Car_motorSpeed);
      ledcWrite(2, Car_motorSpeed);
      delay(3000);
      Up();
      delay(2500);
      Arm_stop();
      ledcWrite(3, 0);
      delay(2000);
      Car_stop();
      ledcWrite(1, 0);
      ledcWrite(2, 0);
      break;
    }
  }
//////////////////////////啟動車體////////////////////////////////
  if (Car_run) {
    delay(400);
    ledcWrite(1, Car_motorSpeed);
    ledcWrite(2, Car_motorSpeed);
  }
  else {
    ledcWrite(1, 0);
    ledcWrite(2, 0);
  }
//////////////////////////啟動手臂////////////////////////////////
  if (Arm_run) {
    ledcWrite(3, Arm_motorSpeed);
  }
  else {
    ledcWrite(3, 0);
  }

}
