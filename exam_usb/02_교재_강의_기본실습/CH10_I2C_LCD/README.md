# CH10 I2C 통신 — BH1750FVI 조도센서 · I2C 문자 LCD

교재 10장(p.260~294), 강의 [11주] 사물인터넷및실습_I2C통신.pdf, 과제 12주(1)(task/12.png)를 다룹니다.
컴파일 환경: arduino-cli, esp8266 코어 3.1.2, 보드 `esp8266:esp8266:nodemcuv2`, 2026-12-05. **실제 보드에서는 검증하지 못했습니다.**

## 공통 배선 (I2C)
| 장치 | VCC | GND | SDA | SCL | 주소 |
|---|---|---|---|---|---|
| BH1750FVI | 3V | GND (ADD도 GND) | D2(GPIO4) | D1(GPIO5) | 0x23 (ADD=VCC이면 0x5C) |
| I2C LCD 16x2 | 3V (흐리면 VU 5V) | GND | D2(GPIO4) | D1(GPIO5) | 0x27 (백팩에 따라 0x3F) |
| DHT22 (자체 코드만) | 3V | GND | DATA → D7(GPIO13) | – | – |

- 센서와 LCD는 같은 SDA/SCL 버스를 같이 씁니다(주소로 구분). 코드에는 항상 `Wire.begin();`(인자 없이)을 씁니다.
- LCD는 교수님 방식인 `LiquidCrystal_I2C lcd(0x27,16,2); lcd.init(); lcd.backlight();`를 따릅니다. `lcd.begin()`은 쓰지 않습니다.
- `lcd.setCursor(열, 행)`은 **열이 먼저**이고 0부터 셉니다. 2행 1열은 `setCursor(0,1)`입니다.

## LCD에 아무것도 안 나올 때 (주소 대처)
1. `_EXTRA_자체제작/CH10_X01_I2CScanner_LCDCheck`를 올리면 시리얼에 `LCD 0x27 found` 또는 `LCD 0x3F found`가 나옵니다. LCD에도 주소가 직접 표시됩니다.
2. 사용할 스케치의 `[시험 수정 구간]`에서 `0x27`을 찾은 주소로 바꿉니다.
3. 백라이트는 켜졌는데 글자가 안 보이면 백팩의 파란 가변저항(명암)을 돌립니다. 3.3V 전원이라 흐린 경우에는 LCD VCC를 VU(5V)에 연결합니다.
4. 스캐너에서 장치가 하나도 안 나오면 SDA/SCL이 바뀌었는지(D2=SDA, D1=SCL) 확인합니다.

## 스케치 목록
| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| CH10_01_I2CScanner | [수업] | I2C 주소 1~126 스캔, 발견한 주소 출력 | 교재 실험 10-1 | BH1750(또는 LCD), I2C D1/D2 | 불필요 | 성공 | 원문 그대로 |
| CH10_02_BH1750Serial | [수업] | BH1750 조도 → 시리얼 모니터/플로터 | 강의 실습1, 교재 실험 10-2 | BH1750, I2C | 불필요 | 성공 | 교재의 `voidsetup()`/`voidloop()`/`floatlux` 띄어쓰기 수정. 주기는 5초(강의 코드 2초) |
| CH10_03_LCDCounter | [수업] | LCD "Welcome I2C LCD" + 0~100 카운터 | 강의 실습2, 교재 실험 10-3 | LCD, I2C | 불필요 | 성공 | 원문 그대로 |
| CH10_04_BH1750LCD | [수업] | 조도 → LCD 2행 "lux : 500.23" | 강의 실습3, 교재 실험 10-4 | BH1750+LCD, I2C 공유 | 불필요 | 성공 | **강의 원본의 짝 없는 `}` 삭제, 빠진 loop 닫는 `}` 추가**. 주기는 5초 |
| CH10_05_LCDCustomChar | [수업] | 사용자 정의문자 ↑↓, 짝수 ↑ / 홀수 ↓ | 강의 실습4, 교재 실험 10-5 | LCD | 불필요 | 성공 | `write((byte)n)`에서 `(byte)`는 반드시 붙입니다 |
| CH10_06_SerialToLCD | [수업] | 시리얼 "열 행 문자열" → LCD (0부터) | 교재 실험 10-6(첫 번째) | LCD | 불필요 | 성공 | `trim()` 한 줄 추가(`\r` 제거) |
| CH10_07_MQTTLight | [수업] | 조도를 MQTT `nodeMCU/light`로 발행 | 강의 p.41~51, 교재 10.6절 | BH1750 | **필요 (시험장 실행 불가)** | 성공 | **`toCharArray(buf, len())` → `len()+1`**(마지막 글자 잘림 버그). ssid는 자리표시자. `wireSensorCtrl()`은 재사용 가능 |
| CH10_08_LCDHelloWorld | [수업] | LCD "Hello, World!" (배선 확인용) | 강의 p.17, 교재 그림 10.9 | LCD | 불필요 | 성공 | 스크린샷이 잘려 있어 닫는 괄호만 보완 |
| CH10_09_LCDFuncDemo | [수업] | setCursor/print, write(97)과 print(97) 비교, scroll, createChar 시연 | 강의 p.18~24, 교재 p.271~276 조각 | LCD | 불필요 | 성공 | 조각 코드를 이어 붙여 실행 가능하게 만듦 |
| _EXTRA_자체제작/CH10_X01_I2CScanner_LCDCheck | [자체] | 스캔하면서 "LCD 0x27/0x3F found", "BH1750 found" 표시, LCD에 주소 출력 | 실험 10-1 응용 | LCD, BH1750 | 불필요 | 성공 | 주소 대처의 1단계 |
| _EXTRA_자체제작/CH10_X02_DHT22_LCD | [자체] | DHT22 온습도 → LCD "Temp: 24.5°C" / "Humi: 40.1 %" | 6장+10장 결합 | DHT22(D7), LCD | 불필요 | 성공 | 도(°) 기호는 createChar(기본)와 `(char)223` 중에서 고를 수 있음 |
| _EXTRA_자체제작/CH10_X03_LuxLCD_Padding | [자체] | 조도 LCD 표시 + 16칸 공백 채움(잔상 제거) | CH10_04 개선 | BH1750, LCD | 불필요 | 성공 | 센서가 없으면 "sensor error" 표시(WDT 리셋 없음) |
| _EXTRA_자체제작/CH10_X04_SerialTextRowCol_LCD | [자체] | **과제 12주** 형식 `문자열 행(1~2) 열(1~16)`, GetLight/GetTemp/GetHumi, clear | 과제 12.png (MQTT 대신 시리얼) | LCD, BH1750, DHT22(D7) | 불필요 | 성공 | 열이 0이면 1로 처리("GetLight 1 0" 대응). MQTT/LoRa 수신부만 바꾸면 그대로 재사용 가능 |
| _EXTRA_자체제작/CH10_X05_LuxThreshold_LCD | [자체] | lux < 100이면 "DARK", 아니면 "BRIGHT", DARK일 때 LED ON | 자체 | BH1750, LCD, LED(D4 온보드 / D5 외부) | 불필요 | 성공 | 임계값과 히스테리시스는 수정 구간에서 바꿈 |
| _EXTRA_자체제작/CH10_X06_ShowLCD_Helper | [자체] | 재사용 함수 `showLCD(line1, line2)`, `showLCDAt(row,col,text)` 데모 | 자체 | LCD | 불필요 | 성공 | 다른 장 스케치에 함수 4개를 복사해서 쓰면 됨 |

`_ORIG_원문/` 폴더에는 original_code/CH10의 원문 txt 15개를 그대로 복사해 두었습니다(오류 포함, 컴파일 대상 아님).

## 원본 오류 요약
- 강의 실습3(CH10-04_lec): 선언부 끝에 짝 없는 `}`가 있고 loop를 닫는 `}`가 빠져 있습니다. 주석은 "1초"인데 값은 2000입니다. 요구사항은 "5초마다"입니다.
- 교재 실험 10-2·10-3·10-4: 인쇄본에 `voidsetup()`, `voidloop()`, `floatlux`처럼 띄어쓰기가 빠져 있습니다.
- MQTT 실습(CH10-07): `toCharArray(publishPayload, strLux.length())` 때문에 마지막 글자가 잘립니다. `+1`을 해야 합니다.
- 실험 10-4의 LCD 출력은 자릿수가 줄어들면 앞 값의 글자가 남습니다(원본 그대로 두었고, CH10_X03에서 보완).
- BH1750 읽기의 `while(Wire.available()<2);`는 센서가 연결되지 않으면 무한히 기다려 WDT 리셋이 일어납니다([수업]판은 원본대로 두었고, 자체판은 반환값을 확인).

## 시험 응용 메모
- 조도 읽기 함수는 CH10_07의 `wireSensorCtrl()`이나 CH10_X03의 `readLux()`를 복사해서 씁니다.
- LoRa 수신 보드에서 LCD에 표시하려면 CH10_X04의 파싱·표시 부분이나 CH10_X06의 `showLCD()`를 씁니다.
- LiquidCrystal I2C 라이브러리는 avr 전용으로 표시되어 컴파일할 때 경고가 나오지만 ESP8266에서도 정상적으로 컴파일됩니다.
