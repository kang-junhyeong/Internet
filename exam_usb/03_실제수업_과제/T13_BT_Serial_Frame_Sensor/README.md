# T13 — 과제 13주(1) : 스마트 폰과 시리얼 모니터를 사용한 센서 제어

분류: **[자체] 과제 해답(자체 작성)** · 근거: `09_자료분석_검증보고서/survey/TASKS.md` "13.png", `survey/CH12_13_Serial_BT.md`, `original_code/CH13/`

## 1. 원본 요구사항 (TASKS.md 인용, task/13.png)
> - 제목: **과제 13주(1) : 스마트 폰과 시리얼 모니터를 사용한 센서 제어**
> - • 내 핸드폰이 010-9080-1183인 경우, BT이름: khj9080, BT비밀번호: 1183, 통신속도: 57600
> - • LED, DHT22 온습도 센서, I2C LCD 센서 이용
>
> | 시작문자(!) | 센서 명 | 구분자(@) | 센서 제어값 | 종료문자(#) |
> |---|---|---|---|---|
> | ! | LED | @ | ON or OFF | # |
> | ! | LEDPWM | @ | 0~1023 | # |
> | ! | GET | @ | dhtTEMP | # |
> | ! | dhtTEMP | @ | VALUE | # |
> | ! | GET | @ | dhtHUMI | # |
> | ! | dhtHUMI | @ | VALUE | # |
>
> - • 프레임 전송은 시리얼모니터와 스마트 폰에서 할 수 있음 (수신 센서명과 센서 제어 값을 LCD에 표시)
> - [LCD 그림] 1행 `SENSOR: dhtTEMP` / 2행 `VALUE : 26°C` (센서명·값은 9열부터)
> - [블루투스] ▪ BT 설정 (BT이름: khj9080, BT비밀번호: 1183, 통신속도: 57600) ▪ 소프트시리얼 객체명 : Serial3

## 2. 해석 (이 폴더의 결정)
| 항목 | 결정 |
|---|---|
| 프레임 | `!센서명@값#`. 문자 단위 파서(`feedChar`) — 한 줄에 여러 프레임, 줄 끝 없는 BT 앱 입력 모두 처리 |
| 입력 경로 | 시리얼 모니터(`Serial`, 115200) + 스마트폰(`SoftwareSerial Serial3(12, 13)`, 57600) **양쪽을 같은 `processFrame()`** 으로 |
| GET 응답 | **요청이 온 쪽으로** `!dhtTEMP@26.3#` 회신 (미지정 → `REPLY_TO_BOTH = true` 로 양쪽 회신 가능) |
| `!dhtTEMP@값#` 수신 | 표의 응답형 프레임을 받으면 LCD 에 표시만 (상대가 값을 보내 주는 문제 대비) |
| LCD | 1행 `SENSOR: ` + 이름(9열부터), 2행 `VALUE : ` + 값(9열부터). 온도는 `(char)223` = '°' + `C`, 습도는 `%` |
| LCD 소수 자리 | 그림 "26°C" 에 맞춰 `LCD_DECIMALS = 0`, 응답 프레임은 `REPLY_DECIMALS = 1` |
| LED / LEDPWM | 같은 LED 한 개(D5). `analogWriteRange(1023)` 필수(코어 3.x 기본 255) |
| 오류 | `[무효] 이유` 출력 + 보낸 쪽에 `!ERR@코드#` (FORMAT/LED/LEDPWM/GET/NAME/LENGTH), LCD `SENSOR: ERR` |
| BT 이름/PIN | **자기 번호로**: 010-AAAA-BBBB → 이름 `이니셜+AAAA`(예 khj9080), PIN `BBBB`(예 1183) |

## 3. 회로 연결표 (T13_01)
| 부품 | 핀 | NodeMCU |
|---|---|---|
| HC-06 | VCC / GND | 3V3 (5V 전용 모듈이면 VIN) / GND |
| HC-06 | TXD → | **D6 (GPIO12)** = RxPin |
| HC-06 | RXD ← | **D7 (GPIO13)** = TxPin |
| I2C LCD | SCL / SDA | **D1 / D2** |
| LED (+220Ω~1kΩ) | 애노드 | **D5 (GPIO14)** (PWM) |
| DHT22 | DATA / VCC / GND | **D3 (GPIO0)** / 3V3 / GND (4핀 센서면 DATA-3V3 10kΩ 풀업) |

- **DHT22 를 D3 에 둔 이유**: 표준 D7 은 HC-06(TxPin)과 충돌, D1/D2 = LCD, D5 = LED, D6 = HC-06 → 남는 D3. D3(GPIO0)는 부팅 시 HIGH 여야 하는데 DHT22 데이터선은 풀업으로 평소 HIGH → 정상 부팅.
- 대안: D4(GPIO2, 부팅 시 HIGH 필요, 온보드 LED 공유) (D0(GPIO16)은 **DHT 불가** — 코어가 INPUT_PULLUP을 무시해 외부 풀업이 있어도 실패, 검수 수정). `DHTPIN` 만 바꿈.

## 4. HC-06 설정 (BT 이름 khj9080 / PIN 1183 / 57600) — 과제 전에 1번만
1. `02_교재_강의_기본실습/CH13_Bluetooth/CH13_01_BT_ATcommand` 업로드 (Serial3 9600 = 공장값). 폰과 **페어링 안 된 상태**(HC-06 LED 깜박임)여야 AT 명령이 먹음.
2. 시리얼 모니터 115200, 줄 끝 **"새 줄"** (HC-06 은 줄 끝 문자를 받지 않음 — 코드가 `\n` 앞까지만 보냄. "Both NL & CR" 이면 `\r` 이 섞여 실패).
3. 입력 → 응답:
   | 입력 | 응답 | 의미 |
   |---|---|---|
   | `AT` | `OK` | 통신 확인 |
   | `AT+NAMEkhj9080` | `OKsetname` | BT 이름 (자기 이니셜+번호 가운데 4자리) |
   | `AT+PIN1183` | `OKsetPIN` | 비밀번호 (번호 끝 4자리, 기본 1234) |
   | `AT+BAUD7` | `OK57600` | 속도 57600 (4=9600, 6=38400, 7=57600, 8=115200) |
4. **BAUD 를 바꾼 뒤에는 모듈이 57600 으로만 대답** → 다시 AT 를 치려면 CH13_01 의 `Serial3.begin(9600)` 을 57600 으로 고쳐 올리거나 `_EXTRA_자체제작/CH13_X01_BT_ATRelay_Baud` 사용.
5. 폰: 설정 → 블루투스 → `khj9080` 페어링(PIN 1183) → "Serial Bluetooth Terminal" 등 앱에서 연결 → `!LED@ON#` 전송.
- 펌웨어가 다른 HC-06(“+NAME=” 형식, 줄 끝 CR LF 필요)도 있음: `AT+NAME=khj9080`, `AT+PSWD=1183`(또는 `AT+PIN=1183`), `AT+UART=57600,0,0` 를 "Both NL & CR" 로 시도.

## 5. 입력 / 예상 출력 (T13_01)
```
[시리얼 모니터 입력]          [시리얼 모니터 출력]                                    [LCD]
!LED@ON#                      [Serial] !LED@ON# → LED ON                              SENSOR: LED     / VALUE : ON
(폰) !LEDPWM@512#             [BT] !LEDPWM@512# → PWM 512                             SENSOR: LEDPWM  / VALUE : 512
(폰) !GET@dhtTEMP#            [BT] !GET@dhtTEMP#                                      SENSOR: dhtTEMP / VALUE : 26°C
                                      → BT 로 응답 !dhtTEMP@26.3#   (폰 앱에 !dhtTEMP@26.3#)
!GET@dhtHUMI#                 [Serial] !GET@dhtHUMI#  → 응답 !dhtHUMI@40.1#            SENSOR: dhtHUMI / VALUE : 40%
!LEDPWM@2000#                 [무효] (Serial) LEDPWM@2000 : LEDPWM 값은 0~1023  → !ERR@LEDPWM#    SENSOR: ERR / VALUE : LEDPWM
!LED@ON                       [무효] (Serial) !LED@ON : 종료문자 '#' 없음 → !ERR@FORMAT#
!LED@OFF#!GET@dhtHUMI#        두 프레임 차례로 처리
```

## 6. 바뀔 수 있는 조건 → 수정 위치
| 바뀌는 조건 | 수정 위치 |
|---|---|
| 프레임 기호 (예 `@CMD#VAL!`) | `START_CH` / `SEP_CH` / `END_CH` |
| BT 속도 (38400/9600) | `BT_BAUD` (+ HC-06 `AT+BAUD6`/`AT+BAUD4`) |
| LED·DHT 핀 | `LED_PIN`, `DHTPIN` |
| 센서명 추가 (예 `!GET@LIGHT#`, `!RGB@255,0,0#`) | `[시험 수정 구간: 명령 처리]` 에 `else if (name == ...)` |
| LCD 값 소수 1자리 | `LCD_DECIMALS = 1` |
| 응답을 시리얼·폰 양쪽에 | `REPLY_TO_BOTH = true` |
| 폰 앱이 줄 단위로만 표시 | `sendTo()` 의 `Serial3.print(msg)` → `Serial3.println(msg)` |
| DHT11 사용 | `DHTTYPE DHT11` |

## 7. 예상 응용 문제 + 응용 코드
**① `!GET@ALL#` → 온도·습도 동시 응답** (`getResponse()` 에 추가)
```cpp
else if (what == "ALL") {
  float t = dht.readTemperature(), h = dht.readHumidity();
  sendTo(src, String(START_CH) + "dhtTEMP" + SEP_CH + String(t, 1) + END_CH +
              String(START_CH) + "dhtHUMI" + SEP_CH + String(h, 1) + END_CH);
  lcdShow("dhtTEMP", String(t, 0) + (char)223 + "C " + String(h, 0) + "%");
  return;
}
```
**② 주기 자동 전송 `!AUTO@5#` (5초마다 온도를 폰으로)**: 전역 `unsigned long autoMs = 0, lastAuto = 0;` → `processFrame` 에 `else if (name == "AUTO") autoMs = value.toInt() * 1000UL;` → `loop` 에 `if (autoMs > 0 && millis() - lastAuto >= autoMs) { lastAuto = millis(); getResponse(SRC_BT, "dhtTEMP"); }`

**③ 임계값: 온도 30도 이상이면 LED 자동 ON** — `getResponse` 온도 분기 뒤 `digitalWrite(LED_PIN, v >= 30 ? HIGH : LOW);`

**④ BT 대신 LoRa 로 같은 프레임** → **T13_02 쌍** (A 시리얼 입력 → LoRa → B 처리·LCD → `!dhtTEMP@26.3#` / `!ACK@LED#` 회신).

**⑤ RGB LED 제어 `!RGB@255,0,128#`**: `int c1 = value.indexOf(','), c2 = value.indexOf(',', c1 + 1);` → `analogWrite(R, value.substring(0, c1).toInt() * 4)` … (핀은 D1/D2 가 LCD 이므로 LoRa 없는 보드에서는 D5/D6/D7 중 남는 핀 — HC-06 이 D6/D7 이면 RGB 는 D5/D8/D0 등으로 재배치, D0 는 PWM 불가)

## 8. DHT22 이상값(예: 140.7°C, 습도 54.0%) 점검 절차
수업 중 온도가 140.7°C 처럼 터무니없이 나오고 습도는 54.0% 로 그럴듯하게 나온 사례 대비. 위에서부터 차례로 확인:
1. **DHTTYPE 불일치** — 코드 `#define DHTTYPE DHT22` 인데 실제 센서가 DHT11(파란색, 작음)이거나 그 반대(흰색 DHT22/AM2302). 형식이 달라 숫자가 엉뚱하게 해석됨. 진단 스케치의 "DHT22 해석/DHT11 해석" 중 어느 쪽이 상식적인지 보면 바로 구분됨.
2. **배선** — VCC/DATA/GND 순서(4핀: 1 VCC, 2 DATA, 3 NC, 4 GND, 그물망 정면 기준 왼쪽부터; 3핀 모듈은 인쇄 확인). DATA 가 다른 장치(HC-06 TX D7 등)와 같은 핀에 꽂혀 있지 않은지.
3. **전원 3.3V** — VCC 를 3V3 에. 브레드보드 전원 레일 끊김(긴 브레드보드 중간 끊김) 확인. 전압이 낮으면 비트 오류 → 엉뚱한 값.
4. **풀업 10kΩ** — 모듈형(보드에 저항 있음)이 아닌 4핀 센서는 DATA–3V3 사이 10kΩ 필수. D0(GPIO16)에는 DHT를 연결하지 말 것(동작 불가). 진단 스케치 시작 시 "대기 레벨 = HIGH" 가 나와야 정상.
5. **읽기 간격 ≥ 2초** — DHT22 는 2초에 한 번만 측정. `readTemperature()` 를 너무 자주(예 loop 마다) 부르면 라이브러리가 이전 값을 돌려주거나 실패. 측정 주기를 `millis()` 로 2초 이상.
6. **라이브러리** — "DHT sensor library"(Adafruit) + "Adafruit Unified Sensor" 가 설치되어 있는지, 다른 DHT 라이브러리(이름이 같은 `DHT.h`)가 먼저 잡히지 않는지(컴파일 출력의 "Multiple libraries were found for DHT.h" 경고 확인).
7. **NaN 검사** — `if (isnan(t) || isnan(h))` 로 실패를 걸러야 함. 실패값을 그대로 출력하면 이상하게 보임.
8. **다른 핀으로** — D3 → D4 → D7 등으로 옮겨 시험 (진단 스케치는 시리얼 `p4`, `p7` 로 즉석 변경). 특정 핀에서만 이상하면 그 핀 배선/부팅 핀 문제.
9. **섭씨/화씨** — `readTemperature()` = `readTemperature(false)` = 섭씨. `readTemperature(true)` 는 화씨(140.7°F = 60.4°C). `computeHeatIndex(t, h)` 는 기본이 화씨 입력이므로 섭씨면 `computeHeatIndex(t, h, false)`. 출력 변수가 섞이지 않았는지 확인.
10. **체크섬** — 진단 스케치의 RAW 5바이트 "체크섬 불일치" 가 반복되면 배선·노이즈·전원 문제(선을 짧게, 다른 점퍼선으로). 체크섬은 맞는데 값이 이상하면 1번(형식) 또는 센서 불량.
11. 그래도 이상하면 **센서 교체**(위조/불량 센서 흔함).

### 진단 스케치 `T13_X_DHT22_Diagnostic` 사용법
- 업로드 → 시리얼 115200(새 줄). 2.5초마다 `[RAW 1.1ms]` → `[RAW 20ms]` → `[LIB DHT22]` → `[LIB DHT11]` 반복.
- 1.1ms 시작신호에 응답하고 DHT22 해석이 상식적 → DHT22 정상. 20ms 에만 응답하고 DHT11 해석이 상식적 → **DHT11 센서**(코드 DHTTYPE 을 DHT11 로).
- 예: RAW `02 1C 01 07 26` → DHT22 해석 습도 54.0%, 온도 26.3°C (정상), DHT11 해석 습도 4.8%, 온도 1.7°C.

## 9. 스케치 표
| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| T13_01_BT_Serial_Frame_LCD | [자체] 과제 해답 | Serial+BT(Serial3 57600) 프레임 → LED/PWM/DHT22 GET 응답, LCD SENSOR/VALUE 9열 | 13.png, CH13-01/03, CH13_X02 | HC-06 D6/D7, LCD D1/D2, LED D5, DHT22 D3 | 불필요 | 성공 | **기본 제출용** |
| T13_02_LoRa_Frame_A_Gateway | [자체] 과제 해답(변형) | 시리얼 프레임 → LoRa 송신, 응답 해석, GET 3초 타임아웃 | LORA_PROTOCOL §4 | RYLR896 D6/D5 | 불필요 | 성공 | 주소 116 |
| T13_02_LoRa_Frame_B_EndNode | [자체] 과제 해답(변형) | LoRa+시리얼 프레임 처리, LCD, `!ACK@LED#`/`!dhtTEMP@..#` 회신 | 13.png, §5 | RYLR896 D6/D5, LCD D1/D2, LED D7, DHT22 D3 | 불필요 | 성공 | 주소 115 |
| T13_X_DHT22_Diagnostic | [자체] 보조 | DHT RAW 5바이트·체크섬, DHT22/DHT11 두 해석, 라이브러리 값, 핀 즉석 변경 | 자체 | DHT DATA D3(기본) | 불필요 | 성공 | 140.7°C 이상값 점검용 |

검증 상태: 모두 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요.

### A/B 프로토콜 대조 (T13_02)
| A 주소 | B 주소 | A→B | B→A | 줄 끝 |
|---|---|---|---|---|
| 116 | 115 | `!LED@ON#`, `!LED@OFF#`, `!LEDPWM@n#`, `!GET@dhtTEMP#`, `!GET@dhtHUMI#` (A 는 `!`로 시작, `@` 포함, `#`로 끝나야 송신) | `!ACK@LED#`, `!ACK@LEDPWM#`, `!dhtTEMP@v#`, `!dhtHUMI@v#`, `!ERR@코드#` (A `parseReplies` 가 모두 해석) | 새 줄 |
- 프레임 문자(`!`,`@`,`#`)·NETWORK_ID 6 양쪽 동일 확인.
