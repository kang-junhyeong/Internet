# 02_교재_강의_기본실습 — 장별 수업 실습 코드 (1~15장)

> **USB 반입 허용 범위 "기존 실습 소스코드"에 가장 가까운 폴더.** [확정] 강의 PDF·교재 코드를 옮긴 것.
> 각 장 폴더 구성:
> - `_ORIG_원문/*.txt` — 강의/교재 코드 **원문 그대로**(오타 포함, 컴파일 대상 아님) [원문]
> - `CHxx_NN_이름/` — 원문을 **컴파일 가능하게 최소 수정**한 스케치 [수업] (수정 내용은 헤더 "원본 대비")
> - `_EXTRA_자체제작/CHxx_Xnn_이름/` — 수업 자료에 없는 보충/응용 [자체] → 반입 규정이 엄격하면 이 폴더들을 빼면 됨
> 검증: 175 스케치 전부 **컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요** (2026-12-05 일괄 재검증)

| 장 | 폴더 | 주제 | [수업] | [자체] | 인터넷 필요 스케치 (헤더 "인터넷: 필요" 기준) |
|---|---|---|---|---|---|
| 1 | CH01_Serial_String | 개발환경, Serial, String, 파싱, millis | 14 | 12 | – |
| 2 | CH02_WiFi | WiFi, 웹서버, NTP (+SoftAP 오프라인 웹서버) | 4 | 3 | 웹서버(AP 필요), NTP |
| 3 | CH03_MQTT | MQTT 발행, Will (+MQTT 계산기 X02/X03) | 2 | 3 | 전부 |
| 4 | CH04_DigitalOutput | LED, RGB, 시리얼 명령 LED | 7 | 5 | MQTT 2 |
| 5 | CH05_DigitalInput | 자석·터치·PIR | 8 | 4 | MQTT 2 |
| 6 | CH06_AnalogInput | TMP36, 가변저항, DHT22 (+X03 DHT22 진단) | 6 | 4 | MQTT 1 |
| 7 | CH07_PWM_Servo | PWM, 서보, RGB 랜덤, Color Picker | 7 | 6 | MQTT 2 |
| 8 | CH08_HWInterrupt | attachInterrupt, PIR/터치 ISR | 8 | 5 | MQTT 1 |
| 9 | CH09_TimerInterrupt | Ticker, Timer1, 스톱워치 (+X04 과제10 오프라인) | 8 | 5 | MQTT 1 |
| 10 | CH10_I2C_LCD | I2C 스캐너, BH1750, LCD (+X04 과제12 시리얼) | 9 | 6 | MQTT 1 |
| 11 | CH11_SPI_NFC | RC522 UID, 블록 R/W (+X05 과제11 오프라인) | 5 | 6 | MQTT 1, NTP 1 |
| 12 | CH12_UART | 시리얼 LED, 프레임 `@CMD#VAL!`, 보드 간 UART | 6 | 6 | MQTT 1 |
| 13 | CH13_Bluetooth | HC-06 AT, BT 제어 (+X02 과제13 프레임) | 4 | 2 | MQTT 1 |
| **14** | **CH14_LoRa** | **RYLR896 AT, 송수신, 양방향(실험 14-3), MQTT 게이트웨이** | 7 | 3 | 게이트웨이 1 |
| 15 | CH15_Sleep | 깊은 수면, 외부 깨우기, 모뎀 수면 (+X03 과제15) | 7 | 3 | MQTT 2, NTP 1 |

## 원문을 고친 대표 사례 (시험장에서 교재 코드를 직접 칠 때 주의)
- 교재 인쇄 오타: `voidsetup()`, `booleancatchFrame`, `#define TxPin14`, `#define timeSeconds10`, `ESP.deepsleep`, `const booleanwillRetain` → 띄어쓰기/대소문자 수정
- `void IRAM_ATTR f()`를 사용 위치보다 **아래에** 정의하면 컴파일 실패 (교재 8-4, 9-2) → 위로 옮기거나 전방 선언
- `volatile String` → 컴파일 실패 → `String`
- `unsigned long time` 전역 → `time()`과 충돌 → `lastTime`
- `bool` 함수의 `return ;` → `return 0;`
- `toCharArray(buf, len)` → 마지막 글자 잘림 → `len+1`
- 수신 문자열 끝 `'\r'` → `trim()` 추가 (LoRa 실험 14-3 포함)
- 코어 3.x `analogWrite` 기본 범위 255 → `analogWriteRange()` 명시

## 참고
- 원본 대조용 전체 원문: `09_자료분석_검증보고서/original_code/CHxx/` (166파일)
- `_ORIG_원문/CH03-02_willMsgIncluded_ideShot_lec.txt`에는 강의 캡처에 찍힌 WiFi 정보가 원문 그대로 남아 있음 (스케치에서는 미사용, 자리표시자 사용)
