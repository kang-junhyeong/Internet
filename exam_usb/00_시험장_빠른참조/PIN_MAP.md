# PIN_MAP.md — NodeMCU(ESP8266) 핀 한 장 정리

> [확정]=강의/교재 · [자체]=이 USB의 결합용 재배치 규칙 · 상세 근거 `09_자료분석_검증보고서/MATERIAL_SURVEY.md` §2~4

## 1. 라벨 ↔ GPIO ↔ 특징
| 라벨 | GPIO | 코드에 쓸 값 | 특징 / 주의 |
|---|---|---|---|
| D0 | 16 | `D0` 또는 `16` | **인터럽트 X**, PWM은 쓰지 말 것(코어 3.1.2는 소프트 PWM이 되긴 하지만 이 USB 코드는 D0에 PWM 안 씀), **내부 풀업 X**(코어가 `INPUT_PULLUP`을 무시) → **DHT22를 D0에 두면 외부 풀업이 있어도 항상 실패**. 단순 digitalWrite/digitalRead(LED·RC522 RST·폴링 입력)만. Deep Sleep 깨우기(D0↔RST, 업로드 후 연결). 온보드 LED2(부논리) |
| D1 | 5 | `D1` / `5` | **I2C SCL** (LCD, BH1750). RGB R(교재) |
| D2 | 4 | `D2` / `4` | **I2C SDA**. RGB G(교재) |
| D3 | 0 | `D3` / `0` | ⚠ 부팅 시 HIGH 필요(FLASH 버튼). RGB B(교재) |
| D4 | 2 | `D4` / `2` | ⚠ 부팅 시 HIGH 필요. **온보드 LED(LED_BUILTIN, 부논리 LOW=켜짐)**. 터치/PIR 입력(교재) |
| D5 | 14 | `D5` / `14` | 외부 LED(교재). **LoRa TX(→모듈 RXD)**. SPI SCK |
| D6 | 12 | `D6` / `12` | **LoRa RX(←모듈 TXD)**. HC-06 RX. SPI MISO. DHT22(14주 강의) |
| D7 | 13 | `D7` / `13` | DHT22(교재), 서보 `attach(13,500,2400)`, HC-06 TX, SPI MOSI |
| D8 | 15 | `D8` / `15` | ⚠ 부팅 시 LOW 필요. RC522 SS |
| RX/TX | 3/1 | – | USB 시리얼(Serial). 사용 금지 |
| A0 | ADC | `A0` | 0~1023 (0~3.3V 기준). TMP36, 가변저항 |
| 3V3 / GND / VIN | – | – | LoRa·RC522·센서 = **3V3**. VIN은 USB 5V |

- `pinMode(D5, OUTPUT)`처럼 **D라벨 그대로** 쓰면 GPIO 혼동 없음. 교수님 코드는 숫자(13, 12, 14)도 씀 → 위 표로 변환.
- 인터럽트: D1~D8 가능 (D0 불가). PWM: D1~D8 사용. `analogWriteRange(1023)` 명시.
- 부팅핀(D3·D4 HIGH, D8 LOW)에 LED를 달 때: D8은 "핀–220Ω–LED–GND"(HIGH=켜짐), D3·D4는 "3V3–220Ω–LED–핀"(LOW=켜짐)이 안전. 교재 RGB B=D3(파랑, 순방향전압 높음)은 그대로 사용.

## 2. 부품별 표준 핀 [확정]
| 부품 (모델) | 핀 | 비고 |
|---|---|---|
| 온보드 LED | D4 (LED_BUILTIN) | LOW=ON |
| 외부 LED + 220Ω | D5 | HIGH=ON |
| RGB LED (캐소드 공통) | R=D1, G=D2, B=D3, 공통(긴 다리)=GND | 애노드 공통이면 논리 반전 |
| 터치스위치 IM120710023 | S=D4, V=3V, G=GND | **터치=LOW** (FALLING=터치, RISING=뗌) |
| PIR SEN0171 | OUT=D4 | 감지=HIGH, 2~3초 유지 |
| 자석 스위치 | D5 + INPUT_PULLUP | |
| TMP36 | 가운데=A0 (평평한 면 보고 왼쪽 3V, 오른쪽 GND) | `T = adc*3.3/1023*100 - 50` |
| 가변저항 | 가운데=A0, 양끝=3V/GND | |
| DHT22 (AM2302) | DATA=D7 (교재) / D6 (14주 강의) | 2초 이상 간격, NaN 검사 |
| 서보 SG90 | 신호=D7 `attach(13,500,2400)`, 빨강=VIN/3V, 갈색=GND | |
| I2C LCD 16x2 | SCL=D1, SDA=D2, VCC, GND | 주소 **0x27** (안 되면 0x3F, 스캐너로 확인) |
| BH1750 | SCL=D1, SDA=D2, ADD=GND | 주소 0x23, raw Wire 명령 0x10 |
| RC522 (RFID) | SDA(SS)=D8, SCK=D5, MOSI=D7, MISO=D6, RST=D0, 3.3V | 강의 캡처는 RST=D4 |
| HC-06 (BT) | 모듈 TXD→D6, 모듈 RXD→D7 `SoftwareSerial Serial3(12,13)` | 초기 9600, 과제 13주 57600 |
| 보드 간 UART (SoftwareSerial) | 이 USB에 두 배치가 있음: 05\04_UART_BT (C4_01~C4_03), 07\SET06 = RX D6 / TX **D7** (`Serial3(12,13)`), `06` 템플릿 TPL_02·TPL_D3 = RX D6 / TX **D5** | A의 TX→B의 RX 교차 + **GND 공통**. 두 보드는 **같은 계열 스케치끼리** 사용 |
| **LoRa RYLR896** | **모듈 TXD→D6, 모듈 RXD→D5** `SoftwareSerial Serial2(12,14)`, VDD=3V3 | 115200, 5V 금지 |
| 깊은 수면 깨우기 | D0 ↔ RST (업로드 후 연결) | 외부 깨우기: 터치 S→RST |

## 3. 충돌표 (결합 문제에서 반드시 확인)
| 결합 | 충돌 핀 | 해결 [자체] |
|---|---|---|
| LoRa + 외부 LED | D5 | LED → D7 |
| LoRa + HC-06 | D6 | 동시 사용 비권장. 필요 시 BT를 D1/D2(LCD 없을 때) |
| LoRa + DHT22(D6) | D6 | DHT22 → **D7** |
| LoRa + RC522 | D5, D6 (SPI 고정) | **LoRa → D3(RX)/D4(TX)** `SoftwareSerial Serial2(0, 2)` — 부팅 핀 주의 |
| I2C LCD + RGB | D1, D2 | RGB → **R=D7, G=D8, B=D3** (과제 14주 엔드노드) |
| 서보 + DHT22 + HC-06 TX | D7 | 하나만 D7, 나머지 이동 |
| 입력센서(D4) + 온보드 LED | D4 | 외부 LED 사용 |
| LCD + RGB + DHT22 + LoRa | D7 | **DHT22 → D4, 터치 → D0(폴링)**. ⛔ DHT22를 D0에 두지 말 것: 코어 3.1.2는 GPIO16의 `INPUT_PULLUP`을 무시 → DHT 라이브러리가 핀을 OUTPUT LOW로 둔 채 읽음 → 10kΩ 외부 풀업이 있어도 항상 NaN (검수 수정: 기존 "D0 + 10kΩ" 안내 삭제) |

## 4. 자주 쓰는 결합 배치 [자체] (권장 배치. 실제 스케치는 헤더의 `핀 연결`이 우선)
> 검수 수정(2026-12-05): 한 행 안에서 같은 핀이 두 장치에 겹치던 곳(온보드 LED D4↔터치 D4, LED D7↔DHT22 D7)을 정리하고, DHT22를 D0에 두던 배치를 D4(터치 D0 폴링)로 바꿈 (GPIO16은 DHT 불가 — 코어 pinMode 소스 확인).
| 결합 | LoRa | LCD | RGB | LED | 입력 | DHT22 |
|---|---|---|---|---|---|---|
| LoRa 단독 + 센서 | D6/D5 | – | D1/D2/D3 | D4(온보드, 터치 안 쓸 때) / 터치 쓰면 외부 LED D8 | 터치 D4 | D7 |
| LoRa + LCD | D6/D5 | D1/D2 | – | D7 (DHT22와 같이 쓰면 D8) | 터치 D4 | D7 |
| **LoRa + LCD + RGB (과제 14)** | D6/D5 | D1/D2 | **D7/D8/D3** | – | 터치 D4 (DHT22를 쓰면 터치→**D0 폴링**) | **D4** (D0 불가) |
| LoRa + NFC | **D3/D4** | – | – | D0 (RC522 RST→3V3, `RST_PIN 255`) | – | – |
| BT + LCD + DHT + LED (과제 13) | – | D1/D2 | – | D5 | – | D3 (D0 불가) (BT=D6/D7) |
| 더 많은 조합 | `06_기능별_교체템플릿/PIN_COMBINATIONS.md` 참고 | | | | | |
