# WORK_PLAN.md — 전체 작업 단계 및 체크리스트

상태 표기: `[ ]` 미착수 · `[~]` 진행 중 · `[x]` 완료 · `[!]` 막힘/보류(사유는 PROGRESS.md)

## Stage 0. 프로젝트 초기화
- [x] 원본 지시문 보관 (`PROJECT_PROMPT.md`)
- [x] CLAUDE.md / WORK_PLAN.md / PROGRESS.md / COVERAGE_MATRIX.md 생성
- [x] 자료 목록 확인 (PDF 16 + PPTX 1 + PNG 10)
- [x] PDF 텍스트 추출 (`exam_usb/09_자료분석_검증보고서/_text/`) — 한글 미추출 확인
- [x] 개발환경 조사 (arduino-cli 존재, ESP8266 코어 미설치)

## Stage 1. 자료 전수조사
자료별 조사 결과: `exam_usb/09_자료분석_검증보고서/survey/*.md`
원본 코드 원문: `exam_usb/09_자료분석_검증보고서/original_code/`
- [x] S1-01 [1주] 개발환경구축및시리얼통신 + [교과운영] + 기울기 보정
- [x] S1-02 [2주] ESP8266 NodeMCU (WiFi)
- [x] S1-03 [3주] MQTT 프로토콜
- [x] S1-04 [4주] 디지털출력 + [7주차 추가] RGB LED 랜덤/PWM
- [x] S1-05 [5주] 디지털입력
- [x] S1-06 [6주] 아날로그입력
- [x] S1-07 [7주] 아날로그출력
- [x] S1-08 [9주] 하드웨어인터럽트
- [x] S1-09 [10주] 타이머인터럽트
- [x] S1-10 [11주] I2C통신
- [x] S1-11 [11주] SPI 통신_NFC (pptx)
- [x] S1-12 [12주] 시리얼통신_BT
- [x] S1-13 [13주] LoRa ★
- [x] S1-14 [14주] 수면모드
- [x] S1-15 task/ PNG 10장 (4,5,6,8,10,11,12,13,14,15)
- [x] S1-16 통합 목록 `MATERIAL_SURVEY.md` (전체 실습 체크리스트, 중복/차이점, 미확인 목록)
- [x] S1-17 CLAUDE.md "확인된 핵심 사실" 갱신, COVERAGE_MATRIX 실습 행 채우기

## Stage 2. 장별 기본 실습 코드 (`exam_usb/02_교재_강의_기본실습/CHxx_*/`)
- [x] CH01 Serial/String  - [x] CH02 WiFi  - [x] CH03 MQTT  - [x] CH04 디지털출력
- [x] CH05 디지털입력  - [x] CH06 아날로그입력  - [x] CH07 PWM/서보
- [x] CH08 HW 인터럽트  - [x] CH09 타이머 인터럽트  - [x] CH10 I2C/LCD
- [x] CH11 SPI/NFC  - [x] CH12 UART  - [x] CH13 Bluetooth  - [x] CH14 LoRa  - [x] CH15 수면모드
- [x] 원본(`_ORIG`)과 수정본 구분, 장별 README

## Stage 3. 실제 수업 과제 (`exam_usb/03_실제수업_과제/`)
- [x] task PNG별 요구사항 정리 + 완성 코드 + 회로표 + 입출력 예시 + 변경 가능 조건/수정 위치 + 응용 코드
- [x] 13주차 BT 프레임 과제 (`!LED@ON#` 등) + DHT22 140.7°C 이상값 점검 절차

## Stage 4. LoRa 집중 대비 (`exam_usb/04_LoRa_집중대비/`) ★ 비중 40%
- [x] 01 기본송수신 (A→B, B→A, AT 터미널, 설정 확인)
- [x] 02 양방향통신 (채팅, 요청/응답, 정수·실수·문자열, 구분자, 프레임, ACK, 타임아웃)
- [x] 03 계산기 (덧셈, 사칙, 식 파싱, 쉼표형, 프레임형, 실수/음수, 0나누기, 양쪽 출력, 송/수신부 LCD)
- [x] 04 LED/RGB/PWM/서보 원격제어
- [x] 05 센서측정 (온·습도, 조도, PIR, 스위치, 가변저항, 임계값 LED)
- [x] 06 LCD
- [x] 07 인터럽트/타이머 결합
- [x] 08 종합제어 (NFC 결과 전송, Deep Sleep+LoRa, 양방향 종합 시스템)
- [x] A/B 프로토콜 호환성 표

## Stage 5. LoRa 외 복합 응용 (`exam_usb/05_기타_복합응용/`)
- [x] 디지털/아날로그 입출력 복합  - [x] 인터럽트·타이머 복합  - [x] I2C·SPI 복합
- [x] UART·Bluetooth 복합  - [x] 절전모드 복합

## Stage 6. 기능 교체형 템플릿 (`exam_usb/06_기능별_교체템플릿/`)
- [x] 입력(Serial/UART/BT/LoRa/MQTT) × 파싱(문자/정수/문자열/CSV/식/프레임/명령+인자) × 기능 × 출력
- [x] `receiveFrame()/processFrame()/sendFrame()/showLCD()` 구조 (교재 원본 아님 명시)

## Stage 7. 모의 실기시험 (`exam_usb/07_모의실기시험/`)
- [x] SET01 ~ SET10 이상 (문제지/준비물/요구사항/입출력/확인기준/난이도/정답코드/활용 파일/수정 부분)

## Stage 8. 빠른참조·개발환경·오류해결
- [x] `00_시험장_빠른참조/`: START_HERE.txt, CODE_INDEX.md, SEARCH_GUIDE.txt, PIN_MAP.md, FUNCTION_REFERENCE.md, LIBRARY_CHECKLIST.md
- [x] `01_개발환경_설정/` (IDE, ESP8266 코어, 라이브러리 오프라인 준비)
- [x] `08_오류해결/` (업로드 실패, 포트, SoftwareSerial, LoRa 무응답, DHT 이상값, LCD 주소 등)
- [x] 각 폴더 README

## Stage 9. 검증
- [x] arduino-cli 로 ESP8266 컴파일 환경 구성 — `_toolchain/` (esp8266 3.1.2, DHT 1.4.7, Adafruit Unified Sensor 1.1.15, LiquidCrystal I2C 1.1.2, MFRC522 1.4.12, PubSubClient 2.8, BH1750 1.3.0, NTPClient 3.2.1), 스모크 테스트 컴파일 성공, 일괄 스크립트 `tools/compile_all.sh`
- [x] 전체 스케치 일괄 컴파일 → 결과 기록 → 실패 수정 → 재컴파일
- [x] 정적 검사: 헤더 누락, 함수 정의 누락, 핀 충돌, A/B 프로토콜 일치
- [x] 파싱 로직 단위 테스트 (Node.js로 동일 로직 시뮬레이션 등)
- [x] `09_자료분석_검증보고서/VERIFICATION_REPORT.md`

## Stage 10. 최종 보고 및 독립 검수
- [ ] 최종 보고서 (PDF 수, 이미지 수, 실습 수, .ino 수, 장별/LoRa/복합 수, 컴파일 성공·실패, 미검증, 하드웨어 확인 목록)
- [ ] 독립 검수 패스 (PROJECT_PROMPT.md 부록 B) → 수정 → 검수 보고서
- [ ] 원본 코드 / 자체 제작 코드 USB 분리 확인
