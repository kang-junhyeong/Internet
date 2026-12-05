# 06_LCD — LoRa + I2C 문자 LCD (A/B 쌍) · 과제 14주 재현 포함

> 분류: 전부 **[자체]** (교재·강의·과제 요구사항을 LoRa 공통 블록과 결합해 새로 만든 응용 코드)
> 규격: `../LORA_PROTOCOL.md` (공통 코드 블록 §3, 프레임 §4, 핀 §5) · `09_자료분석_검증보고서/SKETCH_STANDARD.md`
> 컴파일: 12개 모두 **컴파일 성공** (esp8266 3.1.2, NodeMCU 1.0) / 실제 하드웨어 검증 필요

## ★ 과제 14주(1) "LoRa를 사용한 센서 제어" → **L06_03** (기본) / L06_04 (확인 표시) / L06_05 (프레임)
- 엔드노드 **1183**(전화번호 끝 4자리): 문자 LCD + RGB LED · 게이트웨이 **1184**(+1): 터치스위치 · **NETWORKID 6** · 920.9MHz
- 게이트웨이 터치(HIGH→LOW)마다 +1 → 엔드노드로 전송 → LCD 숫자 + RGB (카운트%4: 0 꺼짐, 1 R, 2 G, 3 B)
- 엔드노드 시리얼(115200, **새 줄**)에서 `reset` → LCD 0, LED 꺼짐, 게이트웨이로 `reset` → 게이트웨이 카운트 0
- **본인 번호로 바꿀 곳**: 두 스케치의 `MY_ADDRESS` / `PEER_ADDRESS` (엔드노드=번호, 게이트웨이=번호+1), 분반 NETWORK_ID(6/7/8)
- 터치 모듈이 "터치하면 HIGH"(TTP223 기본형)라면 게이트웨이 `TOUCH_EDGE` 를 `RISING` 으로.

## 공통 사항
- LoRa 배선(모든 보드): RYLR896 VDD→3V3, GND→GND, **TXD→D6**, **RXD→D5**.
- LCD(16x2, I2C 0x27): **SCL→D1, SDA→D2**, VCC→Vin(5V), GND. 글자 안 보이면 뒷면 명암 조절, 주소는 I2C 스캐너로 확인(0x3F 가능).
- RGB(엔드노드, LCD와 같이 쓸 때 §5): **R→D7, G→D8, B→D3** (캐소드 공통, 220Ω).
- 터치(게이트웨이): **SIG→D4**, VCC→3V3.
- LCD는 **한글 표시 불가**(영문·숫자·기호만).

## 쌍 표
| # | A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 형식 (A→B / B→A) | 줄끝 | 필요 부품 |
|---|---|---|---|---|---|---|---|
| 1 | L06_01_LCDText_A_Gateway | L06_01_LCDText_B_EndNode | 116 | 115 | `문자열 행 열`(과제 12), 문자열만, `CLEAR` / `@ACK#LCD 1 2!`, `@ERR#RANGE!` | 새 줄 | B: LCD |
| 2 | L06_02_LCDEchoRSSI_A_Gateway | L06_02_LCDEchoRSSI_B_EndNode | 116 | 115 | 아무 문자열 / `@ECHO#RSSI,SNR,메시지!` | 새 줄 | B: LCD |
| 3 ★ | L06_03_Touch14_A_Gateway | L06_03_Touch14_B_EndNode | **1184** | **1183** | 숫자 `1` `2` `3`… / `reset` | 새 줄 | A: 터치 D4 · B: LCD + RGB(D7/D8/D3) |
| 4 | L06_04_Touch14Log_A_Gateway | L06_04_Touch14Log_B_EndNode | 1184 | 1183 | 숫자 / `LCD=3`(표시 확인), `reset` ↔ `reset ok` · 게이트웨이 시리얼 `status`/`reset` | 새 줄 | 3번과 같음 |
| 5 | L06_05_Touch14Frame_A_Gateway | L06_05_Touch14Frame_B_EndNode | 1184 | 1183 | `@TOUCH#3!` ↔ `@ACK#TOUCH=3!`, `@RESET#0!` ↔ `@ACK#RESET!` | 새 줄 | 3번과 같음 |
| 6 | L06_06_LCDStatusBoard_A_Gateway | L06_06_LCDStatusBoard_B_EndNode | 116 | 115 | 아무 문자열 (대칭) — LCD 1행 `S:보낸것`, 2행 `R:받은것` | 새 줄 | **양쪽** LCD |

## 어떤 문제에 쓰나
| 시험 문제 유형 (예) | 쓸 쌍 | 고칠 곳 |
|---|---|---|
| **과제 14주 그대로** (터치 카운트 → LCD·RGB, reset 양방향) | **3** | 주소 2개, NETWORK_ID, TOUCH_EDGE |
| 과제 14 + "게이트웨이에서도 카운트/확인 결과를 시리얼에 보여라", "전송 실패 처리" | 4 | 같음 |
| 과제 14 + "프레임(시작·구분·종료 문자)으로 주고받아라" (과제 13 `!이름@값#` 스타일 포함) | 5 | `FRAME_START/SEP/END` 양쪽 동일하게 |
| "게이트웨이에서 보낸 문자열을 엔드노드 LCD 원하는 위치에" (과제 12를 LoRa로) | 1 | `CLEAR_MODE` (0 덮어쓰기, 1 행 지움, 2 전체 지움) |
| "수신 메시지와 RSSI를 LCD에 표시", "통신 품질 확인" | 2 | – |
| "양쪽 보드 LCD에 송수신 내용 표시", "LoRa 채팅 + LCD" | 6 | 머리글 `SENT_HEAD/RECV_HEAD` |

## 주의 (핀·부팅)
- **D8(GPIO15)는 부팅 시 LOW, D3(GPIO0)는 부팅 시 HIGH, D4(GPIO2)는 부팅 시 HIGH** 여야 부팅됨.
  RGB(캐소드 공통+220Ω)는 보통 문제 없음. 부팅이 안 되면 RGB의 G(D8)·B(D3) 선을 잠시 빼고 리셋 후 다시 꽂기.
  터치 모듈은 평소 HIGH라 D4 OK → **리셋 순간에는 터치 금지**.
- 게이트웨이 D4는 온보드 LED와 같은 핀이라 터치 중(LOW) 보드 파란 LED가 켜짐 — 정상.
- 터치 인터럽트 ISR은 `IRAM_ATTR` + `volatile`, ISR 안에서는 카운트·플래그만, LoRa 전송은 loop에서 (ISR 안 Serial/delay 금지).
  떨림 방지 `DEBOUNCE_MS=200`.
- 쌍 3 기본판끼리, 쌍 4끼리, 쌍 5끼리 짝을 맞출 것. (3번 B ↔ 4번 A 도 숫자 전송은 되지만 확인 응답이 없어 4번 A가 `[타임아웃]` 출력.)
- 양쪽이 동시에 송신하면 충돌(반이중) → 번갈아 입력. 송신 후 `delay(300)`은 공통 블록에 포함.

## A/B 프로토콜 대조 결과 (작성 후 확인)
| 쌍 | A → B | B → A | 주소 A/B, NETWORKID | 일치 |
|---|---|---|---|---|
| 1 | 입력 그대로 | `@ACK#LCD r c!` / `@ACK#LCD TEXT!` / `@ACK#CLEAR!` / `@ERR#RANGE!` (A는 @ACK/@ERR 해석) | 116/115, 6 | O |
| 2 | 입력 그대로 | `@ECHO#rssi,snr,msg!` (A가 앞 두 콤마로 분리) | 116/115, 6 | O |
| 3 | `String(count)` 숫자만 | `RESET_CMD`="reset" (A는 대소문자 무시 비교) | 1184/1183, 6 | O |
| 4 | 숫자 / 게이트웨이 reset 시 `0` | `ACK_HEAD`="LCD=" + 숫자, `reset`; A→B `reset ok` | 1184/1183, 6 | O |
| 5 | `@TOUCH#n!`, `@ACK#RESET!` | `@ACK#TOUCH=n!`, `@RESET#0!`, `@ERR#…!` (이름 상수 양쪽 동일) | 1184/1183, 6 | O |
| 6 | 입력 그대로 | 입력 그대로 (대칭) | 116/115, 6 | O |
