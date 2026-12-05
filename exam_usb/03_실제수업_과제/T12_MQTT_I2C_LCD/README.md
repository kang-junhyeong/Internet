# T12 — 과제 12주(1) : MQTT 통신을 활용한 I2C 문자 LCD 제어

분류: **[자체] 과제 해답(자체 작성)** · 근거: `09_자료분석_검증보고서/survey/TASKS.md` "12.png", `survey/CH10_I2C_LCD.md`, `original_code/CH10/`

## 1. 원본 요구사항 (TASKS.md 인용, task/12.png)
> - 제목: **과제 12주(1) : MQTT 통신을 활용한 I2C 문자 LCD 제어**
> - 1. MQTT 앱(클라이언트) 과 NodeMCU(클라이언트) 에서 사용하는 토픽을 설정
> - 2. I2C LCD, 조도센서, DHT22 온습도 센서
> - 3. MQTT 앱(클라이언트) 에서 Text Input 을 사용하여 문자열 전송
> - 포맷 : 문자열 행(1~2) 열(1~16)
> - (예) koreatech 1 2 → 원하는 위치에 문자열 표시
> - (예) GetLight 1 0 → 원하는 위치에 조도 표시
> - (예) GetTemp 2 3 → 원하는 위치에 온도 표시
> - (예) GetHumi 1 2 → 원하는 위치에 습도 표시
> - [LCD 그림] 1행: (빈칸) k o r e a t e c h … → 1행 2열부터 "koreatech"

## 2. 해석 (이 폴더의 결정)
| 항목 | 결정 | 이유 |
|---|---|---|
| 형식 | `<문자열> <행> <열>` — **마지막 두 공백** 기준으로 분리(`lastIndexOf`) → 문자열 안에 공백 허용(`hello world 2 1`) | 교재 10-6 은 "열 행 문자열" 순서(0부터) → 과제는 순서·기준이 다름 |
| 좌표 | 1부터: `lcd.setCursor(열-1, 행-1)`. 그림: koreatech 1 2 → 1행 2번째 칸 | 슬라이드 "행(1~2) 열(1~16)" |
| **"GetLight 1 0" 모순** | 열 **0 은 1열(첫 칸)로 처리**, 행 0 도 1행으로. 거부하지 않음. 17 이상/3 이상은 오류 메시지 | 포맷 1~16 과 예시 0 이 모순 → 둘 다 받아들이는 안전한 처리. 0부터 세는 형식으로 바꾸려면 `ZERO_BASED = true` |
| 조도센서 | **BH1750FVI (I2C 0x23)**, 교재 CH10-07 `wireSensorCtrl()` raw Wire 방식 (`lux = (b0*256+b1)/1.2`) | 강의 I2C 자료 기준(슬라이드엔 "조도센서"만) |
| 값 표시 | 소수 1자리 + 단위: `312.5lx`, `24.5°C`(°=`(char)223`), `40.1%`. `SHOW_UNIT=false` 면 숫자만 | 단위 미지정 |
| 화면 지우기 | **기본은 지우지 않음**(여러 값을 나란히 배치) + 값 뒤 2칸 공백으로 잔상 제거. `clear` 명령 제공. `CLEAR_BEFORE=true` 면 매번 지움 | 미지정 |
| MQTT 토픽 | 구독 `nodeMCU/lcdText`(앱 Text Input 발행), 발행 `nodeMCU/lcdLog`(처리 결과 → 앱 Text Log) | "토픽을 설정" — 자유. 바꿔도 됨 |
| 시험장 | **MQTT/인터넷 불가** → T12_02(시리얼) 또는 T12_03(LoRa: A 가 명령, B 에 LCD+센서) | 시험 조건 |

## 3. 회로 연결표
| 부품 | 핀 | NodeMCU |
|---|---|---|
| I2C LCD 16x2 (PCF8574, 0x27) | SCL / SDA / VCC / GND | **D1 (GPIO5) / D2 (GPIO4)** / VIN(5V) 또는 3V3 / GND |
| BH1750FVI | SCL / SDA / VCC / GND / ADD | **D1 / D2** (LCD 와 같은 I2C 버스) / 3V3 / GND / GND(주소 0x23) |
| DHT22 | DATA / VCC / GND | **D7 (GPIO13)** / 3V3 / GND (4핀 센서는 10kΩ 풀업) |
| (T12_03 양쪽) RYLR896 | VDD / GND / TXD / RXD | 3V3 / GND / **D6** / **D5** |

- LCD(0x27)와 BH1750(0x23)은 주소가 달라 한 버스에 같이 연결(SCL끼리, SDA끼리). 주소 확인: `02_교재_강의_기본실습/CH10_I2C_LCD/CH10_01_I2CScanner`.
- T12_03 B 핀 점검: LoRa D6/D5, I2C D1/D2, DHT22 D7 → **충돌 없음** (LORA_PROTOCOL §5 "LoRa + I2C LCD" 열과 일치).

## 4. 입력 / 예상 출력 (T12_02 시리얼, 115200 · 새 줄)
```
> koreatech 1 2         수신 문자열 :koreatech 1 2   -> LCD 1행 2열 : koreatech        LCD 1행: " koreatech"
> GetTemp 2 3           -> LCD 2행 3열 : 24.5°C                                         LCD 2행: "  24.5°C"
> GetLight 1 0          -> LCD 1행 1열 : 312.5lx   (열 0 → 1열)                          LCD 1행: "312.5lx  h"   ← 겹쳐 쓰기(지우지 않음, clear 로 정리)
> GetHumi 1 2           -> LCD 1행 2열 : 40.1%
> clear                 -> LCD clear
> hello world 2 1       -> LCD 2행 1열 : hello world
> abc 3 1               -> 행은 1~2 (0 은 1행으로 처리)
> abc                   -> 형식 오류 (예: koreatech 1 2)
```
- MQTT 판(T12_01): 앱 Text Input(토픽 `nodeMCU/lcdText`)에 같은 문자열 → `Message arrived [nodeMCU/lcdText] koreatech 1 2` → LCD 표시 → `nodeMCU/lcdLog` 에 `LCD 1R 2C : koreatech` 발행.
- LoRa 판(T12_03): A 모니터 `> koreatech 1 2` → `[송신] koreatech 1 2` → `[수신] OK LCD 1R 2C : koreatech` / B LCD 표시.

## 5. 바뀔 수 있는 조건 → 수정 위치
| 바뀌는 조건 | 수정 위치 |
|---|---|
| 0부터 세는 좌표(교재 10-6 식) | `ZERO_BASED = true` |
| 순서가 "행 열 문자열" | `processLcdCommand()` 분리: `indexOf(' ')` 두 번으로 앞쪽 두 숫자 → 교재 CH10_06 방식 |
| 표시 전 화면 지우기 | `CLEAR_BEFORE = true` |
| 단위 빼기 | `SHOW_UNIT = false` |
| 키워드 추가 (`GetTime`, `GetCount`, `GetRSSI`) | `[시험 수정 구간: 명령 처리]` 에 `else if (text.equalsIgnoreCase("GetTime")) showText = ...;` |
| LCD 주소 0x3F / 20x4 LCD | `lcdAddress`, `lcdColumns`, `lcdRows` |
| 조도를 CdS(A0)로 | `getLightString()` 을 `return String(analogRead(A0));` |
| 토픽 이름 | T12_01 `inTopic` / `outTopic` |
| LoRa 주소 | T12_03 양쪽 `MY_ADDRESS` / `PEER_ADDRESS` / `NETWORK_ID` |

## 6. 예상 응용 문제 + 응용 코드
**① 주기 갱신: `AutoTemp 2 1` → 2초마다 그 위치에 온도 갱신** (전역 `int autoRow = 0, autoCol = 0; unsigned long lastAuto = 0;`)
```cpp
// processLcdCommand 명령 처리 구간
else if (text.equalsIgnoreCase("AutoTemp")) { autoRow = row; autoCol = col; showText = getTempString(); }
// loop()
if (autoRow > 0 && millis() - lastAuto >= 2000) {
  lastAuto = millis();
  lcd.setCursor(autoCol - 1, autoRow - 1);
  lcd.print(getTempString() + "  ");
}
```
**② 조도 임계값 경고: 100 lx 미만이면 2행에 "DARK"** — `getLightString()` 안에서 `if (lux < 100) { lcd.setCursor(12, 1); lcd.print("DARK"); }`

**③ 문자열이 남은 칸보다 길면 다음 줄로 이어 쓰기** — `if ((int)showText.length() > room && row == 1) { lcd.setCursor(col-1, 0); lcd.print(showText.substring(0, room)); lcd.setCursor(0, 1); lcd.print(showText.substring(room)); }`

**④ 게이트웨이(A)가 자기 센서값을 B LCD 에 보내기** — T12_03 A 에서 `loraSend(PEER_ADDRESS, String(lux, 1) + " 2 1");` (B 는 일반 문자열로 표시)

**⑤ LoRa 로 받은 RSSI 를 LCD 에** — T12_03 B 키워드 추가: `else if (text.equalsIgnoreCase("GetRSSI")) showText = String(rxRSSI) + "dBm";`

## 7. 스케치 표
| 폴더명 | 분류 | 기능 | 출처 | 부품/핀 | 인터넷 필요 | 컴파일 | 비고 |
|---|---|---|---|---|---|---|---|
| T12_01_MQTT_LCD_TextInput | [자체] 과제 해답 | MQTT 구독 `nodeMCU/lcdText` → LCD 위치 표시, 결과 `nodeMCU/lcdLog` 발행 | 12.png, CH12-06, CH10-07 | LCD·BH1750 D1/D2, DHT22 D7 | **필요 — 시험장 실행 불가** | 성공 | 원 과제 그대로 (ssid/password 자리표시자) |
| T12_02_Serial_LCD_TextRowCol | [자체] 과제 해답 | 시리얼 "문자열 행 열" → LCD, GetLight/GetTemp/GetHumi, clear | 12.png, CH10-06 | 위와 같음 | 불필요 | 성공 | **시험장 기본** |
| T12_03_LoRa_LCD_A_Gateway | [자체] 과제 해답(변형) | 시리얼 명령 → LoRa 송신, `OK ...`/`ERR ...` 출력, 3초 타임아웃 | LORA_PROTOCOL §3 | RYLR896 D6/D5 | 불필요 | 성공 | 주소 116 |
| T12_03_LoRa_LCD_B_EndNode | [자체] 과제 해답(변형) | LoRa/시리얼 명령 → LCD+BH1750+DHT22, 결과 회신 | 12.png, §5 | RYLR896 D6/D5, LCD·BH1750 D1/D2, DHT22 D7 | 불필요 | 성공 | 주소 115, 응답은 영문(ASCII) |

검증 상태: 모두 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요.

### A/B 프로토콜 대조 (T12_03)
| A 주소 | B 주소 | A→B | B→A | 줄 끝 |
|---|---|---|---|---|
| 116 | 115 | 입력 그대로 `koreatech 1 2`, `GetLight 1 0`, `clear` | `OK LCD 1R 2C : koreatech` / `OK LCD clear` / `ERR ROW 1~2` 등 (A 는 `startsWith("OK")`/`"ERR"` 로 판정) | 새 줄 |
- 온도 응답에는 LCD 용 '°'(0xDF) 바이트가 들어 있어 A 모니터에서는 깨진 글자로 보일 수 있음(정상).
