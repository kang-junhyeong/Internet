# CH05 디지털 입력 (자석스위치 / 터치센서 / PIR / MQTT 모니터링)

- 근거: 강의 `[5주] 사물인터넷및실습_디지털입력.pdf`, 교재 5장(실험 5-1~5-4, 5.5절), 과제 5주(2)(`task/5.png`)
- 조사 보고서: `09_자료분석_검증보고서/survey/CH05_DigitalInput.md`
- 컴파일: arduino-cli, `esp8266:esp8266:nodemcuv2` (esp8266 코어 3.1.2). **보드에 올려 확인하지는 않았음 → 모두 "실제 하드웨어 검증 필요"**

## 핀 요약 (이 장 공통)
| 부품 | 핀 | 값 |
|---|---|---|
| 입력 센서(자석스위치·터치·PIR) | D4 (GPIO2) | 자석: 붙음=LOW / 터치: 터치=LOW(액티브 LOW) / PIR: 감지=HIGH(약 2.3~3초) |
| 외부 LED | D5 (GPIO14) – 220Ω – LED – GND | 정논리 |
| RGB LED (캐소드 공통형) | R=D1, G=D2, B=D3 (각 220Ω), COM=GND | 정논리 |

- D4(GPIO2)는 부팅할 때 HIGH여야 한다. 스위치가 붙어 있거나(LOW) 버튼을 누른 채로 리셋하면 부팅이 실패할 수 있다. 문제가 생기면 입력 핀을 D6(GPIO12)으로 옮긴다.
- 터치센서 IM120710023은 액티브 LOW다. TTP223 같은 액티브 HIGH 모듈을 받으면 에지 조건을 반대로 바꾼다.

## 스케치 목록
| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| `CH05_00_PinModeDemo` | [수업] | pinMode(2, INPUT / INPUT_PULLUP) 조각을 실행할 수 있게 만든 데모: 입력값 변화 출력 | 교재 p.144~146 코드 조각 | 스위치/터치: D4 | 불필요 | 성공 | 원문은 한 줄짜리 코드 조각 → setup/loop를 붙임 |
| `CH05_01_MagneticSwitch_LedBlink` | [수업] | 문이 열리면 LED 0.5초 점멸, 닫히면 끔 | 교재 실험 5-1 | 자석: D4, LED: D5 | 불필요 | 성공 | **`unsigned long time` → `lastTime`** (코어의 time()과 충돌해 컴파일 오류가 나는 것을 확인함) |
| `CH05_02_Touch_RGB` | [수업] | 터치(하강 에지)마다 끄기→빨→초→파 | 강의 실습1 / 교재 실험 5-2 | 터치: D4, RGB: D1~D3 | 불필요 | 성공 | 강의판·교재판 로직 같음(주석만 다름) |
| `CH05_03_Touch_RGB_SerialEdge` | [수업] | 시리얼 1/2/3 = 하강/상승/양쪽 에지 선택 | 교재 실험 5-3 | 터치: D4, RGB: D1~D3 | 불필요 | 성공 | '1'~'3'만 받도록 if 추가("새 줄"로 보내도 동작) |
| `CH05_04_PIR_Detect` | [수업] | PIR 상승 에지에서 "MOTION DETECTED!!!" 출력 | 강의 PIR 실습1 | PIR: D4 | 불필요 | 성공 | 원문 그대로 |
| `CH05_05_PIR_LED` | [수업] | PIR 상승 에지 → LED ON, 하강 에지 → LED OFF | 강의 PIR 실습2 / 교재 실험 5-4 | PIR: D4, LED: D5 | 불필요 | 성공 | 교재판 `booleanlastPirStatus`(띄어쓰기 누락으로 오류) → 강의판 사용 |
| `CH05_06_PIR_MQTT` | [수업] | PIR 상태·LED 상태를 MQTT로 발행 | 강의 p.13~22 | PIR: D4, LED: D5 | **필요 (시험장 실행 불가)** | 성공 | SSID 자리표시자 |
| `CH05_07_Touch_MQTT` | [수업] | 터치 횟수·색을 MQTT로 발행 | 강의 p.31~41 / 교재 5.5절 | 터치: D4, RGB: D1~D3 | **필요 (시험장 실행 불가)** | 성공 | 교재판 `voidpublishMessage` 오류 → 강의판 사용. 핀 모드 강의 INPUT_PULLUP / 교재 INPUT → 상수로 고를 수 있게 함. `char*` → `const char*` |
| `_EXTRA_자체제작/CH05_X01_Button_Debounce` | [자체] | 버튼/자석스위치를 INPUT_PULLUP + millis 50ms 디바운스로 읽음, 누를 때마다 LED 토글 | 자체 | 버튼: D4–GND, LED: D5 | 불필요 | 성공 | `MAGNET_MODE=true`면 열림/닫힘 문구로 출력 |
| `_EXTRA_자체제작/CH05_X02_EdgeCounter` | [자체] | 에지 검출 카운터(F=하강, R=상승, C=양쪽, 0=초기화, ?=상태) | 자체(에지 패턴 정리) | 입력: D4 | 불필요 | 성공 | attachInterrupt의 FALLING/RISING/CHANGE와 같은 개념 |
| `_EXTRA_자체제작/CH05_X03_Touch_RGB_SerialDirection` | [자체] | 과제 5주(2) MQTT 없는 판: 1=정방향, 2=역방향, 끄기→빨→초→노→파→백, 상승 에지 | 자체(task/5.png) | 터치: D4, RGB: D1~D3 | 불필요 | 성공 | 터치 횟수와 색을 시리얼로 출력(Progress/Text Log 대신) |
| `_EXTRA_자체제작/CH05_X04_PIR_AutoLight_Hold` | [자체] | PIR 자동 조명: 마지막 감지 후 5초 유지, 다시 감지되면 연장(millis) | 자체 | PIR: D4, LED: D5 | 불필요 | 성공 | S = 남은 시간 확인 |

## 원문
- `_ORIG_원문/` : `original_code/CH05/*.txt` 11개를 그대로 복사한 것이다(오류도 그대로, 컴파일 대상 아님).

## 원본에서 고친 점
- 실험 5-1: 전역 `unsigned long time;`이 time.h의 `time()` 함수와 충돌한다(실제 컴파일 오류 메시지: "'long unsigned int time' redeclared as different kind of entity") → 이름을 `lastTime`으로 바꿨다.
- 실험 5-4(교재): `booleanlastPirStatus`, `booleancurrentPirStatus`는 띄어쓰기 누락 → 강의판(정상)을 썼다.
- 5.5절(교재): `voidpublishMessage`는 띄어쓰기 누락 → 강의판을 썼다. `"WiFiconnected to "`도 띄어쓰기 누락.
- 실험 5-3: line ending이 "새 줄"이면 `'\n'`이 choice에 덮어써지는 문제 → '1'~'3'일 때만 받도록 했다.
- 실험 5-1 회로의 외부 풀업이 220Ω으로 그려져 있다. 스위치가 닫히면 약 15mA가 계속 흐르므로 10kΩ이나 `INPUT_PULLUP`을 권장한다(`DOOR_PIN_MODE` 상수로 바꿀 수 있다).

## 시험장 활용 메모
- 핵심 패턴: `current=digitalRead(); if(last==HIGH && current==LOW){...} last=current;` (하강 에지 = 터치/누름, 상승 에지 = PIR 감지)
- MQTT 발행(`publishMessage`)은 `Serial.println` 또는 LoRa 송신(`sendData()`)으로 바꾸면 된다. 상태가 변할 때만 보내야 통신이 넘치지 않는다.
