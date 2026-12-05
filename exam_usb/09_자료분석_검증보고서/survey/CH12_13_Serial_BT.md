# CH12·CH13 시리얼 통신 / 시리얼 통신과 블루투스 통신을 활용한 센서 제어 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[12주] 사물인터넷및실습_시리얼통신_BT.pdf`, 총 48쪽, **p.1~48 전부 확인**
  - Read 도구의 PDF 렌더링(pdftoppm)이 이 환경에 없어 scratchpad의 `render_pdf.ps1`(Windows.Data.Pdf)로 PNG 렌더링 후 48쪽 모두 이미지로 확인. 코드 기호는 `_text/[12주] 사물인터넷및실습_시리얼통신_BT.txt`와 대조함.
  - 구성: p.1~17 시리얼 통신 이론·함수표 / p.18~25 실습 1~3(시리얼 모니터 LED) / p.26~35 MQTT 대시보드 채팅 / p.36 "[추가 내용]" 간지 / p.37~48 블루투스(WPAN, BT, HC-06, AT 커맨드, SoftwareSerial, 연결도, SPP, 앱)
  - **강의 PDF에는 블루투스 실습 코드가 없음** (p.45 SoftwareSerial 코드 조각만 있음). BT 실습 코드는 전부 교재에만 있음.
- 교재 12장 「ESP8266 NodeMCU 시리얼 통신을 활용한 센서 제어」: 인쇄 342~368쪽 = PDF p350~p376 (오프셋 +8 일치), 전부 확인
  - 12.1 시리얼 통신 / 12.2 NodeMCU 시리얼 통신을 사용한 제어 실습(실험 12-1~12-5) / 12.3 MQTT 프로토콜을 사용하여 NodeMCU 시리얼 통신 제어 실습(실험 12-6)
- 교재 13장 「ESP8266 NodeMCU 시리얼 통신과 블루투스 통신을 활용한 센서 제어」: 인쇄 369~401쪽 = PDF p377~p409, 전부 확인 (p410 = 14장 LoRa 시작 확인)
  - 13.1 WPAN / 13.2 Bluetooth 통신 / 13.3 Bluetooth 통신 모듈(HC-06, AT 커맨드, SoftwareSerial, 연결) / 13.4 시리얼+BT 센서 제어 실습(실험 13-1~13-3) / 13.5 MQTT로 BT 센서 제어 모니터링(실험 13-4)

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **시리얼 통신**: MCU 내부 병렬 데이터를 직렬 데이터열로 바꾸어 전송. 방식: UART, I2C, SPI. **"시리얼 통신이라고 하면 통상 UART 통신을 의미"**(빨간 글씨). UART = Universal Asynchronous Receiver Transmitter(범용 비동기 송수신기).
- **NodeMCU의 UART 2개**: UART0 = **TXD0(GPIO1) / RXD0(GPIO3)** → 컴퓨터와 통신(① 업로드 ② 시리얼 모니터) / UART1 = **송신만 가능, TXD1(GPIO2 = D4)**. 교재: Serial 객체 = UART0.
- **사용 방법 두 가지**(빨간 글씨): ① **송수신 선 교차 연결**(Tx↔Rx, Rx↔Tx) ② **통신속도 일치** → `Serial.begin(통신속도)`. PC 연결은 USB-UART 변환칩 **CP2102**가 교차 연결 수행(교재 그림 12.5, 전압변환 LM1117 5V→3.3V).
- **전송 프레임**: 시작 비트(St, LOW) + 데이터 비트(LSB부터, 5~9비트) + 패리티(선택) + 정지 비트(Sp, HIGH, 1/1.5/2비트). 일반적으로 **8-N-1 (SERIAL_8N1, 디폴트)**.
- **버퍼 사용**: 송신 `Serial.print()/println()`, 수신 `Serial.read()`. 교재: 버퍼 **64바이트**. 수신 확인은 `Serial.available()`. 수신 방법 2가지: **폴링 방식** vs **시리얼 인터럽트(serialEvent 콜백)** 방식.
- **시리얼 모니터 줄바꿈 옵션**: No line ending / 새 줄(NL, LF 0x0A, `'\n'`) / 캐리지 리턴(CR 0x0D, `'\r'`) / Both NL & CR. 속도 300~2000000 보드율. 실습은 대부분 "새 줄 + 115200".
- 함수 원형(강의 p.11~17, 교재 p.348~351):
  - `void Serial.begin(speed)`, `void Serial.begin(speed, config)` — speed: long(bps), config 디폴트 SERIAL_8N1
  - `int Serial.available(void)` 수신 버퍼 바이트 수 / `int Serial.read(void)` 첫 바이트, 없으면 **-1**, 읽으면 버퍼에서 삭제
  - `String Serial.readStringUntil(terminator)` — **찾는 문자 전까지** 반환(종료문자 미포함)
  - `void serialEvent()` — 수신 버퍼에 데이터가 있을 때마다 호출되는 callback (강의 표기는 `SerialEvent()`, 코드는 `serialEvent()`)
  - `long Serial.print(val)` / `long Serial.println(val)`(끝에 `'\r'`+`'\n'`) / `int Serial.write(val)`(1바이트 바이너리)
    - 강조 예: `Serial.print(65);` → 2바이트 '6''5' / `Serial.println(65);` → 4바이트 '6''5''\r''\n' / `Serial.write(65);` → 1바이트 'A'
  - `long Serial.parseInt()`, `long Serial.parseInt(char skipChar)`, `float Serial.parseFloat(void)` — 못 찾으면 0
  - 교재만: `Serial.end()`, `int Serial.peek()`(삭제 안 함), `Serial.flush()`, `boolean Serial.find(target)`, `boolean Serial.findUntil(target, terminal)`, `print(val, format)` BIN/OCT/DEC/HEX 예: 78→"1001110"/"116"/"78"/"4E", `F("...")`, `write(str)`, `write(buf,len)`
  - String: `int indexOf(value)`, `int indexOf(value, from)` — 없으면 **-1** / `substring(from)`, `substring(from, to)` — **시작 인덱스 포함, 끝 인덱스 미포함** / `long toInt()` — 정수로 시작 안 하면 0
- **WPAN**: 10m 이내 무선기기 연결 네트워크. Bluetooth / Zigbee / UWB / IrDA / 6LoWPAN / Thread(강의 표). 교재 표 13.1: BT IEEE 802.15.1, 2.4GHz ISM, TDMA, 24Mbps, 10~100m / UWB 802.15.3a / Zigbee 802.15.4, CSMA/CA, 250k.
- **블루투스**: 1994 에릭슨, SIG 상용화, **IEEE 802.15.1**, ISM **2400~2483.5MHz**(교재: 2402~2480MHz 79채널, 주파수 호핑 1초 1600번, BLE 40채널), 마스터-슬레이브 1:N(클래식 최대 7대), 최대 24Mbps(클래식 3Mbps 2.0+EDR / 24Mbps 3.0+HS / BLE 2Mbps 5.0), IEEE 802.11b와 간섭. 버전: v1.0 1Mbps(1998), v2.0 3Mbps(2004), v3.0 24Mbps(2009), v4.0 BLE 포함(2010), v5.0(2016)~v5.4(2023). 교재: Class1 100m/Class2 10m/Class3 1m.
- **HC-06**: Rx/Tx 레벨 3.3V UART, VCC 2.6~6V(**강의 (5V) / 교재 (3.3V)** — 차이), STATE·EN 개방, 2.4GHz, 적응 주파수 호핑, BT V2.1(2~3Mbps), Class 2(10m), UART 1200~1382400, **9600(초기값)**, AT 커맨드 사용, **SPP만 지원**(빨간 밑줄).
- **AT 커맨드 표**(강의 p.43 = 교재 표 13.4): `AT`→`OK` / `AT+NAMEname`→`OKsetname`(초기 HC-06) / `AT+PINxxxx`→`OKsetPIN`(초기 1234) / `AT+BAUDn`→`OK<속도>`(초기 9600) / `AT+VERSION`→`OKlinorV1.8`
  - BAUD 코드: **1=1200, 2=2400, 3=4800, 4=9600, 5=19200, 6=38400, 7=57600, 8=115200, 9=230400, A=460800, B=921600, C=1382400**
- **SoftwareSerial**: `#include <SoftwareSerial.h>` → `SoftwareSerial 객체명(Rx_PIN, Tx_PIN);` 예 `SoftwareSerial Serial3(12, 13);` → `Serial3.begin(115200);` → `read()/write()/print()/println()`. 표준 핀: **RxPin 12 = D6(GPIO12), TxPin 13 = D7(GPIO13)**.
- **블루투스 프로파일**: SPP(장치간 시리얼 통신), A2DP(스테레오 오디오), HID(키보드·마우스). **SPP = RS-232/UART를 무선으로 대체**, Rx/Tx가 유선처럼. 앱: Play 스토어 **"Serial Bluetooth Terminal"(Kai Morich)**.

## 2. 실습 목록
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

## 3. 실습별 상세

### CH12-01 시리얼 모니터를 이용하여 LED 제어 (폴링, readStringUntil)
- 요구사항: 시리얼 모니터 줄바꿈 옵션 **"새 줄"**, 통신속도 **115200**. 텍스트 입력 상자에 "LED ON" 입력 → 온보드 LED 켜기, "LED OFF" → 끄기. Polling 방식(수신 버퍼에 데이터가 있는지 체크), `Serial.readStringUntil()` 사용.
- 회로: 온보드 LED(3.3V—저항—LED—D4). LED_BUILTIN = D4(GPIO2), **부논리**(LOW=켜짐).
- 출력 예(강의 p.21 캡처 / 교재 그림 12.11): `입력 명령 :LED ON`, `입력 명령 :LED OFF`
- 동작: `indexOf("LED ON")>-1` 이면 LOW, `indexOf("LED OFF")>-1` 이면 HIGH. 처리 후 `StringPayload=""`.
- 강의/교재 차이: 로직 동일. 교재 setup 주석 "LED 끄기(부논리)", 줄바꿈 주석 차이.
- 주의: `indexOf("LED ON")`이 먼저 검사되므로 "LED ON"이 포함된 다른 문자열도 켬. 교재 본문 "[그림 2.11]"은 그림 12.11의 오타.

### CH12-02 시리얼 모니터를 이용하여 LED 제어 (폴링, Serial.read)
- 요구사항: [실습1]과 동일, 단 `Serial.read()`로 **한 바이트씩** 읽음.
- 동작: `ch != '\n'` 이면 `StringPayload+=ch`, `'\n'`이면 `catchFrame=true` → 출력·LEDCtrl·초기화.
- 강의/교재 차이: 교재 원문 오타 **`booleancatchFrame=false;`**, **`voidLEDCtrl() {`**(공백 누락, 그대로 컴파일 시 오류). 강의는 정상.
- 주의: 줄바꿈 옵션이 "Both NL & CR"이면 `'\r'`이 문자열에 남음(indexOf 검사라 동작에는 지장 없음).

### CH12-03 시리얼 모니터를 이용하여 LED 제어 (시리얼 인터럽트 방식)
- 요구사항: [실습1]과 동일, `serialEvent()` callback + `Serial.readStringUntil()`.
- 동작: serialEvent에서 문자열 저장 후 `catchFrame=true`, loop에서 처리.
- 강의/교재 차이: 강의 `String StringPayload=""; volatile boolean catchFrame=false;` / 교재 **`volatile String StringPayload="";`**.
- 주의: `volatile String` 객체에 `indexOf()`·대입·`+` 연산을 하면 GCC에서 "discards qualifiers" 컴파일 오류가 날 가능성이 큼(실기 때는 강의 버전 사용 권장 — 실제 컴파일 검증 필요). ESP8266 코어에서 serialEvent()는 하드웨어 인터럽트가 아니라 **loop() 한 번이 끝날 때마다 Serial.available()이면 호출**됨(코어 동작, 원문 외 지식).

### CH12-04 시리얼 모니터에서 시리얼 통신을 이용한 센서 제어 (단일 값 전송) — 교재만
- 요구사항: 줄바꿈 **"No line ending"**, 115200. 숫자 입력 → 1 LED ON / 2 LED OFF / 3 RED ON / 4 GREEN ON / 5 BLUE ON / 6 RGB OFF. serialEvent로 수신.
- 회로(그림 12.12):

  | 부품 핀 | NodeMCU |
  |---|---|
  | LED(+1KΩ) | D5(GPIO14) → LED → GND |
  | RGB R(+1KΩ) | D1(GPIO5) |
  | RGB G(+1KΩ) | D2(GPIO4) |
  | RGB B(+1KΩ) | D3(GPIO0) |
  | RGB COM(캐소드 공통) | GND |
- 코드: `ledPin=14, rLedPin=5, gLedPin=4, bLedPin=0`, `volatile char data;`, serialEvent에서 `data=Serial.read(); Serial.println(data);`, loop에서 `switch(data)` case '1'~'6'.
- 주의: GPIO0(D3)는 부팅 모드 스트래핑 핀 — 부팅 시 LOW로 끌리면 플래시 모드 진입(캐소드 공통 LED+1K 정도는 보통 문제없음, 원문 외). switch에 default 없음.

### CH12-05 시리얼 모니터에서 시리얼 통신을 이용한 센서 제어 (사용자 전송 프레임) — 교재만
- 요구사항: 줄바꿈 **"새 줄"**, 115200. 프레임 = **시작문자 '@' + 센서명 + 구분자 '#' + 센서 제어값 + 종료문자 '!'** (그림 12.13).
  - `@LED#1!`(ON) / `@LED#0!`(OFF) / `@RGB#rrrgggbbb!` 각 색 000~255, 예 `@RGB#255255255!`
- 회로: 그림 12.12 동일.
- 파싱(원문 그대로):
  - serialEvent: `frameStr=Serial.readStringUntil('\n'); if(frameStr.indexOf('@') == 0) catchFrame=true;`
  - loop: `sensorName = frameStr.substring(frameStr.indexOf('@')+1,frameStr.indexOf('#'));` / `sensorValue = frameStr.substring(frameStr.indexOf('#')+1,frameStr.indexOf('!'));`
  - FrameAnalysis: `sensorName == "LED"` → `sensorValue.toInt()` switch 0/1 / `"RGB"` → `substring(0,3)`, `substring(3,6)`, `substring(6)` `.toInt()` → `analogWrite`
  - 출력: `" LED OK"`, `" RGB OK"`
- 주의: `volatile String frameStr;` — CH12-03과 같은 volatile String 컴파일 문제 가능. `analogWrite` 범위: ESP8266 코어 3.x 기본 0~255(2.x는 0~1023이라 255가 약 25% 밝기) — 코어 버전 확인 필요(원문 외). sensorValue는 `indexOf('!')` 앞까지 잘라 '!'가 빠지므로 `substring(6)`은 blue 3자리만 남음.

### CH12-06 MQTT 통신을 이용한 대시보드와 IDE 시리얼 모니터간 채팅
- 요구사항: NodeMCU는 시리얼 모니터 입력 문자열을 토픽 **"nodeMCU/Text"**로 발행, 대시보드는 구독해 표시. 대시보드 입력 문자열은 **"nodeMCU/TextIn"**으로 발행, NodeMCU가 구독해 시리얼 모니터에 출력. 브로커 **test.mosquitto.org**(또는 mqtt-dashboard.com), 포트 1883. 줄바꿈 "새 줄", 115200, 폴링.
- 대시보드 앱(MQTT Dashboard) 설정(강의 p.33 / 교재 p.367~368): Input widget — Name "송신 메시지", MQTT enable, connection mosquitto.org, Topic for publish **nodeMCU/TextIn**, Icon size 18 / Text widget — Name "수신 메시지", Subscribe **nodeMCU/Text**, Font size 18, Show unit disable.
- 코드 요점: `char publishPayload[50]`, `StringPayload.toCharArray(publishPayload,StringPayload.length());`, `client.publish(outTopic, publishPayload);`, callback에서 `"Message arrived [" topic "] "` + payload 출력 후 `(String)topic == inTopic`이면 payload 한 번 더 출력. reconnect에서 `"ESP8266Client-"+random(0xffff) HEX` ID, 성공 시 `client.subscribe(inTopic)`.
- 강의/교재 차이: 로직 동일. 교재 `"WiFiconnected to "`(공백 누락, 출력만 영향), 주석 차이, 교재 IP 주석 "AP에 의해"/강의 "DHCP에 의해".
- **원본 오류**: `toCharArray(buf, length())`는 버퍼 크기 인자이므로 마지막 1글자가 잘림("새 줄" 옵션에서 "hello"→"hell"). CH13-04는 `length()+1`로 올바름. 50자 이상 입력 시 잘림.
- 시험 환경에서 MQTT 불가 → 참고용.

### CH13-01 AT 커맨드를 사용한 HC-06 블루투스(BT) 설정변경
- 요구사항: NodeMCU Serial(하드웨어)은 PC, 소프트웨어 시리얼은 HC-06에 연결. PC 시리얼 모니터에서 AT 커맨드 입력 → NodeMCU가 Serial로 받아 소프트웨어 시리얼로 HC-06에 전달 → HC-06 응답을 소프트웨어 시리얼로 받아 Serial로 PC에 표시(강의 p.46 = 교재 p.376).
- 회로(강의 p.46 = 교재 그림 13.3):

  | HC-06 핀 | NodeMCU |
  |---|---|
  | VCC | 3.3V |
  | GND | GND |
  | TXD | RxPin **D6(GPIO12)** |
  | RXD | TxPin **D7(GPIO13)** |
  | (PC) | USB(Tx/Rx = UART0) |
- 코드: `Serial.begin(115200)`, `Serial3.begin(9600)`(HC-06 초기값). loop: Serial에서 `readStringUntil('\n')` → `Serial.print(cmd+" : ")` → `Serial3.print(cmd )`; Serial3 수신 시 while로 1바이트씩 Serial.print.
- 설정변경 실험(교재 p.378~381, 줄바꿈 **"새 줄"**, 115200):

  | 입력 | 응답 | 결과 |
  |---|---|---|
  | `AT` | `OK` | UART 연결 확인 |
  | `AT+NAMEmyBT` | `OKsetname` | 이름 myBT |
  | `AT+PIN4321` | `OKsetPIN` | 비밀번호 4321 |
  | `AT+BAUD6` | `OK38400` | 속도 38400 |
  - 시리얼 모니터 표시 예: `AT : OK` / `AT+NAMEmyBT : OKsetname` / `AT+PIN4321 : OKsetPIN` / `AT+BAUD6 : OK38400`
- 주의: readStringUntil('\n')이 '\n'을 떼고 보내므로 HC-06에는 종료문자 없이 전달됨(HC-06은 종료문자 없이 명령을 받는 펌웨어) → "Both NL & CR"이면 '\r'이 붙어 실패할 수 있음(원문 외 추론). AT 설정은 폰과 페어링/연결되지 않은 상태에서 해야 함(원문 외 일반 지식). AT+BAUD6 이후에는 `Serial3.begin(38400)`으로 바꿔야 통신됨(교재 13-2부터 반영).

### CH13-02 스마트 폰 Serial Bluetooth 앱으로 HC-06과 페어링하기
- 요구사항: 회로 그림 13.12(13.3과 동일 + 폰). 13-1에서 바꾼 **myBT / 4321 / 38400** 유의. 앱 "Serial BlueTooth Terminal" 설치 → 폰 설정에서 블루투스 켜고 myBT 선택, PIN 4321 입력(그림 13.16~13.18) → 앱 메뉴 > Devices > Bluetooth Classic 탭에서 myBT 선택 → "Connected"(그림 13.19~13.22).
- 코드: `Serial3.begin(38400)`, `while (Serial3.available())` 1바이트씩 `myString+=myChar; delay(5);`, `if (!myString.equals(""))` 이면 `Serial.println("input value : "+myString)`.
- 출력 예(그림 13.24): 앱에서 `welcome!!!` 전송 → `input value : welcome!!!`
- 강의 p.47~48: SPP, 앱 이름·설치 화면(교재 그림 13.13~13.15와 같은 캡처)만 있음, 코드 없음.

### CH13-03 스마트 폰에서 HC-06 블루투스(BT)를 통한 센서 제어
- 요구사항: 앱에서 ① LED ON/OFF ② RGB LED 제어 ③ 온도센서 값 읽어오기. 표 13.5 프레임:

  | 시작 | 센서명 | 구분 | 제어값 | 종료 |
  |---|---|---|---|---|
  | @ | LED | # | 1:ON / 0:OFF | ! |
  | @ | RGB | # | 000000000~255255255 | ! |
  | @ | GET | # | TMP | ! |
  | @ | TMP | # | 온도값 | ! (NodeMCU→폰 응답) |
- 회로(그림 13.25): TMP36 1(Vcc)=3.3V, 2(출력)=**A0(ADC0)**, 3(GND)=GND / LED D5(GPIO14)+1K / RGB R D1(GPIO5), G D2(GPIO4), B D3(GPIO0) 각 1K, COM GND / HC-06 VCC 3.3V, TXD→D6(GPIO12), RXD←D7(GPIO13).
- 코드 요점: `Serial3.begin(38400)`, `frameStr=Serial3.readStringUntil('!');`(종료문자로 끊음 → '!' 미포함), `indexOf('@') == 0`이면 catchFrame, `sensorName = substring(indexOf('@')+1, indexOf('#'))`, `sensorValue = substring(indexOf('#')+1)`. GET이면 `getSensorName=sensorValue; getCatchFrame=true;` → GetResponse: `analogRead(tempPin)` → `voltage = getTempC*3.3/1023.0` → `tempC = voltage*100 - 50` → `String sendTmpBack="@TMP#"+(String) (int)tempC+"!";` → `Serial.println` + `Serial3.print`.
- 실행 예: `@RGB#255000000!` → RGB 빨간색(그림 13.26) / `@GET#TMP!` → 폰에 `@TMP#30!`(그림 13.28). 시리얼 모니터에는 수신 프레임, " LED OK"/" RGB OK"/" GET OK", "TMP", "@TMP#30!" 출력.
- 주의: `tempPin = 0` → analogRead(0) = A0(ESP8266에서 동작). analogWrite 범위는 CH12-05 주의 참조. SoftwareSerial readStringUntil 기본 타임아웃 1초.

### CH13-04 BT 센서 제어 상태를 MQTT로 모니터링 (MQTTBOX)
- 요구사항: CH13-03처럼 폰에서 BT로 LED/RGB 제어, 제어값을 MQTT로 발행. LED → 토픽 **"nodeMCU/BT/LED"**(payload 1 또는 0), RGB → **"nodeMCU/BT/Color"**(payload 예 255000000). 브로커 **mqtt-dashboard.com**(코드), 개요문은 test.mosquitto.org 또는 mqtt-dashboard.com. 모니터링: PC **MQTTBOX**(Client Name `btCtrlMonitoring`, Host `mqtt-dashboard.com`, 두 토픽 구독).
- 회로: 그림 13.25 동일. GET/TMP 기능은 이 코드에 없음.
- 코드 요점: `publishMessage(String state, String message)` — `message.toCharArray(publishPayload,message.length()+1)` → `"Publish message: "` 출력 → state "LED"/"RGB"에 따라 publish. 구독·callback 없음.
- 출력 예(그림 13.32, 시리얼 모니터 "No Line Ending" 표시): `@RGB#255000000` / ` RGB OK` / `Publish message: 255000000`.
- 원문 특이점: setup에서 `Serial.begin(115200)` 두 번 호출. 개요문 "[실험 13-4]와 동일하게"는 13-3의 오기. 그림 13.29 payload 표기 "rrggbb"(실제 9자리).

## 4. 과제/연습문제/도전과제
- 강의 PDF·교재 12장·13장 범위에 "과제", "실습 과제", "연습문제", "도전과제"로 표시된 항목 **없음**. (강의 p.36 "[추가 내용]"은 블루투스 파트 간지)

## 5. 시험 대비 메모
- **LoRa(14장) 결합 가능성 매우 높음**: 14장 RYLR896 LoRa 모듈도 UART + AT 커맨드 모듈 → CH13-01의 SoftwareSerial(D6/D7) + "PC 시리얼 모니터 ↔ 모듈" AT 중계 코드가 모듈 설정·테스트용으로 그대로 재사용 가능. 수신 문자열 파싱은 CH12-05/CH13-03의 `indexOf` + `substring` + `toInt` 패턴 활용.
- **사용자 정의 프레임**(`@이름#값!`)과 GET 요청-응답 구조는 두 NodeMCU 간(LoRa 경유) 센서값 요청/제어 문제로 응용하기 좋음. MQTT는 시험에서 불가 → CH12-06, CH13-04는 로직(문자열→페이로드 변환)만 참고.
- 빈칸 대비 키워드: UART 풀네임, "통상 UART", TXD0/RXD0/TXD1(GPIO1/3/2), 교차 연결 + 속도 일치, 8-N-1/SERIAL_8N1, 시작비트 LOW·정지비트 HIGH·LSB부터, 버퍼 64바이트, read() 없으면 -1, readStringUntil 종료문자 미포함, substring 끝 인덱스 미포함, indexOf 없으면 -1, toInt 실패 0, print(65)/println(65)/write(65) 바이트 수, IEEE 802.15.1, 2400~2483.5MHz, ISM, 1:N 최대 7대, HC-06 9600 초기값·SPP만 지원·AT 표·BAUD 코드표, SoftwareSerial(Rx, Tx) 인자 순서, SPP/A2DP/HID.
- 강의 vs 교재 차이 정리: HC-06 VCC 괄호값(강의 5V / 교재 3.3V, 회로도는 둘 다 3.3V 연결), Serial.begin 가능 속도 목록(강의는 115200까지, 교재는 2000000까지), CH12-03 volatile String 여부, CH12-02 교재 오타.
- 두 NodeMCU를 UART로 직접 잇는 실습은 원문에 없음. 만들 경우 원문 원칙(교차 연결 + 속도 일치)대로 A의 TxPin(D7)→B의 RxPin(D6), A의 RxPin(D6)←B의 TxPin(D7), **GND 공통**(GND 공통은 원문에 명시 없음, 일반 원칙).

## 6. 미확인 목록
- 판독 불가 페이지 없음 (강의 48/48쪽, 교재 PDF p350~p409 60/60쪽 확인).
- 참고: `_text` 파일 p.23 부분에 "LED ON … OFF"라는 텍스트 조각이 있으나 슬라이드 이미지에는 보이지 않음(숨은 개체/메모로 추정, 내용 없음).
- 교재 스캔본 코드는 육안 전사이며 `_text` 대조 불가(교재 텍스트 파일 비어 있음). 굽은 따옴표는 직선 따옴표로 바꿔 적음.
- 2단 배치 슬라이드(강의 p.23, p.30~31)는 왼쪽 단 → 오른쪽 단 순서로 이어 적음.
