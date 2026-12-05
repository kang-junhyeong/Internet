# VERIFICATION_REPORT.md — 검증 보고서 (Stage 9)

> 작성 2026-12-05 · 검증 범위: `exam_usb/` 전체 스케치 · **실제 NodeMCU·센서 하드웨어 검증은 하지 않았음** (작업 PC에 보드 미연결)

## 1. 검증 환경
| 항목 | 값 |
|---|---|
| 컴파일러 | arduino-cli (Arduino IDE 2 내장) + 프로젝트 전용 설정 `_toolchain/arduino-cli.yaml` |
| 보드 | `esp8266:esp8266:nodemcuv2` (NodeMCU 1.0 ESP-12E), 기본 옵션 |
| 코어 | esp8266 3.1.2 |
| 라이브러리 | DHT sensor library 1.4.7, Adafruit Unified Sensor 1.1.15, LiquidCrystal I2C 1.1.2, MFRC522 1.4.12, PubSubClient 2.8, (BH1750 1.3.0, NTPClient 3.2.1 — 미사용) / 코어 내장 SoftwareSerial(EspSoftwareSerial 8.0.1), Servo, Ticker, Wire, SPI, ESP8266WiFi |
| 일괄 스크립트 | `tools/compile_all.sh <폴더> <병렬수>` — 폴더명=ino명 검사, 스케치별 build-path, 실패 시 1회 자동 재시도 |
| 결과 파일 | `tools/compile_results_02.tsv`, `_03_실제수업_과제.tsv`, `_04.tsv`, `_05_기타_복합응용.tsv`, `_06.tsv`, `_07_모의실기시험.tsv` |

## 2. 컴파일 결과 (제작 에이전트 자체 컴파일과 별도로, 일괄 스크립트로 독립 재컴파일)
| 폴더 | 스케치 | 결과 | 비고 |
|---|---|---|---|
| 02_교재_강의_기본실습 | 175 | **175 OK** | 1건(CH14_X01) 병렬 빌드 일시 실패 → 단독 재컴파일 성공 |
| 03_실제수업_과제 | 54 | **54 OK** | |
| 04_LoRa_집중대비 | 128 | **128 OK** | 2건(L03_01_A, L04_04_A) 병렬 일시 실패 → 재컴파일 성공 |
| 05_기타_복합응용 | 42 | **42 OK** | |
| 06_기능별_교체템플릿 | 12 (+변형 24) | **36 OK** | 변형: USE_ 전부 켬/최소, 다른 프레임, RC522 RST=255, 과제14 예제 |
| 07_모의실기시험 | 38 | **38 OK** | |
| **합계** | **449 (+24 변형)** | **473 OK / 0 FAIL** | |
- 일시 실패 3건은 오류 메시지 없이 `exit status 1`만 출력되었고, 동일 소스를 단독으로 다시 컴파일하면 성공함 → 병렬 빌드 중 공유 캐시 경합으로 판단. 스크립트에 1회 자동 재시도를 추가함.
- 경고(예: LiquidCrystal I2C "may be incompatible with esp8266", `ICACHE_RAM_ATTR` deprecated)는 컴파일 성공에 영향 없음.
- **원문 그대로는 컴파일되지 않는 교재/강의 코드**(제작 과정에서 원문을 별도 컴파일해 확인): 교재 8-4·9-2(IRAM_ATTR 함수 정의가 사용보다 아래), `volatile String`(12장), 전역 `unsigned long time`(5장), `bool` 함수의 `return ;`(11장), 띄어쓰기 누락 오타 다수 → [수업] 스케치에서 최소 수정, 헤더 "원본 대비"에 기록. 원문은 `_ORIG_원문/`에 그대로 보존.

## 3. 규격 검사 (`tools/check_headers.js` → `tools/header_check.tsv`)
대상 449개 .ino. 검사 항목: 폴더명=ino명, 영문/숫자/밑줄 이름, 헤더 필수 필드(코드명·분류·구현 기능·핀 연결·시리얼·인터넷·검증 상태), `[시험 수정 구간]` 표시, "컴파일 성공"·"하드웨어 검증 필요" 표기, "하드웨어 동작 확인" 허위 표기 없음, WiFi/MQTT/NTP 사용 시 "인터넷 필요" 표기, analogWrite 사용 시 analogWriteRange, attachInterrupt 사용 시 ISR 속성, 실제 SSID/비밀번호 포함 여부.
- 결과: **447 통과, 2건 표시 → 둘 다 오탐 확인**
  - CH02_X02_SoftAP_WebServer_LED: 자체 SoftAP 이름/비번(`NodeMCU_AP`/`12345678`) — 실제 계정 아님
  - L07_03_Timer1Send_B_EndNode: analogWrite는 주석에만 등장(Timer1 충돌 경고 문구)
- 원문 보존 파일 `_ORIG_원문/CH03-02_willMsgIncluded_ideShot_lec.txt`(및 `original_code/CH03/` 동일 파일)에는 강의 캡처에 찍힌 WiFi 정보가 원문 그대로 있음 — 스케치에서는 사용하지 않음.

## 4. 기타 자동 검사
| 검사 | 도구 | 결과 |
|---|---|---|
| 검색표 경로 존재 | `tools/check_guide_paths.js` (SEARCH_GUIDE.txt) | 130개 경로 모두 존재 |
| 전체 목록 | `tools/gen_code_index.js` → `00_시험장_빠른참조/CODE_INDEX.md` | 449개, 컴파일 OK 449 |
| 계산기 파싱 로직 | `04_LoRa_집중대비/03_계산기/CALC_PARSE_TEST.md` (JS로 1:1 재현, dtostrf 반올림 포함) | 78/78 통과 — **보드에서 실행한 것은 아님** |
| LoRa A/B 프로토콜 대조 | 제작 에이전트별 스크립트/수작업 | 04 폴더 64쌍, 03 과제 LoRa 쌍, 06 템플릿 3쌍, 07 모의시험 쌍: 주소·NETWORKID·프레임 문자·명령 이름 일치 |
| 공통 LoRa 블록 동일성 | diff (04 폴더 에이전트) | 01·02·04·06 폴더 내 동일 확인 |
| 템플릿 핀 충돌 | `06_기능별_교체템플릿/_build/pins.js` | 표 자동 검사 + 부팅 시 `[핀 경고]` 출력 |

## 5. 검증되지 않은 것 (중요)
1. **모든 스케치의 실제 동작** — 보드·센서·LoRa 모듈로 실행한 적 없음. "컴파일 성공"은 문법·라이브러리 호환까지만 보장.
2. SoftwareSerial 115200(LoRa) 수신 안정성 — 강의 설정 그대로 사용, 실측 없음.
3. LoRa 왕복 시간(약 1초)·타임아웃 3초 적정성 — 계산·추정치.
4. 부팅 핀(D3/D4/D8)에 RGB·터치·LoRa를 연결한 배치에서 실제 부팅 여부.
5. D0(GPIO16)에 DHT22를 둔 배치 — **사용 금지로 정정**: 코어 3.1.2가 GPIO16의 INPUT_PULLUP을 무시해 외부 풀업이 있어도 실패(LoRa 검수가 코어 소스로 확인). 모든 문서·스케치를 DHT22=D4(터치 D0 폴링) 등으로 변경. 실측은 안 함.
6. 깊은 수면 중 RST 깨우기의 리셋 사유 값(보드마다 5로 나올 수 있음).
7. 시험장 PC의 IDE/코어/라이브러리 버전 — 다르면 일부 경고·동작 차이 가능.
8. 과제 해석이 갈리는 부분(과제 14 "네트워크 ID 6,7,8", 과제 12 "GetLight 1 0", 과제 6 tmp36Temp 등) — 각 README에 스위치로 대응.

## 6. 실제 하드웨어 테스트 우선순위 (시험 전 보드가 있을 때)
| 순위 | 테스트 | 스케치 | 확인할 것 |
|---|---|---|---|
| 1 | LoRa 모듈 응답·설정 | `04/01_기본송수신/L01_00_ATConfigCheck` (양쪽) | `+OK`, 설정값, 115200 수신 안정성 |
| 2 | LoRa 창 2개 채팅 | `04/01_기본송수신/L01_02_Chat` | 글자 왕복, trim, RSSI |
| 3 | 교재 실험 14-3 | `02/CH14_LoRa/CH14_05` + `CH14_06` | DHT 요청·LED ON/OFF |
| 4 | **과제 14** | `03/T14_.../T14_01_A_Gateway_Poll` + `T14_01_B_EndNode` | LCD+RGB(D7/D8/D3) 부팅, 터치 카운트, reset 양방향 |
| 5 | **LoRa 계산기 + LCD** | `04/03_계산기/L03_02`, `L03_08` | 음수·실수·0나누기, LCD 표시 |
| 6 | 원격 센서 요청 | `04/05_센서측정/L05_15_AllInOne` | DHT NaN 처리, 3초 타임아웃·재전송 |
| 7 | 원격 제어 | `04/04_LED_RGB_PWM/L04_07_MultiDevice` | PWM 범위, 서보 D8, ACK |
| 8 | ACK/재전송 | `04/02_양방향통신/L02_06_AckRetry` | 반이중 충돌 시 재전송 |
| 9 | NFC + LoRa (D3/D4) | `04/08_종합제어/L08_01_NFCAuth` | 부팅 가능 여부, RC522 RST=3V3 |
| 10 | 딥슬립 + LoRa | `04/08_종합제어/L08_04_DeepSleepTimer` | D0↔RST, 깨어난 뒤 재설정·송신 |
| 11 | 과제 13 BT | `03/T13_.../T13_01_BT_Serial_Frame_LCD` | 57600, DHT22 D3 부팅 |
| 12 | 과제 10·15 | `03/T10_.../T10_B_Serial`, `03/T15_.../T15_01` | 인터럽트 에지, 40초 깨우기 |
| 13 | UART 계산기 | `05/04_UART_BT/C4_02_UARTCalc_A/_B` | 교차 배선, 9600 |
| 14 | 템플릿 | `06/TPL_04_LoRa_Master_A/B` | `[핀 경고]`, USE_ 스위치 |
| 15 | DHT22 이상값 진단 | `02/CH06_AnalogInput/_EXTRA_자체제작/CH06_X03` | 140.7°C 원인(TMP36 공식 혼동 가설) |

## 7. 문서 측 수정 이력 (검증 중 발견)
- `LORA_PROTOCOL.md` §3 공통 블록에 `rxAddress/rxRSSI/rxSNR` 전역 선언 누락 → 추가 (스케치에는 제작 시 이미 추가됨)
- `LORA_PROTOCOL.md` §5 NFC 열: LED와 RC522 RST가 둘 다 D0 → RST를 3V3(`RST_PIN 255`)로 하는 방법 명시
- `LORA_PROTOCOL.md` §5, `PIN_MAP.md` 등: DHT22 D0 배치 → 처음엔 "외부 풀업 필요"로 적었으나 검수에서 D0는 DHT 불가로 확인되어 D4로 변경
- `08_오류해결`: IRAM_ATTR 전방 선언, Timer1–PWM/서보 충돌, D0 DHT 풀업 항목 추가
- `FUNCTION_REFERENCE.md` AT 표: 자료에 없는 `AT+UID?` 제거, `AT+CPIN`·브로드캐스트·조회 응답 추가 (survey/CH14_LoRa.md §8 대조)
