# 06_기능별_교체템플릿 — "통신 × 입력 × 출력" 조합 문제용 교체 템플릿

> 분류: **[자체]** 이 USB를 위해 만든 보충 코드 (수업 자료에 없음). **receiveFrame / processFrame / sendFrame / showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님.**
> 장치 코드의 공식·변수명(RGBLED_Display, dht, myServo, lcd, lightSensorAddress, Serial2/Serial3, sendData, sensorName/sensorValue)은 교재 원본에서 가져옴.
> USB 반입: 자체 제작 코드는 반입 가능 여부 미확정 [확정: 교수님 공지 "기존 실습 소스코드" 허용] → 이 폴더는 원본 코드 폴더와 분리되어 있음.
> 모든 스케치: **컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요** (보드에서 실행해 본 적 없음).

---

## 1. 5단계 사용법

| 단계 | 할 일 | 어디서 |
|---|---|---|
| 0. 문제 읽기 | 문제 문장을 **통신 방법 / 입력(센서) / 출력(표시·구동) / 메시지 형식** 네 칸으로 나눠 적는다 | 아래 4장 예시 |
| 1. 통신 템플릿 선택 | 시리얼만 → TPL_01 · 보드 2개 선 연결 → TPL_02 · 폰/블루투스 → TPL_03 · **LoRa → TPL_04 A(명령측 116)/B(실행측 115)** · 시리얼과 다른 채널 동시 → TPL_05. 폴더째 복사하고 폴더명=파일명으로 이름 변경 | 2장 표 |
| 2. USE_ 스위치 | `[시험 수정 구간: 기능 스위치]`에서 **꽂은 부품만 1**, 나머지 0 (안 꽂은 부품은 코드·초기화가 통째로 빠짐) | 스케치 맨 위 |
| 3. 명령 표 수정 | `[시험 수정 구간: 명령 처리]`(요청 → 실행·회신)와 `[시험 수정 구간: 응답/표시 처리]`(상대 결과 → 표시)에서 명령 이름·동작·LCD 문구만 고친다. 새 명령 = `if (cmd == "...") { ... return; }` 블록 하나 복사 | `processFrame()` |
| 4. 핀 확인 | `[시험 수정 구간: 핀·상수]`를 PIN_COMBINATIONS.md의 해당 조합대로. 업로드 후 시리얼 모니터의 `[핀]` 목록과 **`[핀 경고]`**(같은 핀 두 장치) 확인 | PIN_COMBINATIONS.md |
| 5. 컴파일·업로드 | 보드 NodeMCU 1.0(ESP-12E), 시리얼 모니터 **115200 / "새 줄"**. 처음엔 `HELP` 입력 → 켜진 명령 목록 출력 | – |

- 블록을 직접 붙이는 방법(스위치 대신): BLOCKS.md에서 `[블록 시작: 이름]`~`[블록 끝: 이름]`을 복사. 데모 TPL_D1~D3이 이 방법으로 만든 결과물(꺼진 블록 삭제).
- 상대 보드 없이 시험: TPL_02/03/04는 `LOCAL_TEST 1` → 시리얼 입력을 이 보드에서 직접 처리하고 답을 시리얼에 출력.

---

## 2. 템플릿 목록

| 폴더 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| `TPL_01_Serial_Master` | [자체] | 시리얼 모니터 명령 → 명령 표 → 회신·LCD | 교재 12-5 구조 확장 | NodeMCU + 켠 부품 | 불필요 | 성공(기본/전부/최소/`!CMD@VAL#`/평문끔) | 기준 뼈대 |
| `TPL_02_UART_Master` | [자체] | 보드 간 UART(SoftwareSerial) 명령·응답 | 12장 응용 | D5(TX)·D6(RX) 교차 + GND, 9600 | 불필요 | 성공(기본/전부/최소) | 같은 스케치를 두 보드에 |
| `TPL_03_BT_Master` | [자체] | HC-06(Serial3) 명령·응답 | 교재 13-3 구조 | HC-06 TXD-D6, RXD-D7, 9600 | 불필요 | 성공(기본/전부/최소) | 줄바꿈 없는 앱도 처리 |
| `TPL_04_LoRa_Master_A` | [자체] | LoRa 게이트웨이 116: 시리얼 입력 → B, B 응답 표시 | LORA_PROTOCOL §3 | RYLR896 TXD-D6, RXD-D5 | 불필요 | 성공(기본/전부/최소/LOCAL_TEST) | B와 같은 뼈대, 주소만 다름 |
| `TPL_04_LoRa_Master_B` | [자체] | LoRa 엔드노드 115: 명령 실행·회신, 터치/자동 보고 | LORA_PROTOCOL §3 | RYLR896 TXD-D6, RXD-D5 | 불필요 | 성공(기본/전부/최소) | A↔B 대조 완료 |
| `TPL_05_MultiChannel` | [자체] | 시리얼 + (UART/BT/LoRa 중 하나) 동시, 답은 온 쪽으로 | 위 통신 블록 결합 | CH2_TYPE 1/2/3 | 불필요 | 성공(CH2 1/2/3, 전부/최소) | 시리얼 `>`로 시작 = 상대에게 |
| `TPL_06_IO_Blocks_Check` | [자체] | 부품 점검 + 입력·타이밍 블록(PIR, HW 인터럽트, Ticker, Timer1, RC522 UID, DeepSleep) | 교재 5·8·9·11·15장 | 기본 D4/D7/A0/RC522 | 불필요 | 성공(기본/전부/RST 255) | 배선 확인용으로도 사용 |
| `TPL_D1_LoRa_DHT_to_LCD_B` | [자체] 데모 | B 115: DHT22 5초마다 A로, 요청 응답 | TPL_04_B 블록 교체 | DHT22 D7, LoRa D6/D5 | 불필요 | 성공 | 코드 수정 0줄 |
| `TPL_D1_LoRa_DHT_to_LCD_A` | [자체] 데모 | A 116: 받은 온습도 LCD 표시 | TPL_04_A 블록 교체 | LCD D1/D2, LoRa D6/D5 | 불필요 | 성공 | 표시 1줄 수정 `[D1 수정]` |
| `TPL_D2_BT_RGB_PWM` | [자체] 데모 | 폰으로 LED·PWM·RGB 제어 + 새 명령 BRIGHT | TPL_03 블록 교체, 회로 교재 13.25 | HC-06 D6/D7, LED D5, RGB D1/D2/D3 | 불필요 | 성공 | 핀 4줄 + 명령 1개 `[D2 추가]` |
| `TPL_D3_UART_Calc_B` | [자체] 데모 | 계산 보드: 식 계산 → LCD + `RES=46` 회신 | TPL_02 블록 교체 | UART D5/D6, LCD D1/D2 | 불필요 | 성공 | 프레임 2줄(평문 응답) |
| `TPL_D3_UART_Calc_A` | [자체] 데모 | 입력 보드: 식 전송, "결과: 46" 출력 | TPL_02 블록 교체 | UART D5/D6 | 불필요 | 성공 | 표시 2줄 `[D3 수정]` |

문서: **BLOCKS.md**(복사용 블록 — 전부 컴파일된 스케치에서 자동 추출) · **PIN_COMBINATIONS.md**(결합별 핀표 12종, 자동 충돌 검사)

---

## 3. 뼈대 구조 (모든 템플릿 동일 — 통신 블록만 다름)

```
setup()  → Serial.begin(115200) → initComm()(통신 블록) → initDevices()(USE_=1 장치만) → showLCD("Ready") → printHelp()
loop()   → receiveFrame()            통신 채널에서 한 줄 → parseFrame() → sensorName / sensorValue
           → processFrame(cmd, val)  [명령 처리] LED/PWM/RGB/SERVO/GET/CALC/LCD/RESET → 실행
                                     [응답/표시]  TEMP/HUMI/DHT/LIGHT/POT/RES/ERR/ACK/TOUCH → 표시만(회신 안 함 = 핑퐁 방지)
              → sendFrame(cmd, val)  @CMD#VAL! (REPLY_FRAME 0 → CMD=VAL) 를 명령이 온 곳(replyTo)으로
              → showLCD(1줄, 2줄)    LCD 16칸 공백 채움, "°" 자동 변환, 시리얼에도 [LCD] 출력
           → serialMonitorInput()    TPL_02~04: 시리얼 입력을 상대에게 전달 (LOCAL_TEST 1이면 직접 처리)
           → checkEvents()           USE_TOUCH: 누를 때마다 @TOUCH#n! / USE_AUTO: AUTO_MS마다 @AUTO_ITEM#값!
```

| 통신 블록 함수 (4개, 모든 통신 동일 이름) | Serial | UART | BT | LoRa |
|---|---|---|---|---|
| `initComm()` | 안내만 | `Serial2.begin(UART_BAUD)` | `Serial3.begin(BT_BAUD)` | `loraSetup()` (교수님 AT 순서) |
| `commSend(msg)` | `Serial.println` | `Serial2.println` | `Serial3.println` | `loraSend(PEER_ADDRESS, msg)` |
| `commReceive()` | `readStringUntil('\n')` | 〃 (Serial2) | 끝 문자·줄바꿈·300ms | `loraReceive()` (+RCV 길이 필드 파싱) |
| `serialMonitorInput()` | 없음 | 상대에게 전달 | 폰으로 전달 | 상대에게 전달 |

**받는 형식** (전부 같은 결과): `@LED#1!` = `!LED@ON#`(ALT) = `LED ON` = `LED=1` = `led on` · 계산식 `12+34`, `-3.5*2`, `7/0` → CALC · 숫자만 `3` → NUM · `reset` → RESET · `DHT`/`TEMP`(값 없음) → 조회 요청
**보내는 형식**: `@ACK#LED!`, `@TEMP#24.5!`, `@DHT#24.5,40.1!`, `@RES#46!`, `@ERR#DIV0!`, `@ERR#UNKNOWN!` (REPLY_FRAME 0 → `RES=46`)
**프레임 바꾸기**: `FRAME_START/SEP/END` 세 줄을 `'!' '@' '#'` → 과제 13주 `!CMD@VAL#` 형식 (컴파일 확인됨)

| 스위치 | 명령(예) | 기본 핀 |
|---|---|---|
| USE_LED / USE_PWM | `LED ON` `LED TOGGLE` / `PWM 512` | LED_PIN D4(온보드, 부논리) |
| USE_RGB | `RGB RED` `RGB 2` `RGB 255,0,128` `RGB 255000128` | D7/D8/D3 |
| USE_SERVO | `SERVO 90` | D7 |
| USE_DHT / USE_TMP36 | `GET TEMP` `GET HUMI` `GET DHT` / `GET TMP` | D7 / A0 |
| USE_POT / USE_LIGHT | `GET POT` / `GET LIGHT` | A0 / I2C D1·D2 |
| USE_LCD | `LCD Hello` `LCD 1줄,2줄` (모든 표시가 LCD로) | I2C D1·D2, 0x27 |
| USE_CALC | `12+34` `CALC 7/2` `ADD 12,34` | – |
| USE_TOUCH / USE_AUTO | (이벤트) `@TOUCH#n!` / (주기) `@DHT#t,h!` | D0 / – |
| 항상 | `RESET`, `HELP` | – |

---

## 4. 문제 → 수정 예시

### 4-1. 과제 14주형 [확정: task/14.png] — LoRa + 터치 카운트 + LCD + RGB + reset
> 문제: 게이트웨이(1184, 터치스위치)는 터치(HIGH→LOW)마다 숫자 1 증가해 엔드노드로 전송. 엔드노드(1183, 문자 LCD + RGB)는 LCD에 숫자, RGB는 꺼짐→R→G→B→꺼짐. 엔드노드 시리얼에서 `reset` → LCD 0, RGB 꺼짐, 게이트웨이 카운트 초기화. 920.9MHz, NETWORKID 6.

**0단계 분해**: 통신 = LoRa / 입력 = 터치(게이트웨이) / 출력 = LCD + RGB(엔드노드) / 메시지 = 게이트웨이→엔드노드 숫자, 엔드노드→게이트웨이 reset

**게이트웨이 1184** — `TPL_04_LoRa_Master_A` 복사 (코드 수정 0줄, 값만 변경)
```cpp
#define MY_ADDRESS   1184      // [시험 수정 구간: 통신]
#define PEER_ADDRESS 1183
#define USE_LED     0          // [기능 스위치] D4를 터치에 쓰므로 온보드 LED 끔
#define USE_PWM     0
#define USE_POT     0
#define USE_CALC    0
#define USE_TOUCH   1          // 터치 → @TOUCH#n! 전송 (TOUCH_ON_RELEASE 1 = HIGH→LOW, 과제 조건과 같음)
#define TOUCH_PIN        D4    // [핀·상수] 교재 터치 핀
```
→ 엔드노드가 보낸 `@RESET#!`은 기본 RESET 명령이 `touchCount = 0` 처리 (명령 표에 이미 있음).

**엔드노드 1183** — `TPL_04_LoRa_Master_B` 복사
```cpp
#define MY_ADDRESS   1183      // [시험 수정 구간: 통신]
#define PEER_ADDRESS 1184
#define LOCAL_TEST   1         // 시리얼의 reset을 이 보드에서 직접 처리
#define USE_LED     0          // [기능 스위치]
#define USE_PWM     0
#define USE_POT     0
#define USE_CALC    0
#define USE_LCD     1          // RGB 핀은 기본값 D7/D8/D3 그대로 (PIN_COMBINATIONS C02)
#define USE_RGB     1
```
응답/표시 처리 1줄 수정 + RESET 명령에 2줄 추가:
```cpp
  if (cmd == "TOUCH" || cmd == "NUM") { showLCD("Count:", val); RGBLED_Display(val.toInt() % 4); return; }  // [예시 수정] 0꺼짐 1R 2G 3B
```
```cpp
    if (REPLY_ACK) sendFrame("ACK", "RESET");
    replyTo = TO_COMM;                      // [예시 추가] 게이트웨이에도 알림
    sendFrame("RESET", "");                 // [예시 추가] → 게이트웨이 touchCount = 0
    return;
```
배선: PIN_COMBINATIONS.md C01(게이트웨이: LoRa D6/D5 + 터치 D4) / C02(엔드노드: LoRa D6/D5 + LCD D1/D2 + RGB D7/D8/D3).
예상 화면: `[게이트웨이] 터치 입력 횟수 : 3 / [송신] @TOUCH#3!` → `[엔드노드] [수신] @TOUCH#3! / [LCD] Count: | 3 / 파란색 LED ON` → 엔드노드 `reset` → `[LCD] Count: | 0 / LED 끄기 / [송신] @RESET#!` → `[게이트웨이] [수신] @RESET#! / [LCD] Count: | 0`
- 이 두 판은 `_build/variants/V_EX_task14_gateway`, `V_EX_task14_endnode`로 **컴파일 성공** 확인 (하드웨어 미검증).
- 과제처럼 "숫자만" 보내야 하면 게이트웨이 `checkEvents()`의 `sendFrame("TOUCH", ...)`을 `commSend(String(touchCount));`로 바꾸면 엔드노드가 NUM으로 받는다(수정 1줄, 같은 표시 줄이 처리).

### 4-2. 작년 기말형 [선배] → LoRa 대체 [예상] — A에서 식 입력, B가 계산해 LCD 표시 후 결과 회신, A도 LCD 표시
- A: `TPL_04_LoRa_Master_A` → `USE_LCD 1`, 나머지 장치 0 / B: `TPL_04_LoRa_Master_B` → `USE_CALC 1`, `USE_LCD 1`, 나머지 0. **코드 수정 0줄** (B 명령-CALC가 LCD에 `12+34` / `= 46` 표시 후 `@RES#46!`, A 응답 표시가 `Result: 46`).
- UART판은 TPL_D3_UART_Calc_A/B 그대로.

### 4-3. 빠른 대응표
| 문제 문장 | 바꿀 곳 |
|---|---|
| "주소를 학번/전화번호로" | `MY_ADDRESS`, `PEER_ADDRESS` (0~65535) |
| "`!GET@dhtTEMP#` 받으면 `!dhtTEMP@24.5#` 응답" (과제 13주형) | FRAME 3줄 `'!' '@' '#'` + 명령 표에 `if (cmd == "GET" && V == "DHTTEMP") { sendFrame("dhtTEMP", readTemp()); return; }` — **명령-GET 블록보다 위에** 붙임 (받은 값은 대문자 V로 비교, 보내는 이름은 그대로) |
| "온도가 30도 넘으면 빨강" | `checkEvents()` 또는 GET 처리 뒤에 `if (readTemp().toFloat() > 30) RGBLED_Display(1);` |
| "5초마다 자동 전송" | `USE_AUTO 1`, `AUTO_MS 5000`, `AUTO_ITEM "DHT"` |
| "LCD 2행에 결과" | `showLCD("1행", "2행")` 문구만 수정 |
| "버튼 누르면 상대 LED 토글" | `USE_TOUCH 1` 후 `checkEvents()`의 `sendFrame("TOUCH", ...)` → `sendFrame("LED", "TOGGLE")` |

---

## 5. 문제 해결 요약
- 아무 응답 없음: 시리얼 모니터 115200 / "새 줄" 확인 → `HELP` 입력. LoRa는 두 보드 NETWORK_ID 같고 주소 교차(A의 PEER = B의 MY)인지.
- `[핀 경고]` 출력: 같은 핀을 두 장치가 씀 → PIN_COMBINATIONS.md대로 핀 변경.
- `@ERR#UNKNOWN!`: 명령 이름이 표에 없음(대문자 비교) 또는 해당 USE_가 0.
- `@ERR#NO_TEMP!`: USE_DHT/USE_TMP36이 0이거나 DHT 읽기 실패("DHT 센서 읽기 실패 !").
- LCD에 아무것도 안 나옴: `LCD_ADDR` 0x27 ↔ 0x3F, 백팩 가변저항(명암), USE_LCD 1 확인. 한글은 LCD에 안 나옴.
- 업로드/부팅 실패: D3/D4/D8 연결 선을 잠시 빼고 리셋 (부팅핀).
- SoftwareSerial 115200(LoRa) 수신이 깨지면: 08_오류해결 참조 (LoRa는 모듈 기본 115200 유지가 강의 설정).

---

## 6. 검증 내역 (2026-12-05)
- 컴파일: `arduino-cli --config-file _toolchain/arduino-cli.yaml compile -b esp8266:esp8266:nodemcuv2` (esp8266 3.1.2). 결과 `_build/compile_result.txt`.
- 스케치 12개 + 변형 24개: 마스터 6종 각각 USE_ 전부 켜기·전부 끄기, TPL_01 `!CMD@VAL#`·평문 끔(REPLY_FRAME 0), TPL_04_A LOCAL_TEST, TPL_05 CH2_TYPE 1/2(+전부 켜기), TPL_06 전부 켜기·RC522 RST 255, 과제 14주 예시 2종, BLOCKS 추출용 stripped 2종.
- A/B 대조: TPL_04 A↔B(주소 116↔115, NETWORKID 6, 프레임 `@#!`, 응답 명령 이름 TEMP/HUMI/DHT/POT/RES/ERR/ACK/TOUCH가 A의 응답 표시 표에 모두 있음), TPL_D1 A↔B(`@DHT#t,h!` ↔ DHT 표시 줄), TPL_D3 A↔B(평문 `RES=46`/`ERR=DIV0` ↔ `=` 기준 평문 해석 → RES/ERR 표시 줄).
- 하드웨어 실행: **안 함** (실제 하드웨어 검증 필요).

## 7. `_build/` (시험장에서는 필요 없음)
- `gen.js`: `src/master_base.ino.txt`(공통 뼈대) + `src/comm/*.txt`(통신 블록) → TPL_01~05, `src/io_check.ino.txt` → TPL_06, `demos.js` → TPL_D*, 컴파일 변형 → `variants/`. `node gen.js --verified`
- `compile_all.sh`: 전부 컴파일 → `compile_result.txt`, 로그 `logs/`
- `blocks.js`: BLOCKS.md 생성 (`src/BLOCKS.src.md`의 자리표시자를 컴파일된 스케치의 블록으로 채움 → 문서와 코드가 항상 같음)
- `pins.js`: PIN_COMBINATIONS.md 생성 + 핀 충돌 자동 검사
- 템플릿 .ino를 직접 고쳤다면 `gen.js`를 다시 돌리면 덮어써지므로 주의 (원본은 `_build/src/`).
