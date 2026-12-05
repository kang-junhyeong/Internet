# BLOCKS.md — 복사·붙여넣기 블록 모음 (06_기능별_교체템플릿)

> 분류: **[자체]** 이 USB용으로 만든 코드 (receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님).
> 장치 코드 안의 공식·변수명(RGBLED_Display, dht, myServo, lcd, lightSensorAddress, sendData 등)은 교재 원본에서 가져옴.
>
> **이 파일의 모든 코드 블록은 컴파일에 성공한 스케치에서 자동으로 잘라 온 것**이다 (`_build/blocks.js`).
> 각 블록 아래 `출처(컴파일된 파일)`가 그 스케치. 템플릿 .ino 파일에서 `[블록 시작: 이름]`을 Ctrl+F로 찾아 복사해도 같은 코드다.
> (`V_..._allon_stripped` = 모든 USE_ 스위치를 켜고 `#if USE_` 줄을 걷어낸 컴파일 확인판 — 블록 안에 `#if`가 남지 않게 하려고 사용)

## 0. 붙이는 규칙 (먼저 읽기)

| 블록 종류 | 어디에 붙이나 | 함께 필요한 것 |
|---|---|---|
| 통신 블록 | 템플릿의 `[블록 시작: 통신-○○]` ~ `[블록 끝: 통신-○○]`를 **통째로 교체** + 맨 위 `[시험 수정 구간: 통신]`도 같이 교체 | `pinUse()`(핀 점검), `parseFrame()`/`processFrame()`(뼈대) |
| 장치 블록 (입력·출력) | 전역 위치(함수 밖), 통신 블록보다 **위** 아무 곳 | 핀 상수(`#define ○○_PIN`), `pinUse()` — 없으면 `pinUse(...)` 줄만 지워도 됨 |
| init 함수 호출 | `initDevices()` 안에 `initDHT();`처럼 한 줄 추가 | – |
| 명령 처리 조각 | `processFrame()` 안 `[시험 수정 구간: 명령 처리]` 구간 (다른 `if` 블록 사이) | 해당 장치 블록 |
| 응답 표시 조각 | `processFrame()` 안 `[시험 수정 구간: 응답/표시 처리]` | `showLCD()` |
| 타이밍 블록 | 전역 위치 + `setup()`에 init 호출 + `loop()`에 `if (플래그) {...}` | – |

- 모든 통신 블록은 **같은 함수 4개**를 가진다: `void initComm()`, `void commSend(String msg)`, `String commReceive()`, `void serialMonitorInput()` → 통신 블록만 바꾸면 뼈대·명령 표는 그대로 동작.
- 공통 함수 이름: 한 줄 수신 `commReceive()` → 해석 `parseFrame(line)` → 명령 처리 `processFrame(cmd, val)` → 회신 `sendFrame(cmd, val)` → 표시 `showLCD(1줄, 2줄)`.
- 장치 블록 안의 `pinUse(핀, "이름")`은 부팅 때 `[핀] D7(GPIO13) = DHT22`를 출력하고 같은 핀을 두 장치가 쓰면 `[핀 경고]`를 출력한다.
- 핀 상수 기본값은 템플릿 `[시험 수정 구간: 핀·상수]` 참고 (LED_PIN D4, RGB D7/D8/D3, SERVO_PIN D7, DHT_PIN D7, TOUCH_PIN D0, ANALOG_PIN A0, LCD_ADDR 0x27, BH1750_ADDR 0x23).

---

## 1. 뼈대 (모든 템플릿 공통)

### 1-1. 핀 점검 `pinUse()` — 전역 맨 위 (모든 장치·통신 블록이 호출)
{{B:V_TPL_01_allon_stripped:핀 점검}}

### 1-2. 공통 도구 — CSV 분리 `csvField/csvCount`, 숫자 검사 `isNumberText`, 숫자 출력 `numText`
- 어디에: 전역 (핀 점검 다음). RGB·계산기·명령 표가 사용.
- 예: `csvField("12,34", 1)` → `"34"`, `csvCount("255,0,128")` → 3, `isNumberText("-3.5")` → true, `numText(46.0)` → `"46"`, `numText(3.5)` → `"3.50"`
- 필요한 상수: `#define CALC_DECIMALS 2`
{{B:V_TPL_01_allon_stripped:공통 도구}}

### 1-3. 프레임 해석 `parseFrame()` — 두 형식 + 평문 (교재 12·13장 `@CMD#VAL!` / 과제 13주 `!CMD@VAL#`)
- 어디에: 전역. 필요한 상수 = 템플릿 `[시험 수정 구간: 프레임]` (과제 13주 `!CMD@VAL#` 형식이면 세 줄을 `'!'` `'@'` `'#'`):
{{E:TPL_01_Serial_Master:프레임}}
- 결과는 전역 `sensorName`(대문자 명령) / `sensorValue`(값)에 들어감. 해석 예:

| 입력 한 줄 | sensorName | sensorValue |
|---|---|---|
| `@LED#1!` | LED | 1 |
| `!LED@ON#` (ALT) | LED | ON |
| `@GET#TEMP` (끝 문자 없음) | GET | TEMP |
| `@RESET!` | RESET | (빈 값) |
| `led on` / `LED=1` | LED | on / 1 |
| `12+34` / `-3*2` | CALC | 12+34 / -3*2 |
| `3` | NUM | 3 |
| `RES=46` (상대의 평문 응답) | RES | 46 |
{{B:V_TPL_01_allon_stripped:프레임 해석 parseFrame}}

### 1-4. 수신·회신 `receiveFrame()` / `sendFrame()`
- 어디에: 전역. 필요한 전역: `String frameStr, sensorName, sensorValue; int replyTo; #define TO_COMM 0; #define TO_SERIAL 1` + `REPLY_FRAME` 상수.
- `sendFrame("TEMP", "24.5")` → `@TEMP#24.5!` (REPLY_FRAME 0이면 `TEMP=24.5`)를 명령이 온 곳(replyTo)으로 보냄.
{{B:V_TPL_01_allon_stripped:뼈대 receiveFrame·sendFrame}}

### 1-5. loop 모양 (모든 템플릿 동일)
```cpp
void loop() {
  if (receiveFrame()) {                       // ① 통신 채널에서 한 줄 수신·해석
    processFrame(sensorName, sensorValue);    // ② 명령 표 처리 → ③ sendFrame()으로 회신 → ④ showLCD()로 표시
  }
  serialMonitorInput();                       // 시리얼 모니터 입력 (통신 블록에 정의)
  checkEvents();                              // 터치·자동 보고
}
```

---

## 2. 통신 블록 (같은 함수 4개 — 통째로 교체)

### 2-1. 시리얼 모니터 (12장)
{{E:TPL_01_Serial_Master:통신}}
{{B:TPL_01_Serial_Master:통신-Serial}}

### 2-2. 보드 간 UART — SoftwareSerial (12장 응용)
- 배선: 이 보드 D5(TX) → 상대 D6(RX), 이 보드 D6(RX) ← 상대 D5(TX), **GND끼리 연결**. 두 보드 같은 UART_BAUD.
{{E:TPL_02_UART_Master:통신}}
{{B:TPL_02_UART_Master:통신-UART}}

### 2-3. 블루투스 HC-06 — Serial3 (13장)
- 배선: HC-06 VCC-3V3, GND-GND, TXD-D6, RXD-D7. 폰 앱이 줄바꿈 없이 보내도 처리(끝 문자 또는 300ms).
{{E:TPL_03_BT_Master:통신}}
{{B:TPL_03_BT_Master:통신-BT}}

### 2-4. LoRa RYLR896 — Serial2 + sendData (14장, LORA_PROTOCOL §3과 같은 함수)
- 배선: VDD-3V3(5V 금지), GND-GND, TXD-D6, RXD-D5. A=116 / B=115 / NETWORKID 6.
- RC522와 같이 쓰면 `RxPin 0`(D3), `TxPin 2`(D4) — PIN_COMBINATIONS.md C05.
{{E:TPL_04_LoRa_Master_A:통신}}
{{B:TPL_04_LoRa_Master_A:통신-LoRa}}

### 2-5. 시리얼 + 두 번째 채널 동시 (TPL_05_MultiChannel)
- 위 2-2~2-4의 코드를 `#if CH2_TYPE == 1/2/3`으로 묶고 `serialMonitorInput()`만 아래처럼 바꾼 것. 시리얼에서 `>`로 시작하면 상대에게 전달, 아니면 이 보드에서 처리(답은 시리얼로).
{{E:TPL_05_MultiChannel:통신}}

---

## 3. 입력 블록

### 3-1. 터치·버튼 에지 + 디바운스 (5장, 폴링)
- 필요한 상수: `#define TOUCH_PIN D0` / `#define TOUCH_MODE INPUT`(버튼은 INPUT_PULLUP, D0은 풀업 없음) / `#define TOUCH_ON_RELEASE 1`
- 사용: `initTouch();` (setup) → loop에서 `if (touchPressed()) { touchCount++; ... }`
{{B:V_TPL_01_allon_stripped:입력-터치·버튼 에지}}

### 3-2. PIR 에지 (5장, 폴링)
- 필요한 상수: `#define PIR_PIN D4`
- 사용: `initPIR();` → loop에서 `int e = pirEdge(); if (e == 1) ...움직임 시작; if (e == -1) ...끝`
{{B:V_TPL_06_allon_stripped:입력-PIR 에지}}

### 3-3. 가변저항 (6장)
- 필요한 상수: `#define ANALOG_PIN A0` · 사용: `int v = readPot();` (0~1023, 서보 각도는 `map(v,0,1023,0,180)`)
{{B:V_TPL_01_allon_stripped:입력-가변저항}}

### 3-4. TMP36 (6장)
- 필요한 상수: `#define ANALOG_PIN A0` (가변저항과 A0 공유 불가) · 사용: `String t = readTMP36();`
{{B:V_TPL_01_allon_stripped:입력-TMP36}}

### 3-5. DHT22 + NaN 검사 (6장)
- 필요한 상수: `#define DHT_PIN D7` · 라이브러리: DHT sensor library + Adafruit Unified Sensor
- 사용: `initDHT();` → `String t = readTemp(); if (t == "") {실패 처리}` (실패 시 빈 문자열)
{{B:V_TPL_01_allon_stripped:입력-DHT22}}

### 3-6. BH1750 조도 — raw Wire (10장, 라이브러리 미사용)
- 필요한 상수: `#define BH1750_ADDR 0x23` · `initI2C();` 다음 `initLight();` · 사용: `String lux = readLight();`
{{B:V_TPL_01_allon_stripped:I2C 시작}}
{{B:V_TPL_01_allon_stripped:입력-BH1750}}

### 3-7. RC522 UID 문자열 (11장)
- 필요한 상수: `#define RFID_SS_PIN D8` / `#define RFID_RST_PIN D0` (RST를 3V3에 직접 연결하면 255) · 라이브러리: MFRC522
- 사용: `initRFID();` → loop에서 `String uid = readUID(); if (uid != "") { ... }`
- 등록 태그 비교 예: `if (uid == "0A1B2C3D") { 허가 }` — 교재 11-2 방식 UID와 비교할 땐 앞 '0' 보충 줄을 지움.
{{B:V_TPL_06_allon_stripped:입력-RC522 UID}}

---

## 4. 출력 블록

### 4-1. LED ON/OFF + PWM (4장·7장, analogWriteRange(1023))
- 필요한 상수: `#define LED_PIN D4` / `#define LED_ACTIVE_LOW 1` (외부 LED는 0)
- 사용: `initLED();` → `setLED(true)`, `setLED(false)`, `setPWM(512)`
{{B:V_TPL_01_allon_stripped:출력-LED·PWM}}

### 4-2. RGB — 이름 / 번호 / CSV / 9자리 / PWM 혼합 (4장·12장)
- 필요한 상수: `#define RGB_R_PIN D7` `#define RGB_G_PIN D8` `#define RGB_B_PIN D3` `#define RGB_ANODE 0` · 공통 도구(csvField 등) 필요
- 사용: `initRGB();` → `RGBLED_Display(1)`(빨강) / `setRGB(255,0,128)` / `setRGBByText("RED")` / `setRGBByText("255,0,128")` / `setRGBByText("255000128")`
{{B:V_TPL_01_allon_stripped:출력-RGB}}

### 4-3. 서보 (7장, attach(핀,500,2400))
- 필요한 상수: `#define SERVO_PIN D7` · 사용: `initServo();` → `setServo(90);`
{{B:V_TPL_01_allon_stripped:출력-서보}}

### 4-4. I2C LCD `showLCD()` — 16칸 공백 채움, `°` 자동 변환 (10장)
- 필요한 상수: `#define LCD_ADDR 0x27` · `initI2C(); initLCD();` · 사용: `showLCD("Temp: 24.5°C", "Humi: 40.1 %");`
- LCD가 없을 때: 아래 블록에서 `#include`~`initLCD()` 부분과 `lcd.` 4줄을 지우면 시리얼에만 `[LCD] ...`로 출력 (템플릿은 USE_LCD 0이 그 상태).
{{B:V_TPL_01_allon_stripped:출력-LCD showLCD}}

---

## 5. 타이밍 블록

### 5-1. millis 주기 (1장 실험 1-7 방식) — 템플릿 `checkEvents()` 안
- 필요한 전역·상수: `unsigned long lastAutoTime = 0;` / `#define AUTO_MS 5000` / `#define AUTO_ITEM "POT"`
{{B:V_TPL_01_allon_stripped:타이밍-millis 주기}}

### 5-2. Ticker 플래그 (9장)
- 필요한 상수: `#define TICKER_MS 1000` · `initTicker();` → loop: `if (tickerFlag) { tickerFlag = false; ...주기 작업... }`
{{B:V_TPL_06_allon_stripped:타이밍-Ticker 플래그}}

### 5-3. Timer1 플래그 (9장, timer1_write(5000000) = 1초)
- 필요한 상수: `#define TIMER1_MS 1000` (최대 1677) · `initTimer1();` → loop: `if (timer1Flag) { timer1Flag = false; ... }`
{{B:V_TPL_06_allon_stripped:타이밍-Timer1 플래그}}

### 5-4. HW 인터럽트 플래그 (8장, IRAM_ATTR + volatile)
- 필요한 상수: `#define INT_PIN D4` `#define INT_MODE RISING` `#define INT_DEBOUNCE_MS 200` · D0은 인터럽트 불가
- `initInterrupt();` → loop: `if (intFlag) { intFlag = false; ...intCount 사용... }`
{{B:V_TPL_06_allon_stripped:타이밍-HW 인터럽트 플래그}}

### 5-5. DeepSleep (15장)
- `goDeepSleep(10);` → 10초 뒤 D0↔RST 연결로 깨어나 setup()부터 다시. 외부 깨우기는 터치 S → RST.
{{B:V_TPL_06_allon_stripped:수면-DeepSleep}}

---

## 6. 계산기 `calculate()` — a 연산자 b, 음수·실수·0나누기

- 지원: `12+34`→46, `-3.5*-2`→7, `7/2`→3.50, `7/0`→ERR:DIV0, `10%3`→1, `12 + 34`(공백), `abc`→ERR:FORMAT
- 공통 도구(isNumberText, numText) 필요.
{{B:V_TPL_01_allon_stripped:계산기 calculate}}

---

## 7. 명령 처리 조각 (processFrame 안에 붙임)

### 7-1. LED
{{B:V_TPL_01_allon_stripped:명령-LED}}

### 7-2. PWM
{{B:V_TPL_01_allon_stripped:명령-PWM}}

### 7-3. RGB
{{B:V_TPL_01_allon_stripped:명령-RGB}}

### 7-4. SERVO
{{B:V_TPL_01_allon_stripped:명령-SERVO}}

### 7-5. GET (TEMP/HUMI/DHT/TMP/LIGHT/POT) — `readItem()` 사용
{{B:V_TPL_01_allon_stripped:명령-GET}}

### 7-6. CALC / ADD·SUB·MUL·DIV (CSV)
{{B:V_TPL_01_allon_stripped:명령-CALC}}

### 7-7. LCD 문자 / RESET(과제 14주) / HELP
- 아래는 장치를 모두 켠 판이라 RESET 안에 `setLED(false)`, `RGBLED_Display(0)`가 있음 → 없는 장치 줄은 지운다.
{{B:V_TPL_01_allon_stripped:명령-LCD·RESET·HELP}}

### 7-8. 응답 표시 (상대가 보낸 결과 → 표시만, 회신 금지)
{{B:V_TPL_01_allon_stripped:응답 표시}}

### 7-9. 새 명령 만들기 (예: TPL_D2의 BRIGHT — if 블록 하나 복사 후 이름·동작만 바꿈)
{{B:TPL_D2_BT_RGB_PWM:명령-BRIGHT(D2 추가)}}
