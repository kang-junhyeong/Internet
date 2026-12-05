# 04_LED_RGB_PWM — LoRa로 LED·RGB·PWM·서보 원격 제어 (A/B 쌍)

> 분류: 전부 **[자체]** (교재·강의 원본 코드를 LoRa 공통 블록과 결합해 새로 만든 응용 코드)
> 규격: `../LORA_PROTOCOL.md` (공통 코드 블록 §3, 프레임 §4, 핀 §5) · `09_자료분석_검증보고서/SKETCH_STANDARD.md`
> 컴파일: 16개 모두 **컴파일 성공** (esp8266 3.1.2, NodeMCU 1.0) / 실제 하드웨어 검증 필요

## 공통 사항
- **A = 게이트웨이(명령 입력) 주소 116**, **B = 엔드노드(실행·회신) 주소 115**, NETWORKID 6 — 각 스케치 맨 위 `[시험 수정 구간]`에서 변경.
- LoRa 배선(두 보드 공통): RYLR896 VDD→3V3, GND→GND, **TXD→D6**, **RXD→D5**.
- 시리얼 모니터: **115200, "새 줄"** (Both NL & CR 도 동작 — 수신 문자열 `trim()` 처리).
- B 회신 형식(공통): 성공 `@ACK#내용!`, 실패 `@ERR#이유!` (FRAME / UNKNOWN / FORMAT / VALUE / RANGE).
- A는 회신을 해석해 `결과: 성공 → …` / `결과: 오류 → …` 출력, **3초 무응답 시 1회 재전송**, 그래도 없으면 `[실패]`.

## 쌍 표
| # | A 스케치 (116) | B 스케치 (115) | 메시지 형식 (A→B / B→A) | 줄끝 | B 쪽 부품·핀 |
|---|---|---|---|---|---|
| 1 | L04_01_LEDOnOff_A_Gateway | L04_01_LEDOnOff_B_EndNode | 평문 `LED ON`/`LED OFF`(교재 14-3), `LED2 ON/OFF`, `ALL ON/OFF`, `STATUS` / `@ACK#LED ON!`, `@STATE#LED=ON,LED2=OFF!` | 새 줄 | 온보드 LED D4(LOW=켜짐), 외부 LED D7 |
| 2 | L04_02_RGBColor_A_Gateway | L04_02_RGBColor_B_EndNode | `RED GREEN BLUE WHITE OFF` 또는 `0~4` / `@ACK#BLUE!`, `@ERR#RANGE!` | 새 줄 | RGB R=D1 G=D2 B=D3 (교재 핀) |
| 3 | L04_03_RGBSequence_A_Gateway | L04_03_RGBSequence_B_EndNode | `UP` `DOWN` `AUTO` `AUTO DOWN` `STOP` `STATUS` / `@COLOR#RED!`, `@ACK#AUTO!` | 새 줄 | RGB D1/D2/D3, millis 자동 순환 1초 |
| 4 | L04_04_PWM_A_Gateway | L04_04_PWM_B_EndNode | `@PWM#0~1023!` (숫자만 치면 자동 프레임) / `@ACK#PWM=512!`, `@ERR#RANGE!`/`FORMAT` | 새 줄 | LED D7, `analogWriteRange(1023)` |
| 5 | L04_05_RGBMix_A_Gateway | L04_05_RGBMix_B_EndNode | `@RGB#255,0,128!` 또는 `rgba(255, 0, 128, 1)` 또는 `255 0 128` / `@ACK#RGB=255,0,128!` | 새 줄 | RGB D1/D2/D3 PWM, `analogWriteRange(255)` |
| 6 | L04_06_Servo_A_Gateway | L04_06_Servo_B_EndNode | `@SERVO#0~180!` (숫자만 치면 자동) / `@ACK#SERVO=90!` | 새 줄 | 서보 D7, `attach(13,500,2400)`, 서보 VCC=Vin |
| 7 | L04_07_MultiDevice_A_Gateway | L04_07_MultiDevice_B_EndNode | `@LED#ON!` `@RGB#RED!` `@RGB#r,g,b!` `@PWM#n!` `@SERVO#n!` `@ALL#OFF!` `@GET#STATUS!` (A에서 `PWM 512`처럼 쳐도 됨) / `@ACK#이름=값!`, `@STATUS#…!`, `@ERR#…!` | 새 줄 | LED D4, RGB D1/D2/D3, PWM LED D7, **서보 D8** |
| 8 | L04_08_PotRemote_A_Gateway | L04_08_PotRemote_B_EndNode | A가 500ms마다 A0 측정, 10 이상 변하면 `@POT#0~1023!` / (기본 회신 없음, `STATUS`→`@STATUS#PWM=..,SERVO=..!`) | 새 줄 | A: 가변저항 A0 · B: LED D7 밝기 + **서보 D8** 각도 |

## 어떤 문제에 쓰나
| 시험 문제 유형 (예) | 쓸 쌍 | 고칠 곳 |
|---|---|---|
| "게이트웨이에서 LED ON/OFF 보내면 엔드노드 LED 제어" (교재 14-3 그대로) | 1 | 명령 문자열 `CMD_LED_ON` 등 |
| "숫자/색 이름으로 엔드노드 RGB 색 바꾸기" (교재 4-5 + LoRa) | 2 | `colorToNum()` 색 이름 |
| "Up/Down으로 끄기→빨→초→파→백 순차 표시" (과제 4주를 LoRa로) | 3 | `CMD_UP/CMD_DOWN`, `AUTO_INTERVAL` |
| "LED 밝기 0~1023 원격 설정, 범위 밖이면 오류 응답" (과제 13 `!LEDPWM@값#`) | 4 | 프레임 문자 `FRAME_START/SEP/END` 를 `!`,`@`,`#` 로, 이름 `LEDPWM` 허용됨 |
| "Color Picker rgba 문자열로 RGB 혼합색" (과제 8주를 LoRa로) | 5 | `COMMON_ANODE` (애노드 공통 LED면 true) |
| "서보 각도 원격 제어" | 6 | 서보 핀, 펄스 폭 |
| "여러 출력 장치를 선택해서 제어 + 결과 응답" (가장 범용) | **7** | `handleFrame()` 에 장치 추가/삭제 |
| "센서(가변저항) 값으로 원격 LED 밝기/서보 제어" (센서→원격 출력) | 8 | `CHANGE_THRESHOLD`, `USE_LED/USE_SERVO`, 서보만이면 `servoPin=13` |

## 주의 (핀·부팅)
- **D5·D6은 LoRa 전용** → 교재의 외부 LED D5는 **D7**로 옮김 (§5).
- RGB B핀 **D3(GPIO0)** 는 부팅 시 HIGH 필요(교재 회로와 동일, 보통 문제 없음). 쌍 7·8의 서보 **D8(GPIO15)** 은 부팅 시 LOW 필요 → 부팅 안 되면 해당 선을 잠시 빼고 리셋.
- 서보 전원은 **Vin(5V)**. 3V3에 물리면 LoRa 모듈 전원이 흔들려 통신 오류.
- RGB는 **캐소드 공통** 기준(HIGH=켜짐). 애노드 공통이면 반전 필요(쌍 5는 `COMMON_ANODE` 옵션).
- 쌍 3의 `AUTO_REPORT=true`, 쌍 8의 `REPLY_ACK=true` 는 주기적 송신이 많아져 충돌 가능 → 기본 false.
- 회신 데이터에 콤마가 있어도(`@ACK#RGB=255,0,128!`) 공통 블록 `loraReceive()` 가 길이 필드로 자르므로 안전. **교수님 원본의 "세 번째 콤마" 파싱으로 바꾸면 잘림.**

## A/B 프로토콜 대조 결과 (작성 후 확인)
| 쌍 | A가 보내는 것 | B가 기다리는 것 | 주소 A/B | 일치 |
|---|---|---|---|---|
| 1 | 입력 그대로 | `LED ON` `LED OFF` `LED2 ON` `LED2 OFF` `ALL ON` `ALL OFF` `STATUS` (대소문자 무시) | 116/115 | O |
| 2 | 입력 그대로 | 색 이름 5개 / 0~4 | 116/115 | O |
| 3 | 입력 그대로 | `UP` `DOWN` `AUTO` `AUTO UP` `AUTO DOWN` `STOP` `STATUS` (대소문자 무시) | 116/115 | O |
| 4 | `@PWM#n!` (숫자 입력 시 자동) | `@PWM#n!` / `@LEDPWM#n!` | 116/115 | O |
| 5 | `@RGB#r,g,b!` / `rgba(…)` 그대로 | `@RGB#…!` / `rgba(` / `rgb(` | 116/115 | O |
| 6 | `@SERVO#n!` | `@SERVO#n!` | 116/115 | O |
| 7 | `@이름#값!` (띄어쓰기 입력 자동 변환), `rgba(…)` 그대로 | LED RGB PWM LEDPWM SERVO ALL GET + `rgba(` | 116/115 | O |
| 8 | `@POT#n!` (이름 `POT_NAME` 양쪽 동일) | `@POT#n!`, `STATUS` | 116/115 | O |
