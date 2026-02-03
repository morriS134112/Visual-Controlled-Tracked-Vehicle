#include <Servo.h>
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

BluetoothSerial SerialBT;
Servo myservo;  // 建立伺服馬達控制
char cmd;
// 伺服馬達的連接 GPIO
static const int servoPin = 13;
int pos = 0;
void setup() {
  SerialBT.begin("ESP321"); //Bluetooth device name
  myservo.attach(servoPin);  // 將伺服馬達連接的GPIO pin連接伺服物件
  Serial.begin(115200);//序列阜連線速率
}

void loop() {
    if (SerialBT.available()) {
    cmd = SerialBT.read();
    switch(cmd) {                            //   
   
      case 'G' :   //1~9
        for(pos = 0; pos < 55; pos += 1)
        myservo.write(pos);
        delay(200);
        break;
      
      case 'O' : // 1~9
        for(pos = 55; pos > 0; pos -= 1)
        myservo.write(pos);
        delay(200);
        break;
    }
  }
}
