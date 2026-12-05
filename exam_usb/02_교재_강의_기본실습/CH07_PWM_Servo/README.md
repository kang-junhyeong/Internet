# CH07 아날로그 출력 (PWM · 서보 · RGB)

- 근거 자료: `09_자료분석_검증보고서/survey/CH07_PWM_Servo.md`, `original_code/CH07/*.txt`, `survey/TASKS.md`의 8.png 항목
- 컴파일 환경: arduino-cli, `esp8266:esp8266:nodemcuv2`, esp8266 코어 3.1.2. **CH07 스케치 13개 모두 컴파일 성공**
- 하드웨어 동작은 확인하지 않았습니다. 모든 스케치가 "실제 하드웨어 검증 필요" 상태입니다.
- 시리얼 속도는 115200 bps입니다.

## 스케치 목록

| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH07_00_MapServoSnippet | [수업] | `map()` 결과 0~180(강의)과 0~255(교재)를 출력하고 서보를 이동 | 강의 7주 p.11~12 / 교재 p.197~199 부분 코드 | 가변저항 A0, 서보 D7 | 불필요 | 성공 | 원문은 조각뿐이라 setup/loop를 감쌈. 핵심 문장은 원문 그대로 |
| CH07_01_PWM_LEDFade | [수업] | 듀티비 0→1023→0 반복(LED 페이드) | 강의 [실습1] p.16 / 교재 실험 7-1 | LED D5(GPIO14) | 불필요 | 성공 | 원문 그대로. `analogWriteRange(1023)` 있음 |
| CH07_02_VarR_PWM_LED | [수업] | 가변저항 ADC 값을 그대로 PWM으로 출력(LED 밝기) | 교재 실험 7-2 / 강의 [실습2] | 가변저항 A0, LED D5 | 불필요 | 성공 | 교재본 기준(`delay(100)` 포함). 강의본에는 delay가 없음 |
| CH07_03_Servo_NoLib | [수업] | 라이브러리 없이 20ms 펄스(HIGH 500~2400us)로 서보 제어 | 교재 실험 7-3 / 강의 [실습3] | 서보 D7, 가변저항 A0 | 불필요 | 성공 | 원문 그대로(교재본, constrain 포함) |
| CH07_04_Servo_Lib | [수업] | Servo 라이브러리 `attach(13,500,2400)`로 가변저항 값을 각도로 바꿔 제어 | 교재 실험 7-4 / 강의 [실습4] | 서보 D7, 가변저항 A0 | 불필요 | 성공 | **교재에 빠진 `loop()` 닫는 중괄호 `}`를 추가함** |
| CH07_05_MQTT_PWM_LED | [수업] | MQTT `nodeMCU/pwmLED`를 구독해 받은 숫자를 `toInt()`한 뒤 PWM으로 출력 | 강의 p.26~28 / 교재 실험 7-5 | LED D5 | **필요 (시험장 실행 불가)** | 성공 | SSID는 자리표시자 |
| CH07_06_RGB_RandomColor | [수업] | 0.5초마다 random(256) RGB 색 출력 | [7주차 추가] RGB 랜덤 자료 | RGB R=D1 G=D2 B=D3 | 불필요 | 성공 | 원문 그대로. `analogWriteRange(255)` |
| _EXTRA_자체제작/CH07_X01_Serial_LED_PWM | [자체] | 시리얼로 0~1023 / ON / OFF / 50% 입력 → LED PWM | CH07-05를 MQTT 없이 구현 | LED D5 | 불필요 | 성공 | 범위 제한, 숫자 검사 |
| _EXTRA_자체제작/CH07_X02_Serial_ServoAngle | [자체] | 시리얼로 0~180 / L / C / R / ? 입력 → 서보 각도 | 자체 제작 | 서보 D7 | 불필요 | 성공 | |
| _EXTRA_자체제작/CH07_X03_Pot_Servo_Lib | [자체] | 가변저항으로 서보 제어(평균 8회, 데드밴드로 떨림 감소) | CH07-04 개선판 | 서보 D7, 가변저항 A0 | 불필요 | 성공 | |
| _EXTRA_자체제작/CH07_X04_Serial_RGB_Mix | [자체] | 시리얼 `R,G,B`(0~255) 또는 색 이름 입력 → RGB PWM 혼색 | 자체 제작 | RGB D1/D2/D3 | 불필요 | 성공 | `COMMON_ANODE` 옵션 |
| _EXTRA_자체제작/CH07_X05_ColorPicker_Serial | [자체] | **과제 8주(2)**: `rgba(255, 0, 0, 1)` 파싱 → RGB 출력(시리얼 입력) | task/8.png를 MQTT 없이 구현 | RGB D1/D2/D3 | 불필요 | 성공 | 공백 유무와 관계없이 동작. `rgb()`, 괄호 없는 입력, `#RRGGBB`도 처리 |
| _EXTRA_자체제작/CH07_X06_ColorPicker_MQTT | [자체] | **과제 8주(2)** MQTT 버전: `nodeMCU/rgba`를 구독하고 결과를 `nodeMCU/rgba/state`로 발행 | task/8.png | RGB D1/D2/D3 | **필요 (시험장 실행 불가)** | 성공 | 파서는 X05와 동일 |

`_ORIG_원문/`에는 강의·교재 원문 13개(.txt)가 수정 없이 들어 있습니다. 컴파일 대상이 아닙니다.

- (검수 수정) **CH07-07 (과제 8주(2) Color Picker)**: 강의·교재 코드가 없는 과제 항목이라 [수업] 스케치는 없습니다. 자체 해답은 `_EXTRA_자체제작/CH07_X05_ColorPicker_Serial`(시리얼), `CH07_X06_ColorPicker_MQTT`(MQTT), `../../03_실제수업_과제/T08_MQTT_ColorPicker_RGBA/`(시리얼·LoRa판)에 있습니다.

## 시험장 메모
- **`analogWriteRange()`는 반드시 명시합니다.** ESP8266 코어 3.x의 기본값은 255입니다(교재의 1023은 코어 2.x 기준).
  - LED 실습: `analogWriteRange(1023)`
  - RGB와 Color Picker: `analogWriteRange(255)`
  - 한 스케치에서 섞을 때는 `map()`으로 변환합니다.
- **PWM 핀과 주파수**
  - D0~D8 9개 핀에서 PWM을 쓸 수 있습니다.
  - 기본 주파수는 1kHz이고, `analogWriteFreq(1~40000)`로 바꿉니다.
  - ESP8266에는 DAC가 없어서 PWM을 씁니다.
- **서보(SG90)**
  - 주기는 20ms입니다. HIGH 시간이 0.5ms면 0°, 1.45ms면 90°, 2.4ms면 180°입니다.
  - 선 색: 갈색 GND, 빨강 전원, 주황 신호.
  - 3.3V에서 떨리면 VIN(5V)에 연결합니다.
  - `attach(pin, 500, 2400)`처럼 펄스 범위를 명시합니다.
- `map()`은 입력 범위를 제한하지 않으므로 `constrain()`을 함께 씁니다.
- `delayMicroseconds()`의 최대 인자는 16383입니다.
- **Color Picker 포맷** `rgba(rrr, ggg, bbb, 1)`
  - ggg와 bbb 앞에 공백이 하나 있습니다.
  - 파싱 순서: 괄호 안쪽을 꺼냄 → 쉼표로 분리 → 각 값 `trim()` → `toInt()`
  - LoRa/BT/MQTT에서는 받은 문자열을 `parseRGBA()`에 넘기기만 하면 됩니다.
- **핀 충돌**
  - 서보 D7과 LED D5는 SPI(RC522) 핀이고, LoRa(Serial2 D5/D6), HC-06(D6/D7)과도 겹칩니다.
  - RGB D1/D2는 I2C(LCD) 핀과 겹칩니다.
  - 결합 문제에서는 핀을 재배치하고, 시험 수정 구간에서 바꿉니다.
