# CH12 시리얼 통신(UART) — 교재 12장 / 강의 [12주] 시리얼통신_BT 전반부

- 근거: `09_자료분석_검증보고서/survey/CH12_13_Serial_BT.md`, `original_code/CH12/*.txt`, `survey/TASKS.md`(13.png)
- 컴파일 환경: arduino-cli, `esp8266:esp8266:nodemcuv2`, esp8266 코어 3.1.2 (2026-12-05 전부 컴파일 성공)
- 하드웨어 동작은 **확인하지 않음**(보드 미연결) → 모든 스케치 "실제 하드웨어 검증 필요"
- 공통: 시리얼 모니터 115200 bps, 대부분 줄 끝 "새 줄" (CH12_04 만 "No line ending")

## [수업] 원본 기반 스케치

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH12_01_SerialLED_readStringUntil | [수업] | "LED ON/OFF" 입력 → 온보드 LED (폴링, readStringUntil) | 강의 p.19~21 실습1 / 교재 실험 12-1 | 온보드 LED D4(부논리) | 불필요 | 성공 | 원문 그대로 |
| CH12_02_SerialLED_read | [수업] | 같은 기능, Serial.read() 1바이트씩 + catchFrame | 강의 p.22~23 실습2 / 교재 실험 12-2 | 온보드 LED D4 | 불필요 | 성공 | 교재 오타 `booleancatchFrame`, `voidLEDCtrl` 수정 |
| CH12_03_SerialLED_serialEvent | [수업] | 같은 기능, serialEvent() 콜백 | 강의 p.24~25 실습3 / 교재 실험 12-3 | 온보드 LED D4 | 불필요 | 성공 | 교재 `volatile String` → `String` (원문은 컴파일 오류 확인함) |
| CH12_04_SerialRGB_singleValue | [수업] | 숫자 1~6 → LED/RGB 제어 | 교재 실험 12-4 | LED D5, RGB R=D1 G=D2 B=D3 (캐소드 공통), 1K×4 | 불필요 | 성공 | 원문 그대로, 줄 끝 "No line ending" |
| CH12_05_SerialFrame_LED_RGB | [수업] | 프레임 `@LED#1!`, `@RGB#255000000!` 파싱·제어 | 교재 실험 12-5 | CH12_04 와 동일 | 불필요 | 성공 | `volatile String` 수정, `analogWriteRange(255)` 추가 |
| CH12_06_MQTT_DashboardChat | [수업] | 시리얼 모니터 ↔ MQTT 대시보드 채팅 | 강의 p.26~35 / 교재 실험 12-6 | 없음 | **필요 — 시험장 실행 불가** | 성공 | `toCharArray(..., length()+1)` 수정(마지막 글자 잘림), SSID 자리표시자 |

## [자체] 보충 스케치 (`_EXTRA_자체제작/`)

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH12_X01_UARTChat_A | [자체] | NodeMCU↔NodeMCU UART 채팅 (A 보드) — 시리얼 모니터 2개로 양방향 대화 | 자체 (교차연결·속도일치 원리) | SoftwareSerial D6=RX, D7=TX; A.D7→B.D6, A.D6←B.D7, **GND 공통**, 링크 9600 | 불필요 | 성공 | B 와 MY_NAME 만 다름 |
| CH12_X02_UARTChat_B | [자체] | 위 채팅의 B 보드 | 자체 | 위와 동일 | 불필요 | 성공 | |
| CH12_X03_UARTReqRes_A_Requester | [자체] | A: "TEMP?" 자동/수동 요청, 응답·왕복시간·시간초과 표시 | 자체 (교재 13-3 GET 구조 응용) | 위 배선 | 불필요 | 성공 | 응답의 숫자 toFloat 추출 예 포함 |
| CH12_X04_UARTReqRes_B_Responder | [자체] | B: "TEMP?"→"TEMP=24.5", "LED ON/OFF"→"OK ..." 응답 | 자체 (TMP36 환산식은 교재 13-3) | 위 배선 + (선택) TMP36 A0, LED D5 | 불필요 | 성공 | 센서 없으면 `USE_DUMMY=true` |
| CH12_X05_FrameParser_Assign13 | [자체] | 과제 13주 형식 `!이름@값#` 한 줄 파서 + 무효 이유 출력 (LED/LEDPWM/GET) | 자체 (task/13.png 표) | LED D5 | 불필요 | 성공 | GET 응답은 더미값. 기호 3개 상수로 교재형식 전환 가능 |
| CH12_X06_FrameParser_MultiFrame | [자체] | 문자 단위 파서: 한 줄 여러 프레임, 줄 끝 없는 입력, 쓰레기 문자·종료 누락·길이 초과 보고, 부팅 시 자체 시험 | 자체 | LED D5 (없어도 됨) | 불필요 | 성공 | `feedChar()` 는 BT/LoRa 입력에도 그대로 사용 가능 |

## `_ORIG_원문/`
교수님 원문 전사본 10개(강의 `_lec`, 교재 `_book`) — 수정하지 않은 원본, 컴파일 대상 아님.

## 시험 메모
- UART 두 보드 연결: **TX↔RX 교차 + 속도 일치 + GND 공통** (GND 공통은 원문에 명시 없음, 일반 원칙).
- `readStringUntil(x)` 는 x 를 떼고 반환, 기본 타임아웃 1초. `substring(from,to)` 는 to 미포함, `indexOf` 없으면 -1, `toInt` 실패 0.
- "Both NL & CR" 이면 `'\r'` 이 남음 → 자체 코드는 `trim()` 처리.
- 교재 프레임 `@이름#값!` (12-5, 13-3) ↔ 과제 13주 프레임 `!이름@값#` — 기호가 반대이므로 주의.
