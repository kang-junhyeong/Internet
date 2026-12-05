# CH15 ESP8266 NodeMCU 수면모드 활용 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[14주] 사물인터넷및실습_수면모드.pdf`, 총 47쪽, **p.1~47 전부 확인** (Read의 PDF 렌더링이 안 돼서 Windows PDF API로 PNG를 만들어 모든 쪽을 이미지로 확인. 코드는 `_text/[14주] 사물인터넷및실습_수면모드.txt`와 대조)
  - 표지 제목: "[MQTT 통신 및 NodeMCU 수면모드를 활용한 센서 제어] - NodeMCU 수면모드 활용"
- 교재: 제15장 "ESP8266 NodeMCU 수면모드 활용"
  - 15.1 수면모드 / 15.2 모뎀 수면모드 / 15.3 깊은 수면모드 / 15.4 NodeMCU 깊은 수면모드를 활용한 센서 제어 실습 (실험 15-1, 15-2) / 15.5 MQTT 통신 및 NodeMCU 깊은 수면모드를 활용한 센서 제어 (실험 15-3) / 15.6 NodeMCU 모뎀 수면모드를 활용한 센서 제어 (실험 15-4) / 15.7 MQTT 통신 및 NodeMCU 모뎀 수면모드를 활용한 센서 제어 (실험 15-5)
  - 인쇄 쪽수 p.449~476 = PDF p457~484 (오프셋 +8, 그대로 맞음)
  - **교재 본문은 인쇄 p.476 (PDF p484)에서 끝남.** PDF p485 = 저자 소개와 판권(2025년 11월 30일 발행, 도서출판 가람), PDF p486 = 빈 쪽. 확인한 PDF p457~486, 30쪽 전부.
  - 교재 텍스트 대조본(`_text/사물인터넷_기울기 보정.txt`)은 0바이트라서 교재 코드는 이미지 판독만 함. 헷갈리는 부분은 확대해서 다시 봄.

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **수면모드가 필요한 이유** (강의 p.3, 교재 p.449~450): ESP8266은 WiFi가 내장되어 전력 소모가 큰 디바이스. IoT에서 중요한 것은 "**배터리 사용 시간을 늘리는 것**"(빨간 글씨). 예) 1시간마다 온도를 보내도 실제 센싱·전송 시간은 1분 정도이고 나머지 시간에는 프로세서가 하는 일 없이 배터리만 소모함 → "**실제 센싱 및 전송 작업을 할 때에만 깨어나서 작업하고 나머지 시간 동안에는 전력 소모를 줄이는 기술이 필요**". 수면모드로 설정하면 "**전력 소비를 줄여(Power Saving) 배터리 가동 시간을 늘릴 수 있음**". 교재에는 "작동하는 동안 전력을 더 많이 쓰는 활동(예: WiFi)은 차단하지만 프로세서를 깨울 수 있는 활동만 남겨 두는 것"이라는 설명도 있음.
- **수면모드 프로그램 흐름** (강의 p.5, 빨간 박스): ① WiFi에 연결 → ② 작업 수행(센서 읽기, MQTT 메시지 발행 등) → ③ 미리 정해 둔 시간 동안 수면모드로 들어감 → ④ 수면모드에서 깨어남 → ⑤ 이 과정을 계속 반복.
- **세 가지 수면모드: 모뎀 수면, 얕은 수면, 깊은 수면** (교재 표 15.1, 강의 p.6, p.8)

| | 모뎀 수면 (Modem-sleep) | 얕은 수면 (Light-sleep) | 깊은 수면 (Deep-sleep) |
|---|---|---|---|
| WiFi | OFF | OFF | OFF |
| 시스템 클럭 | ON | OFF | OFF |
| RTC | ON | ON | ON |
| CPU | ON | Pending | OFF |

  - **강의 p.4의 표는 얕은 수면 칸이 다름**: WiFi = "**대기상태**"(화살표 설명: "데이터 패킷이 도착하면 즉시 깨울 수 있음"), CPU = "**유휴상태**"(설명: "인터럽트(타이머인터럽트, 외부인터럽트)나 WiFi 데이터 수신 시 깨어남"). 깊은 수면 설명: "**전력 절감이 극대화되지만, WiFi 재 연결 시간이 필요**". 필기시험에서 얕은 수면을 물으면 두 표현(OFF/Pending, 대기상태/유휴상태)을 모두 알아 둘 것.
  - 교재 p.450 문장: "모뎀 수면은 WiFi 기능만 끄는 것", "얕은 수면모드에서는 CPU가 유휴상태(Pending)에 있다가 인터럽트(타이머인터럽트, 외부인터럽트)나 WiFi 데이터 수신 시 깨어나는 모드", "가장 효율적으로 전력을 절약하는 깊은 수면모드에서는 ESP8266이 시간을 추적하는 방법인 RTC(Real Time Clock)를 제외하고는 모든 것이 항상 꺼져 있음".
  - **모드별 전류값(mA, µA)은 강의 PDF와 교재 어디에도 없음.** 아래 5절에 원문이 아닌 참고값을 적어 둠.
- **모뎀 수면** (강의 p.6~7, 교재 p.451~452): "스마트폰 배터리가 부족할 때 가장 먼저 끄는 것은 블루투스와 와이파이" → NodeMCU도 WiFi를 꺼서 전력을 아낄 수 있고 이것이 **모뎀 수면**. "**WiFi 만을 끔**". 배선은 "**별도의 배선 불필요**".
  - 진입: `WiFi.disconnect()`(AP 연결 해제) → `WiFi.forceSleepBegin()`(WiFi 종료) → `delay(10)`. 교재: "현재 연결된 WiFi 네트워크에서 강제로 연결을 해제(Disconnect)하고 WiFi 모듈을 강제로 절전 모드인 수면모드(Sleep Mode)로 전환".
  - 탈출: `WiFi.forceSleepWake()`(WiFi 실행) → `setup_wifi()`(WiFi 다시 연결). CPU는 계속 동작하므로 **loop()가 그대로 이어짐**(리셋 없음, 변수 유지).
- **깊은 수면** (강의 p.8~13, 교재 p.452~455): "가장 전력 효율이 높음". "**시간을 추적하는 방법인 RTC (Real Time Clock)를 제외하고는 모든 것이 꺼져 있음**".
  - 깨우는 방법 2가지: 1) **타이머 깨우기** = 정해 둔 시간이 지나면 스스로 깨어남(ESP8266이 다시 시작됨), "**자동 동작**". 2) **외부 깨우기** = RST 핀에 연결한 스위치를 눌러 깨움(다시 시작됨), "**수동 동작**".
  - 함수: `ESP.deepSleep(uS)`, 인수는 **마이크로초(µs)** 단위 수면 시간. 예: `const unsigned long stime = 60000000; // 60초`. 30초 = `30000000`. **`ESP.deepSleep(0)` = 무기한 수면**("deepSleep() 함수에 인수로 0을 전달"). 강의 p.11과 교재 p.454는 `ESP.deepsleep`(소문자 s)으로 오타가 있음. 실제 코드는 `deepSleep`.
  - **타이머 깨우기 배선**: "디바이스 프로그램을 **업로드 한 후에 RST 핀을 D0(GPIO16)에 연결**"(빨간 글씨/굵은 글씨). "D0(GPIO16)이 특수 핀으로 **WAKE 기능**이 있음". "RST 핀은 ESP8266이 실행되는 동안 항상 HIGH이며 **RST 핀이 LOW 신호를 받으면 마이크로컨트롤러를 리셋**함". "수면 모드에 들어갈 때 정한 시간이 지나면 **D0(GPIO16)에 LOW 신호 출력**" → D0가 RST에 연결되어 있으면 정한 시간 뒤에 MCU가 리셋되어 깨어남.
  - **외부 깨우기 배선**: "**RST 핀 외부에 버튼이나 스위치를 연결**". 터치스위치는 터치가 없으면 HIGH, 있으면 LOW. "푸시 버튼이나 스위치를 누르면 RST 핀이 LOW가 되고, **LOW에서 HIGH로 변하면, 즉 상승(RISING) 에지에서 수면모드에서 깨어남**". "터치스위치에서 **터치가 떨어지는 순간** 수면모드에서 깨어남".
  - **가장 중요한 주의점**(빨간 밑줄, 두 번 강조): "수면모드에서 깨어나면 멈췄던 다음부터 다시 시작하는 것이 아니라 **프로그램이 완전히 재시작해서 setup 함수부터 다시 시작함**" → 일반 전역변수(readingNum 등)는 초기화됨.
- **DHT11/DHT22** (강의 p.14~15): 1: 전원(3~6V), 2: 출력, 3: 연결 없음(NC), 4: GND. "온도 및 상대 습도를 측정", "아날로그를 디지털로 변환해서 온도와 습도를 디지털 신호로 내보내는 칩이 들어 있어 마이크로컨트롤러로 제어하기 쉬움", "DHT22는 더 나은 해상도와 더 넓은 온도·습도 측정 범위를 제공". 라이브러리 설치: 라이브러리 매니저에서 "DHT" 검색 후 최신 버전 설치(화면: **DHT sensor library by Adafruit 1.4.6**, Arduino IDE 2.3.2, 보드 NodeMCU 1.0 (ESP-12E Module)).
- 핵심 함수 원형(원문에 쓰인 것만): `ESP.deepSleep(unsigned long us)`(원문은 `const unsigned long` 변수를 넘김), `WiFi.disconnect()`, `WiFi.forceSleepBegin()`, `WiFi.forceSleepWake()`, `DHT dht(pin, type)`, `dht.begin()`, `float dht.readHumidity()`, `float dht.readTemperature()`, `isnan()`, `configTime(GMTOffset, daylightOffset, NTP_server)`(교재 15-4), `time(nullptr)`, `localtime(&rawtime)`.
- **원문에 없는 것**(지시받은 중점 항목 중): `ESP.deepSleep(us, mode)`(RF 모드 인수), `ESP.deepSleepMax()`, `ESP.getResetReason()` / `rst_info` / `ESP.getResetInfoPtr()`, RTC 메모리(`ESP.rtcUserMemoryWrite/Read`), `WiFi.setSleepMode(WIFI_MODEM_SLEEP/WIFI_LIGHT_SLEEP)`, 얕은 수면 실습 코드, 일반 LED 실습. 강의와 교재 모두 **사용하지 않음**. 얕은 수면은 표와 설명만 있고 코드는 없음. LED는 교재 실험 15-4의 온보드 LED만 나옴.

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH15-00 | 수면모드 개념 코드 조각 (모뎀 수면 진입/탈출, deepSleep 예) | 강의 p.7, 11, 13 / 교재 p.452, 454, 455 | 없음 | ESP8266WiFi | 없음 | forceSleepBegin/Wake, deepSleep | 일부(조각) `CH15-00_SleepSnippets_lec.txt`, `CH15-00_SleepSnippets_book.txt` (코드 같음, 주석 다름) | WiFi 함수 | 다른 실습에 끼워 넣기 |
| CH15-01 | DHT22 온습도 값을 시리얼 모니터에 출력 (2초마다) | 강의 p.17~20 (교재 없음) | NodeMCU, DHT22 | DHT.h (Adafruit DHT sensor library) | DHT22 1→3V, 2→D6(GPIO12), 4→GND | dht.readHumidity/readTemperature, millis | 전체 `CH15-01_DHT22_Serial_lec.txt` | X | 기본 센서 읽기 틀 |
| CH15-02 | 깊은 수면 타이머 깨우기 (2초마다 5번 읽고 30초 deep sleep) | 강의 p.33~36 [실습 1] / 교재 실험 15-1 p.456~458 | NodeMCU, DHT22, (준비물에 터치스위치 IM120710023도 있음) | DHT.h | 강의: DHT 출력→D6(GPIO12) / 교재: D7(GPIO13). 업로드 후 **D0(GPIO16)↔RST** | ESP.deepSleep(30000000) | 전체, 강의/교재 다름 → `CH15-02_DeepSleepTimerWake_lec.txt`, `..._book.txt` | X | 주기적 센싱 노드, LoRa 송신 후 수면 |
| CH15-03 | 깊은 수면 외부 깨우기 (터치스위치로 깨우고, 한 번 읽은 뒤 무기한 수면) | 강의 p.37~39 [실습 2] / 교재 실험 15-2 p.458~460 | NodeMCU, DHT22, 터치스위치 IM120710023 | DHT.h | 터치 S→RST, V→3V, R→GND. DHT 출력 강의 D6 / 교재 D7. D0-RST 연결 없음 | ESP.deepSleep(0) | 전체, 다름 → `CH15-03_DeepSleepExternalWake_lec.txt`, `..._book.txt` | X | 버튼으로 깨워 1회 측정·송신 |
| CH15-04 | MQTT + 깊은 수면 타이머 (30초마다 깨어나 Temp/Humi 토픽 발행) | 강의 p.40~47 / 교재 실험 15-3 p.461~466 | NodeMCU, DHT22, 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi, PubSubClient, DHT.h | CH15-02와 같은 회로(D0↔RST 포함). DHT 강의 D6 / 교재 D7 | setup_wifi, reconnect, publishMessage, delay(300), ESP.deepSleep | 전체, 다름 → `CH15-04_MQTT_DeepSleep_lec.txt`, `..._book.txt` | O (test.mosquitto.org:1883) | MQTT 대신 LoRa/시리얼로 바꾸기 |
| CH15-05 | 모뎀 수면 + NTP 날짜·시간 + 온습도 (1초마다 온보드 LED 깜빡임, 20회마다 깨어나 출력) | 교재 실험 15-4 p.467~470 (**강의 없음**) | NodeMCU(온보드 LED), DHT22, NTP 서버 pool.ntp.org | ESP8266WiFi, time.h, DHT.h | DHT 출력→D7(GPIO13), 온보드 LED=D4(LED_BUILTIN, GPIO2, LOW에서 켜짐) | configTime, time, localtime, forceSleepBegin/Wake | 전체 `CH15-05_ModemSleep_DHT22_NTP_book.txt` | WiFi O (NTP) | 시간 기록 로거, LED 상태 표시 |
| CH15-06 | MQTT + 모뎀 수면 (10초마다 깨어나 Temp/Humi 발행) | 강의 p.21~31 / 교재 실험 15-5 p.471~476 | NodeMCU, DHT22, MQTT Dashboard 앱 | ESP8266WiFi, PubSubClient, DHT.h | DHT 출력 강의 D6 / 교재 D7. 별도 배선 없음 | modemSleepBegin/Wake, reconnect, publishMessage | 전체, 다름 → `CH15-06_MQTT_ModemSleep_lec.txt`, `..._book.txt` | O (test.mosquitto.org:1883) | 변수를 유지해야 하는 주기 송신 |

- 강의 순서: DHT22 기본(CH15-01) → MQTT+모뎀 수면(CH15-06) → 깊은 수면 타이머(CH15-02) → 외부 깨우기(CH15-03) → MQTT+깊은 수면(CH15-04). 교재 순서: 15-1(02) → 15-2(03) → 15-3(04) → 15-4(05) → 15-5(06).
- **강의와 교재의 공통 차이: DHT22 데이터 핀이 강의는 D6(GPIO12, `DHTPin=12`), 교재는 D7(GPIO13, `DHTPin=13`).** 회로도도 그에 맞게 서로 다름.

## 3. 실습별 상세

### CH15-00 수면모드 개념 코드 조각
- 강의 p.7: `modemSleepBegin()` / `modemSleepWake()` 정의(주석 "WiFi 종료", "WiFi 실행"이 빨간 글씨). 강의 p.11: `const unsigned long stime = 60000000; // 60초`, `ESP.deepsleep(stime); // 60초 동안 수면모드로 들어 감`. 강의 p.13: `ESP.deepSleep(0); //무기한 수면모드`.
- 교재 p.452: 코드는 같고 주석만 다름(`// 모뎀 수면모드 진입`, `// 수면모드에서 깨워 WiFi 활성화`). 교재 p.454: `stime= 60000000` (= 앞 공백 없음).
- 오류: `ESP.deepsleep`(소문자) → 실제 API는 `ESP.deepSleep`. 그대로 치면 컴파일 에러.

### CH15-01 DHT22 온습도 값을 시리얼 모니터에 출력 (강의 전용)
- 요구사항: "2초마다 DHT22 온습도 센서의 온도 값과 습도 값을 읽고 시리얼 모니터에 출력"
- 준비물: NodeMCU 개발보드 1, Micro 5pin USB 1, 온습도센서 DHT22 1
- 회로: DHT22 1 전원 ↔ 3V / 2 출력 ↔ D6(GPIO12) / 3 NC / 4 GND ↔ GND
- 시리얼 115200. 출력 예(p.20): `Humidity: 47.10 %   Temperature: 29.10 *C` (6줄, 습도 47.10~49.30, 온도 29.10)
- 차이: 캡처에서는 습도와 온도가 **한 줄**에 찍혀 있는데, 코드는 두 줄 모두 `println`이라 실제로는 두 줄로 나옴(캡처가 다른 버전 코드로 찍힌 것으로 보임).
- DHT 실패 시 `"DHT 센서 값을 읽는데 실패 !"` 출력 후 return.

### CH15-02 깊은 수면 타이머 깨우기
- 요구사항(강의 [실습 1] / 교재 실험 15-1): "2초마다 DHT22 온습도 센서의 온도 값과 습도 값을 읽고 시리얼 모니터에 출력", "**5번 읽고 나서 30초 동안 수면모드로 진입**". 교재: "깊은 수면모드 타이머 깨우기를 사용하여…", "[그림 15.4]와 같이 회로를 연결하고 아래의 프로그램을 업로드", "주의사항: 디바이스프로그램을 **업로드 한 후에 RST 핀을 D0(GPIO16)에 연결**".
- 준비물(강의 p.33): NodeMCU, Micro 5pin USB, DHT22, 터치스위치 IM120710023 각 1 (강의 실습 1, 2 공통 준비물). 교재 p.449 "실험에 필요한 부품": DHT22 1, 터치스위치 IM120710023 1.
- 회로:

| 부품 핀 | NodeMCU (강의 p.34) | NodeMCU (교재 그림 15.4) |
|---|---|---|
| DHT22 1 전원 | 3V | 3V |
| DHT22 2 출력 | D6 (GPIO12) | **D7 (GPIO13)** |
| DHT22 3 | NC | NC |
| DHT22 4 GND | GND | GND |
| 점퍼선 | D0(GPIO16) ↔ RST (업로드 후) | D0(GPIO16) ↔ RST (업로드 후) |

- 동작: setup에서 DHT 초기화 → loop에서 millis로 2초마다 readingNum++ 후 `"\nNumber of Reading : N"`, Humidity, Temperature 출력 → readingNum==5가 되면 `"30초 동안 수면모드로 들어 갑니다."` 출력 후 `ESP.deepSleep(30000000)` → 30초 뒤 D0가 LOW가 되어 RST로 리셋 → setup부터 다시 시작(readingNum=0) → 반복.
- 출력 예(강의 p.36): `30초 동안 수면모드로 들어 갑니다.` → **깨진 문자 한 줄** → `Number of Reading : 1 / Humidity: 48.10 % / Temperature: 28.50 *C` … `Number of Reading : 5` → `30초 동안 수면모드로 들어 갑니다.` 교재 그림 15.5도 같은 형태(습도 33.80~35.60, 온도 24.20~24.40, 깨진 문자 줄 있음).
  - 깨진 문자 줄 = 리셋 직후 ESP8266 부트 ROM이 74880bps로 출력하는 부팅 메시지가 115200bps에서 깨져 보이는 것(원문 설명은 없음, 일반 지식). 화면에 이 줄이 보이면 리셋으로 깨어났다는 뜻.
- 강의/교재 차이: DHTPin 12/13, 강의에만 `//#define DHTType DHT11 // DHT 11` 주석 줄이 있음, 주석 문구("회수"/"횟수", "인스턴스"/"객체"), 교재 주석 "센서 값를"(오타).
- **원본 코드 의심점**: `readingNum++`를 DHT 읽기 **전에** 하고, 실패하면 `return`. **5번째 읽기가 실패하면 readingNum이 6이 되어 `== 5` 조건이 영영 맞지 않아 수면에 들어가지 않음** → 응용할 때는 `>= 5`가 안전. 수면 직전에 `Serial.flush()`나 delay가 없어 마지막 출력이 잘릴 수 있음(MQTT 판은 `delay(300)`을 넣음).

### CH15-03 깊은 수면 외부 깨우기 (터치스위치)
- 요구사항(강의 [실습 2] / 교재 실험 15-2): "외부 깨우기 수면모드를 사용", "**터치스위치를 눌러 수면모드에서 탈출**"(빨간 글씨), "무기한 수면모드에 있다가 터치스위치 입력으로 수면모드에서 탈출하고, 깨어나 온습도 값을 읽어 시리얼 모니터에 출력한 후 다시 무기한 수면모드로 들어가는 동작을 반복"
- 회로:

| 부품 핀 | NodeMCU |
|---|---|
| 터치스위치 S (신호) | RST |
| 터치스위치 V | 3V |
| 터치스위치 R (원문 표기 "R", GND에 연결) | GND |
| DHT22 1 / 2 / 4 | 3V / D6(GPIO12) (강의) 또는 D7(GPIO13) (교재 그림 15.6) / GND |

  - 이 실습에서는 D0-RST를 연결하지 않음.
- 동작: setup → loop가 바로 읽기 → `"--------------------"`(20개), Humidity, Temperature, 빈 줄 → `"RST 핀이 LOW일때 까지 무기한 수면모드로 들어 갑니다."` → `ESP.deepSleep(0)`. 터치하면 RST=LOW, 손을 떼면 상승 에지에서 리셋되어 다시 시작.
- 출력 예(강의 p.39 = 교재 그림 15.7): 맨 위에 잘린 한 줄(형태로 보아 "DHT 센서 값을 읽는데 실패 !"), `--------------------`, `Humidity: 45.30 %`, `Temperature: 28.60 *C`, `RST 핀이 LOW일때 까지 무기한 수면모드로 들어 갑니다.`
- 의심점: 부팅 직후 곧바로 DHT를 읽어서 **첫 읽기가 실패(NaN)할 수 있음**. 이 경우 return하고 loop가 다시 돌아 재시도하므로 결과적으로는 동작함(캡처 맨 위 실패 줄과 맞음). 응용할 때는 setup에 `delay(2000)` 정도를 넣는 편이 안정적.
- 차이: DHTPin 12/13, "LOW일때 까지"(강의) / "LOW일 때까지"(교재), 강의에만 `// 온습도 값 읽기` 주석과 DHT11 주석 줄이 있음.

### CH15-04 MQTT 통신 + 깊은 수면 타이머
- 요구사항(강의 p.41 / 교재 p.461): "NodeMCU 클라이언트는 전력절약(Power Saving)을 위해 타이머 수면모드 깨우기를 사용하여 **30초마다** 수면모드에서 깨어나 온도 값과 습도 값을 페이로드로 하는 2개의 토픽을 MQTT 브로커에게 발행하고 다시 수면모드로 들어 감", "대시보드 클라이언트는 구독 토픽의 페이로드 값인 온도 값과 습도 값을 대시보드에 시각적으로 표시하여 온습도를 모니터링", "[실험 1]과 H/W 구성은 동일"(교재: 그림 15.4 이용)
- MQTT: 브로커 `test.mosquitto.org`(또는 `mqtt-dashboard.com`), 포트 1883. 발행 토픽 `nodeMCU/DHT/Temp`(온도), `nodeMCU/DHT/Humi`(습도). 대시보드 앱이 두 토픽을 구독. 클라이언트 ID는 `"ESP8266Client-"` + random(0xffff) HEX.
- 동작: setup(WiFi 연결, setServer) → loop가 한 번 돌면서 MQTT 연결 → 읽기 → Temperature/Humidity 출력 → publishMessage("Temp"), ("Humi") → `"30초 동안 수면모드로 들어 갑니다."` → **`delay(300); // 지연 필요 !!!!`** → `ESP.deepSleep(sTime)`. 깨어나면 setup부터 다시 시작하므로 WiFi와 MQTT를 매번 새로 연결함.
- 대시보드: 강의 p.47 "모뎀 수면모드에서 설계한 Dashboard 앱을 이용"(아래 CH15-06의 Gauge 설정)
- 차이: 강의는 `DHTPin=12`를 include 바로 아래에, 교재는 `DHTPin=13`을 PubSubClient 생성 뒤에 선언. 교재 `Serial.print("WiFiconnected to ")`(공백 없음), 교재 localIP 주석 "AP에 의해", 교재 toCharArray 주석 "String을 문자배열로 변환". 로직은 같음.
- 의심점: 원문 강조대로 publish 뒤 `delay(300)`이 없으면 패킷이 나가기 전에 잠들 수 있음. DHT 실패 시 return하면 loop가 바로 재시도(연결은 유지). 강의 슬라이드 p.43 이미지의 ssid/password 여는 따옴표가 둥근 따옴표(“)로 보임 → PDF에서 복사해 붙이면 컴파일 에러가 날 수 있음.

### CH15-05 모뎀 수면 + NTP 날짜·시간 + 온습도 (교재 전용, 실험 15-4)
- 요구사항(교재 p.467): "1초마다 NodeMCU의 온보드 LED를 점등하는 동작을 수행. WiFi를 사용할 필요가 없으므로 모뎀 수면모드에서 동작", "온보드 LED를 점등하는 동작을 20회 수행하고 나서 모뎀 수면모드에서 깨어나 WiFi 네트워크에 접속하고 NTP 서버에 접속하여 현재 날짜와 시간 정보를 가져오고 DHT22 온습도 센서의 온도 값과 습도 값을 측정한 후 시리얼 모니터에 현재 날짜, 시간, 온도 값, 습도 값을 출력하고 다시 모뎀 수면모드로 들어가는 동작을 반복", "NTP 서버로 "pool.ntp.org"를 이용하고 시간 동기화를 하고 날짜, 시간을 가져옴"
- 회로(그림 15.10): DHT22 1→3V, 2→D7(GPIO13), 4→GND. 온보드 LED는 내부에서 3.3V-저항-LED-D4로 연결(**LOW에서 켜짐**, 그래서 `ledState = HIGH`가 "끔").
- 변수: `GMTOffset = 60*60*9`(UTC+9), `daylightOffset = 0`, `weekDays[]`(선언만 하고 쓰지 않음), `timeNum` 20회 카운트
- 출력 형식(코드 기준, 교재에 실행 캡처는 없음): `-----…`, `현재 날짜와 시간 :YYYY/M/D H:MM:SS`, Temperature, Humidity, `Modem sleep 으로 들어감`, `-----…`
- 의심점: (1) setup에서 `setup_wifi()`를 부르지 않고 WiFi 연결 전에 `configTime()`과 `modemSleepBegin()`을 호출함. 첫 동기화는 20초 뒤 깨어날 때 이루어지는데, 연결 직후 바로 `getDateTime()`을 부르므로 **첫 출력이 1970/1/1처럼 동기화 전 시각일 수 있음**. (2) `setup_wifi()`에 `WiFi.mode(WIFI_STA)`가 없음(다른 실습과 다름). (3) `Time+="0";;` 이중 세미콜론(무해함). (4) DHT 실패로 return하면 modemSleepBegin을 건너뛰어 WiFi가 다음 주기까지 켜져 있음. (5) 깨어나는 동안 `setup_wifi()`의 while에서 블로킹되어 LED 깜빡임이 멈춤.

### CH15-06 MQTT 통신 + 모뎀 수면
- 요구사항(강의 p.22 / 교재 p.471): "NodeMCU 클라이언트는 **10초마다** 온도 값과 습도 값을 페이로드로 하는 2개의 토픽을 MQTT 브로커에게 발행. **전력절약(Power Saving)을 위해 브로커에게 메시지를 전송할 때만 모뎀 수면모드에서 깨어나 MQTT 브로커에게 메시지를 전송하고 모뎀수면모드로 들어 감**"(빨간 글씨)
- 회로: DHT22만 연결(강의 D6, 교재 그림 15.11 D7). 별도 배선 없음.
- 동작: setup(WiFi 연결 → setServer → `modemSleepBegin()`) → loop에서 10초마다 `modemSleepWake()`(forceSleepWake + setup_wifi) → reconnect → client.loop → 읽기 → 출력 → publish 2개 → `"Modem sleep 으로 들어감"` → `delay(300); // 딜레이 필요` → `modemSleepBegin()`. 리셋이 없어서 lasttime 같은 변수가 유지됨.
- **MQTT Dashboard 앱 설정**(강의 p.28~31, 교재 p.465~466): Gauge 위젯 2개.

| Option | 온도 | 습도 |
|---|---|---|
| Name | 온도 | 습도 |
| Min / Max / Min Step | 0 / 50 / 1 | 0 / 100 / 1 |
| MQTT enable / connection | enable / mosquitto.org | enable / mosquitto.org |
| Subscribe to topic | nodeMCU/DHT/Temp | nodeMCU/DHT/Humi |
| Gauge Type / Fill color / Width | Half top / 붉은색 (#c62828) / 15 | Half top / 노랑색 (#f9a825) / 15 |
| Text Value Font size | 14 | 14 |
| Show unit / Unit | enable / (캡처상 `&deg;C`) | enable / % |

  - 배경색 #C2E9F7, 글자색 #2b2b2b, Default value 50, 단위 Position Right / Padding 5 (캡처 p.30~31)
- 차이: 강의 `lasttime`(소문자 t) / 교재 `lastTime`. DHTPin 12/13. 교재 주석 `//1초가 지났는지 체크`는 값 10000과 맞지 않음(**원문 주석 오류**). "Modem sleep 으로"(강의) / "Modem sleep으로"(교재). 교재 "WiFiconnected to "(공백 없음).
- 의심점: DHT 실패 시 return해서 `modemSleepBegin()`을 건너뜀 → WiFi가 켜진 채로 다음 주기에 forceSleepWake와 WiFi.begin을 다시 부름(동작은 함). `modemSleepBegin()`의 `WiFi.disconnect()` 때문에 MQTT 세션이 매번 끊기고, 깨어날 때마다 reconnect함(의도된 동작).

## 4. 과제/연습문제/도전과제
- 강의 PDF 47쪽과 교재 15장(p.449~476)에 "과제", "실습 과제", "연습문제", "도전" 항목은 **없음**. 실습 단위만 있음: 강의 [실습 1]/[실습 2] 표기, 교재 실험 15-1~15-5.

## 5. 시험 대비 메모
- **필기 단골 포인트**: (1) 수면모드 3종과 표 15.1의 ON/OFF(깊은 수면은 RTC만 ON, 모뎀 수면은 WiFi만 OFF, 얕은 수면은 CPU Pending/유휴, 시스템 클럭 OFF). (2) `ESP.deepSleep()` 인수 단위 = **마이크로초**(30초 = 30000000, 60초 = 60000000). (3) **`deepSleep(0)` = 무기한 수면**(외부 깨우기 전용). (4) 타이머 깨우기에는 **D0(GPIO16) ↔ RST** 배선이 필요. D0가 WAKE 기능 핀이고 시간이 되면 LOW를 내보내 RST를 리셋함. (5) RST는 평소 HIGH, LOW가 되면 리셋. 외부 깨우기는 **상승(RISING) 에지**(터치에서 손을 떼는 순간). (6) 깨어나면 **setup()부터 재시작**. (7) 타이머 깨우기 = 자동 동작, 외부 깨우기 = 수동 동작. (8) 모뎀 수면은 배선이 필요 없고 `WiFi.disconnect()` → `WiFi.forceSleepBegin()`, 복귀는 `WiFi.forceSleepWake()` → WiFi 다시 연결.
- **업로드 주의(원문 빨간 글씨)**: "업로드 한 후에 RST 핀을 D0(GPIO16)에 연결". 이유는 원문에 없음. 일반적으로는 D0-RST가 연결되어 있으면 자동 리셋 업로드가 실패하거나 불안정해지기 때문. 또 보드가 deep sleep 중이면 업로드가 안 되므로, 실기에서 다시 업로드할 때는 **점퍼를 빼고 RST 버튼을 누른 상태(또는 깨어난 직후)에 업로드**할 것.
- **실기 응용(MQTT 사용 불가, LoRa 출제 확정)**: CH15-04의 MQTT 부분을 LoRa 송신으로 바꾼 "**DHT22 측정 → LoRa 전송 → deepSleep**" 센서 노드와, 수신측 NodeMCU가 시리얼에 출력하는 구성을 충분히 낼 수 있음. 외부 깨우기(터치/버튼 → 1회 측정·전송 → `deepSleep(0)`)도 같은 방식으로 결합할 수 있음. 깊은 수면에서는 RTC 외에는 모두 꺼지고 setup부터 재시작하므로 **"송신 → (짧은 delay) → deepSleep" 순서**가 핵심(원문의 `delay(300); // 지연 필요 !!!!`).
- **D0(GPIO16)은 deep sleep 깨우기 전용으로 쓰게 되므로**, 다른 장 회로와 합칠 때 D0을 LED나 버튼에 쓰지 말 것.
- **[원문 외 참고. 교재/강의에 없음. 답안에는 원문 표를 우선할 것]** Espressif 공식 자료 기준 대략적인 소비 전류(칩 단독, 보드는 USB 칩과 LDO 때문에 더 큼): 정상 동작 약 70~80mA(송신 피크는 170mA 이상), 모뎀 수면 약 15~20mA, 얕은 수면 약 0.4~1mA, 깊은 수면 약 20µA.
- **[원문 외 참고. 지시받은 중점 API. 원문에서는 사용하지 않음]**
  - `ESP.deepSleep(uint64_t time_us, RFMode mode = RF_DEFAULT)`: mode는 `WAKE_RF_DEFAULT`, `WAKE_RFCAL`, `WAKE_NO_RFCAL`, `WAKE_RF_DISABLED`(깨어난 뒤 WiFi를 쓰지 않음).
  - `ESP.deepSleepMax()`: 최대 수면 시간(µs, uint64_t), 약 3시간대. 예전 SDK는 32비트 한계로 약 71분.
  - `ESP.getResetReason()`: String을 돌려줌. 타이머로 깨어나면 "Deep-Sleep Wake". `ESP.getResetInfoPtr()->reason`(rst_info, user_interface.h)의 `REASON_DEEP_SLEEP_AWAKE`=5, `REASON_EXT_SYS_RST`=6, `REASON_DEFAULT_RST`=0(전원 인가). **deep sleep 중에 RST 버튼으로 깨워도 사유가 5(Deep-Sleep Wake)로 나올 수 있다고 알려져 있어 버튼 깨우기와 타이머 깨우기를 구분하기 어려움**. 실기 전에 실제 보드로 확인할 것.
  - RTC 메모리: `ESP.rtcUserMemoryWrite(offset, (uint32_t*)&data, sizeof(data))` / `ESP.rtcUserMemoryRead(...)`, 사용자 영역 512바이트(4바이트 블록 단위 offset 0~127), bool 반환. deep sleep 중에도 값이 유지되고 전원을 끄면 사라짐. readingNum처럼 재시작해도 남아 있어야 하는 값에 씀.
  - 자동 절전: `WiFi.setSleepMode(WIFI_NONE_SLEEP / WIFI_LIGHT_SLEEP / WIFI_MODEM_SLEEP)`(연결을 유지한 채 DTIM 간격으로 절전). `WiFi.forceSleepBegin(uint32 sleepUs = 0)`, `WiFi.mode(WIFI_OFF)`.

## 6. 미확인 목록
- 강의 PDF: 없음(47쪽 전부 이미지로 확인).
- 교재: 없음(PDF p457~486 전부 확인. 본문은 p484에서 끝나고 p485는 판권, p486은 빈 쪽).
- 판독이 불확실한 세부(내용에는 영향 없음):
  - 교재 코드의 ssid/password 자리표시자 `*` 개수(약 10~11개, 원래 가려 둔 값).
  - 교재 실험 15-4의 긴 구분선 `-` 개수(약 36개로 근사).
  - 교재 "// 토픽설정------" 의 `-` 개수(강의는 24개로 확인, 교재는 근사).
  - 교재 실험 15-1 주석 "센서 값를"은 이미지 그대로 옮김.
  - 교재 인쇄본의 둥근 따옴표는 일반 따옴표로 옮김.
