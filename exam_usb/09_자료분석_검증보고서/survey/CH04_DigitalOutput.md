# CH04 ESP8266 NodeMCU 디지털 출력 제어 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[4주] 사물인터넷및실습_디지털출력.pdf`, 총 44페이지, **p.1~44 전부 확인**
  - 이미지로 직접 확인: p.1~14, 16~23, 25~28, 30~42, 44 (Read 도구의 PDF 렌더링이 안 돼 WinRT로 PNG 변환 후 확인)
  - 텍스트(`_text/[4주]...txt`)로만 확인: p.15, 24, 29, 35(이미지도 확인), 43 — 장 제목 슬라이드 또는 p.42/44와 같은 형식의 표(초록색 Slide 위젯)
  - 구성: Part 1 "NodeMCU LED 제어"(p.1~22), Part 2 "NodeMCU 3색 LED 제어"(p.23~44)
- 교재: 제4장 "ESP8266 NodeMCU 디지털 출력 제어" (4.1 디지털 I/O 함수 / 4.2 LED 점등 회로 / 4.3 3색 RGB LED / 4.4 NodeMCU를 사용한 LED 제어 실습(실험 4-1~4-5) / 4.5 MQTT 프로토콜을 사용하여 NodeMCU에 연결된 LED 제어 실습(실험 4-6, 4-7))
  - 인쇄 쪽수 108~139 = PDF p116~p147 (쪽수+8 규칙 맞음)
  - 지시받은 범위 p116~p149 중 **p148~p149(교재 140~141쪽)는 제5장(디지털 입력) 첫 페이지**라 4장 내용이 아님(확인만 함)
  - 교재 OCR 텍스트(`_text/사물인터넷_기울기 보정.txt`)는 0바이트라 대조에 쓸 수 없음 → 교재 코드는 PNG 이미지만 보고 판독

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- NodeMCU에서 디지털 출력으로 쓸 수 있는 GPIO 핀은 **D0~D8, 총 9개**(교재 108쪽). 출력하려면 ① `pinMode()`로 핀 용도를 설정하고 ② `digitalWrite()`로 출력한다.
- `void pinMode(pinNum, mode)`: 핀을 입력/출력으로 설정. mode는 `INPUT`, `OUTPUT`, `INPUT_PULLUP`(내부 풀업 입력). 출력이면 `OUTPUT`. 반환값 없음(void).
- `void digitalWrite(pinNum, value)`: 지정한 핀으로 디지털 값을 출력. value는 **0(LOW) 또는 3.3V(HIGH)**. 반환값 없음(void).
- LED = Light Emitted Diode(원문 표기 그대로). 전류가 흐르면 빛을 낸다. **긴 다리 = +(Anode), 짧은 다리 = −(Cathode)**. 회로 기호에서 삼각형 쪽이 +.
- **부논리 LED 점등**: GPIO를 전류 **싱크(Sink)**로 사용(3.3V–R–LED–출력핀). LOW(0V) → 켜짐, HIGH(3.3V) → 꺼짐. "LOW일 때 켜지고 HIGH일 때 꺼지는 논리를 부논리라 한다."
- **정논리 LED 점등**: GPIO를 전류 **소스(Source)**로 사용(출력핀–LED–R–GND). HIGH → 켜짐, LOW → 꺼짐.
- **LED 밝기**: 밝기는 전류에 비례. 강의는 `i = (3.3 − 0.7)/R`(LED 전압강하 약 0.7V), 교재는 `i = (3.3 − 1.5)/R`(약 1.5V). **저항이 작을수록 전류가 많이 흘러 밝아진다.** 강의: R=220Ω이면 약 11mA, **NodeMCU 각 I/O의 최대 싱크/소스 전류는 12mA**라서 LED를 구동할 수 있다.
- **온보드 LED = D4(GPIO2), 부논리**, `LED_BUILTIN` 상수로 접근(빨간 글씨 강조). 오프보드(외부) LED = **D5(GPIO14), 정논리**.
- **delay()**: **차단(blocking) 함수**. 정해진 시간 동안 다른 작업을 할 수 없다. 인수 단위는 ms. `delay(2000)` → 2초 동안 프로그램이 멈춘다.
- **millis()**: 타이머. 호출하면 **프로그램이 처음 시작된 뒤 지난 시간을 ms 단위로 반환**한다(빨간 글씨 강조). 여러 작업을 동시에 해야 할 때 delay 대신 쓴다. 관용구: `millis() - lastTime > 2000`.
- **3색 RGB LED**: 빨강·초록·파랑의 밝기를 바꿔 색을 섞는다. **다리 4개**: 3개는 R/G/B, 나머지 하나는 **공통단자**(강의 그림에서 R 다음, 둘째로 긴 다리가 공통 핀).
- **캐소드 공통형(Common Cathode)**: 공통단자를 **GND**에 연결, **정논리**. R=HIGH, G=HIGH, B=LOW → **노란색**.
- **애노드 공통형(Common Anode)**: 공통단자를 **Vcc(3.3V)**에 연결, **부논리**. R=LOW, G=LOW, B=HIGH → **노란색**.
- 색 혼합(그림 4.8): R+G = 노란색, G+B = 청록색, R+B = 진분홍색, R+G+B = 흰색(코드에서는 "백색").
- **실습에서 쓰는 RGB LED는 캐소드 공통형**(준비물 표와 실습 개요에 명시).
- MQTT 브로커는 무료 `test.mosquitto.org`(또는 `mqtt-dashboard.com`), 포트 1883. 클라이언트는 NodeMCU와 MQTT Dashboard 앱. 대시보드가 발행(publish), NodeMCU가 구독(subscribe).

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH04-01 | delay()로 LED 깜박임(온보드+오프보드, 2초) | 강의 p.9~12 [실습 1] / 교재 실험 4-1, 115~116쪽 | NodeMCU, LED 1, 220Ω 1(모델명 없음) | 없음 | 온보드 LED D4(GPIO2), 외부 LED D5(GPIO14)–220Ω–LED–GND | pinMode, digitalWrite, delay, Serial.println | 전체 / `CH04-01_DelayBlink_lec.txt`, `CH04-01_DelayBlink_book.txt`(주석·문자열 차이) | 아니오 | 상태 표시 LED, 동작 확인 |
| CH04-02 | millis()로 LED 깜박임(2초) | 강의 p.13~14 [실습 2] / 교재 실험 4-2, 117~118쪽 | 위와 같음 | 없음 | 위와 같음(그림 4.10 회로) | millis, digitalWrite, `!` 토글 | 전체 / `CH04-02_MillisBlink_lec.txt`, `CH04-02_MillisBlink_book.txt`(공백·주석 차이) | 아니오 | 비차단 주기 작업(LoRa 수신과 함께 돌릴 때 필수) |
| CH04-03 | 시리얼 모니터 문자열 명령("LED ON"/"LED OFF")으로 LED 제어 | 교재 실험 4-3, 118~120쪽 (강의에는 없음) | 위와 같음 + PC USB | 없음 | 위와 같음(그림 4.11) | Serial.available, Serial.read, String.indexOf, '\n' 프레임 | 전체 / `CH04-03_SerialLEDCtrl_book.txt` | 아니오 | **MQTT 대체용 명령 파서**, LoRa로 받은 문자열 처리 |
| CH04-04 | 3색 RGB LED 순차 제어(꺼짐→빨→초→파→백, 1초 간격) | 강의 p.29~34 [실습 1] / 교재 실험 4-4, 121~123쪽 | NodeMCU, **캐소드 공통형** 3색 RGB LED 1, 220Ω 3 | 없음 | R–220Ω–D1(GPIO5), G–220Ω–D2(GPIO4), B–220Ω–D3(GPIO0), COM–GND | switch-case 함수 RGBLED_Display(int), for, delay | 전체 / `CH04-04_RGBSequence_lec.txt`, `CH04-04_RGBSequence_book.txt`(문자열·함수 위치 차이) | 아니오 | 상태별 색 표시, 경보 표시 |
| CH04-05 | 시리얼 모니터 숫자 명령(0~4)으로 RGB LED 제어 | 교재 실험 4-5, 123~125쪽 (강의에는 없음) | CH04-04와 같음 | 없음 | CH04-04와 같음(그림 4.12) | Serial.read, String.toInt, RGBLED_Display | 전체 / `CH04-05_SerialRGBCtrl_book.txt` | 아니오 | **숫자 명령 → 색 매핑**(LoRa 수신 명령에 바로 적용 가능) |
| CH04-06 | MQTT 통신을 통한 단색 LED 제어(토픽 nodeMCU/LED, 페이로드 "1"/"0") | 강의 p.15~22 / 교재 실험 4-6, 126~131쪽 | CH04-01 회로(그림 4.10) + 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi.h, PubSubClient.h | 온보드 D4(GPIO2), 외부 D5(GPIO14) | WiFi.begin, client.setServer, setCallback, subscribe, connect, loop | 전체 / `CH04-06_MQTT_LED_lec.txt`, `CH04-06_MQTT_LED_book.txt`(문자열·주석 차이) | 예(WiFi+MQTT) | 시험장에서는 실제 통신 불가 → 콜백 로직만 시리얼/LoRa로 옮겨 쓰기 |
| CH04-07 | MQTT 통신을 통한 RGB LED 제어(Slide 위젯 3개, nodeMCU/Red·Green·Blue) | 강의 p.35~44 / 교재 실험 4-7, 131~139쪽 | 단색 LED+220Ω, 캐소드 공통형 RGB LED+220Ω×3 (그림 4.16) | ESP8266WiFi.h, PubSubClient.h | D5(GPIO14) LED, D1/D2/D3 = R/G/B, COM–GND | 위와 같음 + 토픽별 분기(`(String)topic ==`) | 전체 / `CH04-07_MQTT_RGB_lec.txt`(**ledPin 미선언으로 컴파일 오류**), `CH04-07_MQTT_RGB_book.txt` | 예(WiFi+MQTT) | 채널별 ON/OFF 명령 구조(토픽→색) |

## 3. 실습별 상세

### CH04-01 delay() 함수를 사용하여 LED 깜박임 제어
- 요구사항(강의 p.9, 11 / 교재 115쪽): "ESP8266 NodeMCU 디바이스에 연결된 2개의 LED를 제어. 하나의 LED는 D4(GPIO2)에 연결된 온보드 LED로 부논리로 동작(LED_BUILTIN 상수를 사용하여 액세스), 다른 하나의 LED는 오프보드 LED로 D5(GPIO14)에 정논리로 동작하도록 외부에서 LED 연결. 2000밀리초(2초)마다 LED를 깜박임(On-Off). delay() 함수 사용."
- 동작: 2초 간격으로 두 LED가 함께 켜지고 꺼짐. 온보드는 LOW일 때 켜지고, 외부는 HIGH일 때 켜짐.
- 회로 연결표(강의 p.10 / 교재 그림 4.10)

| 부품 | NodeMCU |
|---|---|
| 온보드 LED(보드 내부: 3.3V–R–LED–D4) | D4(GPIO2), 부논리 |
| 외부 LED 애노드(+) ← 220Ω 저항 | D5(GPIO14) |
| 외부 LED 캐소드(−) | GND |

- 시리얼 속도 115200. 출력 예시(강의 p.12 시리얼 모니터 캡처, COM6, 115200): "온보드 LED ON, 오프보드 LED OFF"와 "온보드 LED OFF, 오프보드 LED ON"이 번갈아 찍혀 있음. **캡처 내용이 코드의 문자열("…LED ON, 오프보드 LED ON" / "…OFF, …OFF")과 다름** → 다른 버전 코드로 찍은 캡처로 보임.
- 준비물(강의 p.9): NodeMCU 개발보드 1, Micro 5pin USB 1, LED 1, 220Ω 저항 1.
- 강의와 교재 차이: 주석이 다름(교재 `//D5(GPIO14)`, `// 2초 대기` 추가, 강의 "온보드 LED 출력설정"/교재 "온보드 LED 핀 출력설정"). 문자열도 다름: 강의 `"온보드 LED ON, 오프보드 LED ON"`, 교재 `"온보드LED ON, 오프보드 LED ON"`(띄어쓰기 없음). 교재 스케치명 `ESP8266_Delay_LED_On`.
- 의심 오류: 없음. LED_BUILTIN은 NodeMCU 보드 설정에서 2(GPIO2).

### CH04-02 millis() 함수를 사용하여 LED 깜박임 제어
- 요구사항(강의 p.13 / 교재 117쪽): "2000밀리초(2초)마다 LED를 깜박임(On-Off). 타이머인 millis() 함수 사용." 교재: "[실험 4-1]과 동일하나 이번에는 millis() 함수를 사용."
- 동작: `if (millis() - lastTime > timeInterval)`로 2초가 지났는지 확인 → `lastTime = millis()`로 갱신 → `ledState = !ledState`로 토글 → 온보드에는 `ledState`, 외부에는 `!ledState`를 출력. 그래서 두 LED가 함께 켜지고 꺼진다(온보드는 부논리, 외부는 정논리).
- 전역 변수: `const long timeInterval = 2000;`, `unsigned long lastTime = 0;`, `boolean ledState = HIGH;`(시작 시 온보드 꺼짐).
- 강의 말풍선: "millis() 함수가 반환하는 현재 시간에서 이전에 기록된 시간(lastTime)을 빼 경과 시간을 계산", "경과 시간이 2초보다 크면 lastTime을 현재 시간(millis() 반환값)으로 업데이트".
- 회로: CH04-01과 같음. 시리얼 115200.
- 강의와 교재 차이: 공백만 다름(`timeInterval= 2000`, `lastTime> timeInterval`, `ledState== LOW`). 주석 `//D5(GPIO14)`. 교재 스케치명 `ESP8266_millis_LED_On`.
- **교재 오타**: 실험 4-2 제목이 "delay() 함수를 사용하여 LED 깜박임 제어"로 인쇄됨(내용은 millis()).
- ESP8266 주의: millis() 비교를 뺄셈으로 하므로 오버플로(약 49.7일)가 생겨도 안전한 관용구.

### CH04-03 시리얼 모니터를 이용하여 LED 제어 (교재 전용)
- 요구사항(교재 118쪽): "시리얼 모니터에서 줄바꿈 옵션을 **'새줄'**로, 통신속도를 **115200**으로 설정. 시리얼 모니터 입력 상자에 **"LED ON"**을 입력해 NodeMCU로 보내면 온보드 LED와 오프보드 LED를 켜고, **"LED OFF"**를 보내면 둘 다 끈다. NodeMCU는 수신 버퍼를 확인해 데이터가 있으면 읽는 **폴링 방식**을 쓴다."
- 동작: `Serial.available()` → `char ch = Serial.read()` → `ch != '\n'`이면 `StringPayload += ch`, `'\n'`이면 `catchFrame = true` → `Serial.println(" 입력 명령 :"+StringPayload)` → `LEDCtrl()`에서 `indexOf("LED ON")>-1` / `indexOf("LED OFF")>-1`로 판단 → 변수 초기화.
- 회로(그림 4.11): CH04-01과 같음(D4 온보드, D5–220Ω–LED–GND) + PC와 USB(TX/RX).
- 입력 예시: `LED ON`, `LED OFF`(새줄 필요). 출력: " 입력 명령 :LED ON" 다음에 "온보드 LED ON, 오프보드 LED ON".
- 스케치명 `ESP8266_SerialMonitor_LEDCtrl`.
- 주의점: 줄바꿈을 "line ending 없음"으로 두면 `'\n'`이 오지 않아 명령이 처리되지 않음. "Both NL & CR"이면 `'\r'`이 문자열에 붙지만 indexOf 판정에는 지장 없음. `indexOf`는 부분 문자열 검색이라 "xxLED ONxx"도 ON으로 처리됨. 문자는 대소문자를 구분함("led on"은 무시됨).

### CH04-04 3색 RGB LED 순차 제어
- 요구사항(강의 p.30, 32): "ESP8266 NodeMCU 디바이스에 연결된 3색 RGB LED를 제어. **캐소드 공통형** 3색 RGB LED 사용(정논리로 동작). 1초마다 3색 RGB LED의 색이 **끄기 → 빨간색 → 초록색 → 파란색 → 백색 → 끄기 → 빨간색 → 초록색 → …** 순으로 순차적으로 반복 표시." 교재 121쪽도 같음("꺼짐 → 빨간색 → 초록색 → 파란색 → 백색 → 꺼짐 → 빨간색…. 순서로 1초 간격으로 순차적으로 반복").
- 회로 연결표(강의 p.31 / 교재 그림 4.12)

| RGB LED 핀 | 연결 | NodeMCU |
|---|---|---|
| R | 220Ω | **D1(GPIO5)** |
| G | 220Ω | **D2(GPIO4)** |
| B | 220Ω | **D3(GPIO0)** |
| COM(공통 캐소드) | 직결 | **GND** |

- 준비물(강의 p.30): NodeMCU 1, Micro 5pin USB 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 저항 3. (교재 4장 부품표 108쪽: LED 1, 캐소드 공통형 3색 RGB LED 1, 220Ω 저항 4)
- 코드: `RGBLED_Display(int Num)`의 switch로 0=모두 LOW, 1=R, 2=G, 3=B, 4=R+G+B. loop에서 `for(int i=0;i<5;i++){ RGBLED_Display(i); delay(1000); }`.
- 시리얼 115200. 출력 예시(강의 p.34 캡처): "빨강색 LED ON / 초녹색 LED ON / 파랑색 LED ON / 백색 LED ON / LED 끄기"가 반복.
- 강의와 교재 차이:
  - 문자열: 강의 `"빨강색 LED ON"`, `"초녹색 LED ON"`(오타), `"파랑색 LED ON"` / 교재 `"빨간색 LED ON"`, `"초록색 LED ON"`, `"파란색 LED ON"`.
  - 함수 위치: 강의는 RGBLED_Display를 loop 뒤에, 교재는 setup 앞에 정의(Arduino IDE가 프로토타입을 자동 생성하므로 둘 다 컴파일됨).
  - 주석: 강의 for문 주석 "3색 LED에 순차적으로 HIGH, LOW를 출력", 교재 "3색 LED 순차 제어", "//1000ms=1초 지연". 강의 setup의 `Serial.begin(115200);`에는 주석이 없음.
  - 교재 스케치명 `ESP8266_RGBLED_Ctrl`.
- ESP8266 주의: **D3 = GPIO0은 부팅 모드 선택(FLASH) 핀**이라 부팅 때 HIGH여야 한다. 캐소드 공통형에서는 B 다리가 220Ω과 LED를 거쳐 GND로 이어지는데, 파란 LED의 순방향 전압이 높아(약 3V) 보통은 부팅에 문제가 없다. 그래도 업로드나 부팅이 실패하면 B 배선을 빼고 다시 해 보는 것을 2단계 메모로 남긴다. (원문에는 없는 일반 지식)
- 애노드 공통형을 쓰게 되면 COM을 3.3V에 연결하고 HIGH/LOW를 모두 반대로 해야 한다(원문 p.28 설명 근거).

### CH04-05 시리얼 모니터를 이용하여 RGB LED 제어 (교재 전용)
- 요구사항(교재 123쪽): "시리얼 모니터 줄바꿈 옵션 '새줄', 통신속도 115200. 입력 상자에 **0**을 보내면 RGB LED 끄기, **1** 빨간색, **2** 초록색, **3** 파란색, **4** 백색 LED를 켜고, **0~4 이외의 숫자를 보내면 색 변화 없음**. 폴링 방식으로 수신 버퍼를 확인해 데이터가 있으면 읽기. [그림 4.12] 회로 이용."
- 동작: CH04-03의 프레임 수신 + `int color=StringPayload.toInt();` + `RGBLED_Display(color);`.
- 회로: CH04-04와 같음(D1/D2/D3, COM–GND).
- 스케치명 `ESP8266_SerialMonitor_RGBLED_Ctrl`.
- 주의점: 숫자가 아닌 문자열(예: "a")은 `toInt()`가 0을 돌려줘 **LED가 꺼진다**. 그래서 "0~4 이외에는 변화 없음"이라는 설명은 숫자(5, 9 등)를 보낼 때만 맞다.

### CH04-06 MQTT 통신을 통한 단색 LED 제어
- 요구사항(강의 p.16~17 / 교재 126쪽): "MQTT 프로토콜을 사용하여 NodeMCU에 연결된 2개의 LED를 제어. 앞에서 실습한 H/W 구성 이용(D4 온보드 부논리, D5 외부 정논리)."
  - 대시보드 앱 발행 토픽: 대시보드가 발행자가 되어 **토픽 "nodeMCU/LED"에 페이로드 "1" 또는 "0"을 발행**(빨간 글씨).
  - NodeMCU 구독 토픽: NodeMCU가 구독자가 되어 **"nodeMCU/LED"를 구독**하고, 페이로드가 **"1"이면 온보드·오프보드 LED를 켜고 "0"이면 끈다**(초록 글씨).
- MQTT 설정: 브로커 `test.mosquitto.org`, 포트 `1883`, 클라이언트 ID `"ESP8266Client-"` + `String(random(0xffff), HEX)`, 구독 `inTopic = "nodeMCU/LED"`.
- 콜백 판정: `(String)topic == inTopic` 확인 후 `(char)payload[0] == '1'`이면 ON, 아니면 OFF(첫 글자만 봄).
- 시리얼 115200. 출력 형식: `Message arrived [nodeMCU/LED] 1` 다음에 "온보드 LED ON, 오프보드 LED ON". 연결 로그: "Connecting to …", "WiFi connected to …", "IP address: …", "Attempting MQTT connection...test.mosquitto.org", "connected totest.mosquitto.org"(원문에 공백 없음), 실패하면 "failed, rc=N try again in 5 seconds".
- 대시보드(강의 p.21~22 / 교재 130쪽) **Toggle widget**: Name "LED 제어", MQTT enable, MQTT connection "mosquitto.org", Topic for publish "nodeMCU/LED", State(ON) Payload "1", Text "ON", Icon 빨간색 전구(#b71c1c) / State(OFF) Payload "0", Text "OFF", Icon 검은색 전구(#000000). Retain 체크 안 함, QoS 0.
- 강의와 교재 차이: 강의 `"온보드 LED ON, …"` / 교재 `"온보드LED ON, …"`. 강의 `"WiFi connected to "` / 교재 `"WiFiconnected to "`. IP 주석: 강의 "DHCP에 의해" / 교재 "AP에 의해". 라이브러리 주석: 강의 "MQTT로 Pub/Sub를 하는 라이브러리" / 교재 "MQTT 클라이언트 라이브러리". 교재에는 WiFiClient/PubSubClient 설명 주석이 더 있음.
- 의심 오류·주의:
  - `pinMode(BUILTIN_LED, …)`와 `digitalWrite(LED_BUILTIN, …)`를 섞어 씀. ESP8266 코어에서 둘 다 GPIO2지만 `BUILTIN_LED`는 구버전 이름(코어 버전에 따라 경고 가능, 일반 지식) → 2단계에서 `LED_BUILTIN`으로 통일하는 것을 권장.
  - `for (int i = 0; i < length; i++)`: int와 unsigned int 비교(경고만 남).
  - PubSubClient 버전은 원문에 언급 없음.
  - 시험장에서는 MQTT 통신 불가 → 이 실습은 콜백 구조 참고용.

### CH04-07 MQTT 통신을 통한 RGB LED 제어
- 요구사항(강의 p.36~37 / 교재 131~132쪽): "[실험 4-6]에 다음을 추가. 대시보드의 **Slide 위젯**으로 빨간색·초록색·파란색 ON/OFF를 MQTT로 발행해 NodeMCU에 연결된 3색 RGB LED를 제어."
  - 발행: Slide 위젯 3개로 토픽 **"nodeMCU/Red", "nodeMCU/Green", "nodeMCU/Blue"**에 ON/OFF용 페이로드 **"1"/"0"**을 발행.
  - 구독: NodeMCU는 위 3개 토픽과 "nodeMCU/LED"까지 **4개 토픽을 구독**하고, 페이로드에 따라 각 색 LED를 ON/OFF.
- 회로 연결표(교재 그림 4.16; 강의에는 이 실습 전용 회로도가 없음)

| 부품 | NodeMCU |
|---|---|
| RGB R ← 220Ω | D1(GPIO5) |
| RGB G ← 220Ω | D2(GPIO4) |
| RGB B ← 220Ω | D3(GPIO0) |
| RGB COM | GND |
| 단색 LED(+) ← 220Ω, LED(−) → GND | D5(GPIO14) |
| 온보드 LED | D4(GPIO2) |

- 토픽 변수: `inTopic="nodeMCU/LED"`, `colorRedTopic="nodeMCU/Red"`, `colorGreenTopic="nodeMCU/Green"`, `colorBlueTopic="nodeMCU/Blue"`.
- 대시보드 Slide widget(강의 p.42~44 / 교재 138~139쪽): Name "Red Led"/"Green Led"/"Blue Led", Min Value 0, Max Value 1, Min Step 1, Default value 0, MQTT enable Enable, MQTT connection mosquitto.org, Publish to topic nodeMCU/Red·Green·Blue, Orientation "Horozontally"(원문 오타), Show icons enable, Show scale enable, Number of major divisions 0.
- 강의와 교재 차이:
  - **강의판에는 `const int ledPin=14;` 선언과 `pinMode(ledPin, OUTPUT)`이 없는데 callback에서 `ledPin`을 사용 → 강의 코드는 그대로 컴파일하면 오류("'ledPin' was not declared in this scope")**. 교재판에는 선언, pinMode, 초기 LOW가 모두 있음.
  - 강의 setup은 `digitalWrite(BUILTIN_LED, HIGH)`, 교재는 `digitalWrite(LED_BUILTIN, HIGH)`.
  - 주석과 문자열의 차이는 CH04-06과 같음(WiFiconnected, AP/DHCP). 강의 ssid 문자열에 앞 공백 `" **********"`이 있음(가림 표시일 뿐이라 의미 없음).
- 원본 공통 오류: `colorBlueTopic` 주석이 "// Red Led 구독 토픽"(복사 실수, 강의·교재 모두).

## 4. 과제/연습문제/도전과제
- 강의 PDF(44p)와 교재 4장(108~139쪽) 어디에도 **"과제", "실습 과제", "연습문제", "도전과제"라는 제목의 항목이 없다.**
- 실습 지시는 강의의 [실습 1], [실습 2](Part 1: delay/millis 깜박임), [실습 1](Part 2: RGB 순차 제어)과 교재의 실험 4-1~4-7이 전부다.
- 지시에 적힌 "RGB LED 순차 제어"는 강의 Part 2 [실습 1] = 교재 실험 4-4(CH04-04)에 해당한다.
- 참고: RGB LED 랜덤·PWM 확장은 별도 파일 `[7주차 추가]RGB LED 제어_랜덤함수와 PWM이용`(7장 담당 범위)에 있음.

## 5. 시험 대비 메모
- **핀 정리(외워 둘 것)**: 온보드 LED = **D4/GPIO2, 부논리(LOW=켜짐)**, `LED_BUILTIN`. 외부 LED = **D5/GPIO14, 정논리**, 220Ω. RGB(캐소드 공통) = **R:D1/GPIO5, G:D2/GPIO4, B:D3/GPIO0, COM:GND**, 각 220Ω. 코드에서는 GPIO 번호 정수(14, 5, 4, 0)로 씀.
- NodeMCU의 두 번째 온보드 LED(GPIO16/D0)는 **강의와 교재 어디에도 나오지 않는다**(일반 지식: NodeMCU v1.0 보드에는 GPIO16 LED가 있고 역시 부논리. 코어에서는 `LED_BUILTIN_AUX`).
- 강조 문구(빨간 글씨): "D0~D8을 디지털 출력", "LED_BUILTIN 상수를 사용하여 액세스", "공통단자를 GND에 연결 → 정논리", "공통단자를 Vcc(3.3V)에 연결 → 부논리", "delay()는 차단 함수", "millis()는 프로그램이 처음 시작된 이후 경과한 시간을 밀리초 단위로 반환", "저항이 작을수록 전류가 많이 흘러 LED 밝기는 밝아진다", 각 I/O 최대 싱크/소스 전류 12mA.
- 빈칸 출제 후보: 정논리/부논리 표(LOW/HIGH → 켜짐/꺼짐), 싱크(Sink)/소스(Source), 캐소드/애노드 공통형 연결처, 노란색 조합(캐소드: R·G HIGH, B LOW / 애노드: R·G LOW, B HIGH), `i=(3.3-0.7)/R`, 220Ω → 약 11mA, 12mA.
- **MQTT를 쓸 수 없는 시험 환경**: 교재 실험 4-3/4-5의 시리얼 명령 파서(`'\n'` 프레임 + `indexOf`/`toInt`)가 MQTT 콜백을 대신할 핵심 패턴이다. MQTT 콜백의 "토픽 → 색, 페이로드 '1'/'0' → ON/OFF" 구조를 **"R1", "G0" 같은 시리얼/LoRa 문자열 명령**으로 바꾸는 응용이 유력하다.
- **LoRa 결합**: 송신 측은 시리얼 입력 → LoRa 송신, 수신 측은 LoRa 수신 문자열 → RGBLED_Display() 또는 LED ON/OFF. 수신 루프를 막지 않도록 깜박임은 millis() 방식(CH04-02)으로 짠다.
- **핀 충돌 주의**: LoRa 모듈이 SPI 방식이면 D5(GPIO14)=SCK, D6, D7, D8을 쓰게 되어 이 장의 **외부 LED 핀 D5와 겹칠 수 있다**. UART 방식이면 다른 핀을 쓴다. 13장(LoRa) 조사 결과와 대조해 2단계에서 LED 핀을 바꿀지 결정할 것. D3(GPIO0), D4(GPIO2), D8(GPIO15)은 부팅에 관여하는 핀이다(일반 지식).
- 교재 회로 그림 4.4(부논리)는 전원을 **5V**로 그렸지만 표는 HIGH(3.3V) 기준. 강의 p.5는 3.3V. **3.3V가 맞다.**

## 6. 미확인 목록
- 없음(강의 44페이지, 교재 PDF p116~p149 모두 판독 가능).
- 참고 사항:
  - 교재 OCR 텍스트 파일이 비어 있어 교재 코드는 이미지 판독만으로 전사함(굽은 따옴표 “ ”, 인쇄체 〈 〉는 ASCII로 바꿔 적음).
  - 강의 p.15, 24, 29, 43은 텍스트로 확인함(제목 슬라이드, p.42/44와 같은 형식의 표).
  - 강의 p.12 시리얼 캡처의 출력 문자열이 코드와 맞지 않는 점은 원문 자체의 불일치임.
