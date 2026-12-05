# T14 — 과제 14주(1) : LoRa를 사용한 센서 제어 (★ 가장 중요 — LoRa 출제 확정)

분류: **[자체] 과제 해답(자체 작성)** · 근거: `09_자료분석_검증보고서/survey/TASKS.md` "14.png", `04_LoRa_집중대비/LORA_PROTOCOL.md`

## 1. 원본 요구사항 (TASKS.md 인용, task/14.png)
> - 제목: **과제 14주(1) : LoRa를 사용한 센서 제어**
> - · 엔드노드 LoRa 모듈 주소 : 1183(전화번호)
>   - 문자 LCD, RGB LED 연결
> - · 게이트웨이 LoRa 모듈 주소 : 1184(전화번호+1)
>   - 터치스위치 연결
> - · LoRa 모듈 RF 주파수 : 920.9MHz, 네트워크 ID : **6,7,8**로 설정 ("6,7,8" 빨간 글씨)
> - · 동작 :
>   - 게이트웨이에서 터치스위치 입력(HIGH->LOW)마다 숫자 1 증가하여 엔드노드로 전송
>   - 엔드노드는 문자 LCD에 숫자를 표시하고, RGB LED(꺼짐->R->G->B->꺼짐) 표시
>   - 엔드노드 시리얼모니터에서 reset 을 입력하고 보내면, 문자 LCD에 0을 RGB LED는 꺼짐, 게이트웨이로 보내 터치입력을 초기화 (줄바꿈 옵션 "새줄(NL)"로 통신속도를 115200)

## 2. 해석 (이 폴더의 결정)
| 항목 | 결정 | 이유 |
|---|---|---|
| 보드 | 게이트웨이(A) 1184 = 터치, 엔드노드(B) 1183 = LCD + RGB | 슬라이드 그대로 |
| 주소 | `MY_ADDRESS`/`PEER_ADDRESS` 상수 (교수 예 1183/1184) | **자기 전화번호 끝 4자리로 바꿔야 함**(엔드노드 = 끝 4자리, 게이트웨이 = +1). RYLR896 주소 범위 0~65535 |
| 주파수 | `AT+BAND=920900000` (Hz) | 교재 14장 설정 그대로 |
| NETWORKID "6,7,8" | 기본 **6**, `NETWORK_ID` 상수로 수정 | 6·7·8 중 분반/조별 하나로 추정(확인 불가). **두 보드는 반드시 같은 값** |
| 터치 입력 | HIGH→LOW(터치 순간) = 하강 에지. 폴링판(T14_01_A)과 인터럽트판(T14_02_A) | 슬라이드 "(HIGH->LOW)마다" |
| 전송 데이터 | 카운트 숫자 문자열 `"3"` (`AT+SEND=1183,1,3`) | 가장 단순. 프레임판은 `@CNT#3!` |
| 색 | **받은 숫자 % 4** → 0 꺼짐, 1 R, 2 G, 3 B (4 → 꺼짐, 5 → R …) | "꺼짐->R->G->B->꺼짐" 순환. 숫자 기준이라 패킷을 하나 놓쳐도 다음 숫자에서 맞춰짐 |
| LCD 표시 | 1행 `Count : 3` | 표시 형식 미지정 → `LCD_LABEL` 로 변경 가능 |
| reset | 엔드노드 시리얼 `reset` → LCD 0, RGB 꺼짐, 게이트웨이에 `"reset"` 전송 → 게이트웨이 카운트 0 | reset 메시지 형식 미지정 → 평문 "reset" |
| 시리얼 | 115200, **새 줄**(NL). `trim()` 으로 "Both NL & CR" 도 동작 | 슬라이드 밑줄 |

## 3. 회로 연결표 (LORA_PROTOCOL §5 "LoRa + LCD + RGB")
### 게이트웨이 (A, 1184)
| 부품 | 핀 | NodeMCU |
|---|---|---|
| RYLR896 | VDD / GND | 3V3 (5V 금지) / GND |
| RYLR896 | TXD → | **D6 (GPIO12)** = RxPin |
| RYLR896 | RXD ← | **D5 (GPIO14)** = TxPin |
| 터치스위치(IM120710023) | S / V / R | **D4 (GPIO2)** / 3V3 / GND (터치 없음 HIGH, 터치 LOW) |

### 엔드노드 (B, 1183)
| 부품 | 핀 | NodeMCU |
|---|---|---|
| RYLR896 | VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| I2C LCD 16x2 (0x27) | SCL / SDA / VCC / GND | **D1** / **D2** / VIN(5V, 흐리면) 또는 3V3 / GND |
| RGB LED (캐소드 공통) | R / G / B (각 220Ω) | **D7 (GPIO13) / D8 (GPIO15) / D3 (GPIO0)**, 공통(긴 다리) → GND |

- 교재 표준 RGB 핀 D1/D2/D3 는 **D1/D2 가 LCD(I2C)** 라서 못 씀 → R=D7, G=D8, B=D3.
- D8 은 부팅 시 LOW, D3·D4 는 부팅 시 HIGH 여야 함. LED+저항, 평소 HIGH 인 터치 출력은 보통 문제없음. **리셋 순간 터치 금지.** 부팅이 안 되면 B 를 D0 로 옮기고 `BLUE_PIN D0`.
- 애노드 공통 RGB 면 `COMMON_ANODE = true` (공통 다리를 3V3 에).

## 4. 입력 / 예상 출력 (두 모니터)
```
[게이트웨이 1184 모니터]                   [엔드노드 1183 모니터]                         [B LCD]      [B RGB]
LoRa Ready !!                              LoRa Ready !! → LCD 0, RGB 꺼짐                 Count : 0    꺼짐
(터치) [터치] 카운트 1                       [수신] 1 (from 1184, RSSI -41) → LCD 1, RGB 빨강(R)   Count : 1    R
       [송신] 1
(터치) [터치] 카운트 2  / [송신] 2           [수신] 2 ... → LCD 2, RGB 초록(G)               Count : 2    G
(터치) [터치] 카운트 3  / [송신] 3           [수신] 3 ... → LCD 3, RGB 파랑(B)               Count : 3    B
(터치) [터치] 카운트 4  / [송신] 4           [수신] 4 ... → LCD 4, RGB 꺼짐                  Count : 4    꺼짐
                                           > reset (B 모니터에 입력, 새 줄)
                                           > reset → LCD 0, RGB 꺼짐 / [송신] reset          Count : 0    꺼짐
[수신] reset (from 1183, RSSI -40)
터치 입력 초기화 → 카운트 0
(터치) [터치] 카운트 1 / [송신] 1            [수신] 1 ... → LCD 1, RGB 빨강(R)
```
- 무선 원문: 게이트웨이 송신 `AT+SEND=1183,1,1` → 엔드노드 수신 `+RCV=1184,1,1,-41,11`.

## 5. 바뀔 수 있는 조건 → 수정 위치
| 바뀌는 조건 | 수정 위치 (`[시험 수정 구간]` 검색) |
|---|---|
| 내 전화번호 (주소) | 양쪽 `MY_ADDRESS` / `PEER_ADDRESS` (A: 1184/1183, B: 1183/1184) |
| NETWORKID 7 또는 8 | 양쪽 `NETWORK_ID` (반드시 같은 값) |
| 터치 핀 / 극성(손 뗄 때 증가) | A `touchSensorPin`, 폴링판은 `lastTouchState == LOW && touchState == HIGH`, 인터럽트판은 `TOUCH_EDGE RISING` |
| 색 순서 5단계(R→G→B→백색→꺼짐) | B `[시험 수정 구간: 색 규칙]` 에서 `n % 5` 로 (응용 ① 코드) |
| LCD 표시 위치·문구 | B `showCount()` / `LCD_LABEL` |
| RGB 핀 / 애노드 공통 | B `RED_PIN` `GREEN_PIN` `BLUE_PIN` `COMMON_ANODE` |
| LCD 주소 0x3F | B `lcdAddress` |
| reset 문자열 변경(예 "clear") | B 시리얼 비교 `equalsIgnoreCase("reset")` 와 A 수신 비교 둘 다 |
| 프레임 형식 요구 | T14_03 쌍 사용, `FRAME_START/SEP/END` |

## 6. 예상 응용 문제 + 응용 코드
**① 색 5단계 (꺼짐→R→G→B→백색→꺼짐)** — B `showCount()` 색 규칙 교체
```cpp
int c = n % 5;                       // 0 꺼짐, 1 R, 2 G, 3 B, 4 백색
if (c == 0)      RGBLED_Display(0, 0, 0);
else if (c == 1) RGBLED_Display(1, 0, 0);
else if (c == 2) RGBLED_Display(0, 1, 0);
else if (c == 3) RGBLED_Display(0, 0, 1);
else             RGBLED_Display(1, 1, 1);
```
(같은 함수의 `colorName[c]` 출력은 배열을 5개로 늘리거나 해당 줄 삭제)

**② 게이트웨이도 reset 가능 / 게이트웨이에서 현재 값 확인 / 엔드노드 ACK** → 완성본 **T14_04 쌍** (게이트웨이 `reset`·`status`, `ACK=3,BLUE` 회신, 3초 무응답 시 1회 재전송, LCD 2행 `Color : BLUE`).

**③ 터치를 길게(1초) 누르면 감소** — A 폴링판 loop 에 추가
```cpp
static unsigned long pressTime = 0;
if (lastTouchState == HIGH && touchState == LOW) pressTime = millis();          // 누른 순간
if (lastTouchState == LOW && touchState == HIGH && millis() - pressTime > 1000) { // 1초 이상 누름 후 뗌
  if (touchInputNum > 0) touchInputNum--;
  loraSend(PEER_ADDRESS, String(touchInputNum));
}
```
**④ 엔드노드에서 숫자를 직접 입력해 표시(예 "7")** — B 시리얼 처리에 추가: `else if (isNumber(cmd)) { count = cmd.toInt(); showCount(count); loraSend(PEER_ADDRESS, "set" + cmd); }` (A 는 `rx.startsWith("set")` 이면 `touchInputNum = rx.substring(3).toInt();`)

**⑤ RGB 를 PWM 밝기로(카운트가 클수록 밝게)** — B 에서 `analogWriteRange(1023);` 후 `analogWrite(RED_PIN, min(n * 100, 1023));` (D8·D7·D3 모두 PWM 가능, D0 는 불가)

**⑥ 게이트웨이에 DHT22 추가 → 터치 시 온도도 전송** — 메시지를 `"3,24.5"` 로 보내고 B 에서 `indexOf(',')` 로 분리 (`loraReceive()` 는 길이 필드 기반이라 콤마 안전).

**⑦ 무입력 시 게이트웨이 깊은 수면(과제 15주 결합)** → `04_LoRa_집중대비/08_종합제어/L08_07_Task14Int_A_Gateway` (`USE_SLEEP true`, RTC 메모리로 카운트 보존).

## 7. 스케치 표
| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| T14_01_A_Gateway_Poll | [자체] 과제 해답 | 게이트웨이 1184: 터치 폴링(HIGH→LOW) → 숫자 송신, "reset" 수신 시 0 | 14.png, LORA_PROTOCOL §3·§5 | RYLR896 D6/D5, 터치 D4 | 불필요 | 성공 | **기본 제출용** (B = T14_01_B) |
| T14_01_B_EndNode | [자체] 과제 해답 | 엔드노드 1183: 숫자 LCD 표시, RGB = n%4, 시리얼 reset → 0·꺼짐·게이트웨이 reset | 14.png, CH10 LCD | RYLR896 D6/D5, LCD D1/D2, RGB D7/D8/D3 | 불필요 | 성공 | T14_01_A, T14_02_A 공용 |
| T14_02_A_Gateway_Int | [자체] 과제 해답 | 게이트웨이: attachInterrupt(FALLING) + ISR 디바운스 200ms | 14.png, CH08-06 | RYLR896 D6/D5, 터치 D4 | 불필요 | 성공 | B = T14_01_B. 송신 중 터치도 놓치지 않음 |
| T14_03_A_Gateway_Frame | [자체] 과제 해답 | 게이트웨이: `@CNT#n!` 송신, `@RESET#0!` 수신 | 14.png, LORA_PROTOCOL §4 | 위와 같음 | 불필요 | 성공 | B = T14_03_B |
| T14_03_B_EndNode_Frame | [자체] 과제 해답 | 엔드노드: 프레임 검사 후 표시, reset → `@RESET#0!` | 14.png | 위와 같음 | 불필요 | 성공 | 프레임 문자 양쪽 동일하게 |
| T14_04_A_Gateway_AckApp | [자체] 과제 해답(응용) | 게이트웨이: ACK 확인·3초 재전송, 시리얼 reset/status | LORA_PROTOCOL §4 ACK | 위와 같음 | 불필요 | 성공 | B = T14_04_B |
| T14_04_B_EndNode_AckApp | [자체] 과제 해답(응용) | 엔드노드: LCD 2행 색 이름, `ACK=n,COLOR` 회신, 상대 주소 필터 | 14.png | 위와 같음 | 불필요 | 성공 | A 의 reset 수신 시 reset 을 되돌려 보내지 않음 |

검증 상태: 모두 컴파일 성공 (esp8266 3.1.2, arduino-cli, 2026-12-05) / 실제 하드웨어 검증 필요.

### A/B 프로토콜 대조 (작성 후 확인함)
| 쌍 | A 주소 | B 주소 | A→B | B→A | 줄 끝 |
|---|---|---|---|---|---|
| T14_01_A(또는 T14_02_A) ↔ T14_01_B | 1184 | 1183 | `"n"` (숫자만, B 는 `isNumber` 검사) | `"reset"` (A 는 `equalsIgnoreCase`) | 새 줄 |
| T14_03_A ↔ T14_03_B | 1184 | 1183 | `@CNT#n!` | `@RESET#0!` | 새 줄 |
| T14_04_A ↔ T14_04_B | 1184 | 1183 | `"n"`, `"reset"` | `"ACK=n,COLOR"`, `"reset"` | 새 줄 |
- 세 쌍 모두 NETWORK_ID 6, BAND 920900000, PARAMETER 10,7,1,7 동일 (공통 블록).

## 8. 시험장 체크
1. 두 보드 모두 RYLR896 VDD 3V3, TXD→D6, RXD→D5 (교차) 확인. 업로드 후 모니터에 `+OK` 6줄과 `LoRa Ready !!` 확인.
2. 안 되면 `04_LoRa_집중대비/01_기본송수신/L01_00_ATConfigCheck` 로 주소/NETWORKID 확인 → 주소·NETWORKID 불일치가 가장 흔한 원인.
3. LCD 가 안 나오면 `02_교재_강의_기본실습/CH10_I2C_LCD/CH10_01_I2CScanner` 로 주소(0x27/0x3F) 확인, 뒷면 가변저항으로 대비 조절.
