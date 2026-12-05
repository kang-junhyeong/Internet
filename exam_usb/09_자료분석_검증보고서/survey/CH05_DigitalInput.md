# CH05 ESP8266 NodeMCU 디지털 입력 제어 (자석스위치·터치센서·PIR) 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[5주] 사물인터넷및실습_디지털입력.pdf`, 총 41쪽, **p.1~41 전부 확인**(이미지 렌더링 후 확인 + `_text` 대조)
  - 구성: p.1~22 PIR 동작감지 센서(+MQTT), p.23~41 터치센서(+3색 RGB LED, +MQTT)
  - 강의 PDF에는 **자석스위치 실습 없음**(p.28 준비물 표에만 '자석스위치 1개'가 있음)
- 교재: 제5장 「ESP8266 NodeMCU 디지털 입력 제어」, 인쇄 **pp.140~165** = PDF **p148~p173** (26쪽 전부 확인, 오프셋 +8 맞음)
  - 지시받은 범위(pp.142~165)에 장 표지·부품표(p.140), 그림 5.1(p.141)을 추가로 확인. p.166(PDF p174)은 제6장 시작
  - 절: 5.1 자석스위치(p.142~145) / 5.2 터치센서(p.146~147) / 5.3 PIR 동작감지 센서(p.147~149) / 5.4 NodeMCU를 사용한 디지털 입력 제어 실습(실험 5-1~5-4, p.149~158) / 5.5 MQTT 프로토콜을 사용하여 NodeMCU 디지털 입력 제어 실습(실험 "5-4"(번호 중복), p.159~165)
- 추가 확인: `task/5.png` (과제 5주(2) 사진)

## 1. 핵심 개념 요약
- NodeMCU에서 디지털 입력으로 쓸 수 있는 GPIO는 **D0~D8 9개**. 쓰는 순서: ① `pinMode()`로 입력 설정 ② `digitalRead()`로 읽기 (강의 p.3/24, 교재 p.141)
- 핀 표: D0=GPIO16(**인터럽트 불가**, 강의 표 "입력(Input)" 열), D1=GPIO5, D2=GPIO4, D3=GPIO0, D4=GPIO2, D5=GPIO14, D6=GPIO12, D7=GPIO13, D8=GPIO15
- `void pinMode(pinNum, mode)`: 기능 = 핀을 입력으로 쓸지 출력으로 쓸지 설정. mode = 입력(**INPUT**), 출력(OUTPUT), 또는 내부 풀업저항을 쓰는 입력이면 **내부 풀업입력(INPUT_PULLUP)**. 교재 표 5.1 추가 문구: "**→ 입력인 경우 INPUT 또는 INPUT_PULLUP**". 리턴 void
- `int digitalRead(pinNum)`: 지정한 핀의 디지털 값을 읽음. 리턴 value = 디지털 값 **0(LOW) 또는 3.3V(HIGH)**
- **자석스위치**(교재만): 문·창문 개폐 확인용 DC 자석스위치. 형태는 2가지(붙으면 OFF/떨어지면 ON, 붙으면 ON/떨어지면 OFF). 실험에서는 **붙으면 ON(두 단자 연결) → LOW, 떨어지면 OFF → 풀업에 의해 HIGH**인 것을 사용. 회로 구성 1: 외부 풀업 저항 + `pinMode(2, INPUT)`. 회로 구성 2: 내부 풀업 + `pinMode(2, INPUT_PULLUP)`
- **터치센서(터치스위치)**: 모델 **IM120710023**. 핀 S(디지털 출력) / V(강의: 3~5.5V, 교재: 3.3V) / G(GND). 빨간 글씨 강조: "**터치가 없을 때는 HIGH, 터치가 있으면 LOW로 변하는 센서 이용**"(액티브 LOW). 회로도에서는 핀 이름이 S, V, **R**로 적혀 있음(R = GND 단자)
- **PIR**(Pyroelectric infrared Sensor, 적외선 동작감지 센서): 사람·동물·사물의 움직임을 감지해 디지털 신호를 출력함(빨간 글씨). 자동 감지 시스템과 보안 시스템에 사용. 움직임이 없으면 감지하지 못함
- **DFRobot PIR Motion Sensor V1.0 SEN0171** 특징(강의 p.5, 교재 표 5.2): 입력전압 3.3~5V(최대 6V) / **인체 또는 적외선 변화를 감지하면 HIGH 출력 (High 3V(교재 3.3V), low 0V)** / 출력 시간(High Level) **약 2.3~3초** / 동작 방식 **무한 반복 트리거**(빨간 굵은 글씨) / 감지 각도 100° / 감지 거리 7m / 출력 표시 LED는 HIGH일 때 ON. 핀: 출력, Vcc(3.3V), GND
- **무한 반복 트리거**: 감지하면 출력이 HIGH(3.3V)가 되고, 신호가 사라지면 2.3~3초 뒤 LOW가 됨. HIGH인 동안 다시 감지되면 **출력 시간이 초기화되어 HIGH를 유지한 채 다시 카운트**함
- **상태 변화(에지) 검출 패턴**(모든 실습의 핵심): `last`/`current` 두 변수를 두고 `if(last==LOW && current==HIGH)`는 상승(PIR 감지), `if(last==HIGH && current==LOW)`는 하강(PIR 종료, 터치 누름). 루프 끝에서 `last=current;`
- 교재 실험 5-3: 에지 선택 1 = 하강 에지(HIGH→LOW), 2 = 상승 에지(LOW→HIGH), 3 = 상승+하강 에지(change). 시리얼 모니터는 "**No line ending(line ending 없음)**", 115200
- MQTT: 브로커 **test.mosquitto.org**(또는 mqtt-dashboard.com), 포트 1883. NodeMCU가 **발행(publish)만** 하고 대시보드 앱이 구독함. 라이브러리 `ESP8266WiFi.h`, `PubSubClient.h`
- 강의·교재 어디에도 **TTP223, HC-SR501, PIR 워밍업(예열) 시간, 디바운스** 언급은 없음

## 2. 실습 목록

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

## 3. 실습별 상세

### CH05-00 pinMode 코드 조각 (교재)
- p.144 외부 풀업: `pinMode(2, INPUT)` / p.145 내부 풀업: `pinMode(2, INPUT_PULLUP)` / p.146 터치센서: `pinMode(2, INPUT)` (본문 속 코드라 세미콜론 없음)
- 그림 5.6: NodeMCU 안쪽 3.3V–내부 풀업저항 R–D4(GPIO2), 자석스위치는 D4와 GND 사이. 붙어 있으면 ON이 되어 LOW, 떨어져 있으면 OFF가 되어 HIGH

### CH05-01 자석스위치를 이용하여 LED 점멸하기 (millis() 함수 사용) — 교재 실험 5-1
- 요구사항: 붙어 있으면 내부 스위치가 ON이 되어 LOW, 떨어지면 OFF가 되어 HIGH인 자석스위치 사용. **붙어 있으면 LED 끄기, 떨어져 있으면 LED를 0.5초 간격으로 점멸**. millis()로 0.5초 간격 점멸
- 회로(그림 5.11): 3V–**220**(그림 표기)–D4(GPIO2)–자석스위치–GND / D5(GPIO14)–R 220–LED–GND
- 시리얼 115200. 출력: 떨어져 있으면 "Door is open !!!", 붙어 있으면 "Door is closed !!!" (매 loop마다 출력 → 시리얼 폭주)
- 프로그램명 ESP8266_MagneticSensor_LedOnOff
- 의심 오류·주의
  - `unsigned long time;`: ESP8266 Arduino 코어에서는 전역 이름 `time`이 `time()` 함수(time.h)와 충돌해 **"redeclared as different kind of symbol" 컴파일 오류**가 날 수 있음 → 2단계에서 `prevTime` 같은 다른 이름 권장
  - 외부 풀업이 **220Ω**으로 그려져 있음. 스위치가 닫히면 3.3V/220Ω ≈ 15mA가 계속 흐름. 보통은 10kΩ을 쓰고, 실기에서는 `INPUT_PULLUP`(외부 저항 없음)이 안전함
  - D4(GPIO2)는 부팅 스트래핑 핀(부팅할 때 HIGH여야 함)이고 보드 내장 LED가 달린 핀. 자석이 붙은 채(LOW) 리셋하면 부팅이 실패할 수 있음(일반 지식, 원문에 없음)

### CH05-02 터치센서를 이용하여 3색 RGB LED를 순차적으로 켜기 — 강의 [실습1] / 교재 실험 5-2
- 요구사항(원문): "캐소드 공통형 3색 RGB LED를 연결", "터치센서 입력이 발생할 때마다 3색 RGB LED를 끄기→빨간색→초록색→파란색→끄기→빨간색→초록색→.. 순서로 순차적으로 반복", 빨간 글씨 "**터치센서를 누를 때, 즉 터치스위치가 HIGH에서 LOW로 변할 때 터치입력이 발생한 것으로 간주**". 교재 추가 문구: "HIGH에서 LOW로 변하는 순간을 감지하기 위해 읽어들인 이전 값과 현재 값이 필요"
- 회로(강의 p.29 = 교재 그림 5.12):

| 부품 핀 | NodeMCU |
|---|---|
| RGB R (220Ω 경유) | D1(GPIO5) |
| RGB G (220Ω 경유) | D2(GPIO4) |
| RGB B (220Ω 경유) | D3(GPIO0) |
| RGB COM (캐소드) | GND |
| 터치 S | D4(GPIO2) |
| 터치 V | 3V |
| 터치 R(=G) | GND |

- 준비물(강의 p.28): NodeMCU, Micro 5pin USB, 자석스위치, 터치스위치 IM120710023, 캐소드 공통형 3색 RGB LED, 220Ω 저항 4개
- 시리얼 사용 안 함(Serial.begin 없음). touchInputNum 0~3, 4가 되면 0으로 돌아감. RGBLED_Display(Num): 0 = 모두 LOW, 1 = R, 2 = G, 3 = B (HIGH = 켜짐, 캐소드 공통형이라 정논리)
- 강의와 교재 차이: 코드 로직 동일. 주석만 다름(강의 "빨강색/파랑강색", "눌려 졌음", RGBLED_Display 주석 "순차적으로 HIGH 출력(0:끄기…)" / 교재 "빨간색/파란색", "눌러졌음", "// 터치입력 증가", "색 출력 (0: 꺼짐…)"), 공백(`rLedPin = 5` 와 `rLedPin= 5`)
- 주의: RGBLED_Display를 매 loop마다 호출함(문제 없음). 디바운스 없음. D3(GPIO0)·D4(GPIO2)는 부팅 스트래핑 핀이라 부팅할 때 터치 센서나 LED가 이 핀을 LOW로 끌어내리면 부팅·업로드가 실패할 수 있음(일반 지식)

### CH05-03 터치 입력 시점을 시리얼 모니터로 선택 — 교재 실험 5-3
- 요구사항: 실험 5-2와 같은 회로와 동작에, 터치 입력 시점(에지)을 시리얼 모니터 입력으로 바꿈. 표: **1 = 하강 에지(HIGH→LOW일 때 색 변화, 디폴트), 2 = 상승 에지(LOW→HIGH), 3 = 상승+하강 에지 모두**
- 시리얼 모니터: "No line ending", 115200. setup에서 메뉴 출력:
  `=====…` / `1. 하강에지 (falling edge), 디폴트 ` / `2. 상승에지 (Rising edge)` / `3. 상승과 하강에지 (change) ` / `==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)` / `=====…`
- 핵심: `char choice='1';`, `if(Serial.available()) choice = Serial.read();`, `if (currentTouch != lastTouch) { switch(choice){ case '1': if(!currentTouch) touchInputNum++; … } }`
- 주의: line ending이 "새 줄"이면 '\n'이 choice에 덮어써져 이후 입력이 무시됨(이 때문에 No line ending을 요구함). 시리얼 출력에 색 이름은 없음

### CH05-04 PIR 움직임 감지 문자 출력 — 강의 [실습1]
- 요구사항: "움직임이 감지되면 출력 핀이 LOW에서 HIGH로 변화", 빨간 글씨 "**출력 핀을 읽어 이전 값이 LOW이고 현재 값이 HIGH인 순간을 감지하고 문자 출력**"
- 회로(p.9): PIR 출력→D4(GPIO2), Vcc→3V, GND→GND
- 준비물(p.8): NodeMCU, Micro 5pin USB, SEN0171 PIR, LED, 220Ω 저항 각 1개
- 시리얼 115200. 출력 예시(p.10 캡처, COM6): `MOTION DETECTED!!!`가 여러 줄

### CH05-05 PIR 감지 문자 출력 + HIGH 동안 LED 켜기 — 강의 [실습2] / 교재 실험 5-4
- 요구사항: LOW→HIGH 순간에 문자 출력과 LED 켜기. "출력 지연 시간 후 출력 핀은 HIGH에서 LOW로 변화", HIGH→LOW 순간에 LED 끄기, "**LED는 정논리로 동작**"
- 회로(강의 p.11 = 교재 그림 5.13): D5(GPIO14)–R 220–LED–GND / PIR 출력→D4(GPIO2), Vcc→3V, GND→GND
- 시리얼 115200. 출력 예시(강의 p.12 캡처): `MOTION DETECTED!!!` / `출력시간종료!!!` / `======================` 반복
- 강의와 교재 차이:
  - 메시지: 강의 "MOTION DETECTED!!!", "출력시간종료!!!" / 교재 "움직임 감지!!!", "출력시간 종료!!!"
  - setup 주석: 강의 "// LED off" / 교재 "// LED 끄기"
  - 교재 오류: **`booleanlastPirStatus`, `booleancurrentPirStatus` 공백 누락(컴파일 오류)**. 프로그램명이 "**MagneticSensor**"로 잘못 붙음
- 주의: GPIO2는 부팅할 때 HIGH여야 함. PIR 출력이 LOW로 구동되는 상태에서 리셋하면 부팅에 문제가 생길 수 있음(일반 지식, 원문에 없음)

### CH05-06 MQTT 통신을 통한 NodeMCU PIR 동작감지 센서 제어 — 강의 p.13~22
- 개요: PIR 센서 상태와 LED 상태를 MQTT로 대시보드에서 모니터링. [실습2] H/W 사용
- MQTT 동작(p.15): NodeMCU는 토픽 2개를 발행하고 대시보드가 2개를 구독함
  - 움직임 감지: 시리얼 출력, LED ON, **`nodeMCU/pirState` ← "움직임이 감지되었읍니다."**, **`nodeMCU/ledState` ← "1"**
  - HIGH 지속시간 종료: **`nodeMCU/pirState` ← "PIR 하이 기간이 종료되었읍니다."**, **`nodeMCU/ledState` ← "0"**
  - (설명문 p.15는 "…되었습니다."(습), 코드 p.17과 대시보드 캡처는 "…되었읍니다."(읍))
- 코드 구조: `publishMessage(String state, String message)`에서 `state=="pirState"`이면 outTopicPirState, `=="ledState"`이면 outTopicLedState로 발행. `char publishPayload[50]` + `message.toCharArray(publishPayload, message.length()+1)`
- reconnect: clientId = "ESP8266Client-" + `String(random(0xffff), HEX)`, 실패하면 rc를 출력하고 5초 대기
- 대시보드(IoT MQTT Panel 계열 "MQTT Dashboard" 앱, p.19~22):
  - Text widget: Name **PIR상태**, MQTT enable, connection mosquitto.org, Subscribe **nodeMCU/pirState**, Font size 20, (캡처: Color #6a1b9a, Bold), Show unit disable
  - Gauge widget: Name **LED상태**, Min 0, Max 1, Min Step 1, (캡처: Default 50), Subscribe **nodeMCU/ledState**, Type **Half top**, Fill color 붉은색(#b71c1c), Font size 20, Show unit disable
- 주의: 한글 페이로드는 UTF-8 바이트 수 기준이라 "PIR 하이 기간이 종료되었읍니다."는 약 44바이트로 publishPayload[50]에 들어감. 더 긴 문자열로 바꾸면 오버플로 위험. **실기 시험은 MQTT 실통신이 불가**하므로 이 코드는 구조 참고용

### CH05-07 MQTT 통신을 통한 NodeMCU 터치센서 상태 모니터링 — 강의 p.31~41 / 교재 5.5절
- 개요: 터치 입력 횟수(0~3)와 RGB LED 상태(끄기/빨/초/파)를 MQTT로 모니터링. [실습1](=그림 5.12) H/W 사용
- MQTT 동작: 터치 입력(HIGH→LOW)이 생길 때마다 **`nodeMCU/touchNum` ← 터치 횟수(0~3, mod 4)**, **`nodeMCU/ledColor` ← 색 문자열**(`String color[]={"LED 꺼짐","빨간색","초록색","파란색"}`)
- `publishMessage(char *topic, String message)`: 토픽을 인자로 직접 받음(CH05-06과 다른 방식)
- RGBLED_Display가 **if 블록 안**에서만 호출되고 시리얼로 "RGB LED 끄기/빨간색 LED 켜기/초록색 LED 켜기/파란색 LED 켜기"를 출력함
- 대시보드(p.38~41, 교재 p.164~165): Text widget Name **3색 RGB 색**, Subscribe **nodeMCU/ledColor**, Font 20, (캡처: #000000 Bold), Show unit disable / Slider widget Name **터치 회수**(캡처 "터치 횟수"), Min 0, Max 3, Step 1, Default 1(표)/0(캡처), topic **nodeMCU/touchNum**, Orientation Horizontally(표 오타 "Horozontally"), Show icons enable, Show scale enable, major divisions 3
- 강의와 교재 차이:
  - **터치 핀 모드: 강의 `INPUT_PULLUP` / 교재 `INPUT`** (CH05-02 계열은 둘 다 INPUT)
  - 교재 오류: **`voidpublishMessage`(공백 누락 → 컴파일 오류)**, `"WiFiconnected to "`(공백 누락, 동작에는 영향 없음)
  - 주석: 강의 "// MQTT로 Pub/Sub를 하는 라이브러리 삽입", reconnect 주석 영어 "// Create a random client ID", setup_wifi에 "// We start by connecting to a WiFi network", localIP 주석 "DHCP에 의해" / 교재 "MQTT 클라이언트 라이브러리 삽입", "랜덤 클라이언트 ID 생성", "AP에 의해"
  - ssid/password 마스킹 '*' 개수 다름(의미 없음)
- 주의: `char* outTopicTouchNum = "..."`는 문자열 상수를 char*에 넣는 것이라 경고(ISO C++ forbids converting a string constant)가 남. `const char*` 권장. publishMessage의 인자가 `char *topic`이라 const로 바꾸면 함수 시그니처도 함께 바꿔야 함
- 슬라이더 표에는 "**Publish to topic**"이라고 적혀 있으나 캡처에는 "Subscribe to topic"이 표시됨(모니터링 목적이면 Subscribe가 맞음)

## 4. 과제/연습문제/도전과제
- 강의 PDF·교재 5장 본문에는 "과제", "연습문제" 표기 **없음**(실습만 있음)
- **task/5.png — 과제 5주(2): MQTT 통신을 활용한 터치 센서 제어** (원문 요약)
  - 시리얼 모니터 줄바꿈 옵션 "**새줄**", 통신속도 115200
  - 시리얼 모니터에 **1**을 입력하면: 터치 센서 **상승 에지**마다 3색 RGB LED를 **끄기(0)→빨간색(1)→초록색(2)→노란색(3)→파란색(4)→백색(5)→끄기(0)→…** 순으로 표시하고 색을 시리얼 모니터에 출력
  - **2**를 입력하면: **반대 방향**으로 순차 표시하고 색을 시리얼 모니터에 출력(밑줄 강조)
  - MQTT 앱에서 터치횟수와 색을 모니터링: 1) 앱과 NodeMCU 토픽 설정, 2) **Progress**와 **Text Log** 패널 사용, 3) Progress에 터치 횟수, 4) Text Log에 RGB LED 색 표시
  - 원본 코드와의 차이: 색 6단계(mod 6, 노랑=R+G, 백색=R+G+B), **상승 에지**, 방향 전환, 줄바꿈이 "새줄"(교재 5-3의 "No line ending"과 반대 → '\n'을 무시하는 처리가 필요)
  - "과제 5주(1)" 이미지는 task 폴더에 없음(`터치센서를 활용한 RGB 제어`는 강의 [실습1]/교재 실험 5-2 내용으로 추정, 원문 확인 불가)

## 5. 시험 대비 메모
- 강조(빨간 글씨): INPUT_PULLUP, 디지털 입력 = D0~D8, digitalRead 리턴 0(LOW)/3.3V(HIGH), **터치 = 없으면 HIGH, 있으면 LOW**, **PIR = 감지하면 HIGH, 무한 반복 트리거, HIGH 약 2.3~3초**, "이전 값이 LOW이고 현재 값이 HIGH인 순간", "HIGH에서 LOW로 변할 때 터치입력이 발생한 것으로 간주"
- 핀 배정은 장 전체가 일관됨: **입력 센서 = D4(GPIO2)**, 단색 LED = D5(GPIO14), RGB = D1(R)/D2(G)/D3(B), 220Ω, RGB는 캐소드 공통형(HIGH = 켜짐)
- 실기용 권장(2단계): 센서 입력은 `INPUT_PULLUP` 가능(터치·자석). 부팅 문제를 피하려면 D5~D7로 옮길 수 있음(원문은 D4)
- LoRa 결합: 시험에 NodeMCU 2개 + LoRa가 나오면 "송신 측 = PIR/터치/자석 에지 검출 → LoRa로 상태 문자열 전송, 수신 측 = RGB/LED 표시" 구조가 자연스러움. MQTT 발행 부분(publishMessage)을 LoRa 송신이나 Serial 출력으로 바꾸면 됨. 상태 변화가 있을 때만 송신하는 에지 검출 패턴이 핵심
- 하드웨어 인터럽트(9주)와 결합: 같은 에지 검출을 attachInterrupt(FALLING/RISING/CHANGE)로 대체 가능. 교재 5-3의 1/2/3 선택이 FALLING/RISING/CHANGE에 대응함
- 타이머·millis: 실험 5-1의 millis() 논블로킹 점멸 패턴
- 원문에 없는 내용(일반 지식으로만 참고): HC-SR501은 전원 투입 후 약 30~60초 워밍업, 재트리거 점퍼(H/L), 감도·지연 가변저항이 있음. TTP223 모듈은 기본이 액티브 HIGH(교재 IM120710023과 반대). 시험 부품통에 이런 모듈이 나오면 극성을 반대로 처리해야 함

## 6. 미확인 목록
- 교재 p.155 (PDF p163) 실험 5-3 setup의 구분선 `Serial.println("====…");` 2줄: '=' 개수를 스캔으로 정확히 셀 수 없음(약 45개로 근사 기재)
- 교재 p.158 (PDF p166) `"======================"`: 약 22개로 판독(강의와 같은 것으로 추정, 확정 불가)
- 교재 p.160 (PDF p168) ssid/password 마스킹 '*' 개수: 판독 불가(마스킹 값이라 의미 없음)
- 교재 텍스트 대조본(`사물인터넷_기울기 보정.txt`)은 내용이 없어(486바이트) 교재 코드는 이미지 판독만 함
- 그 외 미확인 페이지 없음 (강의 41/41쪽, 교재 26/26쪽 확인)
