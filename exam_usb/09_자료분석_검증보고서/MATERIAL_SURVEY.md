# MATERIAL_SURVEY.md — 자료 전수조사 통합 목록 (Stage 1 결과)

> 작성: 2026-12-05 · 근거: `survey/` 장별 보고서 15개 + `original_code/` 원본 코드 원문
> 각 행의 세부(요구사항, 회로, 원문 오류)는 해당 장 보고서 "3. 실습별 상세" 참조.

## 0. 조사 범위와 수치
| 항목 | 수량 | 비고 |
|---|---|---|
| 강의 PDF | 15개 (13개 주차 강의 + 7주차 추가 + 교과운영) | 전 페이지 이미지 확인, 미확인 페이지 0 |
| 강의 PPTX | 1개 (11주 SPI/NFC, 19슬라이드) | 슬라이드 14 코드 캡처 24행 이후 판독 불가 |
| 교재 | 1권 486쪽 스캔 (pdf/사물인터넷_기울기 보정.pdf) | 1~15장 전 페이지 확인, 텍스트 레이어 없음 → 이미지 판독 |
| 과제 사진 (task/) | 10장 | 전부 판독 |
| 실습/코드 항목 | 109개 (그중 개념 조각·참고 화면 약 17개, 실제 실습 약 92개) | ID: CHxx-NN |
| 과제 | 10개 (4,5,6,8,10,11,12,13,14,15주) | 1~3·7·9주 과제와 (1)/(2) 일부 파트는 사진 없음, MQTT 계산기 사진 없음 |
| 원본 코드 원문 파일 | 166개 (`original_code/CH01~CH15`, 2026-12-05 재집계 — 초기 기재 195는 오기) | 강의판/교재판이 다르면 둘 다 보관 |

## 1. 강의 주차 ↔ 교재 장 ↔ 과제 대응
| 교재 장 | 주제 | 강의 PDF | 과제 사진 | 원본 코드 수 |
|---|---|---|---|---|
| 1장 | IoT, NodeMCU, 개발환경, 아두이노 문법(Serial/String) | [1주] | – | 17 |
| 2장 | WiFi, HTTP 웹서버, NTP | [2주] | – | 8 |
| 3장 | MQTT, PubSubClient | [3주] | – | 6 |
| 4장 | 디지털 출력, RGB LED | [4주] | 4.png | 12 |
| 5장 | 디지털 입력(자석, 터치, PIR) | [5주] | 5.png | 11 |
| 6장 | 아날로그 입력(TMP36, 가변저항, DHT22) | [6주] | 6.png | 10 |
| 7장 | 아날로그 출력(PWM, 서보) + RGB 랜덤 | [7주], [7주차 추가] | 8.png | 13 |
| 8장 | 하드웨어 인터럽트 | [9주] | 10.png(8·9장 결합) | 15 |
| 9장 | 타이머 인터럽트(Ticker, Timer1) | [10주] | 10.png | 13 |
| 10장 | I2C, BH1750, I2C LCD | [11주] I2C | 12.png | 15 |
| 11장 | SPI, RFID/NFC(RC522) | [11주] SPI pptx | 11.png | 6 |
| 12장 | 시리얼 통신(UART) | [12주] | 13.png | 10 |
| 13장 | 블루투스(HC-06) | [12주] | 13.png | 6 |
| 14장 | **LoRa (RYLR896, UART AT)** | [13주] | **14.png** | 12 |
| 15장 | 수면모드(모뎀/깊은 수면) | [14주] | 15.png | 12 |

## 2. 장 공통 하드웨어·소프트웨어 사실 (확정)
- 보드: NodeMCU 1.0 (ESP-12E Module) / 교재 보드 ESP-12F V2 CP2102 / esp8266 코어 3.1.2 / 시리얼 115200 (BT 실험만 9600→38400, 과제13은 57600)
- 보드매니저 URL: `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
- MQTT: test.mosquitto.org:1883 (일부 mqtt-dashboard.com), ESP8266WiFi.h + PubSubClient.h
- 핀 표준(강의/교재): 온보드 LED D4(GPIO2, 부논리) · 외부 LED D5(GPIO14) · RGB(캐소드 공통) R=D1 G=D2 B=D3 · 입력 센서(PIR SEN0171 / 터치 IM120710023) D4 · 자석스위치 D4 또는 D5 · TMP36·가변저항 A0 · DHT22 D7(교재) / D6(14주 강의) · 서보 SG90 D7 attach(13,500,2400) · I2C SCL=D1 SDA=D2 (LCD 0x27, BH1750 0x23) · RC522 SS=D8 SCK=D5 MOSI=D7 MISO=D6 RST=D0 · HC-06 RX=D6 TX=D7 (Serial3) · **LoRa RX=D6 TX=D5 (Serial2)**
- 라이브러리: DHT sensor library(Adafruit 1.4.6) · LiquidCrystal I2C(Frank de Brabander 1.1.2) · MFRC522(GithubCommunity 1.4.11) · PubSubClient · Servo/Ticker/SoftwareSerial(코어 내장) · BH1750 라이브러리는 미사용(raw Wire) · NTP는 time.h configTime(NTPClient 미사용)

## 3. 핀 충돌 (기능 결합 시 반드시 재배치)
| 결합 | 충돌 핀 | 비고 |
|---|---|---|
| LoRa + 외부 LED | D5 | LED를 다른 핀으로 |
| LoRa + RC522(NFC) | D5, D6 (SPI 고정) | LoRa SoftwareSerial을 다른 핀(예: D1/D2 또는 D3/D4)으로 이동, 그러면 I2C와도 충돌 → 보고서 CH11 §5 |
| LoRa + HC-06 | D6 | BT를 다른 핀으로 |
| LoRa + DHT22(14주 강의 D6) | D6 | DHT를 D7로 (교재 14-3도 D7) |
| I2C LCD + RGB LED | D1, D2 | 과제 14주(엔드노드 LCD+RGB) 해당 → RGB를 D0/D3/D4/D7/D8 중 재배치 |
| 서보(D7) + DHT22(D7) / HC-06 TX(D7) | D7 | |
| 입력센서 D4 + 온보드 LED D4 | D4 | |
| D3(GPIO0)/D4(GPIO2)/D8(GPIO15) | 부팅 스트래핑 | 부팅 시 LOW 걸리면 부팅 실패 가능 |

## 4. 강의 vs 교재 주요 차이
- DHT22 핀: 교재 D7 / 14주 강의 D6 / 6주 강의 조각 21(ESP32 잔재)
- RC522 RST: 교재·배선도 D0 / 강의 캡처 D4
- 프레임 형식: 교재 12·13장 `@CMD#VAL!` / 과제 13주 슬라이드 `!CMD@VAL#`
- ISR 속성: 강의 `ICACHE_RAM_ATTR` / 교재 `IRAM_ATTR`
- LoRa 양방향(실험 14-3, DHT22+LED)과 RGB/자석/스톱워치 등 여러 실험은 **교재에만** 있음
- 교재 인쇄 코드는 곡선 따옴표·공백 누락(`voidsetup()`, `WiFiconnected`)이 많아 그대로 칠 수 없음

## 5. 실습 전체 목록 (장별)
### CH01_Basics_Serial.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH01-01 | 개발환경 설치 확인용 온보드 LED 점멸(ESP8266_LED) | 강의 p.5 / 교재 그림 1.11 p.13 | NodeMCU 1.0(ESP-12E/12F) | 없음 | 온보드 LED D4(GPIO2) | pinMode, digitalWrite, Serial.println, delay | 일부(1~14행), `CH01-01_ESP8266_LED_lec.txt` (교재 동일) | 아니오 | 동작 확인용 하트비트 LED |
| CH01-02 | 실험 1-1 개발환경 테스트(Blink 예제) | 교재 p.14~17 | NodeMCU | 없음 | LED_BUILTIN(D4) | pinMode, digitalWrite, delay | 일부(16~38행), `CH01-02_Blink_book.txt` | 아니오 | 1초 점멸 |
| CH01-03 | 업로드 화면 예(WebServer_HelloWorld_Modified 단편) | 강의 p.8 | NodeMCU | (ESP8266WebServer/WiFi 계열 추정, 화면엔 미표시) | – | server.available, client.connected/available/read | 일부(67~81행), `CH01-03_WebServerHelloWorld_fragment_lec.txt` | WiFi | 2장 웹서버 |
| CH01-04 | 시리얼 모니터 명령으로 LED 제어(SerialMonitor_LED) 화면 | 강의 p.13~14,16 / 교재 그림 1.21~1.22 p.28~29 | NodeMCU | 없음 | LED_BUILTIN | indexOf("LED ON"/"LED OFF"), digitalWrite | 일부(1~13행), `CH01-04_SerialMonitor_LED_fragment_lec.txt` (교재 동일, 전체는 CH04-03) | 아니오 | 문자열 명령 파싱 |
| CH01-05 | 문자 배열 → String 변환(ChArraytoString) | 강의 p.15 / 교재 p.25 코드박스, 그림 1.23 p.30 | NodeMCU | 없음 | – | (String) 캐스팅, + 결합, Serial.println | 강의: 일부(1~14행) `CH01-05_ChArrayToString_lec.txt` / 교재 p.25: 조각 완전 `CH01-05_ChArrayToString_book.txt` (그림 1.23은 강의와 동일) | 아니오 | 메시지 조립 |
| CH01-06 | 스케치 기본 구조(C 관점) | 교재 그림 1.18 p.18 | – | – | – | setup, loop | 완전 `CH01-06_SketchStructure_book.txt` | 아니오 | – |
| CH01-07 | 배열·문자 배열 예 | 교재 p.22 | – | – | – | 배열, char[] | 완전(조각) `CH01-07_ArrayCharArray_book.txt` | 아니오 | – |
| CH01-08 | String 객체 사용·결합 예 | 교재 p.23 | – | – | – | substring(1), toInt(), += | 완전(조각, 원문 오류 포함) `CH01-08_StringObject_book.txt` | 아니오 | 숫자 문자열 변환 |
| CH01-09 | 실험 1-2 바이트 값 2/8/10/16진수 표현 | 교재 p.33 | NodeMCU | 없음 | – | Serial.print, println(num, BIN/OCT/DEC/HEX) | 완전 `CH01-09_NumberFormat_BIN_OCT_DEC_HEX_book.txt` | 아니오 | 진법 변환 출력 |
| CH01-10 | 실험 1-3 String 배열 출력(LedColor) | 교재 p.34 | NodeMCU | 없음 | – | String[], for, boolean 플래그 1회 실행 | 완전 `CH01-10_StringArray_LedColor_book.txt` | 아니오 | 1회 실행 패턴 |
| CH01-11 | 실험 1-4 문자열 파싱 "@TMP#25!" | 교재 p.35 | NodeMCU | 없음 | – | indexOf('@','#','!'), substring(s+1,e) | 완전 `CH01-11_StringParse_indexOf_substring_book.txt` | 아니오 | **프레임 파싱(LoRa/BT 수신 메시지 분해)** |
| CH01-12 | 실험 1-5 String → 문자 배열 | 교재 p.36 | NodeMCU | 없음 | – | length(), toCharArray(buf, len+1), strlen | 완전 `CH01-12_StringToCharArray_book.txt` | 아니오 | MQTT publish용 char[] 변환 |
| CH01-13 | 실험 1-6 delay()로 5초마다 1~10 출력 | 교재 p.37 | NodeMCU | 없음 | – | delay(5000), ++num | 완전 `CH01-13_DelayCount_book.txt` | 아니오 | 블로킹 타이밍 |
| CH01-14 | 실험 1-7 millis()로 5초마다 1~10 출력 | 교재 p.38~39 | NodeMCU | 없음 | – | millis() - lastTime > 5000 | 완전 `CH01-14_MillisCount_book.txt` | 아니오 | **논블로킹 주기 작업(통신과 병행)** |
| CH01-15 | 실험 1-8 시리얼 모니터 → NodeMCU 수신(read 누적) | 교재 p.39~40 | NodeMCU | 없음 | – | available, read, '\n' 판정, += , length | 완전 `CH01-15_SerialRead_Accumulate_book.txt` | 아니오 | 명령 수신 |
| CH01-16 | 실험 1-9 시리얼 수신(readStringUntil) | 교재 p.41 | NodeMCU | 없음 | – | readStringUntil('\n') | 완전 `CH01-16_SerialReadStringUntil_book.txt` | 아니오 | 명령 수신(간결형) |

### CH02_WiFi.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH02-01 | 내장 LED 점멸 (개발환경 설치 확인용, ESP8266_LED.ino) | 강의 p.21 (화면 캡처) | ESP8266 NodeMCU (내장 LED) | 없음 | 없음 (LED_BUILTIN = D4/GPIO2, 부논리) | pinMode, digitalWrite, Serial.println | 일부 (1~14행만 보임) `CH02-01_ESP8266_LED_lec.txt` | 불필요 | 동작 확인용 기본 스케치 |
| CH02-02 | NodeMCU 웹서버로 "Hello World!!" + 10초마다 갱신되는 카운터 웹페이지 | 강의 p.26~36 / 교재 실험 2-2 pp.60~65 (PDF p068~p073) | ESP8266 NodeMCU, AP(공유기), PC/스마트폰 브라우저 | ESP8266WiFi.h | 없음 | WiFi.mode(WIFI_STA), WiFi.begin, WiFi.status, WiFi.localIP, WiFiServer(80), server.begin/available, client.connected/available/read/println/print/stop | 전체. 강의 `CH02-02_WebServerHello_lec.txt`, 교재 `CH02-02_WebServerHello_book.txt` (문자열 1곳 등이 달라 둘 다 저장) | **WiFi AP 필요(인터넷 불필요)**. 시험장에서는 SoftAP(192.168.4.1)로 바꿔야 함 | 센서값을 웹에 표시, URL(GET 요청라인) 파싱으로 LED 제어, SoftAP 모드 웹서버 |
| CH02-03 | String → char 배열 변환 `toCharArray()` | 강의 p.37~38 | ESP8266 NodeMCU | 없음 | 없음 | String.toCharArray, length | 전체 `CH02-03_toCharArray_lec.txt` | 불필요 | MQTT/LoRa 송신 버퍼 만들기 (payload를 char[]로) |
| CH02-04 | String → C 문자열 `c_str()` + strcpy | 강의 p.39 | ESP8266 NodeMCU | 없음 (strlen/strcpy는 C 표준) | 없음 | String.c_str, strlen, strcpy | 전체 `CH02-04_c_str_lec.txt` | 불필요 | client.publish(topic, msg.c_str()) 같은 const char* 인자 넘기기 |
| CH02-05 | NTP 서버(pool.ntp.org)에서 날짜·요일·시간을 받아 1초마다 시리얼 출력 | 교재 실험 2-1 pp.57~59 (PDF p065~p067) / 강의 p.48~50 (개념과 조각 코드만) | ESP8266 NodeMCU, AP(공유기) | ESP8266WiFi.h, time.h (보드 패키지 내장. **NTPClient 라이브러리 아님**) | 없음 | configTime, time(nullptr), localtime, struct tm | 교재 전체 `CH02-05_NTP_Time_book.txt`. 조각: 강의 `CH02-05_NTP_snippet_lec.txt`, 교재 `CH02-05_NTP_snippet_book.txt` | **WiFi AP와 인터넷 둘 다 필요** → 시험장에서 실행 불가 | 타임스탬프 로그, 시계 표시. 오프라인이면 millis() 기반 소프트 시계로 대체 |

※ WiFi.scanNetworks(), WiFi.softAP(), WiFi.softAPIP(), WIFI_AP / WIFI_AP_STA 모드는 **강의 p.41~44 함수표에만 있고 예제 코드는 강의·교재 어디에도 없음**. **ESP8266WebServer 라이브러리도 강의·교재 2장에 나오지 않음** (웹서버는 WiFiServer/WiFiClient로 HTTP를 직접 처리).

### CH03_MQTT.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH03-00 | PubSubClient API 표(참고) | 강의 p.29~34, 57 / 교재 p.86~88 | - | PubSubClient.h | - | connect, publish, subscribe, loop, connected, state, setCallback | 일부(원형만) `CH03-00_PubSubClient_API_lec.txt` | - | 콜백 원형과 state 코드 해석 |
| CH03-01 | MQTT로 NodeMCU(발행자)에서 대시보드 앱·MQTTBox(구독자)로 문자 전송 | 강의 p.35~44 (실습 1~3) / 교재 [실험 3-1] p.96~102 | ESP8266 NodeMCU 1.0 (ESP-12E), 안드로이드 "MQTT dashboard" 앱(Lapetov), PC MQTTBox | ESP8266WiFi.h, PubSubClient.h | 없음(외부 부품 없음) | setup_wifi, client.setServer, client.connected, reconnect, client.loop, millis, String.toCharArray, client.publish | 전체 `CH03-01_mqttText_lec.txt`, `CH03-01_mqttText_book.txt`(주석과 문자열 일부가 달라 둘 다 저장) | 예(WiFi STA + 브로커 test.mosquitto.org:1883) | 2초 주기 발행, publishMessage(topicKind, msg) 분기 구조, reconnect와 랜덤 ClientID |
| CH03-02 | MQTT 문자 전송 + Will 메시지 | 강의 p.45~50 (실습 4) / 교재 [실험 3-2] p.103~107 | 위와 같음 | 위와 같음 | 없음 | 위 함수 + client.setKeepAlive(20), client.connect(id, willTopic, willQos, willRetain, willMessage) | 전체 `CH03-02_mqttTextWill_lec.txt`, `CH03-02_mqttTextWill_book.txt`(교재에 오타 있음). 일부 `CH03-02_willMsgIncluded_ideShot_lec.txt`(교수님 IDE 캡처 1~14행) | 예 | 이상 종료 알림(상대 보드 끊김 감지), Keep Alive |
| CH03-03 | IoT MQTT Panel 앱으로 대시보드 구성(문자 수신 + LED 스위치) | 강의 p.58~65 ([추가 내용]) / 교재 없음 | 스마트폰 "IoT MQTT Panel" 앱(Rahul Kundu). 결과 화면 토픽이 ESP32/... | - | - | - | **없음**(이 실습용 보드 코드는 강의·교재 어디에도 없음) | 예 | 토픽 `ESP32/Text`(Text Log), `ESP32/LED`(Switch, on=1, off=0) |

### CH04_DigitalOutput.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH04-01 | delay()로 LED 깜박임(온보드+오프보드, 2초) | 강의 p.9~12 [실습 1] / 교재 실험 4-1, 115~116쪽 | NodeMCU, LED 1, 220Ω 1(모델명 없음) | 없음 | 온보드 LED D4(GPIO2), 외부 LED D5(GPIO14)–220Ω–LED–GND | pinMode, digitalWrite, delay, Serial.println | 전체 / `CH04-01_DelayBlink_lec.txt`, `CH04-01_DelayBlink_book.txt`(주석·문자열 차이) | 아니오 | 상태 표시 LED, 동작 확인 |
| CH04-02 | millis()로 LED 깜박임(2초) | 강의 p.13~14 [실습 2] / 교재 실험 4-2, 117~118쪽 | 위와 같음 | 없음 | 위와 같음(그림 4.10 회로) | millis, digitalWrite, `!` 토글 | 전체 / `CH04-02_MillisBlink_lec.txt`, `CH04-02_MillisBlink_book.txt`(공백·주석 차이) | 아니오 | 비차단 주기 작업(LoRa 수신과 함께 돌릴 때 필수) |
| CH04-03 | 시리얼 모니터 문자열 명령("LED ON"/"LED OFF")으로 LED 제어 | 교재 실험 4-3, 118~120쪽 (강의에는 없음) | 위와 같음 + PC USB | 없음 | 위와 같음(그림 4.11) | Serial.available, Serial.read, String.indexOf, '\n' 프레임 | 전체 / `CH04-03_SerialLEDCtrl_book.txt` | 아니오 | **MQTT 대체용 명령 파서**, LoRa로 받은 문자열 처리 |
| CH04-04 | 3색 RGB LED 순차 제어(꺼짐→빨→초→파→백, 1초 간격) | 강의 p.29~34 [실습 1] / 교재 실험 4-4, 121~123쪽 | NodeMCU, **캐소드 공통형** 3색 RGB LED 1, 220Ω 3 | 없음 | R–220Ω–D1(GPIO5), G–220Ω–D2(GPIO4), B–220Ω–D3(GPIO0), COM–GND | switch-case 함수 RGBLED_Display(int), for, delay | 전체 / `CH04-04_RGBSequence_lec.txt`, `CH04-04_RGBSequence_book.txt`(문자열·함수 위치 차이) | 아니오 | 상태별 색 표시, 경보 표시 |
| CH04-05 | 시리얼 모니터 숫자 명령(0~4)으로 RGB LED 제어 | 교재 실험 4-5, 123~125쪽 (강의에는 없음) | CH04-04와 같음 | 없음 | CH04-04와 같음(그림 4.12) | Serial.read, String.toInt, RGBLED_Display | 전체 / `CH04-05_SerialRGBCtrl_book.txt` | 아니오 | **숫자 명령 → 색 매핑**(LoRa 수신 명령에 바로 적용 가능) |
| CH04-06 | MQTT 통신을 통한 단색 LED 제어(토픽 nodeMCU/LED, 페이로드 "1"/"0") | 강의 p.15~22 / 교재 실험 4-6, 126~131쪽 | CH04-01 회로(그림 4.10) + 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi.h, PubSubClient.h | 온보드 D4(GPIO2), 외부 D5(GPIO14) | WiFi.begin, client.setServer, setCallback, subscribe, connect, loop | 전체 / `CH04-06_MQTT_LED_lec.txt`, `CH04-06_MQTT_LED_book.txt`(문자열·주석 차이) | 예(WiFi+MQTT) | 시험장에서는 실제 통신 불가 → 콜백 로직만 시리얼/LoRa로 옮겨 쓰기 |
| CH04-07 | MQTT 통신을 통한 RGB LED 제어(Slide 위젯 3개, nodeMCU/Red·Green·Blue) | 강의 p.35~44 / 교재 실험 4-7, 131~139쪽 | 단색 LED+220Ω, 캐소드 공통형 RGB LED+220Ω×3 (그림 4.16) | ESP8266WiFi.h, PubSubClient.h | D5(GPIO14) LED, D1/D2/D3 = R/G/B, COM–GND | 위와 같음 + 토픽별 분기(`(String)topic ==`) | 전체 / `CH04-07_MQTT_RGB_lec.txt`(**ledPin 미선언으로 컴파일 오류**), `CH04-07_MQTT_RGB_book.txt` | 예(WiFi+MQTT) | 채널별 ON/OFF 명령 구조(토픽→색) |

### CH05_DigitalInput.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH05-00 | pinMode 코드 조각(외부/내부 풀업, 터치) | 교재 p.144, 145, 146 | 자석스위치, 터치센서 | - | D4(GPIO2) | pinMode | 일부 / CH05-00_PinModeSnippets_book.txt | X | INPUT_PULLUP 사용법 |
| CH05-01 | 자석스위치로 LED 점멸(millis) | 교재 실험 5-1 p.149~151 | 자석스위치(모델명 없음), LED, 220Ω×2 | - | 자석스위치 → D4(GPIO2), 풀업 220Ω→3V(그림 표기), 다른 단자 GND / LED: D5(GPIO14)-220Ω-LED-GND | digitalRead, millis, digitalWrite | 전체 / CH05-01_MagneticSwitch_LedBlink_book.txt | X | 도어 경보, 논블로킹 점멸 |
| CH05-02 | 터치센서로 3색 RGB LED 순차 켜기 | 강의 [실습1] p.28~30 / 교재 실험 5-2 p.151~153 | 터치센서 IM120710023, 캐소드 공통형 3색 RGB LED, 220Ω×3 | - | 터치 S→D4(GPIO2), V→3V, R(G)→GND / RGB R→D1(GPIO5), G→D2(GPIO4), B→D3(GPIO0) (각 220Ω), COM→GND | digitalRead, switch, digitalWrite | 전체 / CH05-02_Touch_RGB_lec.txt, CH05-02_Touch_RGB_book.txt (주석만 다름) | X | 터치 카운터, 모드 전환 |
| CH05-03 | 터치 입력 시점(하강/상승/양쪽 에지)을 시리얼로 선택 | 교재 실험 5-3 p.154~156 | CH05-02와 동일(그림 5.12) | - | CH05-02와 동일 | Serial.available, Serial.read, switch(char) | 전체(구분선 '=' 개수만 근사) / CH05-03_Touch_RGB_SerialEdge_book.txt | X | 시리얼 명령으로 모드 바꾸기 |
| CH05-04 | PIR 움직임 감지 문자 출력 | 강의 [실습1] p.8~10 | SEN0171 PIR | - | PIR 출력→D4(GPIO2), Vcc→3V, GND→GND | digitalRead, 상승 에지 | 전체 / CH05-04_PIR_Detect_lec.txt | X | 침입 감지 |
| CH05-05 | PIR 감지 시 문자 출력 + HIGH 동안 LED ON | 강의 [실습2] p.11~12 / 교재 실험 5-4 p.157~158 | SEN0171 PIR, LED, 220Ω | - | PIR 출력→D4(GPIO2), Vcc→3V, GND / LED: D5(GPIO14)-220Ω-LED-GND (정논리) | 상승·하강 에지 | 전체 / CH05-05_PIR_LED_lec.txt, CH05-05_PIR_LED_book.txt | X | 자동 조명 |
| CH05-06 | MQTT로 PIR 상태·LED 상태 발행(대시보드 모니터링) | 강의 p.13~22 | CH05-05와 동일 | ESP8266WiFi, PubSubClient | CH05-05와 동일([실습2] H/W) | client.publish, setServer, connect, loop | 전체 / CH05-06_PIR_MQTT_lec.txt | O | 원격 보안 알림 |
| CH05-07 | MQTT로 터치 횟수·RGB 색 발행 | 강의 p.31~41 / 교재 5.5절 "실험 5-4" p.159~165 | CH05-02와 동일 | ESP8266WiFi, PubSubClient | CH05-02와 동일 | publishMessage(char*,String), String color[] | 전체 / CH05-07_Touch_MQTT_lec.txt, CH05-07_Touch_MQTT_book.txt | O | 과제 5주(2) 기반 코드 |

### CH06_AnalogInput.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH06-01 | TMP36 온도센서 온도 값 출력 | 강의 [실습1] p.12~14 / 교재 실험 6-1 pp.175~176 (PDF p183~184) | TMP36, NodeMCU | 없음 | TMP36 1-3V, 2-A0, 3-GND | analogRead, String() | 전체 / `CH06-01_TMP36_lec.txt`, `CH06-01_TMP36_book.txt` (공백만 다름) | 아니오 | 온도 임계값 알람, LoRa 전송 |
| CH06-02 | 가변저항 10비트 ADC 값과 전압(mV) 시리얼 출력 | 강의 [실습2] p.15~16 / 교재 실험 6-4 p.180 (PDF p188) | 10kΩ 가변저항 | 없음 | Vcc-3V, 출력(와이퍼)-A0, GND-GND | analogRead, (String) 캐스트 | 전체 / `CH06-02_VarR_lec.txt`, `CH06-02_VarR_book.txt` (변수 선언 위치 다름) | 아니오 | 입력값을 PWM·서보·LoRa 송신값으로 사용 |
| CH06-03 | DHT22 온습도 값 시리얼 출력 | 교재 실험 6-2 pp.176~177 (PDF p184~185) / 강의 p.28~30은 사용법 조각만 있음 | DHT22 (AM2302) | DHT sensor library (Adafruit) 1.4.6 | DHT22 1-3V, 2-D7(GPIO13), 3-NC, 4-GND (교재). 강의 조각은 DHTPin=21 | dht.begin, readHumidity, readTemperature, isnan, millis | 교재 전체 `CH06-03_DHT22_book.txt` / 강의 일부 `CH06-03_DHTsnippet_lec.txt` | 아니오 | MQTT·LoRa로 온습도 전송 (14주 강의에 MQTT 버전 있음) |
| CH06-04 | 시리얼 모니터 입력(1~3)에 따라 DHT22 온도/습도/둘 다 출력 | 교재 실험 6-3 pp.178~179 (PDF p186~187) | DHT22 | DHT sensor library (Adafruit) | CH06-03과 같음 (D7/GPIO13) | Serial.available, Serial.read, switch | 전체 / `CH06-04_DHT22_SerialMonitor_book.txt` | 아니오 | 명령 기반 센서 조회 (LoRa 수신 명령으로 대체 가능) |
| CH06-05 | 가변저항 ADC 값에 따른 3색 RGB LED 색 변화 | 교재 실험 6-5 pp.181~183 (PDF p189~191) | 10kΩ 가변저항, 캐소드 공통형 3색 RGB LED, 220Ω 저항 ×3 | 없음 | 가변저항 출력-A0, R-220Ω-D1(GPIO5), G-220Ω-D2(GPIO4), B-220Ω-D3(GPIO0), COM-GND | analogRead, digitalWrite, if-else, switch | 전체 / `CH06-05_VarR_RGBLED_book.txt` | 아니오 | 구간별 상태 표시, LoRa 수신 값 표시 |
| CH06-06 | MQTT 통신을 통한 NodeMCU 온도센서(TMP36) 온도 모니터링 | 강의 p.17~26 / 교재 실험 6-6 pp.184~189 (PDF p192~197) | TMP36, 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi, PubSubClient | CH06-01과 같음 (A0) | WiFi.begin, client.setServer/connect/publish/loop, millis, toCharArray | 전체 / `CH06-06_MQTT_TMP36_lec.txt`, `CH06-06_MQTT_TMP36_book.txt` | **예** (WiFi + test.mosquitto.org:1883) | MQTT 대신 LoRa로 온도 전송 (시험은 MQTT 실통신이 안 됨) |

### CH07_PWM_Servo.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH07-00 | (부분코드) Servo 선언, map 예시 | 강의 p.11~12 / 교재 p.197~199 | - | Servo.h | - | map, attach, write | 일부: `CH07-00_MapServoSnippet_lec.txt`, `_book.txt` | X | - |
| CH07-01 | 듀티비를 조절하며 LED 밝기 제어(페이드) | 강의 [실습1] p.15~16 / 교재 실험 7-1 p.199~200 | LED, 220Ω | 없음 | LED → D5(GPIO14) 정논리 | analogWriteRange(1023), analogWrite | 전체: `CH07-01_PWM_LEDFade_lec.txt`, `_book.txt`(공백만 다름) | X | LoRa 수신값으로 밝기 제어, 숨쉬기 LED |
| CH07-02 | 가변저항으로 LED 밝기 제어 | 강의 [실습2] p.17~18 / 교재 실험 7-2 p.200~201 | 10kΩ 가변저항, LED, 220Ω | 없음 | 가변저항 출력 → A0, LED → D5(GPIO14) | analogRead, analogWrite | 전체: `CH07-02_VarR_PWM_LED_lec.txt`, `_book.txt`(다름) | X | A보드 가변저항 → LoRa → B보드 PWM |
| CH07-03 | 가변저항으로 서보 위치 제어(라이브러리 미사용) | 강의 [실습3] p.19~20 / 교재 실험 7-3 p.202~203 | SG90, 10kΩ 가변저항 | 없음 | 서보 오렌지 → D7(GPIO13), 빨강 → 3V, GND; 가변저항 → A0 | map, digitalWrite, delayMicroseconds | 전체: `CH07-03_Servo_NoLib_lec.txt`, `_book.txt`(다름) | X | 소프트웨어 PWM 원리 문제 |
| CH07-04 | 가변저항으로 서보 위치 제어(Servo 라이브러리) | 강의 [실습4] p.21~22 / 교재 실험 7-4 p.204 | SG90, 10kΩ 가변저항 | Servo.h | CH07-03과 같음(D7, A0) | attach(13,500,2400), write, map | 전체: `CH07-04_Servo_Lib_lec.txt`, `_book.txt`(다름, 닫는 괄호 누락) | X | LoRa 각도 원격 제어 |
| CH07-05 | MQTT 대시보드 슬라이더로 LED 밝기 제어 | 강의 p.23~30 / 교재 실험 7-5 p.205~210 | LED, 220Ω([실습1] 회로) | ESP8266WiFi.h, PubSubClient.h | LED → D5(GPIO14) | setCallback, toInt, analogWrite | 전체: `CH07-05_MQTT_PWM_LED_lec.txt`, `_book.txt`(다름) | O (test.mosquitto.org:1883, 구독 "nodeMCU/pwmLED") | MQTT 대신 Serial/LoRa 문자열 → toInt → PWM |
| CH07-06 | RGB LED 랜덤 색 표현(random, randomSeed, PWM) | [7주차 추가] p.1~2 (교재 없음) | 3색 RGB LED(모델명은 문서에 없음) | 없음 | R → D1(GPIO5), G → D2(GPIO4), B → D3(GPIO0) | analogWriteRange(255), random(256), randomSeed, millis | 전체: `CH07-06_RGB_RandomColor_lec.txt` | X | LoRa로 RGB 값 전송 |
| CH07-07 | (과제 8주(2)) MQTT Color Picker로 RGB LED 제어 | `task/8.png` (강의/교재 코드 없음) | RGB LED | (MQTT: ESP8266WiFi, PubSubClient 추정) | 핀 지정 없음 | 문자열 파싱 + analogWrite | **없음**(과제 문제만 있음) | O | 문자열 "rgba(r, g, b, 1)" 파싱은 LoRa/Serial 수신에도 그대로 재사용 |

### CH08_HWInterrupt.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH08-00 | ISR 형태·함수 원형(문법) | 강의 p.10~11 / 교재 216~217쪽 | - | - | - | attachInterrupt, detachInterrupt, interrupts, noInterrupts | 일부(템플릿) `CH08-00_ISRForm_lec.txt`, `CH08-00_ISRForm_book.txt` | X | 모든 인터럽트 스케치의 뼈대 |
| CH08-01 | 자석스위치 문 열림/닫힘(폴링 방식 예) | 강의 p.4 / 교재 212쪽 그림 8.2 | 자석스위치, 220Ω, (교재: LED) | - | 자석스위치 → D5(GPIO14), 3V-220Ω 풀업, GND | digitalRead | 일부(loop만) `CH08-01_DoorPolling_lec.txt`, `CH08-01_DoorPolling_book.txt` | X | 문 열림 감지 |
| CH08-02 | 자석스위치(인터럽트 방식 개념) | 강의 p.5 / 교재 213쪽 그림 8.3 | 자석스위치, 220Ω | - | 위와 같음 | ISR doorChange(본문 생략) | 일부(개념도) `CH08-02_DoorInterrupt_lec.txt`, `CH08-02_DoorInterrupt_book.txt` | X | 자석스위치 + CHANGE 인터럽트로 응용 |
| CH08-03 | [실습 1]/[실험 8-1] PIR 움직임 감지 문자 출력(폴링) | 강의 p.13~15 / 교재 218~219쪽 (ESP8266_PIR_Polling) | NodeMCU, Micro 5pin USB, **SEN0171 PIR 동작감지 센서** | - | PIR 출력 → D4(GPIO2), Vcc → 3V, GND → GND | digitalRead, 에지 검출(last/current) | 전체 `CH08-03_PIRPolling_lec.txt`, `CH08-03_PIRPolling_book.txt`(공백만 다름) | X | 폴링으로 에지 검출 |
| CH08-04 | [실습 2]/[실험 8-2] PIR 움직임 감지 문자 출력(인터럽트, RISING) | 강의 p.16~17 / 교재 219~220쪽 (ESP8266_PIR_ExtINT) | SEN0171 PIR | - | 위와 같음 | attachInterrupt(..., RISING), ICACHE_RAM_ATTR / IRAM_ATTR | 전체 `CH08-04_PIRExtINT_lec.txt`, `CH08-04_PIRExtINT_book.txt` | X | 침입 감지 |
| CH08-05 | [실습 3]/[실험 8-3] PIR 감지 문자 출력 + HIGH 동안 LED 켜기(CHANGE) | 강의 p.18~20 / 교재 220~222쪽 | SEN0171 PIR, LED, 220Ω | - | PIR 출력 → D4(GPIO2), LED: D5(GPIO14) → 220Ω → LED → GND | attachInterrupt(..., CHANGE), ISR 안에서 digitalRead로 RISING/FALLING 구분 | 전체 `CH08-05_PIRChangeLED_lec.txt`, `CH08-05_PIRChangeLED_book.txt` | X | 감지 지속시간 동안 출력 |
| CH08-06 | [실험 8-4] 터치스위치로 3색 RGB LED 순차 켜기(FALLING) | 교재 223~225쪽 (**교재 전용**, 강의 없음) | 터치스위치 **IM120710023**, **캐소드 공통형** 3색 RGB LED, 220Ω ×3 | - | 터치 S → D4(GPIO2), V → 3V, R(그림 표기)→GND / RGB R ← 220Ω ← D1(GPIO5), G ← 220Ω ← D2(GPIO4), B ← 220Ω ← D3(GPIO0), COM → GND | attachInterrupt(..., FALLING), volatile 카운터, switch | 전체 `CH08-06_TouchRGB_book.txt` | X | 버튼 횟수 세기, 상태 순환 |
| CH08-07 | MQTT로 PIR 상태와 LED 상태 대시보드 모니터링(인터럽트) | 강의 p.21~31 / 교재 226~232쪽 [실험 8-5] | 실습 3과 같은 H/W(그림 8.8) | ESP8266WiFi.h, PubSubClient.h | 실습 3과 같음 | ISR에서 플래그 세팅 → loop에서 publish, client.setServer(…,1883), client.publish | 전체 `CH08-07_MQTT_PIR_lec.txt`, `CH08-07_MQTT_PIR_book.txt` | **O** (시험장에서는 MQTT 불가) | ISR 플래그 패턴 → LoRa 송신으로 대체 가능 |

### CH09_TimerInterrupt.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH09-01 | Ticker 타이머를 이용한 LED 깜박임 제어 | 강의 [실습1] p.15~16 / 교재 실험 9-1 p.239~240 | LED, 220Ω | Ticker.h | LED → D5(GPIO14), 정논리 | `blinker.attach(2, changeState)`, `digitalWrite(ledPin, !digitalRead(ledPin))` | 전체 / `CH09-01_TickerLEDBlink_lec.txt`, `_book.txt` (서로 다름) | 불필요 | 주기 바꾸기, attach_ms, 여러 Ticker로 LED 여러 개 |
| CH09-02 | PIR(하드웨어 인터럽트) + Ticker 타이머로 LED 10초 켜기 | 강의 [실습2] p.17~18 / 교재 실험 9-2 p.240~242 | SEN0171 PIR, LED, 220Ω | Ticker.h | LED → D5(GPIO14), PIR 출력 → D4(GPIO2), PIR Vcc → 3V, GND 공통 | `attachInterrupt(..., RISING)`, `timer2.attach(1, printCounter)`, `timer2.detach()` | 전체 / `CH09-02_PIRTicker10s_lec.txt`, `_book.txt` (서로 다름) | 불필요 | 켜짐 시간 변경, 남은 시간 출력, 부저 추가 |
| CH09-03 | PIR + 하드웨어 타이머(Timer1)로 LED 10초 켜기 | 강의 [실습3] p.19~21 / 교재 실험 9-3 p.243~244 | SEN0171 PIR, LED, 220Ω | 없음(코어 내장 timer1_*) | CH09-02와 동일(그림 9.6) | `timer1_attachInterrupt`, `timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP)`, `timer1_write(5000000)`, `timer1_disable()` | 전체 / `CH09-03_PIRHWTimer1_lec.txt`, `_book.txt` (서로 다름, 교재판 컴파일 에러) | 불필요 | 틱 값 계산 응용, us 단위 주기 |
| CH09-04 | 3색 RGB LED 제어(Ticker 1초) | 교재 실험 9-4 p.245~247 (강의 없음) | 캐소드 공통형 3색 RGB LED, 220Ω×3 | Ticker.h | R → D1(GPIO5), G → D2(GPIO4), B → D3(GPIO0), COM → GND, 각 220Ω | `timer2.attach_ms(1000, colorChange)`, `switch` 색 표시 | 전체 / `CH09-04_RGBTicker1s_book.txt` | 불필요 | 색 순서 바꾸기, PWM 혼색(7장 결합) |
| CH09-05 | 3색 RGB LED 제어(Ticker 0.1초 주기, 10회 세서 1초) | 교재 실험 9-5 p.247~249 (강의 없음) | CH09-04와 동일 | Ticker.h | 그림 9.7(CH09-04와 동일) | `timer2.attach_ms(100, colorChange)`, `intCount==10` | 전체 / `CH09-05_RGBTicker100ms_book.txt` | 불필요 | ISR 안에서 횟수 세기 패턴 |
| CH09-06 | 스톱워치 만들기(하드웨어 타이머 10ms) | 교재 실험 9-6 p.249~251 (강의 없음) | NodeMCU만 | 없음(코어 내장) | 없음 | `timer1_write(50000)`, `Serial.readStringUntil('\n')`, `toInt()`, 플래그 패턴 | 전체 / `CH09-06_StopWatchHWTimer10ms_book.txt` | 불필요 | 타이머/카운트다운, LCD 표시(10장 결합) |
| CH09-07 | MQTT 통신을 통한 NodeMCU PIR 동작감지 센서 모니터링(Ticker 이용) | 강의 p.22~33 / 교재 실험 9-7 p.252~259 | SEN0171 PIR, LED, 220Ω, 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi.h, PubSubClient.h, Ticker.h | CH09-02와 동일 | `client.setServer(mqtt_server, 1883)`, `client.publish`, `timer2.attach/detach`, 플래그 3개 | 전체 / `CH09-07_MQTTPIRTicker_lec.txt`, `_book.txt` (서로 다름, 교재판 컴파일 에러) | **필요**(WiFi + test.mosquitto.org) | MQTT 대신 시리얼/LoRa로 상태 전송 |
| CH09-08 | (참고) IDE 캡처 속 코드 조각 | 강의 p.7 / 교재 그림 9.3 p.236 | - | - | - | `pirDurationEnd` 플래그 | 일부 / `CH09-08_IDEScreenshotFragment_lec.txt` | - | 8장 MQTT PIR 코드로 보임(실습 아님) |
| CH09-09 | (개념) delay() vs millis() | 강의 p.5 / 교재 그림 9.2 p.235 | - | - | - | `delay`, `millis` | 일부 / `CH09-09_DelayVsMillis_lec.txt` (교재는 delay(1000)만 다름, 헤더에 기록) | 불필요 | 논블로킹 패턴 |

### CH10_I2C_LCD.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH10-01 | I2C 주소 스캐너 (조도센서 주소 찾기) | 교재 실험 10-1 p.276~278 (강의 없음) | BH1750FVI | Wire | SDA D2, SCL D1, ADD·GND→GND, VCC 3V | beginTransmission, endTransmission()==0, println(addr,HEX) | 전체, `CH10-01_I2CScanner_book.txt` | 불필요 | LCD 주소(0x27/0x3F) 확인용 필수 도구 |
| CH10-02 | BH1750 조도값 → 시리얼 모니터/플로터 | 강의 [실습1] p.27~30 / 교재 실험 10-2 p.279~280 | BH1750FVI | Wire | 위와 동일 | write(0x10), requestFrom(0x23,2), read×2, /1.2 | 전체, `_lec`(2초) / `_book`(5초) 둘 다 | 불필요 | 조도 기반 LED 제어 등 |
| CH10-03 | I2C LCD 문자 출력 + 0~100 카운터 | 강의 [실습2] p.31~33 / 교재 실험 10-3 p.281~282 | I2C 16×2 문자 LCD(0x27) | LiquidCrystal_I2C | GND, VCC 3V, SDA D2, SCL D1 | init, backlight, print, setCursor(0,1) | 전체, `_lec`(int 변수) / `_book`(#define) | 불필요 | 값 표시 기본 틀 |
| CH10-04 | BH1750 조도값 → I2C LCD 출력 | 강의 [실습3] p.34~37 / 교재 실험 10-4 p.282~284 | BH1750FVI + I2C LCD | Wire, LiquidCrystal_I2C | 두 모듈 SDA/SCL 버스 공유(D2/D1), GND·3V 공유 | "lux : "+(String)lux, setCursor(0,1) | 전체, `_lec`(괄호 오류 있음) / `_book` | 불필요 | 센서값 LCD 표시 (작년 "crystal" 출력 유형) |
| CH10-05 | 사용자 정의문자(↑↓) + 카운터 | 강의 [실습4] p.38~40 / 교재 실험 10-5 p.285~286 | I2C LCD | LiquidCrystal_I2C | CH10-03과 동일 | createChar(0/1), write((byte)n) | 전체, `_lec` / `_book` | 불필요 | 특수기호(아이콘) 표시 |
| CH10-06 | 시리얼 입력 "열 행 문자열" → LCD 표시 | 교재 실험 10-6(첫 번째) p.287~288 (강의 없음) | I2C LCD | LiquidCrystal_I2C | CH10-03과 동일 | readStringUntil('\n'), indexOf(' '), substring, toInt, clear, setCursor(col,row) | 전체, `CH10-06_SerialToLCD_book.txt` | 불필요 | 다른 보드(LoRa 수신 등)에서 받은 문자열을 LCD 표시하는 틀 |
| CH10-07 | MQTT로 조도값 발행 → 대시보드(게이지/라인차트) | 강의 p.41~51 / 교재 10.6 실험 10-6(두 번째) p.288~294 | BH1750FVI | ESP8266WiFi, PubSubClient, Wire | CH10-02와 동일 | wireSensorCtrl(), client.publish("nodeMCU/light", ...) | 전체, `_lec` / `_book` | **필요** (test.mosquitto.org:1883) | 시험에선 MQTT 불가 → wireSensorCtrl 함수만 재사용 |
| CH10-08 | (참고) LCD Hello World 예제 화면 | 강의 p.17 / 교재 그림 10.9 p.271 (동일) | I2C LCD | LiquidCrystal_I2C | – | init, backlight, setCursor(0,0), print("Hello, World!") | 일부(1~23행), `CH10-08_LCDHelloWorldIDE_lec.txt` | 불필요 | – |
| CH10-09 | (참고) LCD 함수 예시 조각 | 강의 p.18,21,22,24 / 교재 p.271~276 | – | LiquidCrystal_I2C | – | setCursor, print, write, scroll, createChar | 일부, `_lec` / `_book` | 불필요 | – |

### CH11_SPI_NFC.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH11-01 | RFID/NFC 태그의 UID, 타입, 데이터 블록을 읽어 시리얼 모니터에 출력 (실험 11-1) | 강의 슬라이드 13(배선), 14(코드 캡처 일부) / 교재 p.308~311 (PDF p316~319) | RFID-RC522 리더(MFRC522 칩), MIFARE 1K 카드형·열쇠고리형 태그 | SPI.h, MFRC522.h (GithubCommunity 1.4.11) | SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), IRQ-NC, GND-GND, RST-D0(GPIO16), 3.3V-3V. 강의 캡처 코드만 RST=2(D4) | PCD_Init, PCD_DumpVersionToSerial, PICC_IsNewCardPresent, PICC_ReadCardSerial, PICC_DumpToSerial | 교재 전체: `CH11-01_rfidTagDataRead_book.txt` / 강의 일부(캡처, 1~23행): `CH11-01_TagRead_lec.txt` | 불필요 | UID 확인 도구(다른 실습에서 등록할 UID를 알아낼 때) |
| CH11-02 | 태그 UID로 접속 제어(마스터 태그 등록 후 Access Granted/Denied) (실험 11-2) | 교재 p.312~314 (PDF p320~322) | RC522, MIFARE 태그 2개 이상 | SPI.h, MFRC522.h | 11-1과 같음(그림 11.10) | PICC_IsNewCardPresent, PICC_ReadCardSerial, uid.uidByte[i], String(…, HEX), concat, toUpperCase, PICC_HaltA | 교재 전체: `CH11-02_MyUidReg_book.txt` | 불필요 | 등록 카드 비교, 도어락, LED/부저 반응 추가, LoRa로 출입 이벤트 전송 |
| CH11-03 | 시리얼로 받은 값(1~3)에 따라 블록 2에 "Welcome Arduino"를 쓰기/지우기/덤프 (실험 11-3) | 교재 p.315~323 (PDF p323~331) | RC522, MIFARE 1K 태그 | SPI.h, MFRC522.h | 11-1과 같음(그림 11.15, USB 시리얼 추가) | MIFARE_Key, PCD_Authenticate(KEY_A), MIFARE_Write, MIFARE_Read, PICC_HaltA, PCD_StopCrypto1, memcpy/memset, Serial.write | 교재 전체: `CH11-03_StringWriteRead_book.txt` | 불필요 | 태그에 문자열 저장(이름, 메모), 블록 읽기/쓰기 |
| CH11-04 | 블록 2의 하위 4바이트를 정수로 쓰기: 1=+100, 2=0으로 초기화, 3=덤프 (실험 11-4) | 교재 p.323~331 (PDF p331~339) | RC522, MIFARE 1K 태그 | SPI.h, MFRC522.h | 11-1과 같음(그림 11.15) | 11-3 함수 + 바이트↔정수 변환(시프트), Serial.print(byte) | 교재 전체: `CH11-04_DataUpdate_book.txt` | 불필요 | 선불카드/포인트 적립·차감, 출석 횟수 카운트 |
| CH11-05 | MQTT로 태그 UID와 저장값 모니터링 (실험 11-5) | 교재 p.332~341 (PDF p340~349) | RC522, MIFARE 태그, (스마트폰 MQTT Dashboard 앱) | ESP8266WiFi.h, PubSubClient.h, SPI.h, MFRC522.h | 11-1과 같음(그림 11.15) | 11-4 함수 + setup_wifi, reconnect, client.publish | 교재 전체: `CH11-05_MQTT_nfcMonitor_book.txt` | **필요**(WiFi, test.mosquitto.org:1883) | MQTT를 LoRa 전송으로 바꿔 수신 측에 UID/값 표시 |

### CH12_13_Serial_BT.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH12-01 | 시리얼 모니터로 LED 제어(폴링, readStringUntil) | 강의 p.19~21 [실습1] / 교재 실험12-1 p.351~353 | NodeMCU, 온보드 LED | 없음 | LED_BUILTIN = D4(GPIO2), 부논리 | available, readStringUntil('\n'), indexOf | 전체 / `CH12-01_SerialLED_readStringUntil_lec.txt`, `_book.txt` (주석만 차이) | 불필요 | 명령 문자열 파싱 기본형 |
| CH12-02 | 시리얼 모니터로 LED 제어(폴링, Serial.read 1바이트) | 강의 p.22~23 [실습2] / 교재 실험12-2 p.354~355 | 동일 | 없음 | 동일 | read(), String+=char, catchFrame | 전체 / `CH12-02_SerialLED_read_lec.txt`, `_book.txt` (교재 오타 2곳) | 불필요 | 바이트 단위 수신·종료문자 검출 |
| CH12-03 | 시리얼 모니터로 LED 제어(시리얼 인터럽트 serialEvent) | 강의 p.24~25 [실습3] / 교재 실험12-3 p.355~356 | 동일 | 없음 | 동일 | serialEvent(), readStringUntil, volatile | 전체 / `CH12-03_SerialLED_serialEvent_lec.txt`, `_book.txt` (교재 volatile String) | 불필요 | 콜백형 수신 |
| CH12-04 | 시리얼 통신 센서 제어(단일 값 '1'~'6') | 교재 실험12-4 p.357~359 | LED 1, 캐소드 공통 3색 RGB LED 1, 1KΩ 4 | 없음 | LED D5(GPIO14), R D1(GPIO5), G D2(GPIO4), B D3(GPIO0), COM GND | serialEvent, read, switch-case | 전체 / `CH12-04_SerialRGB_singleValue_book.txt` | 불필요 | 1문자 명령 메뉴 |
| CH12-05 | 시리얼 통신 센서 제어(사용자 전송 프레임 `@센서명#값!`) | 교재 실험12-5 p.359~362 | CH12-04와 동일 | 없음 | CH12-04와 동일 | indexOf('@'/'#'/'!'), substring, toInt, analogWrite | 전체 / `CH12-05_SerialFrame_LED_RGB_book.txt` | 불필요 | **프레임 파서(LoRa 수신 문자열 파싱에 직접 응용)** |
| CH12-06 | MQTT 대시보드 ↔ IDE 시리얼 모니터 채팅 | 강의 p.26~35 / 교재 실험12-6 p.363~368 | NodeMCU(그림 12.10 구성) | ESP8266WiFi, PubSubClient | 없음 | readStringUntil, toCharArray, publish, subscribe, callback | 전체 / `CH12-06_MQTT_DashboardChat_lec.txt`, `_book.txt` | **필요**(test.mosquitto.org:1883) | 시리얼 입력→무선 송신 중계 |
| CH13-01 | AT 커맨드로 HC-06 설정변경(이름·PIN·속도) | 강의 p.41~46(개념·표·코드조각·연결도) / 교재 실험13-1 p.373~381 | HC-06 | SoftwareSerial | HC-06 VCC-3.3V, GND-GND, HC-06 TXD→D6(GPIO12, RxPin), HC-06 RXD←D7(GPIO13, TxPin) | Serial3.begin(9600), readStringUntil, Serial3.print, Serial3.read | 강의 일부(코드조각) `CH13-01_SoftwareSerial_snippet_lec.txt` / 교재 조각 `CH13-01_SoftwareSerial_snippet_book.txt` / 교재 전체 `CH13-01_BT_ATcommand_book.txt` | 불필요 | **PC↔모듈 AT 중계(LoRa RYLR896 설정에도 그대로 사용 가능)** |
| CH13-02 | 스마트폰 Serial Bluetooth 앱으로 HC-06 페어링·문자 수신 | 강의 p.47~48(SPP·앱) / 교재 실험13-2 p.381~386 | HC-06, 스마트폰 | SoftwareSerial | CH13-01과 동일 | Serial3.begin(38400), read, String.equals | 교재 전체 `CH13-02_BT_PhonePairing_book.txt` (강의 코드 없음) | 불필요 | BT 수신 문자열 모으기 |
| CH13-03 | 스마트폰에서 BT로 LED·RGB 제어 + 온도(TMP36) 요청/응답 | 교재 실험13-3 p.386~393 | HC-06, TMP36, RGB LED, LED, 1KΩ 4 | SoftwareSerial | CH12-04 핀 + TMP36(Vcc 3.3V, 출력 A0, GND) + HC-06(D6/D7) | readStringUntil('!'), indexOf, substring, toInt, analogRead, analogWrite, Serial3.print | 교재 전체 `CH13-03_BT_SensorCtrl_Frame_book.txt` | 불필요 | **요청(GET)-응답 프레임 프로토콜** |
| CH13-04 | BT 센서 제어 상태를 MQTT로 발행, MQTTBOX에서 모니터링 | 교재 실험13-4 p.393~401 | CH13-03과 동일(그림 13.25) | SoftwareSerial, ESP8266WiFi, PubSubClient | CH13-03과 동일 | publishMessage, toCharArray(len+1), publish | 교재 전체 `CH13-04_BT_MQTT_Monitoring_book.txt` | **필요**(mqtt-dashboard.com:1883) | BT 수신→다른 무선망 중계 |

- 원본 코드 파일 총 16개: CH12 10개, CH13 6개.
- **요청서에 언급된 항목 중 원문에 없는 것**: NodeMCU↔NodeMCU UART 직결 실습(없음, 일반 교차연결 개념도만 있음), `Serial1` 사용 코드(없음, UART1=TXD1 송신 전용이라는 설명만), HC-05(없음, HC-06만), `!LED@ON#`·`!LEDPWM@512#`·`!GET@dhtTEMP#` 형식(없음 — 실제 프레임은 **시작 '@', 구분 '#', 종료 '!'** 예 `@LED#1!`, `@RGB#255000000!`, `@GET#TMP!`, 응답 `@TMP#30!`), DHT22·LCD 출력(12·13장에 없음 — 온도센서는 **TMP36**, DHT22는 14장 LoRa 부품표에 등장), 시리얼 모니터 입력과 BT 입력을 함께 받는 코드는 CH13-01(AT 중계: Serial→Serial3, Serial3→Serial)뿐.

### CH14_LoRa.md
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH14-01 | SoftwareSerial 사용법(부분 코드) | 강의 p.24~25 / 교재 p.418 | NodeMCU | SoftwareSerial | RxPin 12=D6, TxPin 14=D5 | SoftwareSerial(), begin, read, print | 일부 / `CH14-01_SoftwareSerialSnippet_lec.txt`, `_book.txt` (교재판은 `#define TxPin14` 오타) | 아니오 | 모든 LoRa 실습의 기본 |
| CH14-02 | [실습 1]/실험 14-1 AT 커맨드를 사용한 LoRa 모듈 설정 변경 (시리얼 모니터↔LoRa 중계) | 강의 p.28~32 / 교재 p.420~425 (스케치 ESP8266_RYLR_ATcommand) | NodeMCU 1, Micro 5pin USB 1, RYLR896(강의 준비물 표엔 2개) | SoftwareSerial | 아래 3장 회로표 | Serial↔Serial2 바이트 중계 | 전체 / `CH14-02_ATcommand_lec.txt`, `_book.txt` (로직 동일, 주석·조판 오타만 다름) | 아니오 | **시험 "시리얼 모니터 두 개로 보드끼리 대화"를 손으로 AT+SEND 쳐서 할 수 있음** |
| CH14-03 | [실습 2]/실험 14-2 엔드 노드: 2초마다 "Welcome to Koreatech N" 송신 | 강의 p.33~35, 39 / 교재 p.425~428, 431 (ESP8266_RYLR_Tx_SimpleMessage) | NodeMCU, RYLR896 | SoftwareSerial | 동일, LoRa 주소 115 | sendData, millis, AT+SEND | 전체 / `CH14-03_TxSimpleMessage_lec.txt`, `_book.txt` (문자열 공백 차이) | 아니오 | 주기 송신 틀(센서값 송신으로 변형) |
| CH14-04 | [실습 2]/실험 14-2 게이트웨이: +RCV 수신·파싱 출력 | 강의 p.33, 36~39 / 교재 p.428~431 (ESP8266_RYLR_Rx_SimpleMessage) | NodeMCU, RYLR896 | SoftwareSerial | 동일, LoRa 주소 116 | readStringUntil('\n'), startsWith, indexOf, substring | 전체 / `CH14-04_RxSimpleMessage_lec.txt`, `_book.txt` ("LoRa Ready" 공백 차이) | 아니오 | +RCV 파싱 → 명령 분기 |
| CH14-05 | 실험 14-3 양방향 전송 — 엔드 노드(DHT22 + 온보드 LED 제어) | 교재 p.431~435 (ESP8266_RYLR_Tx_biDirectionComm) — **강의에 없음** | NodeMCU, RYLR896, **DHT22** | SoftwareSerial, **DHT.h** | LoRa 동일(주소 115), DHT22 DATA→D7(GPIO13), LED_BUILTIN(D4/GPIO2, 부논리) | dht.readHumidity/readTemperature, isnan, rxData 비교 분기 | 전체 / `CH14-05_TxBiDirection_book.txt` | 아니오 | **원격 명령→센서값 회신, 원격 LED 제어** (시험 출제 유력 패턴) |
| CH14-06 | 실험 14-3 양방향 전송 — 게이트웨이(시리얼 모니터 입력을 LoRa로 송신 + 응답 수신) | 교재 p.436~440 (ESP8266_RYLR_Rx_biDirectionComm) — **강의에 없음** | NodeMCU, RYLR896 | SoftwareSerial | LoRa 동일(주소 116) | Serial.readStringUntil('\n'), AT+SEND=115 | 전체 / `CH14-06_RxBiDirection_book.txt` | 아니오 | 시리얼 모니터 채팅/명령 전송 |
| CH14-07 | [MQTT 실습]/실험 14-4 LoRa 엔드 노드 → 게이트웨이 → MQTT 브로커 → 대시보드 | 강의 p.40~50 / 교재 p.440~448 | NodeMCU 2, RYLR896 2, 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi, PubSubClient, SoftwareSerial | LoRa 동일(게이트웨이 116) | setup_wifi, reconnect, publishMessage, client.publish | 전체 / `CH14-07_MqttLoRaGateway_lec.txt`, `_book.txt` (강의판 `inTopic` 미선언 오류). 엔드 노드는 CH14-03 그대로 | **예**(WiFi+MQTT, 시험장에선 불가) | LoRa→MQTT 게이트웨이 |

### CH15_Sleep.md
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

## 6. 실제 수업 과제 (task/ 10장)
| 이미지 | 과제명 | 주차(과제/강의/교재) | 통신 | 부품 | MQTT 의존 여부 |
|---|---|---|---|---|---|
| 4.png | 과제 4주(2) MQTT 통신을 활용한 RGB LED 제어 | 4주 / [4주] / 4장 | WiFi+MQTT | RGB LED | **의존**(Up/Down 입력, Text Log 출력) → 시리얼/LoRa로 대체 가능 |
| 5.png | 과제 5주(2) MQTT 통신을 활용한 터치 센서 제어 | 5주 / [5주] / 5장 | Serial 115200(새줄) + MQTT | 터치센서(D4), RGB LED | 부분(모니터링만) |
| 6.png | 과제 6주 MQTT 통신을 활용한 DHT22 온습도센서 모니터링 | 6주 / [6주] / 6장 | WiFi+MQTT | DHT22, TMP36(A0) | **의존**(명령·응답 모두) |
| 8.png | 과제 8주(2) MQTT 통신 및 아날로그 출력을 통한 RGB LED 제어 | 8주 / [7주] / 7장 | WiFi+MQTT | RGB LED(PWM) | **의존**(Color Picker 입력) |
| 10.png | 과제 10주 터치 스위치 HW 인터럽트, 타이머 인터럽트 및 3색 LED 제어와 MQTT 모니터링 (1) | 10주 / [9주]+[10주] / 8·9장 | WiFi+MQTT | 터치스위치, RGB LED | 부분(모니터링만) |
| 11.png | 과제 11주(1) 태깅한 날짜와 시간을 태그에 쓰기 | 11주 / [11주] NFC / 11장 | Serial 115200(No line ending) + SPI + WiFi(NTP) | NFC/RFID 리더, 태그 | 없음(단 **NTP=인터넷 필요**) |
| 12.png | 과제 12주(1) MQTT 통신을 활용한 I2C 문자 LCD 제어 | 12주 / [11주] I2C / 10장 | WiFi+MQTT, I2C | I2C LCD(0x27), 조도센서, DHT22 | **의존**(Text Input 명령) |
| 13.png | 과제 13주(1) 스마트 폰과 시리얼 모니터를 사용한 센서 제어 | 13주 / [12주] / 12~13장 | Serial + BT(Serial3, 57600) | HC-06, LED, DHT22, I2C LCD | 없음 |
| 14.png | 과제 14주(1) LoRa를 사용한 센서 제어 | 14주 / [13주] / 14장 | LoRa(920.9MHz, NETWORKID 6/7/8, 주소 1183/1184) + Serial 115200(새줄) | NodeMCU×2, RYLR896×2, 터치스위치, 문자 LCD, RGB LED | 없음 |
| 15.png | 과제 15주(1) 절전모드 타이머 깨우기 | 15주 / [14주] / 15장 | Serial 115200(새줄) | RGB LED, (에지 입력장치 미지정), D0-RST | 없음 |

## 7. 미확인 목록 (장별 보고서 §6 발췌)
#### CH01_Basics_Serial.md
| 위치 | 사유 |
|---|---|
| 강의 p.5 / 교재 그림 1.11 ESP8266_LED 15행 이후 | 스크린샷 화면 밖 (외부 "오프보드 LED" 핀 정의 여부 미확인) |
| 강의 p.8 WebServer 스케치 1~66행, 82행 이후 | 스크린샷 화면 밖 |
| 강의 p.13 / 교재 그림 1.22 SerialMonitor_LED 14행 | 하단 잘림으로 판독불가 (15행 이후 화면 밖) |
| 강의 p.15 / 교재 그림 1.23 ChArraytoString 14행 이후(loop 본문) | 화면 밖 |
| 교재 그림 1.13·1.16 Blink 1~15행, 16행 일부 | 화면 밖/잘림 (표준 예제 헤더로 추정되나 미확인) |
| 교재 그림 1.20·1.21 내 축소 IDE 화면 코드 | 해상도 부족으로 판독 불가 (다른 그림과 같은 스케치로 보임) |

#### CH02_WiFi.md
- 강의 p.21: ESP8266_LED.ino 화면이 14행에서 잘려 15행 이후(loop를 닫는 중괄호 등)는 확인 불가 → `/* 판독불가 */` 표시
- 강의 p.31 / 교재 p.63: `"... Hello World!!` 뒤에서 줄이 넘어가 `</font>` 앞 공백 유무 판독 불가 (HTML 표시에는 영향 없음)
- 교재 코드 ssid/password의 `*` 개수는 스캔 해상도 때문에 정확히 세기 어려움 (자리표시 문자라 의미 없음. 10개로 기록)
- 교재 텍스트 추출본이 비어 있어 교재 코드는 기호 대조를 못 함 (이미지 판독만)
- 그 밖의 페이지는 전부 확인함 (강의 53/53, 교재 24/24)

#### CH03_MQTT.md
- 강의 p.28, p.56 / 교재 p.86 그림 3.16: IDE 캡처 속 스케치의 15행 이후는 화면 밖이라 확인할 수 없음. 1~14행만 전사함.
- 교재 그림 3.20, 3.35(MQTTBox 수신 창): "length"와 "Raw payload" 숫자열이 흐려서 정확히 읽을 수 없음. 판독할 필요가 없는 부분이라 생략함.
- 교재 p.98, p.104 코드의 `// 토픽설정-----` 대시 개수는 스캔으로 정확히 셀 수 없음(주석이라 기능에 영향 없음). 강의 판은 대조 텍스트 기준 24개임.
- 그 밖에 판독하지 못한 페이지는 없음.

#### CH04_DigitalOutput.md
- 없음(강의 44페이지, 교재 PDF p116~p149 모두 판독 가능).
- 참고 사항:
  - 교재 OCR 텍스트 파일이 비어 있어 교재 코드는 이미지 판독만으로 전사함(굽은 따옴표 “ ”, 인쇄체 〈 〉는 ASCII로 바꿔 적음).
  - 강의 p.15, 24, 29, 43은 텍스트로 확인함(제목 슬라이드, p.42/44와 같은 형식의 표).
  - 강의 p.12 시리얼 캡처의 출력 문자열이 코드와 맞지 않는 점은 원문 자체의 불일치임.

#### CH05_DigitalInput.md
- 교재 p.155 (PDF p163) 실험 5-3 setup의 구분선 `Serial.println("====…");` 2줄: '=' 개수를 스캔으로 정확히 셀 수 없음(약 45개로 근사 기재)
- 교재 p.158 (PDF p166) `"======================"`: 약 22개로 판독(강의와 같은 것으로 추정, 확정 불가)
- 교재 p.160 (PDF p168) ssid/password 마스킹 '*' 개수: 판독 불가(마스킹 값이라 의미 없음)
- 교재 텍스트 대조본(`사물인터넷_기울기 보정.txt`)은 내용이 없어(486바이트) 교재 코드는 이미지 판독만 함
- 그 외 미확인 페이지 없음 (강의 41/41쪽, 교재 26/26쪽 확인)

#### CH06_AnalogInput.md
- 없음. 강의 30쪽과 교재 PDF p174~p198 25쪽을 모두 이미지로 확인했다.
- 판독 한계(내용 미확인은 아님)
  - 교재 코드의 따옴표·꺾쇠는 인쇄체(“ ” 〈 〉)라서 ASCII로 정규화했다.
  - 교재 코드의 구분선 "=====/-----" 문자 수, `"  "` 안의 공백 수, ssid의 `*` 개수는 정확히 셀 수 없었다.
  - 교재 텍스트 대조 파일(`_text/사물인터넷_기울기 보정.txt`)이 0바이트라서 교재 코드는 텍스트 대조를 하지 못했다.

#### CH07_PWM_Servo.md
- 없음: 강의 30쪽, 보충 2쪽, 교재 PDF p198~p219 모두 이미지로 판독했다.
- 참고 사항(누락이 아니라 원문에 정보가 없는 것):
  - RGB LED 모델명과 공통극 종류, 저항값이 7주차 추가 자료에 없다.
  - Color Picker 과제의 토픽 이름, 핀, 앱 이름이 과제 이미지에 없다.
  - 과제 8주(1) 이미지는 task 폴더에 없다.
  - 시리얼 모니터 출력 캡처는 강의와 교재 모두 없다.

#### CH08_HWInterrupt.md
- 교재 실험 8-5의 ssid/password 별표 개수(PDF p236): 스캔 해상도 때문에 정확한 개수를 세지 못함(동작에는 영향 없음, 12개로 적음).
- 교재 코드 전체(PDF p220~p240): `_text`의 교재 텍스트가 비어 있어서 텍스트로 대조하지 못하고 이미지 판독만 함. 판독이 안 된 문자는 없음.
- 교재 그림 8.2·8.3의 "LED(3번)": 어느 핀을 뜻하는지 본문에 설명이 없음.
- 그 외 판독할 수 없었던 페이지는 없음.

#### CH09_TimerInterrupt.md
- 교재 대조 텍스트 파일(`_text/사물인터넷_기울기 보정.txt`)이 0바이트라 **교재 코드는 이미지 판독만으로 전사**함(문자 대조 불가). 스캔 상태가 좋아 판독 불가 문자는 없음.
- 교재 페이지 경계의 빈 줄 여부(실험 9-2 p.241→242, 9-4 p.246→247, 9-7 p.254→255)는 판단 불가 — 코드 동작과 무관.
- 교재 실험 9-7 ssid/password 자리표시자 별표(*) 개수는 인쇄가 뭉개져 정확히 셀 수 없음.
- 교재 스케치명의 "1" / "I" 글꼴 구분(1secTimer, 100msTimer, 10msTimer로 판단).
- 강의 p.7 IDE 캡처 127행은 화면 하단에서 잘려 일부만 판독.
- 판독 자체가 불가능했던 페이지: **없음** (강의 33/33쪽, 교재 PDF p241~p268 28/28쪽 확인).

#### CH10_I2C_LCD.md
| 위치 | 사유 |
|---|---|
| 강의 p.33, p.40 `lcd.print("…")` 공백 개수 | 이미지상 넓은 공백이나 개수 판독 불가, 텍스트 레이어는 2칸으로 추출. 교재(p.282, p.286)에 "공백 16개" 명시되어 16칸 채택 |
| 강의 p.17 / 교재 그림 10.9 IDE 코드 24행 이후 | 스크린샷 화면 밖(판독 불가) |
| 강의 p.17 라이브러리 매니저 첫 번째 검색 결과 이름(2.0.1) | 스크롤로 잘려 이름 미확인 |
| I2C LCD 어댑터 칩 모델명(PCF8574 여부) | 강의·교재 모두 칩 이름 언급 없음(사진만) |

#### CH11_SPI_NFC.md
| 위치 | 사유 |
|---|---|
| 강의 슬라이드 14 코드 캡처(image15) 24행 이후, 각 행 오른쪽 끝 | 캡처 범위 밖이라 잘림. 내용은 교재 실험 11-1 코드와 같을 것으로 추정되나 확인할 수 없음 |
| 교재 코드 중 `"----…---- !!"`, `"====…===="`, `"---- Completion !!"`, `// 토픽설정----` 의 대시/등호 개수 | 스캔 해상도로는 정확한 개수를 셀 수 없음. 원본 코드 파일에 "근사"로 표시함(기능에는 영향 없음) |
| 교재 코드 전체의 기호 대조 | 교재 대조용 txt가 0바이트이고, 11주 SPI 강의용 `_text` 파일도 없어 이미지 판독만으로 전사함 |

#### CH12_13_Serial_BT.md
- 판독 불가 페이지 없음 (강의 48/48쪽, 교재 PDF p350~p409 60/60쪽 확인).
- 참고: `_text` 파일 p.23 부분에 "LED ON … OFF"라는 텍스트 조각이 있으나 슬라이드 이미지에는 보이지 않음(숨은 개체/메모로 추정, 내용 없음).
- 교재 스캔본 코드는 육안 전사이며 `_text` 대조 불가(교재 텍스트 파일 비어 있음). 굽은 따옴표는 직선 따옴표로 바꿔 적음.
- 2단 배치 슬라이드(강의 p.23, p.30~31)는 왼쪽 단 → 오른쪽 단 순서로 이어 적음.

#### CH14_LoRa.md
- 없음(강의 50쪽, 교재 47쪽 모두 판독). 아래만 불확실:
  - 교재 코드의 `Serial.println("-----...")` 대시 개수: 스캔상 약 28개로 판독(강의 텍스트는 정확히 28개).
  - 강의 p.47 `readStringUntil('\n’)`의 닫는 따옴표가 이미지에서 곡선(’)처럼 보임. 텍스트 추출본은 ASCII '로 나옴. 실제 슬라이드 원본 문자 확인 불가 → USB 코드엔 ASCII로.
  - 교재 ssid/password의 별표 개수(원문도 가림 처리).

#### CH15_Sleep.md
- 강의 PDF: 없음(47쪽 전부 이미지로 확인).
- 교재: 없음(PDF p457~486 전부 확인. 본문은 p484에서 끝나고 p485는 판권, p486은 빈 쪽).
- 판독이 불확실한 세부(내용에는 영향 없음):
  - 교재 코드의 ssid/password 자리표시자 `*` 개수(약 10~11개, 원래 가려 둔 값).
  - 교재 실험 15-4의 긴 구분선 `-` 개수(약 36개로 근사).
  - 교재 "// 토픽설정------" 의 `-` 개수(강의는 24개로 확인, 교재는 근사).
  - 교재 실험 15-1 주석 "센서 값를"은 이미지 그대로 옮김.
  - 교재 인쇄본의 둥근 따옴표는 일반 따옴표로 옮김.

## 8. 체크리스트 운용
- 각 실습 ID의 코드 제작·검증 현황은 `COVERAGE_MATRIX.md`와 `exam_usb/00_시험장_빠른참조/CODE_INDEX.md`에서 관리한다.
