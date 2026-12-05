# CLAUDE.md — 사물인터넷 및 실습 기말 실기 대비 USB 코드 라이브러리

> 새 세션 시작 시: 이 파일 → `WORK_PLAN.md` → `PROGRESS.md` → `COVERAGE_MATRIX.md` 순서로 읽고, PROGRESS.md의 "다음 작업"부터 이어서 진행한다.
> 원본 지시문 전문: `PROJECT_PROMPT.md` (판단이 애매하면 원문을 우선한다)

## 1. 목표
- 한국기술교육대 AI정보통신공학과 「사물인터넷 및 실습」(김한종 교수) 기말 **실기** 대비.
- 강의자료·과제를 전수조사하여 시험장(인터넷 X)에서 USB만으로 바로 쓸 수 있는 ESP8266 NodeMCU용 Arduino 스케치 라이브러리를 `exam_usb/`에 구축.
- 코드 개수보다 **대응 가능한 기능 범위 + 정확성**이 목표.

## 2. 시험 조건 (교수님 확정 공지)
- 실기: 2026-12-09(수) 13:30, 2층 컴퓨터 실습실 / 필기: 2026-12-16 A411 (8~15장)
- 범위 1~15장, 2~3문제, 실습실 데스크톱, 인터넷·휴대폰 불가, 교재·참고서 지참 가능
- **USB 반입 허용: 기존 실습 소스코드** (자체 제작 응용/정답 코드·라이브러리 설치파일은 반입 가능 여부 미확정 → 폴더 분리 필수)
- NodeMCU 2개, USB-A 데이터 케이블 2개, LoRa 모듈, 부품통 지참
- MQTT 실제 통신 불가, **LoRa 출제 확정**, "창 2개 띄워 서로 통신" 언급
- LoRa가 모든 문제에 나온다는 뜻은 아님 → 비LoRa 전 범위도 대비

## 3. 정보 출처 구분 (문서에 반드시 표기)
- [확정] 교수님 공지 / 강의자료에서 확인한 사실
- [선배] 작년 수강생 전언 (작년 기말: MQTT 양방향 계산기 + LCD("크리스탈") 출력)
- [예상] 자체 예상 (예: MQTT→LoRa 대체된 A↔B 요청/응답 구조)

## 4. 강의자료에서 확인한 핵심 사실 (갱신하며 누적)
- 보드: ESP8266 NodeMCU (ESP32/UNO 코드 금지)
- LoRa [확정, 13주 PDF]: **REYAX RYLR896** (Semtech SX1276), **UART AT 명령** 방식 (SPI LoRa 아님)
  - `#include <SoftwareSerial.h>` / `SoftwareSerial Serial2(12, 14);` → RX=GPIO12(D6), TX=GPIO14(D5)
  - LoRa UART 115200 bps, 시리얼 모니터 115200, "Both NL & CR"
  - 설정: `AT+PARAMETER=10,7,1,7`, `AT+BAND=920900000`, `AT+ADDRESS=115/116`, `AT+NETWORKID=6`
  - 송신: `AT+SEND=<주소>,<길이>,<데이터>\r\n` / 수신: `+RCV=<주소>,<길이>,<데이터>,<RSSI>,<SNR>`
  - 교수님 헬퍼: `String sendData(String command, const int timeout, boolean debug)`
- 교재: `pdf/사물인터넷_기울기 보정.pdf` = 김한종 『ESP8266과 MQTT 통신으로 만드는 사물인터넷 세상』 486쪽 스캔 (PDF 페이지 ≈ 교재 쪽수 + 8)
- 핀 표준 [확정]: 온보드 LED D4(부논리) / 외부 LED D5 / RGB 캐소드공통 R=D1 G=D2 B=D3 / PIR·터치 D4 / TMP36·가변저항 A0 / DHT22 D7(교재), D6(14주 강의) / 서보 D7 attach(13,500,2400) / I2C SCL=D1 SDA=D2, LCD 0x27, BH1750 0x23(raw Wire) / RC522 SS=D8 RST=D0 / HC-06 Serial3 RX=D6 TX=D7
- 교재 LoRa 실험 14-3 (교재 전용): 엔드노드 115(DHT22 D7 + LED_BUILTIN) ↔ 게이트웨이 116(시리얼 입력 송신) 양방향. 게이트웨이 시리얼 모니터는 "새 줄", AT 수동 입력은 "Both NL & CR". +RCV 데이터 끝에 r이 남음 → trim() 필요
- 과제 14주(1) [확정, task/14.png]: 엔드노드 주소 1183(문자 LCD + RGB LED) ↔ 게이트웨이 1184(터치스위치 카운트 전송), 920.9MHz, 엔드노드에서 "reset" 입력 시 LCD 0·LED OFF·게이트웨이 카운트 초기화
- 프레임: 교재 12·13장 `@CMD#VAL!`, 과제 13주 `!CMD@VAL#` (BT 57600, Serial3)
- 타이머: Ticker(attach/attach_ms/detach) + Timer1(timer1_enable(TIM_DIV16,TIM_EDGE,TIM_LOOP), timer1_write(5000000)=1s)
- 수면: ESP.deepSleep(us), D0↔RST(업로드 후 연결), 외부 깨우기 = 터치스위치 S→RST, 모뎀수면 WiFi.forceSleepBegin/Wake
- 핀 충돌표·강의/교재 차이: `exam_usb/09_자료분석_검증보고서/MATERIAL_SURVEY.md` §3~4
- 기타 장별 사실은 `exam_usb/09_자료분석_검증보고서/MATERIAL_SURVEY.md` 및 `survey/CHxx_*.md` 참조

## 5. 자료 처리 시 주의
- `pdf/`, `task/` 원본은 **절대 수정·삭제 금지**.
- PDF는 한글 폰트에 ToUnicode가 없어 `pdftotext`로 **한글이 추출되지 않음**(코드·영문만 추출됨). 한글 설명/요구사항은 Read 도구로 페이지를 이미지로 직접 확인해야 함.
- 추출 텍스트: `exam_usb/09_자료분석_검증보고서/_text/*.txt` (코드 원문 대조용)
- `pdf/[11주] ..._SPI 통신_NFC.pptx` 는 PDF가 아님 → unzip 후 slide XML / media 확인.
- 읽지 못한 파일·페이지는 MATERIAL_SURVEY.md의 "미확인 목록"에 기록. 추측으로 채우지 말 것.

## 6. 환경
- Windows 11, 작업 디렉터리 `C:\Users\USER\Internet`
- Python은 미설치(Windows Store 스텁만 존재). Node.js, Git Bash, PowerShell, `pdftotext`(mingw64) 사용 가능.
- Arduino IDE 2 설치됨. arduino-cli: `C:\Users\USER\AppData\Local\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`
- Arduino15: `C:\Users\USER\AppData\Local\Arduino15` — AVR 코어만 설치, **ESP8266 코어 미설치**. 사용자 라이브러리: Keypad, TimerOne 뿐.
- 외부 패키지/코어 설치는 사용자 승인 후에만.
- [승인됨 2026-12-05] 컴파일 검증용 툴체인은 **프로젝트 전용 폴더** `_toolchain/`에 설치 (설정: `_toolchain/arduino-cli.yaml`, 기존 IDE 설정 미변경).
  - 사용: `arduino-cli --config-file _toolchain/arduino-cli.yaml compile -b esp8266:esp8266:nodemcuv2 <스케치폴더>`

## 7. 코드 작성 규칙
- 스케치 폴더명 = `.ino` 파일명, 영문/숫자/밑줄만. 하나의 폴더에 하나의 스케치.
- 교수님 스타일 유지: `Serial2`, `sendData()`, `rcvString`, `#define RxPin 12` 등 원본 변수명·구조 재사용. 고급 C++/OOP 금지.
- 모든 스케치 상단 헤더 주석 (코드명/기능/장·주차/출처 PDF p./부품/라이브러리/핀/시리얼 설정/입력 예시/예상 출력/수정할 부분/검증 상태)
- 수정 구간 표시:
  ```
  // ===== [시험 수정 구간] =====
  ...
  // ===== [수정 구간 끝] =====
  ```
- 한글 주석. 시리얼 속도 명시. 인터넷 의존(WiFi/MQTT/NTP) 여부 명시.
- 원본 강의 코드와 자체 수정/응용 코드는 파일·폴더 수준에서 구분 (`_ORIG` 원본 / 그 외 수정·응용).
- 검증 상태 표기(하나 이상): 원본 코드 확인 / 코드 검토 완료 / 컴파일 성공 / 컴파일 실패 / 환경 부족으로 컴파일 미실시 / 실제 하드웨어 검증 필요 / 실제 하드웨어 동작 확인
- 하드웨어로 실행하지 않은 코드는 절대 "동작 확인"으로 표기하지 않는다.

## 8. ESP8266 기술 주의 (체크리스트)
- D0~D8 라벨 ≠ GPIO 번호 (D0=16, D1=5, D2=4, D3=0, D4=2, D5=14, D6=12, D7=13, D8=15, RX=3, TX=1, SD3=10, SD2=9)
- 부팅 스트래핑: D3(GPIO0)·D4(GPIO2)는 부팅 시 HIGH 필요, D8(GPIO15)은 LOW 필요
- GPIO16(D0): 인터럽트·PWM 불가, Deep Sleep 깨우기용(D0↔RST)
- 온보드 LED: GPIO2(D4), GPIO16(D0) 모두 부논리(LOW=켜짐)
- analogWrite 범위: 코어 2.x 기본 0~1023, 코어 3.x 기본 0~255 (`analogWriteRange(1023)`로 통일 권장)
- ISR: `ICACHE_RAM_ATTR`/`IRAM_ATTR`, `volatile`, ISR 안에서 Serial·delay 금지
- SoftwareSerial 115200 수신은 불안정할 수 있음 (강의 설정은 115200 유지, 문제 시 대처법 문서화)
- LoRa(D5/D6) ↔ SPI(D5~D8) 핀 충돌 주의, I2C 기본 D1(SCL)/D2(SDA)

## 9. 산출물 위치
- `exam_usb/` (구조는 WORK_PLAN.md 참조)
- 진행 기록: `PROGRESS.md`, 커버리지: `COVERAGE_MATRIX.md`
