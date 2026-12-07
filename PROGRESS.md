# PROGRESS.md — 진행 상황

> 재개 방법: 새 세션에서 `PROJECT_PROMPT.md` 부록 A의 재개 프롬프트를 입력하거나, "CLAUDE.md, WORK_PLAN.md, PROGRESS.md, COVERAGE_MATRIX.md 읽고 이어서 진행해"라고 입력.
> 마지막 갱신: 2026-12-07

## 현재 단계
**전체 완료 (Stage 0~10) + 10_주차별_참조 주석 보강** — 결과 요약 `exam_usb/09_자료분석_검증보고서/FINAL_REPORT.md`. 남은 일: 실제 보드 하드웨어 테스트(VERIFICATION_REPORT §6 우선순위), USB 반입 범위 확인. 수정 시 `bash tools/compile_all.sh <폴더>` → `node tools/check_headers.js` → `node tools/gen_code_index.js` → `node tools/check_guide_paths.js` → git commit/push

## 다음 작업
- 10_주차별_참조 주석 보강 완료 (2026-12-07)
  - 전체 CH (CH01~CH15, CH14 제외) 패턴 구성표 추가
  - CH01/CH04/CH05/CH06/CH07/CH08/CH09/CH10 에 5존 조립 가이드 추가
  - 분리 스케치 생성: CH10_A/_B/_C/_D/_E, CH01_A, CH04_A, CH06_A, CH07_A, CH08_A, CH09_A
  - 기존 실행 코드 수정 없이 주석만 추가 (컴파일 영향 없음)

## 단계별 완료 현황
| 단계 | 상태 | 비고 |
|---|---|---|
| Stage 0 초기화 | ✅ 완료 | 지시문 보관, 추적 파일, 환경 조사 |
| Stage 1 자료 전수조사 | ✅ 완료 (15/15) | 통합 목록 `exam_usb/09_자료분석_검증보고서/MATERIAL_SURVEY.md` (실습 109항목, 원본코드 166파일, 미확인 페이지 0) |
| Stage 9 중 컴파일 환경 구성 | ✅ 완료 | `_toolchain/` (사용자 승인: 별도 폴더 설치) |
| Stage 2 장별 기본 실습 | ✅ 완료 (15/15장, 175 스케치 — compile_all 독립 재검증 175/175 OK, 1건은 병렬 빌드 일시 실패 후 재시도 성공) | 규격 09_자료분석_검증보고서/SKETCH_STANDARD.md. 세부표 참조 |
| Stage 4 LoRa 집중대비 | ✅ 완료 | 01~08 전 폴더 128 스케치 — compile_all 독립 재검증 128/128 OK (2건 병렬 일시 실패 → 재시도 성공, 스크립트에 자동 재시도 추가). 세부표 참조 |
| Stage 3 실제 과제 | ✅ 완료 | 10과제 + T00(선배 계산기 README) — 54스케치, compile_all 독립 재검증 54/54 OK (T04·05·06·08·10: 32, T11~15: 22). 각 과제 README(요구사항·회로·수정위치·응용) |
| Stage 5 기타 복합응용 | ✅ 완료 | 01 입출력 9 · 02 인터럽트·타이머 9 · 03 I2C·SPI 8 · 04 UART·BT 10 · 05 절전 6 = 42스케치, compile_all 독립 재검증 42/42 OK → `exam_usb/05_기타_복합응용/` |
| Stage 8 일부 (환경설정·오류해결·빠른참조 3종) | ✅ 완료 | `00_시험장_빠른참조/PIN_MAP.md`, `FUNCTION_REFERENCE.md`(AT표 survey 대조), `LIBRARY_CHECKLIST.md` · `01_개발환경_설정/README.md` + 오프라인 설치파일(반입여부미확정 폴더, 117MB 코어+라이브러리 ZIP 7), `08_오류해결/README.md` |
| Stage 6 교체 템플릿 | ✅ 완료 | 마스터 6(TPL_01~05 + TPL_06 블록검사) + 데모 5, BLOCKS.md(41블록, 컴파일 코드에서 자동 추출), PIN_COMBINATIONS.md(12조합), 변형 포함 36컴파일 OK. 생성 소스 `_build/` (gen.js 재실행 시 .ino 덮어씀) |
| Stage 7 모의 실기시험 | ✅ 완료 | SET01~12, 25문제(LoRa 12 = 48%), 정답 38스케치 38/38 OK → `exam_usb/07_모의실기시험/` (각 PROBLEM.md·ANSWER.md) |
| Stage 8 폴더 색인 README | ✅ 완료 | 02·03·04·05 최상위 README.md (문제 문구→스케치 선택표 포함) |
| Stage 8 빠른참조 나머지 | ✅ 완료 | START_HERE.txt, SEARCH_GUIDE.txt(경로 130개 존재 검사 `tools/check_guide_paths.js`), CODE_INDEX.md(자동 생성 `tools/gen_code_index.js` — Stage 6 끝나면 재생성) |
| Stage 9 검증 | ✅ 완료 | 449 스케치(+변형 24) 독립 재컴파일 473/473 OK, 규격 검사 447+오탐2, 경로 검사 130/130 → `09_자료분석_검증보고서/VERIFICATION_REPORT.md` |
| Stage 10 최종 보고·독립 검수 | ✅ 완료 | 독립 검수 3개(REVIEW_LORA·REVIEW_COVERAGE·REVIEW_DOCS, 수정분 재컴파일 OK) · FINAL_REPORT.md · DHT22-D0 불가 정정 전파 · WIRING_GUIDE.md(물리 배선 412줄, 스케치 #define과 대조 불일치 0) |
| Git 업로드 (사용자 요청) | ✅ 완료 | https://github.com/kang-junhyeong/Internet (main). pdf/·_toolchain/ 제외(.gitignore), task/ 포함. 강의 캡처 속 실제 WiFi 정보 가림 처리 후 업로드. 이후 변경은 `git add -A && git commit && git push` |

### Stage 2 세부 (`exam_usb/02_교재_강의_기본실습/`)
| 장 | 상태 | 스케치 수 (수업+자체) | 컴파일 |
|---|---|---|---|
| CH01~03 | ✅ 완료 | 20+18 = 38 | 38/38 OK |
| CH04~05 | ✅ 완료 | 15+9 = 24 | 24/24 OK |
| CH06~07 | ✅ 완료 | 13+10 = 23 | 23/23 OK |
| CH08~09 | ✅ 완료 | 16+10 = 26 | 26/26 OK |
| CH10~11 | ✅ 완료 | 14+12 = 26 | 26/26 OK |
| CH12~13 | ✅ 완료 | 10+8 = 18 (+원문 16) | 18/18 OK |
| CH14~15 | ✅ 완료 | 14+6 = 20 | 20/20 OK |

### Stage 4 세부 (`exam_usb/04_LoRa_집중대비/`)
| 폴더 | 상태 | 결과 |
|---|---|---|
| LORA_PROTOCOL.md | ✅ 완료 | 공통 코드블록·주소·메시지형식·결합 핀배치 |
| 01 기본송수신 + 02 양방향 | ✅ 완료 | 8 + 14(7쌍) = 22스케치 22/22 OK, A/B 대조 스크립트 확인, 브로드캐스트(주소0) L01_05 |
| 03 계산기 | ✅ 완료 | 11쌍 22스케치 22/22 OK, CALC_PARSE_TEST.md 78/78(JS 재현) |
| 04 LED_RGB_PWM + 06 LCD(과제14) | ✅ 완료 | 8쌍 + 6쌍 = 28스케치 28/28 OK. 과제14 재현 L06_03(기본)/L06_04(로그)/L06_05(프레임) |
| 05 센서측정 | ✅ 완료 | 15쌍 30스케치 30/30 OK (DHT NaN/범위 오류 응답, 재전송 1회) |
| 07 인터럽트·타이머 + 08 종합 | ✅ 완료 | 6쌍 + 7쌍 = 26스케치 26/26 OK (NFC+LoRa: LoRa D3/D4, RC522 RST→3V3) |

### Stage 1 세부 (조사 보고서: `exam_usb/09_자료분석_검증보고서/survey/`, 원본 코드: `.../original_code/CHxx/`)
| ID | 대상 | 상태 | 결과 파일 |
|---|---|---|---|
| S1-01 | 1주 + 교과운영 (CH01) | ✅ 완료 | survey/CH01_Basics_Serial.md, original_code/CH01 (17) |
| S1-02 | 2주 WiFi (CH02) | ✅ 완료 | survey/CH02_WiFi.md, original_code/CH02 (8) |
| S1-03 | 3주 MQTT (CH03) | ✅ 완료 | survey/CH03_MQTT.md, original_code/CH03 (6) — 3장엔 subscribe/callback 구현 없음 |
| S1-04 | 4주 디지털출력 (CH04) | ✅ 완료 | survey/CH04_DigitalOutput.md, original_code/CH04 (11) |
| S1-05 | 5주 디지털입력 (CH05) | ✅ 완료 | survey/CH05_DigitalInput.md, original_code/CH05 (11) |
| S1-06 | 6주 아날로그입력 (CH06) | ✅ 완료 | survey/CH06_AnalogInput.md, original_code/CH06 (10) |
| S1-07 | 7주 아날로그출력 + 7주추가 (CH07) | ✅ 완료 | survey/CH07_PWM_Servo.md, original_code/CH07 (12) |
| S1-08 | 9주 HW 인터럽트 (CH08) | ✅ 완료 | survey/CH08_HWInterrupt.md, original_code/CH08 (15) |
| S1-09 | 10주 타이머 (CH09) | ✅ 완료 | survey/CH09_TimerInterrupt.md, original_code/CH09 (13) |
| S1-10 | 11주 I2C (CH10) | ✅ 완료 | survey/CH10_I2C_LCD.md, original_code/CH10 (14) |
| S1-11 | 11주 SPI/NFC pptx (CH11) | ✅ 완료 | survey/CH11_SPI_NFC.md, original_code/CH11 (6) |
| S1-12 | 12주 시리얼/BT (CH12, CH13) | ✅ 완료 | survey/CH12_13_Serial_BT.md, original_code/CH12 (10) + CH13 (6) — 교재 프레임은 @CMD#VAL! (과제 13주 슬라이드는 !CMD@VAL#), BT 핀 RX=D6 TX=D7 |
| S1-13 | 13주 LoRa (CH14) ★ | ✅ 완료 | survey/CH14_LoRa.md, original_code/CH14 (12) — 교재 실험 14-3 양방향(DHT22+LED) 교재 전용 |
| S1-14 | 14주 수면모드 (CH15) | ✅ 완료 | survey/CH15_Sleep.md, original_code/CH15 (13) |
| S1-15 | task PNG 10장 | ✅ 완료 | survey/TASKS.md |
| S1-16 | 통합 MATERIAL_SURVEY.md | ✅ 완료 | 09_자료분석_검증보고서/MATERIAL_SURVEY.md |
| S1-17 | CLAUDE.md/COVERAGE 갱신 | ✅ 완료 | |

**세션이 끊겼다면:** "🔶 진행 중/미확인" 항목은 해당 survey 파일이 존재하고 마지막 섹션(6. 미확인 목록)까지 작성됐는지 확인. 없거나 미완성이면 `survey/_SURVEY_BRIEF.md` 지침대로 그 장만 다시 조사.

## 지금까지 확인된 핵심 사실 (요약 — 상세는 각 survey 파일)
- 교재 = `pdf/사물인터넷_기울기 보정.pdf` (김한종 『ESP8266과 MQTT 통신으로 만드는 사물인터넷 세상』, 486쪽 스캔본). **PDF 페이지 = 교재 쪽수 + 8** (장 경계에서 ±1 차이 있음, 각 survey 참고)
  - 교재 렌더링 PNG: scratchpad `book/pNNN.png` (세션 종료 시 삭제될 수 있음 → 필요하면 PowerShell WinRT `Windows.Data.Pdf`로 재렌더링. 경로에 `[ ]`가 있으면 복사 후 렌더링)
- 공통: 시리얼 115200, MQTT 브로커 test.mosquitto.org:1883, ESP8266WiFi.h + PubSubClient.h, 보드 "NodeMCU 1.0 (ESP-12E Module)", esp8266 코어 3.1.2
- 핀 (강의 공통):
  - 온보드 LED D4(GPIO2) 부논리 / 외부 LED D5(GPIO14) / RGB LED **캐소드 공통** R=D1(5) G=D2(4) B=D3(0), 220Ω
  - TMP36 A0 (T = V*100-50), 가변저항 A0, DHT22 교재 D7(GPIO13), 14주 자료 D6(GPIO12), 2초 간격
  - PIR(SEN0171) D4, 터치스위치 D4(터치 시 LOW), 자석스위치 D5
  - 서보 SG90 `attach(13,500,2400)` (D7)
  - I2C: D1=SCL, D2=SDA, `Wire.begin()`; LCD 16x2 0x27 `LiquidCrystal_I2C lcd(0x27,16,2); lcd.init(); lcd.backlight();`; BH1750 0x23 raw Wire (0x10 명령, lux=(hi*256+lo)/1.2)
  - RC522: SS=D8(15), SCK=D5, MOSI=D7, MISO=D6, RST=D0(16) (강의 캡처는 RST=D4 → 차이 기록) — **LoRa(D5/D6)와 충돌** → NFC+LoRa 결합 시 LoRa를 다른 핀으로 이동 필요
  - LoRa RYLR896: SoftwareSerial Serial2(12,14) RX=D6 TX=D5, 115200
  - BT HC-06: 과제 13주는 `Serial3`, 57600, (강의 텍스트) `SoftwareSerial Serial3(12, 13)`
- 과제(task PNG): 4주 MQTT RGB Up/Down, 5주 MQTT 터치 RGB, 6주 MQTT DHT22 모니터링, 8주 Color Picker `rgba(r, g, b, 1)`, 10주 터치 인터럽트+타이머 RGB, 11주 NFC 블록에 NTP 날짜/시간 쓰기, 12주 MQTT I2C LCD(`문자열 행 열`), 13주 BT+시리얼 프레임 `!LED@ON#` 등, **14주 LoRa 센서 제어(엔드노드 1183: LCD+RGB / 게이트웨이 1184: 터치 카운트, `reset` 명령)**, 15주 절전모드 타이머 깨우기(40초)
  - "MQTT 계산기" 과제 사진은 없음 (1)/(2) 중 일부 파트 사진 없음
- 원본 코드 오류 다수 (교재 `WiFiconnected` 공백 누락, `voidsetup()` 붙음, 강의 MQTT RGB ledPin 미선언, BH1750+LCD 괄호 오류, CH11 `return ;` 등) → Stage 2에서 원본/수정본 분리

## 환경
- 컴파일: `"C:/Users/USER/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" --config-file _toolchain/arduino-cli.yaml compile -b esp8266:esp8266:nodemcuv2 <스케치폴더>` (약 13초/개)
- 일괄 컴파일: `bash tools/compile_all.sh [폴더] [병렬수]` → `tools/compile_results.tsv`
- 사용자 PC에 보드 미연결 → 하드웨어 검증 불가 (모든 코드 "실제 하드웨어 검증 필요")

## 오류 / 이슈
- Read 도구가 일부 에이전트에서 강의 PDF 렌더링 실패 → scratchpad 복사 후 PNG 렌더링으로 우회 (성공)
- 교재 텍스트 레이어 없음 → 교재 코드는 이미지 판독만 (기호 대조 불가 표시됨)

## 다음 작업
1. [완료 2026-12-07] 10_주차별_참조 CH14_LoRa 주석 보강 + 패턴 분리 스케치 작성
   - CH14_LoRa.ino: 파일 상단 기능 구성표(A~M), LoRa 공통 블록 5존 조립 가이드,
     패턴 A~M 각각 5존 조립 가이드 추가 (컴파일 영향 없는 // 주석 형태)
   - 분리 스케치: CH14_LoRa_A~I/ 9개 폴더, 단독 업로드 가능 (.ino 파일 각 1개)
   - 컴파일 검증: arduino-cli 미설치(macOS 환경) → "환경 부족으로 컴파일 미실시"
2. 10_주차별_참조 나머지 CH (2순위~15순위) 주석 보강 + 패턴 분리 스케치 작성
   - 2순위: CH10_I2C_LCD → 3순위: CH01_Serial → ... (우선순위 목록대로)
3. (이미 완료된 Stage 2~10은 그대로 유지)
