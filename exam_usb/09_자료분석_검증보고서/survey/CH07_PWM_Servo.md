# CH07 ESP8266 NodeMCU 아날로그 출력 제어 (PWM·서보·RGB) 조사 보고서

## 0. 조사 대상
- 강의 PDF 1: `[7주] 사물인터넷및실습_아날로그출력.pdf`, 총 30쪽, **p.1~30 전부 확인** (PNG 렌더링 + `_text` 대조)
- 강의 PDF 2: `[7주차 추가]RGB LED 제어_랜덤함수와 PWM이용.pdf`, 총 2쪽, **p.1~2 전부 확인**
- 교재: 제7장 「ESP8266 NodeMCU 아날로그 출력 제어」
  - 7.1 아날로그 출력 / 7.2 서보 모터 / 7.3 NodeMCU 아날로그 출력을 사용한 센서 제어 실습 (실험 7-1~7-4) / 7.4 MQTT 통신을 사용하여 NodeMCU 아날로그 출력 제어 실습 (실험 7-5)
  - 인쇄 쪽수 **p.190~210** = PDF **p198~p218** (오프셋 +8 맞음)
  - 지시 범위는 p199~p219였지만, 실제 장 시작(장 표지·부품표)은 **p198(교재 190쪽)**, p219(교재 211쪽)는 **제8장 시작**. p198~p219를 모두 확인했다.
  - 교재 텍스트 레이어(`_text/사물인터넷_기울기 보정.txt`)는 비어 있어(0줄) 교재 코드는 스캔 이미지만 보고 판독했다.
- 참고(과제 원문): `task/8.png` = 「과제 8주(2): MQTT 통신 및 아날로그 출력을 통한 RGB LED 제어」 (Color Picker RGBA 과제. 7장 내용이라 여기에 포함)

## 1. 핵심 개념 요약
- **아날로그 출력 핀**: NodeMCU **D0~D8 총 9개**를 analogWrite()로 아날로그 출력에 쓸 수 있다. 디지털 입출력 핀이 곧 아날로그 출력 핀이다. (강의 p.3, p.7 / 교재 p.190~191)
- **`void analogWrite(pinNum, value)`**: 지정한 핀에 지정한 듀티비의 사각파(PWM 신호)를 내보내 아날로그 값을 출력한다. pinNum = 핀 번호(D0~D8), value = **0~1023**(1023이 100% 듀티비, 0이 0%). 반환값은 void.
- **DAC**: LED 밝기나 모터 속도를 조절하려면 3.3V/0V 외의 전압(예: 2.5V)이 필요하고, 이를 위해 DAC가 필요하다. 그러나 **ESP8266 NodeMCU에는 DAC가 내장되어 있지 않다**(빨간 밑줄). 교재에는 "대부분의 개발 보드에는 DAC가 내장되어 있지 않음"으로 되어 있다.
- **PWM(Pulse Width Modulation, 펄스 폭 변조)**: 외부 DAC 칩 대신 디지털 신호로 아날로그와 비슷한 효과를 내는 기술. 1주기 안에서 HIGH(3.3V)와 LOW(0V) 시간 폭의 비율을 바꿔 **평균 직류 전압**을 바꾼다.
- **듀티비(duty cycle)** = Ton / T × 100 [%]. 1주기 T 중 HIGH 시간 Ton의 비율이다. 25%→0.825V, 50%→1.65V, 75%→2.475V, 100%→3.3V. 주기의 역수가 주파수다. (교재 p.193)
- **ESP8266 PWM 사양(강의 p.7 빨간 글씨)**: D0~D8 모든 I/O 핀에서 PWM 가능. **듀티비는 10비트 값(0~1023)**. **기본 PWM 주파수는 1kHz**(주기 1ms).
- **`void analogWriteFreq(frequency)`**: PWM 주파수 설정, **1Hz~40kHz**. *교재 p.194에만 있고 강의에는 없다.*
- **`void analogWriteRange(range)`**: PWM 값 범위(최댓값) 설정. 교재 기준 **기본값 1023(10비트)**, 255로 설정하면 8비트(0~255). 강의 코드에는 모두 "`//또는 analogWriteResolution(10) 10비트 해상도`" 주석이 있다(RGB 보충자료는 `analogWriteRange(255); //또는 ,analogWriteResolution(8) 8비트 해상도`).
- **서보 모터**: 원하는 각도(위치)만큼 회전하고 다음 값을 받을 때까지 그 위치에 머무는 모터. 위치는 신호선 PWM의 펄스 폭으로 정해진다. **SG90**은 0~180도 회전, **20ms 주기** PWM으로 제어한다.
  - 배선: **브라운=접지, 빨간색=전원, 오렌지=PWM 제어선**. 전원은 강의 p.9에는 **(5V)**, 교재 그림 7.6에는 **(3.3V)**로 되어 있어 서로 다르다. 실습 회로도(강의 p.19·21, 교재 그림 7.10)는 빨간색을 **3V**에, GND선은 "검정색(GND)"으로 표기했다.
  - 펄스: **HIGH 0.5ms(500us)/LOW 19.5ms → 0°**, **1.45ms(1450us)/18.55ms → 90°**, **2.4ms(2400us)/17.6ms → 180°**. "서보의 위치는 펄스의 HIGH 시간에 비례"(빨간 밑줄). 0.5ms에서 2.4ms까지의 차이는 1.9ms=1900us다.
- **Servo 라이브러리**: `#include <Servo.h>`, `Servo myServo;`
  - `myServo.attach(servoPin, min, max)`: 서보 초기화. min과 max는 생략 가능하며 0°와 180°에 대응하는 microsecond 펄스 폭이다. 교재는 **디폴트 min=544, max=2400**이라고 적었다.
  - `myServo.write(angle)`: angle은 0°~180°, 반환값 void.
  - `myServo.writeMicroseconds(us)`: 500~2500us. *교재에만 있다.*
- **`int map(value, fromLow, fromHigh, toLow, toHigh)`**: 선형 매핑하며 **입력 값을 제한하지 않는다**(빨간 밑줄). 강의 예시는 0~1023→0~180, 교재 예시는 0~1023→0~255. 교재 실험 7-3·7-4는 `constrain(adcRValue,0,1023)`로 범위를 제한한다.
- **delayMicroseconds() 파라미터 최댓값: 16383** (교재 실험 7-3 설명에만 있다)
- **RGB 보충자료**: `random(256)` → 0~255 난수. `randomSeed(seed)` → 난수 발생 초기화(seed는 unsigned long). 예제는 `randomSeed(analogRead(A0))`.

## 2. 실습 목록
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH07-00 | (부분코드) Servo 선언, map 예시 | 강의 p.11~12 / 교재 p.197~199 | - | Servo.h | - | map, attach, write | 일부: `CH07-00_MapServoSnippet_lec.txt`, `_book.txt` | X | - |
| CH07-01 | 듀티비를 조절하며 LED 밝기 제어(페이드) | 강의 [실습1] p.15~16 / 교재 실험 7-1 p.199~200 | LED, 220Ω | 없음 | LED → D5(GPIO14) 정논리 | analogWriteRange(1023), analogWrite | 전체: `CH07-01_PWM_LEDFade_lec.txt`, `_book.txt`(공백만 다름) | X | LoRa 수신값으로 밝기 제어, 숨쉬기 LED |
| CH07-02 | 가변저항으로 LED 밝기 제어 | 강의 [실습2] p.17~18 / 교재 실험 7-2 p.200~201 | 10kΩ 가변저항, LED, 220Ω | 없음 | 가변저항 출력 → A0, LED → D5(GPIO14) | analogRead, analogWrite | 전체: `CH07-02_VarR_PWM_LED_lec.txt`, `_book.txt`(다름) | X | A보드 가변저항 → LoRa → B보드 PWM |
| CH07-03 | 가변저항으로 서보 위치 제어(라이브러리 미사용) | 강의 [실습3] p.19~20 / 교재 실험 7-3 p.202~203 | SG90, 10kΩ 가변저항 | 없음 | 서보 오렌지 → D7(GPIO13), 빨강 → 3V, GND; 가변저항 → A0 | map, digitalWrite, delayMicroseconds | 전체: `CH07-03_Servo_NoLib_lec.txt`, `_book.txt`(다름) | X | 소프트웨어 PWM 원리 문제 |
| CH07-04 | 가변저항으로 서보 위치 제어(Servo 라이브러리) | 강의 [실습4] p.21~22 / 교재 실험 7-4 p.204 | SG90, 10kΩ 가변저항 | Servo.h | CH07-03과 같음(D7, A0) | attach(13,500,2400), write, map | 전체: `CH07-04_Servo_Lib_lec.txt`, `_book.txt`(다름, 닫는 괄호 누락) | X | LoRa 각도 원격 제어 |
| CH07-05 | MQTT 대시보드 슬라이더로 LED 밝기 제어 | 강의 p.23~30 / 교재 실험 7-5 p.205~210 | LED, 220Ω([실습1] 회로) | ESP8266WiFi.h, PubSubClient.h | LED → D5(GPIO14) | setCallback, toInt, analogWrite | 전체: `CH07-05_MQTT_PWM_LED_lec.txt`, `_book.txt`(다름) | O (test.mosquitto.org:1883, 구독 "nodeMCU/pwmLED") | MQTT 대신 Serial/LoRa 문자열 → toInt → PWM |
| CH07-06 | RGB LED 랜덤 색 표현(random, randomSeed, PWM) | [7주차 추가] p.1~2 (교재 없음) | 3색 RGB LED(모델명은 문서에 없음) | 없음 | R → D1(GPIO5), G → D2(GPIO4), B → D3(GPIO0) | analogWriteRange(255), random(256), randomSeed, millis | 전체: `CH07-06_RGB_RandomColor_lec.txt` | X | LoRa로 RGB 값 전송 |
| CH07-07 | (과제 8주(2)) MQTT Color Picker로 RGB LED 제어 | `task/8.png` (강의/교재 코드 없음) | RGB LED | (MQTT: ESP8266WiFi, PubSubClient 추정) | 핀 지정 없음 | 문자열 파싱 + analogWrite | **없음**(과제 문제만 있음) | O | 문자열 "rgba(r, g, b, 1)" 파싱은 LoRa/Serial 수신에도 그대로 재사용 |

## 3. 실습별 상세

### CH07-00 부분 코드 (Servo 선언, map 예시)
- 강의 p.12: `adcRValue=analogRead(varR);` / `pwmValue=map(adcRValue,0,1023,0,180);`
- 교재 p.198~199: `pwmValue=map(adcRValue, 0, 1023, 0, 255);` (교재는 **0~255로 매핑**)
- 교재 p.197: `#include<Servo.h> // 서보라이브러리 삽입`, 표에 `Servo 객체명 // Servo 인스턴스 생성`

### CH07-01 듀티비를 조절하며 LED 밝기 제어
- 요구사항(강의 p.15 빨간 글씨): "듀티 비를 0부터 1023까지 증가시키고 다시 1023부터 0까지 감소시키는 과정을 반복하여 LED가 밝아졌다가 어두워지는 과정을 반복하며 LED 밝기를 제어". "LED는 D5(GPIO14)에 연결하며 정 논리로 동작"
- 회로: D5(GPIO14) – 220Ω – LED(+) / LED(−) – GND
- 동작: 0→1023을 1ms 간격으로 올린 뒤(약 1초) 1초 대기, 1023→0을 1ms 간격으로 내린 뒤 1초 대기. 시리얼 출력 없음.
- 준비물(강의 p.14): NodeMCU, SG90 서보 모터, LED, 10kΩ 가변저항, 220Ω 저항 각 1개
- 강의와 교재 차이: 공백만 다름(`ledPin= 14`, `dutyCycle= 0` 등). 교재 스케치명 **ESP8266_PWM_LEDCtrl**
- 주의: ESP8266 Arduino core 3.x는 analogWriteRange 기본값이 255로 바뀌었다(교재가 말하는 1023은 core 2.x 기준). 그래서 `analogWriteRange(1023)`을 반드시 호출해야 0~1023 범위가 맞다. 원본 코드는 이미 호출하고 있다. 이 내용은 원문이 아니라 조사자 메모다.

### CH07-02 가변저항으로 LED 밝기 제어
- 요구사항: 10kΩ 가변저항을 아날로그 입력단자(A0)에 연결하고, ADC 값(0~1023)에 따라 PWM 듀티비를 조절해 LED 밝기를 제어한다. 교재는 "**0.1초 간격**으로 가변저항을 ADC한 값(0~1023)에 따라 PWM 듀티비(0~1023)를 조절"이라고 썼다.
- 회로: 가변저항 1(Vcc) → 3V, 2(출력) → A0(ADC0), 3(GND) → GND / LED는 D5(GPIO14) – 220Ω – LED – GND
- 시리얼 115200. 출력 형식은 `AD값, PWM 파형듀티비 값 = 512` 같은 꼴(캡처 화면은 없다)
- ADC 10비트(0~1023)와 PWM 10비트(0~1023)가 같아 **매핑 없이** 그대로 출력한다.
- 강의와 교재 차이: 강의는 `int getVarR = 0;` 전역변수에 delay가 없고, 교재는 loop 안 지역변수 `int getVarR = ...`에 `delay(100); //0.1초`가 있다. 교재 스케치명 **ESP8266_SerialMonitor_LEDCtrl**
- 주의: 강의 코드는 delay가 없어 시리얼 출력이 매우 빠르게 쏟아진다.

### CH07-03 가변저항으로 서보 제어 (라이브러리 미사용)
- 요구사항(빨간 글씨): "서보 위치는 서보 라이브러리를 이용하지 않고 디지털 출력 핀을 사용하여 HIGH와 LOW 시간을 가지고 제어". ADC 값(0~1023)에 따라 0~180도로 제어한다.
- 회로: 서보 오렌지(Control) → **D7(GPIO13)**, 빨강(Power) → **3V**, 검정(GND) → GND / 가변저항 출력 → A0
- 원리: HIGH 시간 = 500us + map(adc,0,1023,0,1900)us → **500~2400us**. LOW 시간 = (1900−high) + 600us + 17ms. 한 주기는 500+1900+600us+17ms = **20ms**로 일정하다.
- 시리얼 115200, 출력 `ADC 값 : xxx`
- 강의와 교재 차이: 교재는 `int adcRValue`가 지역변수이고 `adcRValue=constrain(adcRValue,0,1023);`가 추가되었으며 주석이 조금 다르다("// HIGH 출력", "// LOW 출력"). 교재 스케치명 **ESP8266_Servo_Ctrl_NoLibrary**
- 교재 추가 문구: "delayMicroseconds() 함수 사용 시 파라미터의 최대 값 : delayMicroseconds(16383)"

### CH07-04 가변저항으로 서보 제어 (Servo 라이브러리)
- 요구사항: CH07-03과 같고, "서보 위치는 서보 라이브러리를 이용하여 제어"(빨간 글씨). 회로도 CH07-03과 같다(교재 그림 7.10).
- 코드 핵심: `myServo.attach(servoPin,500,2400);` → `pos=map(adcRValue,0,1023,0,180); myServo.write(pos);`
- 강의와 교재 차이:
  - 강의: 전역 `int adcRValue; int pos=0;`, constrain 없음, **delay(10)**
  - 교재: 지역변수, `constrain(...)` 추가, 주석 "// 지정된 위치로 서보 이동", **delay(20)**. 교재 스케치명 **ESP8266_Servo_Ctrl_WithLibrary**
- **원본 오류**: 교재 p.204 코드에 `loop()`의 닫는 `}`가 없다. 인쇄본을 그대로 옮겼다.
- 주의(조사자 메모, 원문 아님):
  - `pinMode(servoPin, OUTPUT)`는 attach가 처리하므로 없어도 된다(있어도 무해).
  - ESP8266 core의 Servo 라이브러리 기본 min/max는 버전마다 다르다(교재는 544/2400이라고 적었지만 최신 core는 다를 수 있다). 그러니 **attach(pin,500,2400)처럼 명시하는 원본 방식이 안전**하다.
  - 서보 전원 3.3V는 SG90 정격(약 4.8~6V)보다 낮아 토크가 약하거나 떨릴 수 있다. 강의 p.9는 5V로 표기했고, 시험장에서는 VIN(USB 5V)을 쓰는 것도 고려할 만하다.

### CH07-05 MQTT 대시보드 슬라이더로 LED 밝기 제어
- 요구사항: "ESP8266 NodeMCU 디바이스에 연결된 LED의 밝기를 MQTT 프로토콜을 사용하여 대시보드에서 제어". 하드웨어는 [실습1](교재 그림 7.8) 구성을 쓴다.
- MQTT 브로커: 무료 "**test.mosquitto.org**"(또는 "mqtt-dashboard.com"), 포트 **1883**
- 토픽: 대시보드가 듀티비 값을 페이로드로 **"nodeMCU/pwmLED"**에 발행(빨간 글씨)하고, NodeMCU가 이를 구독해 페이로드 값(PWM 듀티비)으로 LED 밝기를 제어한다.
- 페이로드: 숫자 문자열(예: "512") → `stringPayload.toInt()` → `analogWrite(ledPin, value)`
- 대시보드(MQTT Dashboard 앱) Slider 위젯 설정(강의 p.29~30 / 교재 p.209):
  - Name = pwm 10비트값, Min Value = 0, Max Value = 1023, Min Step = 1
  - MQTT: MQTT enable = enable, MQTT connection = mosquitto.org, Publish to topic = nodeMCU/pwmLED
  - Design: Orientation = "Horozontally"(원문 오타), Show icons = enable, Show scale = enable, Number of major divisions = 5
  - 스크린샷 추가값: Default value 0, Qos 0, Retain 꺼짐, Color #C2E9F7, Background #33B5E5
- 시리얼 115200. 출력은 `Message arrived [nodeMCU/pwmLED] 512` 다음 줄에 `value : 512` 형식(코드 기준, 캡처 없음)
- clientId = "ESP8266Client-" + random(0xffff) HEX
- 강의와 교재 차이(로직은 같다):
  - 교재 `Serial.print("WiFiconnected to ");` (공백 없음), 강의는 `"WiFi connected to "`
  - 교재 주석 "//AP에 의해 ESP 모듈에 할당된 IP 출력", 강의는 "//DHCP에 의해 ..."
  - 교재 include 주석 "// MQTT 클라이언트 라이브러리 삽입", WiFiClient·PubSubClient 주석이 더 길다.
  - 교재 setCallback 주석 "구독 토픽에 대한 메시지를 받았을 때...", 강의는 "가입한(subscribe) 토픽에서..."
  - 교재는 `} else {`를 `}` / `else {` 두 줄로 나눴다.
- 주의:
  - 강의 슬라이드 이미지에서 ssid/password 문자열의 여는 따옴표가 굽은 따옴표(“)로 보인다. 그대로 복사하면 컴파일 오류가 난다(_text는 직선 따옴표).
  - **시험장에서 MQTT 실통신 불가**. 이 실습의 callback 파싱 로직(문자열→toInt→analogWrite)은 Serial/LoRa 수신 처리로 바꿔 써야 한다.

### CH07-06 RGB LED 랜덤 색 표현 (7주차 추가)
- 요구사항: random(256)으로 Red·Green·Blue 핀에 각각 0~255 난수를 만들고, randomSeed(seed)로 난수 발생을 초기화한다.
- 핀: rLedPin = 5 (**D1**), gLedPin = 4 (**D2**), bLedPin = 0 (**D3**)
- `analogWriteRange(255)`: 8비트 해상도라 random(256) 값을 그대로 출력한다.
- `millis()-lastTime>500` 조건으로 **0.5초마다** 새 색을 낸다(delay 미사용 논블로킹 패턴).
- 시리얼 115200. 출력은 `\n======================` 다음에 `RGB : 123 45 210` 형식
- RGB LED 종류(공통 캐소드/애노드)와 저항은 이 문서에 없다. 교재 8장 부품표에는 "캐소드 공통형 3색 RGB LED"와 220Ω이 있다. 4주차 디지털 출력 장의 RGB 회로와 대조가 필요하다.
- 주의(조사자 메모):
  - D3=GPIO0은 부팅 모드 핀(FLASH)이다. 부팅 때 LOW로 끌리면 부팅에 실패할 수 있다. 공통 캐소드에 저항을 거쳐 연결하면 대체로 문제없다.
  - 공통 애노드라면 값이 반전된다(255−값).

### CH07-07 (과제 8주(2)) MQTT Color Picker로 RGB LED 제어 (`task/8.png`)
- 원문:
  - 「MQTT 앱의 Color Picker를 이용하여 NodeMCU(클라이언트)에 연결된 RGB LED를 제어」
  - 1. MQTT 앱(클라이언트)과 NodeMCU(클라이언트)에서 사용하는 토픽을 설정
  - 2. MQTT 앱(클라이언트)에서 Color Picker 판넬을 이용
  - 3. Color Picker 판넬에서 RGB 포맷 선택
    - 전송 포맷 : **`rgba(rrr, ggg, bbb, 1)`**
    - 각 값은 **0~255**
    - **ggg와 bbb 값 앞에 공백이 하나 있음**
- 예시 페이로드(포맷 그대로 적용): `rgba(255, 0, 0, 1)`. 쉼표 뒤 공백이 있으므로 `"rgba(255,0,0,1)"` 꼴이 아니다.
- **파싱 코드는 강의, 교재, 과제 이미지 어디에도 없다.** 2단계에서 새로 작성해야 한다. 이 경우 원본이 아닌 자체 작성 코드임을 표기해야 한다.
- 토픽 이름과 RGB 핀은 과제에 지정되어 있지 않다. 7주차 추가 자료(D1/D2/D3, analogWriteRange(255))를 따르는 것이 자연스럽다(추정).
- "판넬"이라는 용어로 보아 이 과제는 강의의 "MQTT Dashboard" 앱(위젯)이 아니라 다른 앱(IoT MQTT Panel 계열)을 쓰는 것으로 보인다(추정).
- 제목은 "8주(2)"인데 task 폴더에는 이 이미지 하나뿐이다. 8주(1)는 확인되지 않았다.
- 이미지 위의 손글씨("0°", "180°", 상단 판독 불가 메모)는 과제 내용과 관계없어 보인다.

## 4. 과제/연습문제/도전과제
- 교재 7장(p.190~210)에는 **연습문제나 과제 절이 없다**(p.218 = 교재 210쪽 Dashboard 그림 7.12로 장이 끝남).
- 강의 PDF(30쪽)에도 "과제" 슬라이드가 없다.
- 7주차 관련 과제: **과제 8주(2)** 「MQTT 통신 및 아날로그 출력을 통한 RGB LED 제어」(task/8.png). 상세는 CH07-07 참고. 전송 포맷은 `rgba(rrr, ggg, bbb, 1)`, 값 범위 0~255, ggg와 bbb 앞에 공백 1개.

## 5. 시험 대비 메모
- **필기·빈칸 대비 키워드**:
  - DAC 미내장 → PWM 사용
  - PWM = Pulse Width Modulation(펄스 폭 변조), 평균 직류 전압
  - 듀티비 = Ton/T×100
  - D0~D8 9개 핀, 10비트 0~1023, 1023 = 100%, 기본 1kHz
  - analogWriteFreq는 1Hz~40kHz
  - analogWriteRange 기본 1023, 255이면 8비트
  - SG90: 20ms 주기, 0.5ms = 0°, 1.45ms = 90°, 2.4ms = 180°. 브라운 = GND, 빨강 = 전원, 오렌지 = PWM
  - attach(pin,min,max): 교재 디폴트 544/2400, 실습은 500/2400
  - map은 입력 값을 제한하지 않는다(그래서 constrain 사용)
  - delayMicroseconds 최대 16383
- **빨간 글씨로 강조된 문장**: "D0~D8을 아날로그 출력", "DAC가 내장되어 있지 않음", "디지털 신호 값으로 아날로그 값과 유사한 효과를 만들어내는 기술로 PWM 방식을 사용", "서보의 위치는 펄스의 HIGH 시간에 비례", "입력 값을 제한하지는 않음", "analogWriteRange(1023); //또는 analogWriteResolution(10) 10비트 해상도"
- **LoRa 결합 예상**: A보드 가변저항 ADC → LoRa 전송 → B보드 LED PWM 밝기(CH07-02 로직), 서보 각도(CH07-04 로직), RGB 색(`rgba(r, g, b, 1)` 또는 "r,g,b" 문자열 파싱 + analogWriteRange(255)) → 결과를 반환해 A보드에 출력. MQTT callback의 "문자열 → toInt → analogWrite" 패턴을 LoRa 수신 문자열 처리에 그대로 옮기면 된다.
- **범위 혼동 주의**: LED 실습은 0~1023(Range 1023), RGB 보충자료와 Color Picker는 0~255(Range 255). 한 스케치에서 섞을 때는 map으로 변환하거나 Range를 통일해야 한다.
- **핀 충돌 주의**: 서보 D7(GPIO13)과 LED D5(GPIO14)는 SPI(HSPI MOSI/SCLK) 핀과 겹친다. LoRa 모듈이 SPI(D5~D8)를 쓰면 **핀 재배치가 필요**하다. 13주 LoRa 핀과 반드시 대조해야 한다.
- RGB D1/D2(GPIO5/4)는 I2C(SCL/SDA) 기본 핀과 겹친다. LCD(I2C)와 함께 쓸 때 충돌하므로 재배치가 필요하다.
- Servo 라이브러리는 ESP8266 core에 포함되어 있다(별도 설치 불필요). PubSubClient는 외부 라이브러리지만 MQTT는 시험에서 실통신이 불가하다.

## 6. 미확인 목록
- 없음: 강의 30쪽, 보충 2쪽, 교재 PDF p198~p219 모두 이미지로 판독했다.
- 참고 사항(누락이 아니라 원문에 정보가 없는 것):
  - RGB LED 모델명과 공통극 종류, 저항값이 7주차 추가 자료에 없다.
  - Color Picker 과제의 토픽 이름, 핀, 앱 이름이 과제 이미지에 없다.
  - 과제 8주(1) 이미지는 task 폴더에 없다.
  - 시리얼 모니터 출력 캡처는 강의와 교재 모두 없다.
