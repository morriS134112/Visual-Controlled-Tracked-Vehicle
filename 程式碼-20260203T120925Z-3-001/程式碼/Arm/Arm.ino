#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

BluetoothSerial SerialBT;
// 接收序列埠值的變數
char cmd;
// 設定啟動或停止馬達的參數
// 一開始先設定成「停止」
boolean run = false;

// 左馬達
 //控制設定
const byte LEFT1 = 13;
const byte LEFT2 = 12;
const byte LEFT_PWM = 32;

 
// 設定PWM輸出值（註：FA-130馬達供電不要超過3v）
byte motorSpeed = 1;
void bfer() {
 ledcWrite(0,0);
}

void forward() {  // 馬達轉向：前進
 digitalWrite(LEFT1, HIGH);
 digitalWrite(LEFT2, LOW);
}
 
void backward() { // 馬達轉向：後退
 digitalWrite(LEFT1, LOW);
 digitalWrite(LEFT2, HIGH);
}
void sttop() { // 馬達轉向：後退
 digitalWrite(LEFT1, LOW);
 digitalWrite(LEFT2, LOW);
}
void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32test"); //Bluetooth device name
  pinMode(LEFT1, OUTPUT);
  pinMode(LEFT2, OUTPUT);
  pinMode(LEFT_PWM, OUTPUT);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(LEFT_PWM, 0);
}
void loop() {
if (SerialBT.available()) {
cmd = SerialBT.read();
bfer();
delay(200);
switch (cmd) {
      case 'w':   // 接收到'w'，前進。
        forward();
        run = true;
        break;
      case 'b':   // 接收到'b'，後退。
        backward();
        run = true; // 啟動馬達
        break;
      case 's':
        sttop();
        run = true;  // 停止馬達
        break;
    }
  }
if (run) {  
    // 如果要啟動馬達…
    // 向馬達輸出指定的類比電壓值
    ledcWrite(0, motorSpeed);
}
 else {
    // 否則…
    // 將馬達的電壓值設定成0
    ledcWrite(0,0);
  }
}
