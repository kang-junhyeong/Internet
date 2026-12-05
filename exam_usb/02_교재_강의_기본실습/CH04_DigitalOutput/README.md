# CH04 디지털 출력 (LED / 3색 RGB LED / MQTT LED 제어)

- 근거: 강의 `[4주] 사물인터넷및실습_디지털출력.pdf`, 교재 4장(실험 4-1~4-7), 과제 4주(2)(`task/4.png`)
- 조사 보고서: `09_자료분석_검증보고서/survey/CH04_DigitalOutput.md`
- 컴파일: arduino-cli, `esp8266:esp8266:nodemcuv2` (esp8266 코어 3.1.2). **보드에 올려 확인하지는 않았음 → 모두 "실제 하드웨어 검증 필요"**

## 핀 요약 (이 장 공통)
| 부품 | 핀 | 논리 |
|---|---|---|
| 온보드 LED | D4 (GPIO2), `LED_BUILTIN` | 부논리 (LOW = 켜짐) |
| 외부 LED | D5 (GPIO14) – 220Ω – LED – GND | 정논리 (HIGH = 켜짐) |
| RGB LED (캐소드 공통형) | R=D1(GPIO5), G=D2(GPIO4), B=D3(GPIO0), 각 220Ω, COM=GND | 정논리 |

- D3(GPIO0)·D4(GPIO2)는 부팅에 쓰이는 핀이다. 업로드나 부팅이 안 되면 그 핀 배선을 잠시 빼고 다시 해 본다.
- 애노드 공통형 RGB를 받으면 COM을 3V3에 연결하고 HIGH/LOW를 모두 반대로 바꾼다.

## 스케치 목록
| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| `CH04_01_DelayBlink` | [수업] | delay()로 온보드·외부 LED 2초 깜박임 | 강의 p.9~12 / 교재 실험 4-1 | LED: D4, D5 | 불필요 | 성공 | 강의판·교재판 통합(문자열 띄어쓰기만 다름) |
| `CH04_02_MillisBlink` | [수업] | millis()로 2초 깜박임(비차단) | 강의 p.13~14 / 교재 실험 4-2 | LED: D4, D5 | 불필요 | 성공 | 교재 제목 "delay()"는 오인쇄 |
| `CH04_03_SerialLEDCtrl` | [수업] | 시리얼 "LED ON"/"LED OFF" 명령 | 교재 실험 4-3 | LED: D4, D5 | 불필요 | 성공 | `trim()` 추가. 줄 끝 "새 줄" 필수 |
| `CH04_04_RGBSequence` | [수업] | RGB 끄기→빨→초→파→백 1초 순환 | 강의 p.29~34 / 교재 실험 4-4 | RGB: D1, D2, D3 | 불필요 | 성공 | 교재 문자열 사용(강의판 "초녹색" 오타) |
| `CH04_05_SerialRGBCtrl` | [수업] | 시리얼 숫자 0~4로 RGB 색 선택 | 교재 실험 4-5 | RGB: D1, D2, D3 | 불필요 | 성공 | `trim()` 추가. 숫자 아닌 입력은 0(끄기)으로 처리됨(원문 동작) |
| `CH04_06_MQTT_LED` | [수업] | MQTT nodeMCU/LED "1"/"0" → LED ON/OFF | 강의 p.15~22 / 교재 실험 4-6 | LED: D4, D5 | **필요 (시험장 실행 불가)** | 성공 | SSID 자리표시자 |
| `CH04_07_MQTT_RGB` | [수업] | MQTT 토픽 4개(LED/Red/Green/Blue) 구독 | 교재 실험 4-7 / 강의 p.35~44 | LED: D4, D5 / RGB: D1~D3 | **필요 (시험장 실행 불가)** | 성공 | **강의판은 ledPin 선언이 없어 컴파일 오류 → 교재판 사용** |
| `_EXTRA_자체제작/CH04_X01_OnboardVsExternalLED` | [자체] | 부논리 vs 정논리 4단계 비교, ledOn()/ledOff() 함수 | 자체(강의 p.5~8 개념) | LED: D4, D5 | 불필요 | 성공 | 개념 확인용 |
| `_EXTRA_자체제작/CH04_X02_SequentialLEDs` | [자체] | LED 4개 순차 점등(시리얼 1=한 방향, 2=왕복, 3=누적) | 자체 | LED: D5, D6, D7, D0 | 불필요 | 성공 | 부팅 핀은 피함 |
| `_EXTRA_자체제작/CH04_X03_RGBSequence_Millis` | [자체] | CH04-04를 millis로(비차단), 온보드 LED 동시 깜박임, P=일시정지 | 자체 | RGB: D1~D3, D4 | 불필요 | 성공 | LoRa 수신 등과 함께 쓸 때 기본형 |
| `_EXTRA_자체제작/CH04_X04_SerialRGBCommand` | [자체] | 시리얼 R/G/B/W/OFF(+Y/C/M) → RGB | 자체(CH04-03/05 수신 패턴) | RGB: D1~D3 | 불필요 | 성공 | CH04-07 MQTT의 대체 |
| `_EXTRA_자체제작/CH04_X05_SerialUpDown_RGB` | [자체] | 과제 4주(2): Up/Down으로 끄기→빨→초→파→백 한 칸씩 순환 | 자체(task/4.png) | RGB: D1~D3 | 불필요 | 성공 | MQTT 없는 과제판. `(n-1+5)%5`로 음수 방지 |

## 원문
- `_ORIG_원문/` : `original_code/CH04/*.txt` 13개를 그대로 복사한 것이다(오류도 그대로, 컴파일 대상 아님).

## 원본에서 고친 점
- CH04-07 강의판: `const int ledPin=14;`와 `pinMode(ledPin, OUTPUT)`이 빠져 있다 → 그대로 컴파일하면 "'ledPin' was not declared in this scope" 오류. 이 줄들이 있는 교재판을 썼다.
- CH04-07: `colorBlueTopic` 주석이 "Red Led"로 되어 있다(강의·교재 모두 복사 실수) → 주석을 고쳤다.
- CH04-06/07: `BUILTIN_LED`(옛 이름)는 원문대로 두었다. 코어 3.1.2에서 컴파일되고 `LED_BUILTIN`과 같은 GPIO2다.
- 시리얼 수신 스케치(03, 05)에는 `StringPayload.trim()` 한 줄을 추가했다("Both NL & CR"로 보내면 붙는 `\r`을 지운다).

## 시험장 활용 메모
- MQTT를 쓸 수 없으므로 **"MQTT 콜백 → 시리얼/LoRa 문자열 명령"**으로 바꾼다: 03(문자열), 05(숫자), X04(문자), X05(Up/Down).
- 색 상태를 순환시킬 때: 다음 색은 `(n+1)%N`, 이전 색은 `(n-1+N)%N`.
