# REVIEW_DOCS.md — 빠른참조 문서·핀맵·비LoRa 코드 독립 검수 보고서

- 검수일: 2026-12-05 / 검수자: 독립 검수(작성자 아님)
- 검수 기준: ESP8266 코어 **3.1.2** 실제 소스(`_toolchain/data/packages/esp8266/hardware/esp8266/3.1.2/`), 설치 라이브러리 헤더(`_toolchain/user/libraries/`), 강의·교재 조사(`MATERIAL_SURVEY.md`, `survey/*.md`, `original_code/`)
- **하드웨어 실행은 하지 않음.** 아래 "재컴파일"은 컴파일 성공만 뜻한다 (실제 하드웨어 검증 필요).

## 1. 검사한 것

| 범위 | 방법 |
|---|---|
| `00_시험장_빠른참조/` START_HERE, SEARCH_GUIDE, PIN_MAP, FUNCTION_REFERENCE, LIBRARY_CHECKLIST | 경로: `node tools/check_guide_paths.js` + 자체 스크립트(문서 속 스케치/폴더 이름이 exam_usb 아래 실제 있는지). 기술 내용: 코어·라이브러리 소스와 대조 |
| `01_개발환경_설정/README.md` | boards.txt(NodeMCU 1.0 기본 업로드 115200, Flash 4MB(FS:2MB OTA:~1019KB)), 오프라인 설치 폴더 실제 구성(ZIP 5+7개, 루트 폴더 구조) 대조 |
| `08_오류해결/README.md`, `02~07` 최상위 README | 기술 주장, 스케치 개수(02=175, 03=54, 04=128, 05=42, 06=12+변형24, 07=38) 실제 개수와 대조 |
| 함수 시그니처 | Ticker(`attach(float)`, `attach_ms(uint32_t)`, `once`, `detach`), `timer1_enable/attachInterrupt/write/disable`(최대 8388607), TIM_DIV1/16/256 최대 주기, `ESP.deepSleep(uint64_t)`, `ESP.getResetReason()`, `WiFi.forceSleepBegin/Wake`, `analogWriteRange`(3.x 기본 255), MFRC522 1.4.12(`PCD_Init`, `PICC_*`, `PCD_Authenticate`, `MIFARE_Read/Write`, `UNUSED_PIN=255`), LiquidCrystal_I2C 1.1.2(`init()` 안에서 `Wire.begin()`), String `toUpperCase/replace/trim`(void 반환) → **모두 일치** |
| PIN_MAP ↔ LORA_PROTOCOL §5 ↔ PIN_COMBINATIONS | 행·열 단위 대조, 같은 행/열 핀 중복, 부팅핀, GPIO16 제약을 코어 `core_esp8266_wiring_digital.cpp`·`core_esp8266_wiring_pwm.cpp`로 확인 |
| `05_기타_복합응용/` 42 스케치 | 핀 정의 일괄 추출(중복·부팅핀·D0 사용), ISR 본문(IRAM_ATTR·volatile·Serial/delay 금지), Timer1+PWM/Servo 동시 사용 여부, analogWriteRange·trim 누락, 온보드 LED 극성, 수정 구간 유무. 고위험 스케치(IT08, IT09, C4_07, C5_05 등)는 전문 읽기 |
| `06_기능별_교체템플릿/` 12 템플릿 | `_build/src/` 원본(master_base, io_check, PIN.src.md, pins.js) 기준 검토 → gen.js 재생성 |
| `07_모의실기시험/` 비LoRa 정답 14개 (S01~S12_P2, S06_P1 A/B) | 위와 같은 일괄 검사 + S12_P2 전문 |

## 2. 발견·수정 표

| 파일 | 문제 | 심각도 | 수정 | 재컴파일/재검사 |
|---|---|---|---|---|
| `05/01_입출력/IO01_ButtonModeLED`, `IO02_TouchRGBCycle`, `05/02_인터럽트_타이머/IT01_ButtonISRToggleLED`, `IT02_ISRCountLCD`, `IT03_ISRModeChangeLCD`, `IT09_LongShortPress` | `#define PRESSED HIGH` + 주석 "터치센서 HIGH". 교재 5장 [확정]: IM120710023은 **터치 시 LOW**. 터치센서로 쓰면 IT01~03·IO는 손 뗄 때 반응, **IT09는 대기 상태(HIGH)를 '누름'으로 판정해 길게/짧게 판정이 완전히 깨짐** | **높음** (IT09 기능 불량), 중간(나머지) | 기본값 `PRESSED LOW`(INPUT_PULLUP+FALLING 자동 — 터치센서 출력에도 무해), 주석·헤더 배선 문구 정정, 헤더 `검수 수정:` 추가 | 7개 컴파일 성공 (IT08 포함) |
| `05/02_인터럽트_타이머/IT08_Timer1StopwatchLCD` + `05/01·02 README` | 주석 "터치센서(누르면 HIGH)면 PRESSED HIGH" 오류 | 중간 | 주석·README 정정 (코드 기본값은 원래 LOW) | 컴파일 성공 |
| `06/_build/src/master_base.ino.txt` → TPL_01~05 | `TOUCH_ON_RELEASE 1` 주석 "터치는 손 뗄 때" — 실제로는 HIGH→LOW = **터치 순간** | 중간(문서 오류, 동작 코드 정상) | src 주석 정정, gen.js에 해당 스케치 헤더 `검수 수정:` 한 줄 자동 삽입 추가 → `node gen.js` → 전부 컴파일 → `node gen.js --verified` → `node blocks.js`, `node pins.js` | `compile_all.sh` **36/36 성공**(템플릿 12 + 변형 24), BLOCKS 41블록, PIN CHECK OK 12 |
| PIN_MAP §3·§4, PIN_COMBINATIONS C03·§3(`pins.js`, `src/PIN.src.md`), 08 §5, 03 README, 07 SET06 ANSWER | "DHT22를 D0에 + 10kΩ 외부 풀업" 안내. **코어 3.1.2 `pinMode(16, INPUT_PULLUP)`은 아무것도 안 함** → DHT 라이브러리가 시작 신호 뒤 핀을 OUTPUT LOW로 둔 채 응답을 기다림 → 외부 풀업이 있어도 항상 실패 (코어 소스 + DHT.cpp 1.4.7 확인; LoRa 검수자도 LORA_PROTOCOL §5를 같은 결론으로 수정) | **높음** (시험장에서 그 배치로 배선하면 해결 불가) | 모든 빠른참조 문서를 **DHT22 = D4, 터치 = D0(폴링)** 으로 통일, "D0 불가" 명시 | check_guide_paths 0 오류, pins.js OK |
| PIN_MAP §4 결합표 | 한 행 안 핀 중복: "LoRa 단독" 온보드 LED D4 ↔ 터치 D4, "LoRa+LCD" LED D7 ↔ DHT22 D7. 제목 "(모두 컴파일 확인된 코드에서 사용)"도 사실과 다름 | 중간 | 행 수정(터치 쓰면 외부 LED D8, DHT 같이 쓰면 LED D8), 제목을 "권장 배치, 헤더 `핀 연결` 우선"으로 | 재검사 |
| LORA_PROTOCOL.md §5 (문서 일관성만) | 같은 열에 외부 LED·DHT22·서보가 모두 D7, 터치 D4 ↔ 온보드 LED D4 — 동시 사용 시 충돌 안내 없음. 폴더명 예시 `L03_01_Calc_*`는 실제로 없음 | 낮음 | "같은 열에서 한 핀이 여러 번 나오면 동시에 쓰지 않는다" 규칙 추가(이후 LoRa 검수자가 DHT→D4로 문구 갱신), 예시를 `L03_01_CalcAdd_*`로 | check_guide_paths 0 |
| PIN_COMBINATIONS §3 | "확인 요청" 항목이 이미 §5에 반영돼 낡음, MFRC522 버전 1.4.11 표기(컴파일은 1.4.12) | 낮음 | "관계 정리"로 다시 씀, 1.4.12 | pins.js 재생성 |
| PIN_COMBINATIONS C10 (`pins.js`) | 부팅핀 LED 주의가 D4만 언급. D3에 "핀–빨강LED–GND"면 부팅 시 GPIO0이 LOW 쪽으로 끌릴 수 있음 | 낮음 | D3·D4 모두 "3V3–220Ω–LED–핀(LOW=켜짐)" 권장으로 | pins.js OK |
| FUNCTION_REFERENCE §8 | BH1750 `Wire.read() << 8 \| Wire.read()` — C++에서 두 호출 순서 미보장(바이트 뒤바뀜 가능). 교재는 firstByte/secondByte 따로 읽음 | 중간 | 교재 방식으로 교체 + 이유 주석 | – |
| PIN_MAP §1, FUNCTION_REFERENCE §2, 08 §11, LORA_PROTOCOL §5 | "D0 PWM 불가" — 코어 3.1.2는 GPIO16도 소프트 PWM 지원(`__analogWriteMode` pin≤16, waveform이 GP16O 처리). 실전 영향 없음 | 낮음 | "이 USB는 D0에 PWM 안 씀(코어는 가능)"으로 정확히 표기, D0 내부 풀업 없음·DHT 불가 추가 | – |
| PIN_MAP §2 | 보드 간 UART 배치가 두 가지(05 C4·07 SET06 = TX D7 / 06 템플릿 = TX D5)인데 안내 없음 → 서로 다른 계열 스케치를 섞으면 통신 안 됨 | 중간 | 행 추가: 두 배치와 "같은 계열끼리" 안내 | check_guide_paths 0 |
| 08 §5 | "A0≈591이면 **정확히** 140.7°C" — 계산값 140.65 | 낮음 | "약 140.6~140.7°C (591→140.65)" | – |
| 08 §10 | 터치 핀 "R→GND" 설명 없음 | 낮음 | "R(교재 그림 표기 = GND 단자)" | – |
| 03 README | `T11_02_Offline` 폴더 없음 → `T11_02_NFC_DateTime_Offline`. T13 DHT "대안 D4/D0" | 낮음/중간 | 이름 정정, D0 삭제 | 자체 경로 검사 0 |
| START_HERE | "LoRa A/B 쌍 128개"(실제는 스케치 128개), DHT NaN 항목에 D0 금지 없음 | 낮음 | 문구 정정 | check_guide_paths 0 |

정상으로 확인한 것(수정 없음): SEARCH_GUIDE 130개 경로 전부 존재, START_HERE의 과제 14 핀(LCD D1/D2, RGB D7/D8/D3, 터치 D4)·주소 1183/1184가 T14 스케치와 일치, LIBRARY_CHECKLIST 버전(1.4.7/1.1.15/1.1.2/1.4.12/2.8/1.3.0/3.2.1)이 설치본과 일치, RYLR896 AT 표(`AT+NETWORKID?` → `+NETWORK=6`은 교재 근거), HC-06 `AT+BAUD4/6/7/8`, Timer1 분주표, 01 README 보드 설정, 05·07 비LoRa 스케치의 ISR(IRAM_ATTR·volatile, ISR 안 Serial/delay 없음)·Timer1 사용 스케치(IT08, S09_P2, S12_P2)에 analogWrite/Servo 없음·부팅핀 LED 극성(C3_06/07/08 LOW=켜짐), 핀 중복 없음, 전 스케치에 `[시험 수정 구간]` 있음.

## 3. 재생성·재검사 결과
- `node tools/gen_code_index.js` → 449/449 ok
- `node tools/check_headers.js` → issue 2건, 둘 다 다른 검수자 범위이며 기존 항목: `02/CH02_X02_SoftAP_WebServer_LED`(SSID 의심 — 자리표시자 여부 확인 필요), `04/L07_03_Timer1Send_B_EndNode`("analogWriteRange 없음" — 주석의 단어 때문에 생긴 오탐, 실제 analogWrite 호출 없음)
- 06: `_build/compile_all.sh` 36/36 OK → `gen.js --verified`, `blocks.js`, `pins.js` 재실행

## 4. 해결 못 한 것 / 다른 검수자에게 넘김 (해당 폴더 소유자가 고쳐야 함)
| 위치 | 내용 |
|---|---|
| `03/T13_BT_Serial_Frame_Sensor/README.md` 47행, `T13_01_*.ino` 28행, `T13_02_LoRa_Frame_B_EndNode.ino` 16행, `T13_X_DHT22_Diagnostic.ino` 135행 | "D0 + 10kΩ 외부 풀업" 안내 → D0은 DHT 불가(위 근거). D4로 고쳐야 함 |
| `03/T06_MQTT_DHT22_Monitor/README.md` 59행 | "LoRa+LCD+RGB 결합 시 §5대로 D0" → D4 |
| `04/05_센서측정/L05_01·03·04·12·13·14·15_B` 주석 "LCD+RGB 함께 쓰면 D0" | D4로 (04 README는 LoRa 검수자가 이미 고침, 스케치 주석은 남아 있음) |
| 이름 `TOUCH_ON_RELEASE` | 값 1이 "누를 때"라 이름이 반대 의미. 시험 직전 이름 변경은 위험해 주석만 고침 |

## 5. 확인하지 못한 것
- 실제 보드·부품 동작 전부 (실제 하드웨어 검증 필요). 특히 D3(GPIO0)에 파랑 RGB LED가 달린 채 부팅되는지, D4 DHT22 + 온보드 LED 공유, SoftwareSerial 2개(C4_07) 동시 수신.
- 템플릿 900~1000줄 스케치의 모든 명령 분기 동작(컴파일·구조만 확인). 시험장에서는 README 4장 예시와 `[시험 수정 구간]` 위주로 쓰는 것이 안전.
- 오프라인 설치(staging 캐시 방식)의 실제 시험장 PC 동작.
