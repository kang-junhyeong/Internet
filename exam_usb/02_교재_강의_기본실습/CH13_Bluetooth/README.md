# CH13 블루투스(HC-06) — 교재 13장 / 강의 [12주] 시리얼통신_BT 후반부(p.37~48)

- 근거: `09_자료분석_검증보고서/survey/CH12_13_Serial_BT.md`, `original_code/CH13/*.txt`, `survey/TASKS.md`(13.png = 과제 13주(1))
- 컴파일 환경: arduino-cli, `esp8266:esp8266:nodemcuv2`, esp8266 코어 3.1.2 (2026-12-05 전부 컴파일 성공)
- 하드웨어 동작은 **확인하지 않음**(보드 미연결) → 모든 스케치 "실제 하드웨어 검증 필요"
- HC-06 배선(교재 그림 13.3, 모든 스케치 공통): VCC-3.3V, GND-GND, **HC-06 TXD → D6(GPIO12, RxPin)**, **HC-06 RXD ← D7(GPIO13, TxPin)**, `SoftwareSerial Serial3(12, 13);`
- 강의 PDF 에는 BT 실습 코드가 없음(p.45 코드 조각만). 아래 [수업] 코드는 모두 교재 원문 기반.

## [수업] 원본 기반 스케치

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH13_01_BT_ATcommand | [수업] | 시리얼 모니터 ↔ HC-06 AT 커맨드 중계 (이름·PIN·속도 변경) | 교재 실험 13-1 / 강의 p.41~46 | HC-06 (D6/D7), 9600 | 불필요 | 성공 | 원문 그대로 (속도만 상수화). 헤더에 AT/BAUD 코드표 |
| CH13_02_BT_PhonePairing | [수업] | 폰 Serial Bluetooth Terminal 앱 → "input value : ..." 출력 | 교재 실험 13-2 / 강의 p.47~48 | HC-06, 스마트폰, 38400 | 불필요 | 성공 | 원문 그대로 |
| CH13_03_BT_SensorCtrl_Frame | [수업] | BT 프레임 `@LED#1!`, `@RGB#rrrgggbbb!`, `@GET#TMP!`→`@TMP#30!` | 교재 실험 13-3 | HC-06, LED D5, RGB D1/D2/D3, TMP36 A0, 38400 | 불필요 | 성공 | `analogWriteRange(255)` 추가 |
| CH13_04_BT_MQTT_Monitoring | [수업] | BT 로 LED/RGB 제어 + 제어값 MQTT 발행(MQTTBOX 모니터링) | 교재 실험 13-4 | CH13_03 과 동일(TMP36 없음) | **필요 — 시험장 실행 불가** | 성공 | 중복 `Serial.begin` 제거, `analogWriteRange(255)`, SSID 자리표시자 |

## [자체] 보충 스케치 (`_EXTRA_자체제작/`)

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH13_X01_BT_ATRelay_Baud | [자체] | AT 중계 + `#BAUD 57600`(NodeMCU 쪽 속도 변경) + `#FIND`(HC-06 속도 자동 찾기) | 자체 (13-1 확장) | HC-06 (D6/D7), 시작 9600 | 불필요 | 성공 | 헤더에 과제 13주 설정 순서(AT+NAMEkhj9080 / AT+PIN1183 / AT+BAUD7) 및 BAUD 표 |
| CH13_X02_BT_Serial_LEDPWM_DHT_Frame | [자체] | 과제 13주 프레임 `!LED@ON#`, `!LED@OFF#`, `!LEDPWM@0~1023#`, `!GET@dhtTEMP#`→`!dhtTEMP@값#`, `!GET@dhtHUMI#` — **Serial 과 BT 양쪽 입력**, 공통 `processFrame()`, 요청한 쪽으로 응답, 무효 프레임 보고 | 자체 (task/13.png, 13-3 구조) | HC-06 D6/D7 57600, LED D5, **DHT22 D3**(GPIO0) | 불필요 | 성공 | LCD 없음(과제 완성본은 별도). DHT22 를 D3 에 둔 이유 헤더 참고 |

## `_ORIG_원문/`
교재·강의 원문 전사본 6개 — 수정하지 않은 원본, 컴파일 대상 아님. (`CH13-01_SoftwareSerial_snippet_*` 는 완전한 스케치가 아니라 코드 조각이므로 별도 [수업] 스케치 없음 → CH13_01 에 포함됨)

## 핀 배정 메모 (과제 13주 결합 대비)
| 기능 | 핀 | 비고 |
|---|---|---|
| HC-06 (Serial3) | RX=D6(GPIO12), TX=D7(GPIO13) | 교재·과제 지정 |
| I2C LCD | SCL=D1, SDA=D2 | 과제 13주 완성본에서 사용 |
| LED (PWM) | D5(GPIO14) | |
| DHT22 | D3(GPIO0) | 표준 D7 은 HC-06 과 충돌. 부팅 문제 시 D4(GPIO2) |

## 시험 메모
- HC-06: 초기 9600 / 이름 HC-06 / PIN 1234, SPP 만 지원, AT 설정은 **폰과 연결 안 된 상태**에서.
- `AT+BAUDn` 후에는 NodeMCU 의 `Serial3.begin(속도)` 도 바꿔야 통신됨 (n: 4=9600, 6=38400, 7=57600, 8=115200).
- HC-06(linvor)은 줄 끝 문자 없이 명령을 받음 → 시리얼 모니터 "새 줄" + `readStringUntil('\n')` 로 '\n' 제거 후 전송. "Both NL & CR" 이면 `'\r'` 때문에 실패 가능(X01 은 trim 처리).
- 교재 프레임 `@이름#값!` ↔ 과제 프레임 `!이름@값#` — 기호 반대.
