#include <NewPing.h>
#define TRIG_PIN    15          // trigger Pin
#define ECHO_PIN    14          // Echo Pin
#define MAX_DISTANCE 200        // Maximum distance we want to ping for (in centimeters). Maximum sensor distance is rated at 400-500cm.
#include "BluetoothSerial.h"

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif
int i = 0;
BluetoothSerial SerialBT;
NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DISTANCE);    // 設定 NewPing 物件，並給與最遠測試距離

void setup() {
  Serial.begin(115200);         // 開啟串列埠顯示 ping 的距離值
  SerialBT.begin("Cam"); //Bluetooth device name
}

void loop() {
  delay(50);                        // 等待 50 毫秒，需大於前程式說明的 29 秒
  unsigned int uS = sonar.ping();   // 送出 ping，並取得微秒 microseconds(uS) 時間
  Serial.print("Ping: ");
  Serial.print(uS);    // 換算時間為公分，如顯示 0，表示超出距離範圍
  Serial.println("cm");
  if((uS > 1000) && (uS < 1750)){
    if(i % 20==0){
      SerialBT.write('h');
      SerialBT.write(' ');
    }
   i++;
  }
  if((uS < 1000) && (uS !=0)){
    SerialBT.write('a');
    SerialBT.write(' ');
    delay(200);
  }
}
