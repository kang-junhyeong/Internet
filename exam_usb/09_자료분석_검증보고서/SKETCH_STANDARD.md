# 스케치 작성 공통 규격 (코드 제작 에이전트·작성자 공통)

프로젝트 루트 `C:\Users\USER\Internet` · 규칙 원문 `CLAUDE.md` / `PROJECT_PROMPT.md` · 자료 근거 `exam_usb/09_자료분석_검증보고서/MATERIAL_SURVEY.md`, `survey/CHxx_*.md`, `original_code/CHxx/*.txt`

## 1. 폴더·파일
- 스케치 하나 = 폴더 하나, **폴더명 = .ino 파일명**, 영문/숫자/밑줄만 (예: `CH04_03_SerialLEDCtrl/CH04_03_SerialLEDCtrl.ino`).
- 스케치 폴더 안에 `.ino` 하나만 둔다 (추가 .h/.cpp 금지 — 시험장 단순성).
- 분류(USB 반입 규정 대응, 반드시 지킬 것):
  - **[수업] 원본 기반**: 강의/교재 실습 코드를 옮기고 컴파일 가능하게 최소 수정한 것 → `02_교재_강의_기본실습/CHxx_*/CHxx_NN_이름/`
  - **[원문]** 원본 그대로(오류 포함) → `02_교재_강의_기본실습/CHxx_*/_ORIG_원문/` 에 `.txt`로 복사 (컴파일 대상 아님)
  - **[자체] 보충/응용**: 수업 자료에 없는 코드 → `02_.../CHxx_*/_EXTRA_자체제작/CHxx_Xnn_이름/` 또는 03~07 폴더
- 각 CHxx 폴더에 `README.md` (표: 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고)

## 2. 상단 헤더 주석 (모든 .ino 필수, 이 순서)
```cpp
/*
 * ==================================================================
 * 코드명   : CH14_05_LoRa_BiDir_EndNode
 * 분류     : [수업] 교재 실험 14-3 기반 (원문 오류 수정)   ← [수업]/[자체] 중 하나
 * 구현 기능: 게이트웨이(116)에서 온 명령에 따라 DHT22 값 회신 / 온보드 LED ON·OFF
 * 장/주차  : 14장 LoRa / 13주
 * 출처     : 교재 p.431~435 (실험 14-3), original_code/CH14/CH14-05_TxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / DHT22 DATA-D7(GPIO13)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (상대 보드에서) DHT  /  LED ON
 * 예상 출력: +RCV=116,3,DHT,-40,11 → 응답 "T:24.5,H:40.1" 송신
 * 인터넷   : 불필요   (WiFi/MQTT/NTP 사용 시 "필요 — 시험장 실행 불가" 명시)
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, 핀, 주기
 * 원본 대비: (수정한 점 나열 — 예: 곡선따옴표→직선, voidsetup()→void setup(), trim() 추가)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
```
- 검증 상태 값: 원본 코드 확인 / 코드 검토 완료 / 컴파일 성공 / 컴파일 실패 / 환경 부족으로 컴파일 미실시 / 실제 하드웨어 검증 필요. **"실제 하드웨어 동작 확인"은 절대 쓰지 않는다**(보드 미연결).

## 3. 시험 수정 구간
```cpp
// ===== [시험 수정 구간] =====
#define LED_PIN D5
const unsigned long INTERVAL = 1000;
// ===== [수정 구간 끝] =====
```
- 핀·주소·주기·임계값·문자열 상수를 이 구간에 모은다. 기능 분기(명령어 처리 부분)는 `// ===== [시험 수정 구간: 명령 처리] =====` 처럼 이름을 붙여 별도 표시해도 된다.

## 4. 코드 스타일
- 교수님 원본의 변수명·함수명·구조 유지 (`Serial2`, `sendData()`, `rcvString`, `RxPin/TxPin`, `RGBLED_Display()`, `publishMessage()`, `reconnect()`, `lastTime` 등).
- [수업] 코드는 원본 로직을 바꾸지 말고 **컴파일·명백한 버그만** 최소 수정하고 헤더 "원본 대비"에 기록.
- 고급 C++/클래스/템플릿/포인터 트릭 금지. `String` + `indexOf/substring/toInt/toFloat/trim` 사용.
- 한글 주석. 시리얼 속도 명시. 각 함수 위에 한 줄 설명.
- ESP8266 주의: `analogWriteRange(1023)` 명시(코어 3.x 기본 255), ISR은 `IRAM_ATTR` + `volatile` + ISR 안 Serial/delay 금지(원본이 그렇게 했으면 [수업]판은 유지하되 주석으로 경고), 수신 문자열 `trim()`으로 `\r` 제거, 0으로 나누기·잘못된 입력 처리.
- WiFi/MQTT 코드: SSID/비밀번호는 `"your_ssid"` / `"your_password"` 자리표시자, 인터넷 필요 명시.

## 5. 표준 핀 (MATERIAL_SURVEY §2, 충돌표 §3)
온보드 LED D4(부논리) · 외부 LED D5 · RGB(캐소드공통) R=D1 G=D2 B=D3 · PIR/터치 D4 · A0 아날로그 · DHT22 D7 · 서보 D7 · I2C SCL=D1 SDA=D2 (LCD 0x27) · RC522 SS=D8 SCK=D5 MOSI=D7 MISO=D6 RST=D0 · HC-06 Serial3 RX=D6 TX=D7 · LoRa Serial2 RX=D6 TX=D5
- 결합 시 충돌하면 재배치하고 헤더 핀 연결에 명확히 적는다.

## 6. 컴파일 (모든 스케치 필수)
```bash
"/c/Users/USER/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" \
  --config-file /c/Users/USER/Internet/_toolchain/arduino-cli.yaml \
  compile -b esp8266:esp8266:nodemcuv2 "<스케치 폴더 절대경로>"
```
- 실패하면 고치고 재컴파일. 성공 후에만 헤더를 "컴파일 성공"으로. 경고는 무시 가능.
- 설치된 라이브러리: DHT sensor library, Adafruit Unified Sensor, LiquidCrystal I2C, MFRC522, PubSubClient, BH1750, NTPClient (+코어 내장 SoftwareSerial, Servo, Ticker, Wire, SPI, ESP8266WiFi). **새 라이브러리 설치 금지.**
- 폴더 경로에 한글이 있어도 컴파일은 됨(확인 필요 시 보고).

## 7. 금지
- `pdf/`, `task/`, `original_code/`, `survey/` 수정 금지 (원문은 복사해서 사용).
- 자기 담당 폴더 밖 파일 생성·수정 금지.
