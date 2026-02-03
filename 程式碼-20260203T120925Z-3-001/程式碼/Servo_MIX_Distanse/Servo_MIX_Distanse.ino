#include <Servo.h>
#include "BluetoothSerial.h"
#include <NewPing.h>
#define TRIG_PIN    13          // trigger Pin
#define ECHO_PIN    27          // Echo Pin
#define MAX_DISTANCE 200

NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DISTANCE);


BluetoothSerial SerialBT;
Servo myservo;
int i = 0;
int pos = 0;  
char cmd;
static const int servoPin = 14;


void setup() {
  SerialBT.begin("ESP32test"); //Bluetooth device name
  myservo.attach(servoPin);  // 將伺服馬達連接的GPIO pin連接伺服物件
  Serial.begin(115200);//序列阜連線速率
}

void loop() {
  
  delay(50);                        // 等待 50 毫秒，需大於前程式說明的 29 秒
  unsigned int uS = sonar.ping();   // 送出 ping，並取得微秒 microseconds(uS) 時間
  if((uS > 1000) && (uS < 1750))
  {
    if(i % 30==0)
    {
      SerialBT.write('R');
    }
   i++;
  }
  if((uS < 1000) && (uS !=0) && (i % 20==0))
  {
    SerialBT.write('T');
  }
  
  if (SerialBT.available()) 
  {
    cmd = SerialBT.read();
    switch(cmd) {
      case 'G' :   //1~9
        pos = 64;
        myservo.write(pos);
        break;
      
      case 'O' : // 1~9
        pos = 20;
        myservo.write(pos);
        break;
    }
  }
}
