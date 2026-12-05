# CH06 ESP8266 NodeMCU 아날로그 입력제어 조사 보고서

## 0. 조사 대상
- **강의 PDF**: `[6주] 사물인터넷및실습_아날로그입력.pdf`, 총 30쪽, **p.1~30 전부 확인**
  - 확인 방법: Windows PDF API로 PNG를 만들어(scratchpad `lec06\pNNN.png`) 이미지로 읽었고, `_text/[6주]...txt`로 코드 기호를 대조함.
- **교재**: 제6장 "ESP8266 NodeMCU 아날로그 입력제어"
  - 6.1 아날로그 입력 함수 / 6.2 아날로그 입력 / 6.3 온도센서(TMP36, DHT22) / 6.4 가변저항 / 6.5 NodeMCU를 사용한 아날로그 입력 제어 실습(실험 6-1~6-5) / 6.6 MQTT 프로토콜을 사용하여 NodeMCU 아날로그 입력 제어 실습(실험 6-6)
  - 인쇄 쪽수 **pp.166~189**, PDF **p174~p197**. 오프셋 +8이 맞음. p198(교재 190쪽)부터는 제7장 아날로그 출력이며 첫 쪽만 확인함.
  - 교재 텍스트 대조 파일 `_text/사물인터넷_기울기 보정.txt`가 **0바이트(빈 파일)** 여서 교재 코드는 스캔 이미지만 보고 판독함.

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **아날로그 입력 핀은 A0 하나뿐이다** (빨간 글씨 강조). 보드 라벨 A0 = GPIO 표기 ADC0 (핀맵에서는 TOUT/ADC0).
- 함수 원형 **`int analogRead(pinNum)`**: 지정된 핀으로 입력된 아날로그 값을 읽음. 매개변수 pinNum은 값을 읽을 핀 번호(A0)이고, 반환값 value는 **0~1023 (10비트 ADC 범위)** 이다 (강의 p.3, 교재 표 6.1).
- **ADC(Analog-Digital Converter)**: 연속적인 아날로그 신호를 MCU가 인지할 수 있는 디지털 값으로 바꾸는 장치. NodeMCU에 **ADC가 내장**되어 있다 (밑줄 강조).
- **2비트 ADC 예시**: 0~3.3V를 4등분하면 간격 = 3.3/2² = 0.825V. 구간 경계는 0.825 / 1.65 / 2.475 / 3.3이고 각각 00·01·10·11에 매핑된다.
- **v비트 ADC 일반화**: 진폭을 2^v 단계로 나누어 출력값이 0 ~ (2^v − 1)이 된다. v가 클수록 정밀도가 높다 (교재 p.169).
- **ESP8266 NodeMCU ADC 사양** (강의 p.6, 교재 p.169~170)
  - 아날로그 입력 핀 1개(A0), 10비트 해상도의 10비트 ADC 내장, 변환값 0~1023 (= 2^10 − 1)
  - **입력 전압 범위 0~3.3V**. 기준 전압을 1024 등분하며 Vref = 3.3V이다. 3.3V는 1023, 0V는 0, 1.65V는 512로 변환된다.
  - 강의·교재 모두 "칩 자체 ADC는 0~1V이고 NodeMCU 보드의 분압 회로 덕분에 0~3.3V"라는 설명은 **없다**. 0~3.3V만 나온다.
- **TMP36 온도센서** (강의 p.7, 교재 그림 6.5): 저전압 정밀 온도센서이다.
  - 핀: 1 = 입력전압(교재: 전원 3.3V), 2 = 출력, 3 = GND
  - 특성: 2.7~5.5V에서 동작, 섭씨 온도 측정, **+10mV/°C 선형 특성**, 25°C에서 ±1°C 정확도, 측정범위 −40~125°C, 원격 응용에 적합, 50µA 미만 소모 전류
  - 사용하는 센서는 **LM35가 아니라 TMP36** 이다.
- **온도 계산식** (강의 p.8)
  - `Voltage[V] = getTempC*3.3/1023`
  - `TempC[°C] = voltage[V]*100 - 50`
  - 교재 p.171에는 `temp [C°] = 100*voltage [V] * 100 - 50`이라고 **오식**되어 있다(100이 두 번 들어감). 교재 코드는 `voltage *100 - 50`으로 맞게 되어 있다.
  - 그래프는 TMP36(b선), +Vs = 3V 조건이다. 0.5V일 때 0°C, 1.0V일 때 50°C.
- **가변저항(Potentiometer, variable resistor)** (강의 p.9~10, 교재 6.4)
  - 1·3번 핀 사이는 고정 저항이고 2번 핀(와이퍼)의 위치로 저항값을 조절한다.
  - 예: 10kΩ에서 1–2 사이가 4kΩ이면 2–3 사이는 6kΩ이다. 3.3V를 걸면 전류는 0.33mA이고 전압은 1.32V와 1.98V로 분배된다.
  - 전압 계산: `3.3[V] : 1023 = Voltage[V] : getVarR` 이므로 `voltage[V] = getVarR*3.3/1023`
  - 강의 p.10에는 "아두이노 아날로그 입력 핀"이라는 표현이 남아 있다. 교재는 "NodeMCU A0 핀"이다.
  - 강의·교재 모두 "anlogRead()" 오타가 그대로 있다(설명문만 해당, 코드는 정상).
- **DHT11 / DHT22 온습도 센서** (강의 p.28~30 [추가 내용], 교재 p.172~173)
  - 온도와 상대습도를 측정한다. **아날로그를 디지털로 변환해 디지털 신호로 내보내는 칩이 들어 있다**(빨간 글씨 강조). 그래서 TMP36처럼 온도를 계산하는 절차가 필요 없다.
  - DHT22는 DHT11보다 해상도가 높고 측정 범위가 넓다.
  - 핀: 1 = 전원(강의는 3~6V, 교재는 3.3V), 2 = 출력, 3 = 연결 없음(NC), 4 = GND
- **DHT 라이브러리**: Adafruit의 DHT 라이브러리를 쓴다. 라이브러리 매니저에서 "DHT"로 검색해 **"DHT sensor library by Adafruit"** 최신 버전을 설치한다. 스크린샷에는 **1.4.6 설치됨**, Arduino IDE 2.3.2, 보드 "NodeMCU 1.0 (ESP-12E Module)"이 보인다.
  - `#include "DHT.h"`
  - 객체 생성: `DHT dht(DHTPin, DHTType);`, `#define DHTType DHT22`
  - `dht.begin()`, `dht.readHumidity()`, `dht.readTemperature()`
  - 비슷한 이름의 "DHT sensor library for ESPx by beegee_tokyo"도 검색 목록에 나오지만 **사용하지 않는다**.
- **map() 함수는 6장 강의와 교재 어디에도 쓰이지 않는다.** RGB LED 실험은 if-else 구간 비교를 쓴다.

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH06-01 | TMP36 온도센서 온도 값 출력 | 강의 [실습1] p.12~14 / 교재 실험 6-1 pp.175~176 (PDF p183~184) | TMP36, NodeMCU | 없음 | TMP36 1-3V, 2-A0, 3-GND | analogRead, String() | 전체 / `CH06-01_TMP36_lec.txt`, `CH06-01_TMP36_book.txt` (공백만 다름) | 아니오 | 온도 임계값 알람, LoRa 전송 |
| CH06-02 | 가변저항 10비트 ADC 값과 전압(mV) 시리얼 출력 | 강의 [실습2] p.15~16 / 교재 실험 6-4 p.180 (PDF p188) | 10kΩ 가변저항 | 없음 | Vcc-3V, 출력(와이퍼)-A0, GND-GND | analogRead, (String) 캐스트 | 전체 / `CH06-02_VarR_lec.txt`, `CH06-02_VarR_book.txt` (변수 선언 위치 다름) | 아니오 | 입력값을 PWM·서보·LoRa 송신값으로 사용 |
| CH06-03 | DHT22 온습도 값 시리얼 출력 | 교재 실험 6-2 pp.176~177 (PDF p184~185) / 강의 p.28~30은 사용법 조각만 있음 | DHT22 (AM2302) | DHT sensor library (Adafruit) 1.4.6 | DHT22 1-3V, 2-D7(GPIO13), 3-NC, 4-GND (교재). 강의 조각은 DHTPin=21 | dht.begin, readHumidity, readTemperature, isnan, millis | 교재 전체 `CH06-03_DHT22_book.txt` / 강의 일부 `CH06-03_DHTsnippet_lec.txt` | 아니오 | MQTT·LoRa로 온습도 전송 (14주 강의에 MQTT 버전 있음) |
| CH06-04 | 시리얼 모니터 입력(1~3)에 따라 DHT22 온도/습도/둘 다 출력 | 교재 실험 6-3 pp.178~179 (PDF p186~187) | DHT22 | DHT sensor library (Adafruit) | CH06-03과 같음 (D7/GPIO13) | Serial.available, Serial.read, switch | 전체 / `CH06-04_DHT22_SerialMonitor_book.txt` | 아니오 | 명령 기반 센서 조회 (LoRa 수신 명령으로 대체 가능) |
| CH06-05 | 가변저항 ADC 값에 따른 3색 RGB LED 색 변화 | 교재 실험 6-5 pp.181~183 (PDF p189~191) | 10kΩ 가변저항, 캐소드 공통형 3색 RGB LED, 220Ω 저항 ×3 | 없음 | 가변저항 출력-A0, R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND | analogRead, digitalWrite, if-else, switch | 전체 / `CH06-05_VarR_RGBLED_book.txt` | 아니오 | 구간별 상태 표시, LoRa 수신 값 표시 |
| CH06-06 | MQTT 통신을 통한 NodeMCU 온도센서(TMP36) 온도 모니터링 | 강의 p.17~26 / 교재 실험 6-6 pp.184~189 (PDF p192~197) | TMP36, 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi, PubSubClient | CH06-01과 같음 (A0) | WiFi.begin, client.setServer/connect/publish/loop, millis, toCharArray | 전체 / `CH06-06_MQTT_TMP36_lec.txt`, `CH06-06_MQTT_TMP36_book.txt` | **예** (WiFi + test.mosquitto.org:1883) | MQTT 대신 LoRa로 온도 전송 (시험은 MQTT 실통신이 안 됨) |

## 3. 실습별 상세

### CH06-01 TMP36 온도센서 온도 값 출력
- **요구사항**: "TMP36 온도센서를 아날로그 입력단자 A0에 연결", "2초마다 온도센서의 온도 값을 읽어 시리얼 모니터에 출력"
- **회로** (강의 p.13, 교재 그림 6.11)

  | TMP36 핀 | NodeMCU |
  |---|---|
  | 1 Vcc | 3V |
  | 2 출력 | A0 (ADC0) |
  | 3 GND | GND |

- **시리얼**: 115200 bps
  - 출력 예시(강의 p.14 캡처, COM6): ` Temperature : 28.00 C`가 반복되고 중간에 `26.00 C`가 한 번 나온다. 모니터 설정은 Both NL & CR, 115200 보드레이트.
- **코드 요점**
  - `const int tmp36TempPin = 0;`으로 A0 대신 숫자 0을 쓴다.
  - `getTempC*3.3/1023.0`처럼 1023.0(실수)으로 나눈다.
  - `delay(2000)`
- **강의와 교재 차이**: '=' 앞 공백만 다르다. 로직은 동일하다.
- **주의점**
  - `analogRead(0)`: ESP8266 Arduino 코어는 0과 A0(=17)을 모두 ADC로 받아들여서 동작한다. 다만 가독성을 위해 A0 사용을 권장한다. 이 내용은 원문이 아니라 조사자의 메모이다.
  - 실제 ESP8266 칩 ADC는 0~1V이고, NodeMCU 보드에 분압기(220k/100k)가 있어 0~3.3V가 된다. 이것도 조사자 메모이며 교재에는 없다.
  - 변수명이 getTempC이지만 실제로는 섭씨가 아니라 ADC 원시값이다.

### CH06-02 가변저항 10비트 ADC 값과 전압 값 출력
- **요구사항**: "10kΩ의 가변 저항을 아날로그 입력단자에 연결", "1초 간격으로 ADC한 값과 전압 값(mV)을 시리얼 모니터에 출력"
- **회로** (강의 p.15, 교재 그림 6.13)

  | 가변저항 핀 | NodeMCU |
  |---|---|
  | 1 Vcc | 3V |
  | 2 출력(Vin, 와이퍼) | A0 (ADC0) |
  | 3 GND | GND |

- **시리얼**: 115200 bps
  - 출력 예시(강의 p.16 캡처): `ADC 값 : 351 ===> input voltage : 1132 mV`, … 410→1322, 433→1396, 468→1509, 514→1658, 546→1761, 580→1870, 598→1929 mV. 설정은 line ending 없음, 115200.
- **코드 요점**
  - 정수 연산 `getVarR*3300/1023`
  - 문자열 연결에 `(String)` 캐스트를 쓴다.
  - `delay(1000)`
- **강의와 교재 차이**
  - 강의: `int getVarR = 0; int voltage_mV;`를 전역으로 선언한다.
  - 교재: loop 안에서 `int getVarR=`, `int voltage_mV=`로 지역 선언한다.
  - 주석: 강의 "1000ms 지연", 교재 "1초 지연"
- **주의점**
  - `getVarR*3300`의 최댓값은 1023×3300 = 3,375,900이다. ESP8266의 int는 32비트라서 오버플로가 없다(16비트 AVR이었다면 오버플로).

### CH06-03 DHT22 온습도 값 시리얼 출력 (교재 실험 6-2)
- **요구사항**: "2초마다 DHT22 온습도 센서의 온도 값과 습도 값을 읽어 시리얼 모니터에 출력"
- **회로** (교재 그림 6.12)

  | DHT22 핀 | NodeMCU |
  |---|---|
  | 1 전원 | 3V |
  | 2 출력 | **D7 (GPIO13)** |
  | 3 NC | 연결 없음 |
  | 4 GND | GND |

  - 풀업 저항은 그림에 없다.
- **코드 요점**
  - `const int DHTPin=13;` (주석 "D7"), `#define DHTType DHT22`, `DHT dht(DHTPin, DHTType);`
  - `pinMode(DHTPin, INPUT);`를 setup에서 호출한다.
  - `dht.begin();`
  - `millis()-lastTime >=2000`으로 **읽기 주기 2초**
  - `isnan(h) || isnan(t)` 검사, 실패 시 `"DHT 센서 읽기 실패 !"`
  - 출력: `Humidity: xx.xx %  Temperature: xx.xx *C `
- **시리얼**: 115200 bps, 시작 시 `DHT22 test!`를 출력한다.
- **강의 PDF와 차이**
  - 강의 p.30은 사용법 조각뿐이며 **`const int DHTPin=21;`** 이다. ESP8266에는 GPIO21이 없어서 이 값은 **오류(ESP32 자료 잔재)로 의심**된다.
  - 강의 주석은 "(DHT 22)", 교재 주석은 "DHT22"이다.
  - 강의의 객체 생성 주석은 "DHT 인스턴스 생성", 교재는 "DHT 객체 생성"이다.
- **주의점**
  - Adafruit DHT 라이브러리 1.3 이상은 **"Adafruit Unified Sensor"** 라이브러리에 의존한다. 이 내용은 원문에 없고 조사자 메모이다. IDE 2는 설치할 때 의존 라이브러리 설치를 묻는다. **시험장은 인터넷이 안 되므로 미리 설치하거나 ZIP으로 USB에 넣어 가야 한다.**
  - `pinMode(DHTPin, INPUT)`은 dht.begin()이 내부에서 처리하므로 없어도 된다(있어도 무방).
  - DHT22는 최소 2초 간격으로 읽기를 권장하며, 코드도 2초로 맞춰져 있다.
  - DHT22 모듈 보드형은 풀업이 내장된 경우가 많다. 센서 단품이면 10kΩ 풀업이 필요할 수 있다(조사자 메모).

### CH06-04 시리얼 입력에 따른 DHT22 온습도 출력 (교재 실험 6-3)
- **요구사항**
  - "시리얼 모니터에서 줄바꿈 옵션을 'No line ending (line ending 없음)'으로, 통신속도를 115200으로 설정"
  - "텍스트 입력 상자에 숫자 값을 입력(1~3)하고 NodeMCU로 전송"
  - "수신받은 값이 1이면 온도 값만 출력, 2이면 습도 값 출력, 3이면 온도와 습도 값 모두 출력"
- **회로**: 그림 6.12와 같다 (D7/GPIO13).
- **코드 요점**
  - `char choice; boolean readDone=false;`
  - setup에서 메뉴를 출력한다: "1. 현재 온도 / 2. 현재 습도 / 3. 현재 온도 및 습도 / ==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)"
  - `Serial.available()` → `Serial.read()` → `switch(choice)`이며, case는 `'1'`, `'2'`, `'3'` 문자 비교이다.
- **주의점**
  - #define 줄 주석이 `// // DHT 타입 결정`처럼 이중 `//`로 되어 있는 오식이 있다(동작에는 영향 없음).
  - Both NL & CR로 두면 '\r', '\n'도 choice로 읽힌다. 그러면 readDone 처리가 반복되어 구분선만 출력된다. 그래서 "No line ending" 설정이 중요하다.

### CH06-05 가변저항 ADC 값에 따른 3색 RGB LED 색 변화 (교재 실험 6-5)
- **요구사항**: "10KΩ 가변저항을 아날로그 입력단자 A0에 연결", "0.5초 간격으로 가변저항 값을 읽음", "ADC 값에 따라 RGB LED 색을 표시"

  | ADC 값 | RGB LED 색 |
  |---|---|
  | 0~204 | LED 끄기 |
  | 205~409 | 빨간색 |
  | 410~614 | 초록색 |
  | 615~819 | 파란색 |
  | 820~1023 | 백색 |

- **회로** (그림 6.14)
  - 가변저항: Vcc-3V, 출력-A0(ADC0), GND-GND
  - RGB LED: B-220Ω-**D3(GPIO0)**, G-220Ω-**D2(GPIO4)**, R-220Ω-**D1(GPIO5)**, COM-GND (캐소드 공통형)
- **코드 요점**
  - `const int varR=0; rLedPin = 5; gLedPin = 4; bLedPin = 0;`
  - if-else 구간 비교 후 `RGBLED_Display(int Num)` switch에서 digitalWrite HIGH/LOW
  - `Serial.print((String)getVarR+"==>")` 다음에 색 이름을 println으로 출력
  - `delay(500)`
- **원문 표기 오류**
  - 스케치명이 "VarR_Read_RGBLcd"이다(RGBLed의 오기).
  - 출력 문자열 "초녹색 LED ON"은 초록색의 오기이다.
  - 부품표에 "220KΩ 저항"으로 적혀 있지만 회로도는 220(Ω)이다. **220Ω가 맞다**.
- **주의점**
  - D3(GPIO0)은 부팅 모드 스트래핑(FLASH) 핀이다. LED와 저항이 GND로 연결되어 있어도 보통 부팅은 되지만, 문제가 생기면 다른 핀으로 옮긴다(조사자 메모).
  - 디지털 ON/OFF만 쓰고 PWM은 쓰지 않는다. PWM은 7장 내용이다.

### CH06-06 MQTT 통신을 통한 TMP36 온도 모니터링
- **요구사항**
  - "[실험 1]에서와 같이 … 온도 값을 2초마다 읽어 시리얼 모니터에 출력"
  - "또한, MQTT 프로토콜을 사용하여 대시보드에 온도 값을 표시하여 온도를 모니터링"
- **MQTT 네트워크**
  - 브로커: 무료 "test.mosquitto.org" (또는 "mqtt-dashboard.com"), 포트 **1883**
  - 클라이언트: NodeMCU와 대시보드 앱
- **토픽**
  - NodeMCU 발행 토픽 **`nodeMCU/tmp36/Temp`**, 페이로드는 "온도 값"(String(tempC), 예: "26.00")
  - 대시보드가 같은 토픽을 구독한다.
- **회로**: 그림 6.11 / 실습 1과 같다.
- **코드 구조**
  - `setup_wifi()`: WIFI_STA, WiFi.begin, WL_CONNECTED 대기, IP 출력
  - `reconnect()`: clientId = "ESP8266Client-" + random(0xffff) HEX. 실패하면 rc 출력 후 5초 대기
  - `publishMessage(topicKind, message)`: toCharArray로 `char publishPayload[50]`에 담은 뒤 `client.publish(outTopicTemp, publishPayload)`
  - loop: 연결 확인 → `client.loop()` → `millis() - lastTime > 2000`이면 측정하고 발행
- **MQTT Dashboard 앱 설정** (강의 p.23~26, 교재 p.188~189)
  - **Gauge 위젯**
    - Name 온도값, Min 0, Max 50, Min Step 1
    - MQTT enable, connection mosquitto.org, Subscribe nodeMCU/tmp36/Temp
    - Gauge Type "Top left quarter", Fill color "<붉은색 선택>"(스크린샷 실제 값은 #6a1b9a 보라)
    - Text Font size 20, Show unit enable (Unit `&deg;C`)
    - Payload is JSON은 off, QoS 0
  - **Slider 위젯**
    - Name 온도값, Min 0, Max 50, Min step 1 (스크린샷 Default value 3)
    - MQTT enable, mosquitto.org, nodeMCU/tmp36/Temp
    - Orientation Vertically, Show icons enable, Show scale enable, Number of major divisions 10
  - 결과 화면: "온도센서제어" 대시보드에 26°C 표시 (11:19:36)
- **강의와 교재 차이**
  - 주석 문구가 다르다.
  - 교재는 `"WiFiconnected to "`로 공백이 빠져 있다(오식). 강의는 `"WiFi connected to "`이다.
  - localIP 주석: 강의 "DHCP에 의해", 교재 "AP에 의해"
  - 로직은 동일하다.
- **주의점**
  - `String clientId` 등은 PubSubClient 표준 예제와 같은 구조이다.
  - **시험은 MQTT 실통신이 불가하다.** 이 구조(측정 → 문자열화 → 주기 발행)를 LoRa 송신으로 바꾸는 것이 핵심이다.
  - publishPayload는 50바이트로 충분하다.

## 4. 과제/연습문제/도전과제
- 6주 강의 PDF에는 "과제", "실습 과제", "연습", "도전" 항목이 **없다**. p.27~30 "[추가 내용]"은 DHT11/DHT22 소개와 라이브러리 사용법이다.
- 교재 6장 끝에도 연습문제나 과제가 **없다**. 6장이 p197(교재 189쪽)에서 끝나고 p198부터 7장이다.
- **"DHT22 온습도 측정 및 MQTT 전송" 관련 위치**
  - DHT22는 **6장에서 처음 소개된다**: 교재 6.3절(pp.172~173)과 실험 6-2·6-3, 강의 6주 p.28~30.
  - 6장에는 **DHT22 + MQTT 실습 코드가 없다**. 6장의 MQTT 실습은 TMP36뿐이다.
  - **DHT22 + MQTT 전송 코드는 `[14주] 사물인터넷및실습_수면모드.txt`(수면모드 강의)에 있다** (`_text` 검색 결과).
    - `const int DHTPin=12; // D6`, `#define DHTType DHT22 // DHT 22 (AM2302)`
    - 토픽 `"nodeMCU/DHT/Temp"`, `"nodeMCU/DHT/Humi"`
    - `publishMessage("Temp",tString)`, `publishMessage("Humi",hString)`
    - 브로커 test.mosquitto.org, `ESP.deepSleep` 결합
    - 세부 내용은 CH14 조사 보고서에서 확인할 것.

## 5. 시험 대비 메모
- **강조 사항**
  - "한 개의 아날로그 입력 핀 A0"
  - "0~1023 범위 값 : 10비트 ADC 범위"
  - "ADC를 내장"
  - TMP36 공식 `voltage*100 - 50`, 전압 공식 `ADC*3.3/1023`
  - DHT 센서는 "디지털 출력"이라 계산이 필요 없다는 점
  - 빈칸 문제로 나오기 쉽다.
- **A0는 1개뿐이다.** TMP36과 가변저항을 동시에 쓰는 문제가 나오면 A0 하나로는 불가능하다. 그 경우 NodeMCU 2개로 나눠 쓰는(LoRa로 연결) 구성이 자연스럽다.
- **LoRa 결합 가능성 (높음)**
  - 송신측 NodeMCU: TMP36/가변저항(A0) 또는 DHT22(D7 등) 값을 읽어 LoRa로 송신한다.
  - 수신측: 시리얼 출력, RGB LED 색 표시(CH06-05 구간 로직), PWM 출력 등
  - CH06-06의 `millis()` 2초 주기 + 문자열 페이로드 구조를 그대로 LoRa 송신에 재사용할 수 있다.
- **핀 충돌 주의**
  - DHT22 핀이 교재 6장은 D7(GPIO13), 14주는 D6(GPIO12)이다.
  - LoRa 모듈이 SPI(D5~D8: GPIO14/12/13/15)를 쓰면 **D6·D7과 충돌**한다. 시험에서 LoRa와 DHT22를 같이 쓰면 DHT 핀을 D1/D2/D3/D4 등으로 옮겨야 한다. 이는 조사자 판단이며, LoRa 모듈 결선은 CH13 보고서를 확인할 것.
- **오프라인 시험 대비**
  - 라이브러리를 사전 설치해 두어야 한다: DHT sensor library(Adafruit) 1.4.6, Adafruit Unified Sensor, PubSubClient.
  - 보드는 "NodeMCU 1.0 (ESP-12E Module)"
- **기타**
  - 시리얼 속도는 6장 전 실습에서 **115200**으로 통일되어 있다.
  - map()은 6장에 없다. 필요하면 `map(analogRead(A0),0,1023,0,100)` 같은 응용을 2단계에서 별도로 준비한다.

## 6. 미확인 목록
- 없음. 강의 30쪽과 교재 PDF p174~p198 25쪽을 모두 이미지로 확인했다.
- 판독 한계(내용 미확인은 아님)
  - 교재 코드의 따옴표·꺾쇠는 인쇄체(“ ” 〈 〉)라서 ASCII로 정규화했다.
  - 교재 코드의 구분선 "=====/-----" 문자 수, `"  "` 안의 공백 수, ssid의 `*` 개수는 정확히 셀 수 없었다.
  - 교재 텍스트 대조 파일(`_text/사물인터넷_기울기 보정.txt`)이 0바이트라서 교재 코드는 텍스트 대조를 하지 못했다.
