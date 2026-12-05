# FUNCTION_REFERENCE.md — 시험에 쓰는 함수 문법 한 장

> [확정] 교재/강의에서 쓴 함수 위주. 예제 코드는 이 USB의 컴파일 성공 스케치에서 발췌한 형태.

## 1. Serial / String
```cpp
Serial.begin(115200);
if (Serial.available()) {
  String cmd = Serial.readStringUntil('\n');   // '\n'은 버려짐
  cmd.trim();                                  // '\r', 공백 제거 (Both NL & CR 대비)
  if (cmd.length() == 0) return;               // 빈 줄 무시
}
Serial.print("값: "); Serial.println(x);       // println(x, HEX/BIN/OCT/DEC), println(f, 2) 소수 2자리
```
| 함수 | 반환 | 예 |
|---|---|---|
| `s.indexOf("@")` / `s.indexOf(',', from)` | 위치, 없으면 **-1** | `int p = s.indexOf('#');` |
| `s.lastIndexOf(',')` | 마지막 위치 | |
| `s.substring(a, b)` | a ≤ i < b (**b 미포함**) | `s.substring(p+1)` = p+1부터 끝 |
| `s.toInt()` / `s.toFloat()` | 숫자 아니면 0 | `"12".toInt()` |
| `s.startsWith("+RCV=")` / `endsWith` | bool | |
| `s.equals("ON")` / `s == "ON"` / `equalsIgnoreCase` | bool | |
| `s.toUpperCase()` / `toLowerCase()` | (s 자체 변경, 반환 X) | `cmd.toUpperCase();` |
| `s.charAt(i)` / `s[i]` | char | |
| `s.length()` | 길이 | LoRa AT+SEND 길이 |
| `s.replace("a","b")` | (s 자체 변경) | |
| `String(3.14159, 2)` | `"3.14"` | 소수 자릿수 |
| `String(255, HEX)` | `"ff"` | UID 변환 시 `< 0x10`이면 앞에 "0" |
| `s.toCharArray(buf, s.length()+1)` | char[]로 | MQTT publish 등 |
| `isDigit(c)` | 숫자 문자인지 | 입력 검사 |

### 프레임 파싱 `@CMD#VAL!` [확정 교재 1·12장]
```cpp
int s = str.indexOf('@'), m = str.indexOf('#'), e = str.indexOf('!');
if (s >= 0 && m > s && e > m) {
  String cmd = str.substring(s + 1, m);   // "LED"
  String val = str.substring(m + 1, e);   // "ON"
}
```
### 계산식 `a op b` (음수 허용) [자체]
```cpp
int opPos = -1;  char op = 0;
for (int i = 1; i < (int)expr.length(); i++) {          // i=1부터: 맨 앞 '-'는 부호
  char c = expr.charAt(i);
  if ((c=='+'||c=='-'||c=='*'||c=='/') && expr.charAt(i-1) != '+' && expr.charAt(i-1) != '-'
      && expr.charAt(i-1) != '*' && expr.charAt(i-1) != '/') { opPos = i; op = c; break; }
}
float a = expr.substring(0, opPos).toFloat(), b = expr.substring(opPos + 1).toFloat();
if (op == '/' && b == 0) → "ERR DIV0"
```
(정식 버전: `04_LoRa_집중대비/03_계산기/` — 공백 제거, 형식 검사 포함, 78개 테스트 통과)

## 2. 디지털 / 아날로그
```cpp
pinMode(D5, OUTPUT);  pinMode(D4, INPUT);  pinMode(D5, INPUT_PULLUP);
digitalWrite(D5, HIGH);  int v = digitalRead(D4);
int adc = analogRead(A0);                    // 0~1023
analogWriteRange(1023);                      // ★ 코어 3.x 기본 255 → 반드시 지정
analogWrite(D5, 512);                        // PWM 0~1023 (D1~D8 사용. D0은 이 USB에서 PWM에 안 씀)
long y = map(adc, 0, 1023, 0, 180);          // 범위 변환
y = constrain(y, 0, 180);
```
- 온보드 LED: `digitalWrite(LED_BUILTIN, LOW)` = **켜짐**
- TMP36: `float v = adc * 3.3 / 1023.0; float t = v * 100 - 50;`

## 3. 시간
```cpp
delay(ms);  delayMicroseconds(us);
unsigned long lastTime = 0;
if (millis() - lastTime >= 1000) { lastTime = millis(); /* 1초마다 */ }
```

## 4. 하드웨어 인터럽트 [확정 8장]
```cpp
volatile bool flag = false;
void IRAM_ATTR isr() { flag = true; }        // ★ setup()보다 위에 정의 (아래면 전방선언 필요)
attachInterrupt(digitalPinToInterrupt(D4), isr, FALLING);  // LOW/CHANGE/RISING/FALLING
detachInterrupt(digitalPinToInterrupt(D4));
// loop: if (flag) { flag = false; ...Serial/LoRa 처리... }
```
- 강의 표기 `ICACHE_RAM_ATTR void isr()`도 컴파일됨. ISR 안 Serial/delay/String 금지. D0 불가.

## 5. 타이머 [확정 9장]
```cpp
#include <Ticker.h>
Ticker ticker;
ticker.attach(1.0, onTick);        // 초 (float)
ticker.attach_ms(200, onTick);     // 밀리초
ticker.once(10, onEnd);            // 1회
ticker.detach();
// Timer1 (하드웨어)
timer1_attachInterrupt(onTimer);   // void IRAM_ATTR onTimer()
timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP);   // 80MHz/16 = 5MHz
timer1_write(5000000);             // 1초 (최대 8388607 ≈ 1.68초)
timer1_disable();
```
| 분주 | 틱 주파수 | 1초 틱 | 최대 주기 |
|---|---|---|---|
| TIM_DIV1 | 80MHz | 80,000,000(초과) | 0.105초 |
| TIM_DIV16 | 5MHz | 5,000,000 | 1.68초 |
| TIM_DIV256 | 312.5kHz | 312,500 | 26.8초 |

## 6. 서보 [확정 7장]
```cpp
#include <Servo.h>
Servo myservo;
myservo.attach(13, 500, 2400);     // D7, 펄스 500~2400us
myservo.write(90);                 // 0~180도
```

## 7. DHT22 [확정 6장]
```cpp
#include <DHT.h>
#define DHTPin 13                  // D7
#define DHTType DHT22
DHT dht(DHTPin, DHTType);
dht.begin();
float h = dht.readHumidity();  float t = dht.readTemperature();   // (true)면 화씨
if (isnan(h) || isnan(t)) { Serial.println("DHT 읽기 실패"); }
// 2초 이상 간격
```

## 8. I2C LCD / BH1750 [확정 10장]
```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);
lcd.init(); lcd.backlight();       // (Wire.begin() 기본 SDA=D2, SCL=D1)
lcd.clear(); lcd.setCursor(0, 0);  // (열, 행) ★ 열이 먼저
lcd.print("Temp:"); lcd.print(t, 1); lcd.print((char)223); lcd.print("C");
byte arrow[8] = {...}; lcd.createChar(0, arrow); lcd.write((byte)0);
// BH1750 raw
Wire.beginTransmission(0x23); Wire.write(0x10); Wire.endTransmission();
delay(180);
Wire.requestFrom(0x23, 2);
if (Wire.available() == 2) {
  byte firstByte = Wire.read();  byte secondByte = Wire.read();   // ★ 따로 읽기 (교재 방식)
  float lux = (firstByte * 256 + secondByte) / 1.2;
}
// (검수 수정: `Wire.read() << 8 | Wire.read()` 한 줄 쓰기는 C++에서 두 read() 호출 순서가 보장되지 않아 바이트가 뒤바뀔 수 있음)
```

## 9. RC522 [확정 11장]
```cpp
#include <SPI.h>
#include <MFRC522.h>
#define SS_PIN 15   // D8
#define RST_PIN 16  // D0
MFRC522 rfid(SS_PIN, RST_PIN);
SPI.begin(); rfid.PCD_Init();
if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
String uid = "";
for (byte i = 0; i < rfid.uid.size; i++) { if (rfid.uid.uidByte[i] < 0x10) uid += "0"; uid += String(rfid.uid.uidByte[i], HEX); }
uid.toUpperCase();
rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
// 블록 R/W: MFRC522::MIFARE_Key key; key.keyByte[i]=0xFF;
// rfid.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, block, &key, &(rfid.uid));
// rfid.MIFARE_Write(block, buf16, 16);  rfid.MIFARE_Read(block, buf18, &size18);  (트레일러 블록 3,7,11,... 금지)
```

## 10. SoftwareSerial / Bluetooth / UART [확정 12·13장]
```cpp
#include <SoftwareSerial.h>
SoftwareSerial Serial3(12, 13);    // RX=D6, TX=D7 (HC-06)
Serial3.begin(9600);               // 과제 13주 57600
if (Serial3.available()) { String s = Serial3.readStringUntil('\n'); s.trim(); }
Serial3.print("!dhtTEMP@24.5#");
```
HC-06 AT (연결 끊긴 상태): `AT` → OK, `AT+NAMEkhj9080`, `AT+PIN1183`, `AT+BAUD7`(57600) — 4=9600, 6=38400, 7=57600, 8=115200
보드 간 UART: A의 TX → B의 RX, A의 RX ← B의 TX, **GND 공통**.

## 11. LoRa RYLR896 [확정 14장] → 상세 `04_LoRa_집중대비/LORA_PROTOCOL.md`
```cpp
#include <SoftwareSerial.h>
#define RxPin 12   // D6 ← 모듈 TXD
#define TxPin 14   // D5 → 모듈 RXD
SoftwareSerial Serial2(RxPin, TxPin);
Serial2.begin(115200);
sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
sendData("AT+BAND=920900000\r\n", 300, DEBUG);
sendData("AT+ADDRESS=116\r\n", 300, DEBUG);
sendData("AT+NETWORKID=6\r\n", 300, DEBUG);
Serial2.print("AT+SEND=115," + String(msg.length()) + "," + msg + "\r\n");
// 수신: +RCV=115,5,HELLO,-40,11
```
| AT 명령 | 의미 | AT 명령 | 의미 |
|---|---|---|---|
| `AT` | 연결 확인 → +OK | `AT+ADDRESS=n` / `?` | 주소 0~65535 |
| `AT+RESET` | 재시작 → +RESET, +READY | `AT+NETWORKID=n` / `?` | 네트워크 0~16 |
| `AT+PARAMETER=SF,BW,CR,Preamble` | 10,7,1,7 (SF10, 125kHz, 4/5, 7) | `AT+BAND=920900000` | 주파수 Hz |
| `AT+SEND=addr,len,data` | 송신 (240바이트 이하) | `AT+IPR=115200` | UART 속도 |
| `AT+CRFOP=15` | 출력 0~15 dBm | `AT+VER?` | 펌웨어 버전 |
| `AT+MODE=0/1` | 송수신/수면 | `AT+FACTORY` | 공장 초기화 (BAND 915MHz, SF12, NETWORKID 0으로 바뀜 → 재설정 필요) |
| `AT+CPIN=<32자 HEX>` | AES128 암호 (강의에만) | `AT+SEND=0,...` | 주소 0 = 모든 주소로 전송 |

조회는 `?` (예: `AT+NETWORKID?` → `+NETWORK=6`). 다음 명령은 `+OK`를 받은 뒤에.

## 12. 수면 [확정 15장]
```cpp
ESP.deepSleep(30e6);               // 30초 (마이크로초) — D0↔RST 연결 필요, 깨면 setup부터
ESP.deepSleep(0);                  // 외부 리셋(RST)까지 무한 수면
WiFi.forceSleepBegin(); delay(1);  // 모뎀 수면 (WiFi만 끔)
WiFi.forceSleepWake();
String r = ESP.getResetReason();   // "Deep-Sleep Wake", "External System" 등
```

## 13. WiFi / MQTT (참고 — 시험장 실행 불가)
```cpp
WiFi.mode(WIFI_STA); WiFi.begin(ssid, password); while (WiFi.status() != WL_CONNECTED) delay(500);
client.setServer("test.mosquitto.org", 1883); client.setCallback(callback);
client.publish("nodeMCU/temp", msg); client.subscribe("nodeMCU/led"); client.loop();
void callback(char* topic, byte* payload, unsigned int length) { String s=""; for (unsigned int i=0;i<length;i++) s+=(char)payload[i]; }
```
→ 시험에서 MQTT 문제가 나오면 **같은 로직을 LoRa/Serial로 바꾼 버전** 사용 (`03_실제수업_과제/T??_B_Serial`, `T??_C_LoRa_*`)
