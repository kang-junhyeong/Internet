# CH10 ESP8266 NodeMCU I2C 통신을 활용한 센서 제어 (I2C·BH1750FVI·문자 LCD) 조사 보고서

## 0. 조사 대상
- **강의 PDF**: `[11주] 사물인터넷및실습_I2C통신.pdf`, 총 51쪽, **p.1~51 전부 확인**
  (Read 도구 PDF 렌더링이 안 되어(pdftoppm 없음) scratchpad에 복사 후 Windows.Data.Pdf로 PNG 렌더링해 전 페이지 이미지 확인 + `_text/[11주] 사물인터넷및실습_I2C통신.txt`로 코드 기호 대조)
- **교재**: 제10장 「ESP8266 NodeMCU I2C 통신을 활용한 센서 제어」
  - 10.1 I2C 통신 또는 TWI 통신 / 10.2 BH1750FVI 조도 센서 / 10.3 Wire 라이브러리 / 10.4 문자 LCD / 10.5 NodeMCU I2C 통신을 사용한 센서 제어 실습(실험 10-1~10-6) / 10.6 MQTT 통신을 사용하여 NodeMCU에 연결된 조도센서 제어 실습(실험 10-6, 번호 중복)
  - 인쇄 쪽수 **260~294쪽**, PDF 페이지 **p268~p302** (지시 범위 p269~p302 + 장 표지 p268, 다음 장 시작 p303(11장, 295쪽) 확인). 쪽수 오프셋 +8 일치.
  - 장 끝 연습문제 없음.

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **I2C(TWI)**: 1980년대 초 **필립스** 개발 IC 간 직렬통신. **2개 선(SDA 데이터, SCL 클럭)** → TWI(Two Wire Serial Interface). 마스터 1개, 슬레이브 1개 이상. **슬레이브는 7비트 주소로 구분**. (교재) 두 회선에 **풀업저항** 필요, 주소 범위 **1~126(0x01~0x7E)**, 0x00=브로드캐스트, 0x7F=테스트(할당 불가).
- **스타트 조건**: SCL High일 때 SDA High→Low. **스톱 조건**: SCL High일 때 SDA Low→High.
- **쓰기 포맷**: Start | 주소7bit | R/W=0 | ACK | Register Address(8bit) | ACK | Data(8bit) | ACK | Stop. ACK = LOW '0'.
- **읽기 포맷**: Start|주소|0|ACK|Register(또는 명령어)|ACK|Stop → Start|주소|**1**|ACK|Data|ACK|Stop (11단계).
- **NodeMCU I2C 핀(빨간 강조)**: **D1 = GPIO5 = SCL**, **D2 = GPIO4 = SDA**. 코드는 항상 `Wire.begin();`(인자 없음, 기본핀). `Wire.begin(SDA,SCL)` 형태는 강의·교재 어디에도 없음.
- **BH1750FVI**: ADD=HIGH → **0x5C(1011100)**, ADD=LOW → **0x23(0100011)**(실습은 ADD를 GND에 연결 → 0x23). 0~65535 lux, **16비트(2바이트) 출력, 초기값 0x00 0x00**, 6가지 모드. Continuously H-Resolution Mode = **0x10 (0001_0000)**, 1 lx 해상도, 측정 120ms(최대 180ms). Mode2 = 0x11(0.5 lx, "1lx보다 2배 높게 나옴"). L-Res=0x13(4lx,16ms). One Time H=0x20/H2=0x21/L=0x23. Power Down 0x00, Power On 0x01, Reset 0x07.
- **조도 계산(빨간 강조)**: `lux = (firstByte*256 + secondByte)/1.2` (상위 바이트 먼저).
- **Wire 함수 원형**: `void Wire.begin(address)`(주소 없으면 마스터), `void Wire.beginTransmission(address)`, `byte Wire.write(value|string|data,length)`(쓴 바이트 수), `byte Wire.endTransmission()/(stop)` 리턴 **0 성공, 1 버퍼 초과, 2 주소 NACK, 3 데이터 NACK, 4 기타**, `byte Wire.requestFrom(address, quantity[, stop])`(받은 바이트 수), `byte Wire.available()`, `byte Wire.read()`.
- **문자 LCD**: LCD = Liquid Crystal Display. 문자형/그래픽형. 드라이버 **Hitachi HD44780**(교재). **16×2(16문자×2줄)**, 16핀(VSS GND, VDD 5V, V0 밝기, RS, R/W, EN, D0~D7, A/K 백라이트), 4비트/8비트 인터페이스, 문자 **5×8 픽셀**, **사용자 정의 문자 8개(ID 0~7)**.
- **I2C 문자 LCD**: 후면에 **I2C LCD 인터페이스 어댑터** 장착(사진상 A0/A1/A2 점퍼, 가변저항, LED 점퍼가 있는 흔한 PCF8574 계열 백팩 모양 — 단 **칩 이름 "PCF8574"는 자료에 없음**). **7비트 주소 0100111 = 0x27**(0x3F 언급 없음). 배선 GND, **VCC 3.3V(빨간색)**, SDA→D2, SCL→D1.
- **라이브러리**: 라이브러리 매니저에서 `LiquidCrystal_I2C` 검색 → **"LiquidCrystal I2C by Frank de Brabander"**, 화면상 **1.1.2 설치됨**. 헤더 `#include <LiquidCrystal_I2C.h>`.
- **LCD 함수(원형)**: `LiquidCrystal_I2C lcd(addr, cols, rows);` 예 `lcd(0x27, 16, 2)` / `void lcd.init()`(LCD 초기화, 화면 지움·커서 홈) / `lcd.backlight()`(코드에서만 사용, 표 없음) / `void lcd.clear()` / `void lcd.home()` / `void lcd.setCursor(col, row)` **col 0~15, row 0~1 (열 먼저!)** / `byte lcd.print(data[, BASE])`(char, byte, int, long, string, String; BIN/DEC/OCT/HEX) / `byte lcd.write(data)` / `lcd.cursor()`, `lcd.noCursor()` / `lcd.scrollDisplayRight()`, `lcd.scrollDisplayLeft()`(강의만; 두 줄이 함께 이동) / `byte lcd.createChar(num, data)`(표에는 리턴 void).
- **lcd.begin()은 강의·교재 어디에도 없음. 항상 `lcd.init();` → `lcd.backlight();`.**
- **사용자 정의문자(빨간 강조)**: setup()에서 `lcd.createChar(0, UpArrow);`, 출력은 `lcd.write((byte)0);` — **"(byte)를 꼭 붙임"**. 문자 생성 사이트(교재): https://omerk.github.io/lcdchargen/
- `lcd.write(97)` → 'a' 출력, `lcd.print(97)` → "97" 출력 (교재 예, write와 print 차이).

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH10-01 | I2C 주소 스캐너 (조도센서 주소 찾기) | 교재 실험 10-1 p.276~278 (강의 없음) | BH1750FVI | Wire | SDA D2, SCL D1, ADD·GND→GND, VCC 3V | beginTransmission, endTransmission()==0, println(addr,HEX) | 전체, `CH10-01_I2CScanner_book.txt` | 불필요 | LCD 주소(0x27/0x3F) 확인용 필수 도구 |
| CH10-02 | BH1750 조도값 → 시리얼 모니터/플로터 | 강의 [실습1] p.27~30 / 교재 실험 10-2 p.279~280 | BH1750FVI | Wire | 위와 동일 | write(0x10), requestFrom(0x23,2), read×2, /1.2 | 전체, `_lec`(2초) / `_book`(5초) 둘 다 | 불필요 | 조도 기반 LED 제어 등 |
| CH10-03 | I2C LCD 문자 출력 + 0~100 카운터 | 강의 [실습2] p.31~33 / 교재 실험 10-3 p.281~282 | I2C 16×2 문자 LCD(0x27) | LiquidCrystal_I2C | GND, VCC 3V, SDA D2, SCL D1 | init, backlight, print, setCursor(0,1) | 전체, `_lec`(int 변수) / `_book`(#define) | 불필요 | 값 표시 기본 틀 |
| CH10-04 | BH1750 조도값 → I2C LCD 출력 | 강의 [실습3] p.34~37 / 교재 실험 10-4 p.282~284 | BH1750FVI + I2C LCD | Wire, LiquidCrystal_I2C | 두 모듈 SDA/SCL 버스 공유(D2/D1), GND·3V 공유 | "lux : "+(String)lux, setCursor(0,1) | 전체, `_lec`(괄호 오류 있음) / `_book` | 불필요 | 센서값 LCD 표시 (작년 "crystal" 출력 유형) |
| CH10-05 | 사용자 정의문자(↑↓) + 카운터 | 강의 [실습4] p.38~40 / 교재 실험 10-5 p.285~286 | I2C LCD | LiquidCrystal_I2C | CH10-03과 동일 | createChar(0/1), write((byte)n) | 전체, `_lec` / `_book` | 불필요 | 특수기호(아이콘) 표시 |
| CH10-06 | 시리얼 입력 "열 행 문자열" → LCD 표시 | 교재 실험 10-6(첫 번째) p.287~288 (강의 없음) | I2C LCD | LiquidCrystal_I2C | CH10-03과 동일 | readStringUntil('\n'), indexOf(' '), substring, toInt, clear, setCursor(col,row) | 전체, `CH10-06_SerialToLCD_book.txt` | 불필요 | 다른 보드(LoRa 수신 등)에서 받은 문자열을 LCD 표시하는 틀 |
| CH10-07 | MQTT로 조도값 발행 → 대시보드(게이지/라인차트) | 강의 p.41~51 / 교재 10.6 실험 10-6(두 번째) p.288~294 | BH1750FVI | ESP8266WiFi, PubSubClient, Wire | CH10-02와 동일 | wireSensorCtrl(), client.publish("nodeMCU/light", ...) | 전체, `_lec` / `_book` | **필요** (test.mosquitto.org:1883) | 시험에선 MQTT 불가 → wireSensorCtrl 함수만 재사용 |
| CH10-08 | (참고) LCD Hello World 예제 화면 | 강의 p.17 / 교재 그림 10.9 p.271 (동일) | I2C LCD | LiquidCrystal_I2C | – | init, backlight, setCursor(0,0), print("Hello, World!") | 일부(1~23행), `CH10-08_LCDHelloWorldIDE_lec.txt` | 불필요 | – |
| CH10-09 | (참고) LCD 함수 예시 조각 | 강의 p.18,21,22,24 / 교재 p.271~276 | – | LiquidCrystal_I2C | – | setCursor, print, write, scroll, createChar | 일부, `_lec` / `_book` | 불필요 | – |

## 3. 실습별 상세

### CH10-01 I2C 주소 스캐너 (교재 전용)
- 요구사항: ADD를 접지에 연결(LOW)한 상태에서 주소 확인. 쓰기 모드로 7비트 주소 1~126을 하나씩 전송하여 응답 확인 → 응답 주소를 시리얼 모니터에 출력.
- 회로(그림 10.11): 조도센서 GND·ADD → NodeMCU GND, VCC → 3V, SDA → D2(GPIO4), SCL → D1(GPIO5).
- 115200bps. 출력 예(그림 10.12): `I2C 장치 스캔 중 ...` / ` - 장치 발견 : 0x23` / ` ==> 발견 된 I2C 장치 :1`. 5초마다 반복.
- 스케치명 `ESP8266_I2C_Sensor_AddressFinding`. 루프 범위 `address < 127`(1~126). 각 주소 후 `delay(5)`.
- 교재 HelloWorld 화면 주석에도 "if you don't know your display address, run an I2C scanner sketch" 문구 있음 → LCD가 0x27이 아닐 때 이 스캐너로 확인.

### CH10-02 BH1750 조도값 → 시리얼 (강의 실습1 / 교재 실험 10-2)
- 요구사항: "BH1750FVI 조도 센서를 사용하여 **5초마다** 조도 값을 읽어 시리얼 플로터(교재: 시리얼 모니터)에 출력". 절차: ① 0x23+W로 0x10(continuously H-resolution) 전송 ② 최대 180ms 측정 대기 ③ 0x23+R로 2바이트(High[15:8], Low[7:0]) 읽기 → (first*256+second)/1.2.
- 회로: CH10-01과 동일(강의 p.28, 교재 그림 10.11).
- 115200bps, 결과: 강의 p.30 시리얼 플로터(값 약 50~300, 손으로 가리면 떨어짐), 시리얼 모니터 `295.83`, `295.00` 등. `Serial.println(lux)` → float 소수 2자리.
- **강의 vs 교재 차이**: 주기 **강의 2000ms(주석 "2초")** vs **교재 5000ms**. 강의 주석 "continously", 교재 "continuously". 교재는 `while(Wire.available() < 2) ;` 한 줄. 강의는 `//Serial.println("H resolution mode");` 주석 줄 있음.
- 오류/주의: 요구사항 5초 ↔ 강의 코드 2초 불일치. 주석 "(0x00100011)"은 2진수를 0x로 잘못 표기(실제 0x23 = 0b0100011). 교재 인쇄본 `voidsetup()`, `voidloop()`, `floatlux` 공백 누락 → 그대로 치면 컴파일 오류. 측정 명령 후 대기(120~180ms) 없이 바로 requestFrom 하므로 첫 읽기는 이전 측정값/0일 수 있음(연속 모드라 2회차부터 정상). `while (Wire.available() < 2);`는 센서 미연결 시 무한대기 가능(ESP8266 WDT 리셋 위험).

### CH10-03 I2C LCD 문자 출력 + 카운터 (강의 실습2 / 교재 실험 10-3)
- 요구사항: "I2C 인터페이스를 갖는 LCD에 텍스트 표시 및 1초에 1씩 증가시켜 0~100을 반복 표시", LCD 주소 0x27.
- LCD 표시(원문 격자): 1행 `Welcome I2C LCD` (15자, 16번째 칸 빈칸), 2행 `0`(→1,2,…,100).
- 회로: LCD GND→GND, VCC→3V, SDA→D2(GPIO4), SCL→D1(GPIO5).
- 동작: setup에서 init→backlight→print(InitMessage)(커서 (0,0)부터). loop: setCursor(0,1)→print(numValue)→delay(1000)→`++numValue == 101`이면 0으로, 2행을 공백 16개로 지움("100" 잔상 제거 목적).
- **강의 vs 교재**: 강의 `int lcdColumns = 16; int lcdRows = 2; LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);` / 교재 `#define lcdAddress 0x27`, `#define lcdColumns 16`, `#define lcdRows 2`, `lcd(lcdAddress, lcdColumns, lcdRows)`. 교재 주석 "(공백 16개 임)".
- 주의: 강의 이미지의 공백 개수는 셀 수 없음(텍스트 레이어 2칸) → 교재 "16개"를 채택. 이 코드는 Wire.h를 include하지 않음(라이브러리가 내부 include). Serial 미사용.

### CH10-04 BH1750 조도값 → I2C LCD (강의 실습3 / 교재 실험 10-4) ★LCD 출력 형식 핵심
- 요구사항: "BH1750FVI 조도 센서를 사용하여 **5초마다** 조도 값을 읽어 LCD에 출력". 센서 0x23(ADD LOW), continuously H-resolution(0x10), LCD 0x27.
- **LCD 표시 형식(원문 격자)**: 1행 `Welcome I2C LCD`, 2행 `lux : 500.23` (l,u,x,공백,:,공백,5,0,0,.,2,3 — 열 0부터 12자).
  - 코드: `String luxString="lux : "+(String)lux;` → `Serial.println(luxString);` + `lcd.setCursor(0,1); lcd.print(luxString);`
  - `(String)lux` = String(float) → **소수 둘째 자리까지** 표시.
- 회로(강의 p.35, 교재 그림 10.15): 센서 GND·ADD·LCD GND → GND, 센서 VCC·LCD VCC → 3V, 센서 SDA·LCD SDA → D2, 센서 SCL·LCD SCL → D1 (**한 I2C 버스에 두 슬레이브 공유**, 주소 0x23/0x27로 구분).
- 115200bps, 시리얼 출력 `lux : 500.23` 형식.
- **강의 vs 교재**: 강의 2000ms(주석은 "1초가 지났는지 확인") / 교재 5000ms("5초"). 교재 #define 사용. 교재 스케치명 표기 `ESP8266_SerialMonitor_LEDCtrl`(다른 실습 이름이 잘못 들어간 것으로 보임).
- **강의 원본 오류**: ① p.36 선언부 끝에 짝 없는 `}` ② p.37 loop()를 닫는 `}` 누락 ③ 주석 "1초" vs 값 2000 ④ 요구 5초 vs 2초. → 원본 파일에는 그대로 두었음. 2단계에서 수정 필요.
- 잠재 문제: 2행을 지우지 않고 덮어쓰므로 자릿수가 줄면(예 `lux : 1000.00` → `lux : 99.17`) 뒷글자 잔상이 남음 → 응용 시 2행을 공백으로 지우거나 뒤에 공백 패딩 권장.

### CH10-05 사용자 정의문자 ↑↓ + 카운터 (강의 실습4 / 교재 실험 10-5)
- 요구사항: "사용자 정의문자로 8개까지의 8×5 픽셀 문자를 생성할 수 있으므로 위쪽 화살표(↑)와 아래쪽 화살표(↓)를 생성하여 사용자 정의문자 ID 0, 1에 할당", "1초 간격으로 0~100까지 카운트를 하고 **짝수이면 위쪽 화살표(↑) 홀수이면 아래쪽 화살표(↓)**를 표시".
- LCD 표시(원문 격자): 1행 `WelcoMe I2C LCD`(격자 그림만 M 대문자 — 오타, 코드는 "Welcome I2C LCD"), 2행 `0-->↑`.
- 비트맵: UpArrow = 0b00100, 0b01110, 0b11111, 0b00100 ×5 (hex 0x04,0x0e,0x1f,0x04,0x04,0x04,0x04,0x04). DownArrow = 0b00100 ×5, 0b11111, 0b01110, 0b00100.
- 코드 핵심: `numDisplay=(String)numValue+"-->"; lcd.print(numDisplay); if(numValue%2) lcd.write((byte)1); else lcd.write((byte)0);`
- setup 순서: init → backlight → print(InitMessage) → createChar(0, UpArrow) → createChar(1, DownArrow). (createChar를 print 뒤에 호출해도 loop의 setCursor가 DDRAM 주소를 재설정하므로 정상.)
- 강의 vs 교재: 강의 int 변수, 교재 #define. 로직 동일.
- 주의: `lcd.write(0)`처럼 (byte) 없이 쓰면 모호성 컴파일 오류 가능 → 교수님이 "(byte)를 꼭 붙임" 강조.

### CH10-06 시리얼 입력 → LCD (교재 실험 10-6 첫 번째, 강의 없음)
- 요구사항: 시리얼 모니터 줄바꿈 옵션 **"새 줄"**, **115200**. 입력 형식 **`열 (SP) 행 (SP) 문자열`**. 폴링으로 수신 → 열·행·문자열 분리 → LCD (열, 행)에 문자열 표시. LCD 0x27, 회로 그림 10.14.
- 동작: `readStringUntil('\n')` → `indexOf(' ')`, `indexOf(' ', fstBlank+1)` → `substring().toInt()` → `lcd.clear(); lcd.setCursor(col,row); lcd.print(message);`. 시리얼 에코 `" 수신 문자열 :"+StringPayload`.
- 입력 예(조사자 예시, 원문에 없음): `3 1 Hello` → 2행 4번째 칸부터 Hello.
- 주의: 교재 실험 번호 "10-6"이 10.6절 MQTT 실험과 중복. lcd.clear()로 이전 내용 전부 삭제(초기 Welcome 메시지도 사라짐). "새 줄" 대신 "Both NL & CR"이면 문자열 끝에 '\r'이 붙어 LCD에 이상 문자 가능.

### CH10-07 MQTT 조도 모니터링 (강의 p.41~51 / 교재 10.6절)
- 요구사항: NodeMCU가 **2초마다** I2C로 조도 읽고 토픽 **"nodeMCU/light"**에 조도 값 페이로드 발행. 대시보드는 구독 후 Gauge/Line chart로 표시. 브로커 **test.mosquitto.org**(또는 mqtt-dashboard.com), 포트 1883. H/W는 앞 실험(조도센서만) 그대로.
- 핵심 함수: `void wireSensorCtrl(byte SensorAddress, byte SensorCmd, byte numByte, byte *dataByte)` — beginTransmission/write(cmd)/endTransmission → requestFrom(addr, numByte) → while(available()) `*(dataByte+i)=Wire.read(); i++;`. **센서 읽기 범용 함수로 재사용 가치 큼.**
- 시리얼 출력: `illumination value : 295.83`, `Publish message: ...`.
- 대시보드(MQTT Dash 앱) Gauge: Name 조도값, Min 0, Max 300, Min Step 1, MQTT connection mosquitto.org, topic nodeMCU/light, Type Half top, Fill color 붉은색(#b71c1c), Font size 20, Show unit, Unit lux. Line chart: Name 조도값, Points 100, Show X/Y axis(표의 "ensble/enble"은 enable 오타). 결과 화면 "293 lux".
- 강의 vs 교재: 로직 동일. 교재 `Serial.print("WiFiconnected to ");`(공백 누락), IP 주석 "AP에 의해"(강의 "DHCP에 의해"), PubSubClient 주석 차이, `else {` 줄바꿈.
- **원본 버그**: `strLux.toCharArray(publishPayload, strLux.length());` — 두 번째 인자는 null 포함 버퍼 크기이므로 **마지막 한 글자가 잘림**(예 "295.83" → "295.8"). 올바르게는 `strLux.length()+1`. reconnect()에서 연결 실패 시 delay(5000) 블로킹. 시험에서는 MQTT 사용 불가.

### CH10-08 / CH10-09 참고 코드
- CH10-08: Arduino IDE 2.3.2, 보드 "NodeMCU 1.0 (ESP-12E Module)", COM10, 파일 `ESP8266_I2C_LCD.ino`. 라이브러리 매니저 결과 3개: (맨 위 이름 잘림, 2.0.1 설치 버튼), **LiquidCrystal I2C by Frank de Brabander 1.1.2 설치됨**, LiquidCrystal I2C Multilingual by Loc P...
- CH10-09: 함수 예시 조각. 강의에만 scrollDisplayRight/Left 예(4회 오른쪽, 6회 왼쪽), 교재에만 write(97)/print(97) 예.

## 4. 과제/연습문제/도전과제
- 강의 PDF에 "과제", "실습 과제", "연습" 슬라이드 **없음** (실습 1~4 + MQTT 실습만).
- 교재 10장에 장 끝 연습문제 **없음** (294쪽 그림 10.17 다음 바로 11장).

## 5. 시험 대비 메모
- **LCD 기본 틀(교수님 방식)**: `#include <LiquidCrystal_I2C.h>` → `LiquidCrystal_I2C lcd(0x27, 16, 2);` → setup `lcd.init(); lcd.backlight(); lcd.print(...)` → loop `lcd.setCursor(0,1); lcd.print(값);`. `lcd.begin()` 사용 안 함. 출력 형식은 `"라벨 : "+(String)값` 문자열을 만들어 Serial과 LCD에 동시에 출력하는 패턴.
- **setCursor(col, row)** — 열이 먼저(0~15), 행이 나중(0~1). 2행 첫 칸 = `setCursor(0,1)`. 빈칸 문제로 자주 나올 만함.
- 2행 지우기 = `lcd.print("                ")`(공백 16개) 패턴, 전체 지우기 = `lcd.clear()`.
- 사용자 정의 문자: `createChar(ID, 배열)` + `write((byte)ID)`. **도(°) 기호, 한글 등은 자료에 전혀 없음** — 필요 시 createChar로 직접 만들거나(자료 방식) HD44780 내장 문자 사용(자료 외 지식, 미검증).
- LCD 주소: 자료는 **0x27만** 사용. 실제 부품이 0x3F일 수 있으므로 CH10-01 스캐너를 USB에 반드시 준비(LCD도 같은 버스에 꽂으면 0x27 표시됨).
- 전원: 자료는 LCD·센서 모두 **3.3V(3V 핀)**. 5V LCD를 3.3V로 구동하면 글자가 흐릴 수 있음 → 백팩 가변저항(파란 트리머)으로 명암 조정(자료 사진에 가변저항 있음, 조정 설명은 없음).
- 핀: I2C 고정 **D1=SCL(GPIO5), D2=SDA(GPIO4)**. LoRa 등 다른 모듈과 결합 시 D1/D2를 비워 둬야 함(LoRa 장 핀 배치와 충돌 여부 확인 필요).
- **LoRa 결합 가능성**: 송신 보드에서 BH1750 조도(CH10-02/wireSensorCtrl) 측정 → LoRa 전송 → 수신 보드에서 I2C LCD에 `"lux : "+값` 표시(CH10-04 형식) 또는 CH10-06의 문자열 파싱 + LCD 표시 틀 활용. MQTT 실습은 시험 불가이므로 센서·LCD 부분만 분리 재사용.
- 작년 "crystal" LCD 출력 문제 대비: LiquidCrystal_I2C 라이브러리(Frank de Brabander 1.1.2)가 시험 PC에 설치돼 있는지 사전 확인 필요(인터넷 불가) → 라이브러리 zip을 USB에 넣어 두는 것을 2단계에서 검토.

## 6. 미확인 목록
| 위치 | 사유 |
|---|---|
| 강의 p.33, p.40 `lcd.print("…")` 공백 개수 | 이미지상 넓은 공백이나 개수 판독 불가, 텍스트 레이어는 2칸으로 추출. 교재(p.282, p.286)에 "공백 16개" 명시되어 16칸 채택 |
| 강의 p.17 / 교재 그림 10.9 IDE 코드 24행 이후 | 스크린샷 화면 밖(판독 불가) |
| 강의 p.17 라이브러리 매니저 첫 번째 검색 결과 이름(2.0.1) | 스크롤로 잘려 이름 미확인 |
| I2C LCD 어댑터 칩 모델명(PCF8574 여부) | 강의·교재 모두 칩 이름 언급 없음(사진만) |
