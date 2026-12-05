# PIN_COMBINATIONS.md — 기능 결합별 검증 핀표

> 분류: [자체] 핀 배치 (교재·강의 표준 핀 [확정]을 바탕으로 결합 시 충돌을 피하도록 재배치한 것)
> 근거: MATERIAL_SURVEY.md §2(표준 핀)·§3(충돌표), `04_LoRa_집중대비/LORA_PROTOCOL.md` §5(LoRa 결합 표준 핀)
> 검증: 아래 표는 `_build/pins.js`가 자동 검사함 — ①한 핀에 두 장치 없음(I2C 버스 공유 제외) ②D0에 PWM·인터럽트·DHT 없음 ③USB 시리얼 핀(RX/TX) 미사용 ④부팅핀 사용 시 주의 문구 자동 표시. **실제 보드 배선 검증은 아님** (실제 하드웨어 검증 필요).
> 템플릿은 부팅할 때 시리얼 모니터에 `[핀] D7(GPIO13) = RGB_R` 목록과 겹침 경고 `[핀 경고]`를 출력한다 → 배선 전에 확인.

## 1. 먼저 외울 것

| 라벨 | GPIO | 쓸 수 있는 것 | 주의 |
|---|---|---|---|
| D0 | 16 | 디지털 입출력, DeepSleep 깨우기(D0↔RST) | **PWM·인터럽트 불가**(이 USB 기준), 내부 풀업 없음(INPUT_PULLUP 무시) → **DHT22 불가** |
| D1 | 5 | I2C SCL (LCD·BH1750), 일반 | – |
| D2 | 4 | I2C SDA, 일반 | – |
| D3 | 0 | 일반, PWM | **부팅 순간 HIGH 필요** (LOW로 당기면 업로드 모드) |
| D4 | 2 | 온보드 LED(부논리), 터치/PIR(교재) | **부팅 순간 HIGH 필요** |
| D5 | 14 | 외부 LED(교재), SPI SCK, LoRa TX(교재) | – |
| D6 | 12 | SPI MISO, LoRa RX / HC-06 RX(교재) | – |
| D7 | 13 | SPI MOSI, DHT22·서보(교재), HC-06 TX | – |
| D8 | 15 | RC522 SS(교재), 일반 | **부팅 순간 LOW 필요** (보드에 풀다운 있음) |
| A0 | ADC | TMP36 / 가변저항 (하나만) | 0~3.3V → 0~1023 |

- 통신이 차지하는 핀: **LoRa = UART(보드 간) = D6(RX)/D5(TX)** · **HC-06 = D6(RX)/D7(TX)** · **SPI(RC522) = D5/D6/D7 고정 + SS D8**
- I2C(LCD 0x27 + BH1750 0x23)는 D1/D2 한 쌍에 여러 장치 연결 가능 (주소로 구분).
- 템플릿 기본 장치 핀: LED D4(온보드) · RGB D7/D8/D3 · 서보 D7 · DHT22 D7 · 터치 D0 · A0 · I2C D1/D2 → **기본값끼리 겹치는 것(D7)이 있으므로 아래 표대로 바꾼다.**

## 2. 결합별 핀표

### C01. LoRa + I2C LCD
쓰는 곳: 04 L03_06~08 계산기 LCD, TPL_D1 A

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| LoRa RX ← 모듈 TXD | D6 | GPIO12 | 디지털 |
| LoRa TX → 모듈 RXD | D5 | GPIO14 | 디지털 |
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |
| (선택) 터치/버튼 (과제 14주 게이트웨이) | D4 | GPIO2 | 입력(인터럽트 가능) |
| (선택) 가변저항 | A0 | A0 | 아날로그 |

- 남는 핀: D0, D3, D7, D8
- 부팅핀: D4(GPIO2) 부팅 시 HIGH 필요
- 템플릿 설정: TPL_04_LoRa_Master_A/B → USE_LCD 1. 터치 쓰면 USE_TOUCH 1, TOUCH_PIN D4, USE_LED 0, USE_PWM 0
- 주의: 터치를 D4에 달면 온보드 LED(D4)는 쓰지 않는다. 외부 LED가 필요하면 D7(PWM 가능) 또는 D8.

### C02. LoRa + I2C LCD + RGB LED (과제 14주 엔드노드)
쓰는 곳: 과제 14주(1) 엔드노드 1183, LORA_PROTOCOL §5

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| LoRa RX | D6 | GPIO12 | 디지털 |
| LoRa TX | D5 | GPIO14 | 디지털 |
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |
| RGB R | D7 | GPIO13 | PWM/출력 |
| RGB G | D8 | GPIO15 | PWM/출력 |
| RGB B | D3 | GPIO0 | PWM/출력 |
| (선택) 터치 | D4 | GPIO2 | 입력(인터럽트 가능) |
| (선택) 가변저항 | A0 | A0 | 아날로그 |

- 남는 핀: D0
- 부팅핀: D8(GPIO15) 부팅 시 LOW 필요, D3(GPIO0) 부팅 시 HIGH 필요, D4(GPIO2) 부팅 시 HIGH 필요
- 템플릿 설정: TPL_04 → USE_LCD 1, USE_RGB 1 (RGB 핀은 기본값 D7/D8/D3 그대로). 터치: USE_TOUCH 1, TOUCH_PIN D4, USE_LED 0, USE_PWM 0
- 주의: RGB를 교재 원본 D1/D2/D3에 두면 LCD(I2C)와 충돌 → 반드시 D7/D8/D3. 템플릿 기본값과 같음(RGB_R_PIN D7, RGB_G_PIN D8, RGB_B_PIN D3).

### C03. LoRa + I2C LCD + RGB + DHT22 + 터치 (핀 전부 사용)
쓰는 곳: 엔드노드 최대 구성

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| LoRa RX | D6 | GPIO12 | 디지털 |
| LoRa TX | D5 | GPIO14 | 디지털 |
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |
| RGB R | D7 | GPIO13 | PWM/출력 |
| RGB G | D8 | GPIO15 | PWM/출력 |
| RGB B | D3 | GPIO0 | PWM/출력 |
| DHT22 DATA | D4 | GPIO2 | 입력(풀업 필요) |
| 터치 (폴링, INPUT) | D0 | GPIO16 | 디지털 |
| 가변저항/TMP36 | A0 | A0 | 아날로그 |

- 남는 핀: 없음
- 부팅핀: D8(GPIO15) 부팅 시 LOW 필요, D3(GPIO0) 부팅 시 HIGH 필요, D4(GPIO2) 부팅 시 HIGH 필요
- 템플릿 설정: TPL_04 → USE_LCD 1, USE_RGB 1, USE_DHT 1, DHT_PIN D4, USE_TOUCH 1 (TOUCH_PIN D0 기본), USE_LED 0, USE_PWM 0
- 주의: DHT22는 반드시 D4, 터치(출력이 HIGH/LOW로 구동됨)는 D0 폴링. ⛔ DHT22를 D0(GPIO16)에 두면 안 됨: 코어 3.1.2의 pinMode(16, INPUT_PULLUP)은 아무 동작도 안 해서 DHT 라이브러리가 핀을 OUTPUT LOW로 둔 채 응답을 기다림 → 10kΩ 외부 풀업이 있어도 항상 실패 (검수 수정: 기존 "D0이면 10kΩ 추가" 삭제, LORA_PROTOCOL §5도 D4로 통일됨). D4 사용 중엔 온보드 LED가 DHT 통신 때 깜박일 수 있음(무해).

### C04. LoRa + DHT22 + LED (교재 실험 14-3)
쓰는 곳: TPL_D1 B, 04 L05 센서

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| LoRa RX | D6 | GPIO12 | 디지털 |
| LoRa TX | D5 | GPIO14 | 디지털 |
| DHT22 DATA | D7 | GPIO13 | 입력(풀업 필요) |
| 온보드 LED (부논리) | D4 | GPIO2 | PWM/출력 |
| (선택) 외부 LED | D1 | GPIO5 | PWM/출력 |

- 남는 핀: D0, D2, D3, D8, A0
- 부팅핀: D4(GPIO2) 부팅 시 HIGH 필요
- 템플릿 설정: TPL_04_B 또는 TPL_D1_B → USE_DHT 1 (DHT_PIN D7 기본), USE_LED 1 (LED_PIN D4 기본). 외부 LED: LED_PIN D1, LED_ACTIVE_LOW 0
- 주의: 교재 14-3은 LED_BUILTIN(D4) 사용. 외부 LED를 교재 D5에 두면 LoRa TX와 충돌 → D1(LCD를 안 쓸 때) 또는 D8. 14주 강의의 DHT D6은 LoRa RX와 충돌 → D7.

### C05. LoRa + NFC(RC522) (+ I2C LCD)
쓰는 곳: 11장 NFC + 14장 LoRa 결합

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| LoRa RX ← 모듈 TXD (RxPin 0) | D3 | GPIO0 | 디지털 |
| LoRa TX → 모듈 RXD (TxPin 2) | D4 | GPIO2 | 디지털 |
| RC522 SCK | D5 | GPIO14 | 버스 |
| RC522 MISO | D6 | GPIO12 | 버스 |
| RC522 MOSI | D7 | GPIO13 | 버스 |
| RC522 SDA(SS) | D8 | GPIO15 | 디지털 |
| RC522 RST | D0 | GPIO16 | 디지털 |
| (선택) LCD SCL | D1 | GPIO5 | 버스 |
| (선택) LCD SDA | D2 | GPIO4 | 버스 |

- 남는 핀: A0 (LCD를 안 쓰면 D1, D2)
- 부팅핀: D3(GPIO0) 부팅 시 HIGH 필요, D4(GPIO2) 부팅 시 HIGH 필요, D8(GPIO15) 부팅 시 LOW 필요
- 템플릿 설정: TPL_04 통신 구간 RxPin 0, TxPin 2 / USE_LED 0, USE_PWM 0 / BLOCKS.md "입력-RC522 UID" 블록 붙이기 (RFID_SS_PIN D8, RFID_RST_PIN D0)
- 주의: SPI(D5~D7)는 바꿀 수 없으므로 LoRa를 D3/D4로 옮긴다(통신 구간 RxPin 0, TxPin 2). LoRa TXD는 평소 HIGH라 D3 부팅 조건(HIGH) 만족. 온보드 LED(D4)는 LoRa 송신 때 깜박임 → LED로 쓰지 않음. LED가 꼭 필요하면 RC522 RST를 3V3에 직접 연결하고 RFID_RST_PIN 255(MFRC522::UNUSED_PIN, 소프트 리셋)로 바꾼 뒤 D0을 LED(ON/OFF만)로 사용.

### C06. BT(HC-06) + I2C LCD + DHT22 + LED
쓰는 곳: 13장 BT 센서 제어 + LCD

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| HC-06 TXD → RX | D6 | GPIO12 | 디지털 |
| HC-06 RXD ← TX | D7 | GPIO13 | 디지털 |
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |
| DHT22 DATA | D5 | GPIO14 | 입력(풀업 필요) |
| 외부 LED (PWM 가능) | D8 | GPIO15 | PWM/출력 |
| (선택) TMP36/가변저항 | A0 | A0 | 아날로그 |

- 남는 핀: D0, D3, D4(온보드 LED)
- 부팅핀: D8(GPIO15) 부팅 시 LOW 필요
- 템플릿 설정: TPL_03_BT_Master → USE_LCD 1, USE_DHT 1, DHT_PIN D5, USE_LED 1, USE_PWM 1, LED_PIN D8, LED_ACTIVE_LOW 0
- 주의: 교재 DHT D7 = HC-06 TX와 충돌 → D5. 교재 LED D5를 DHT가 쓰므로 LED는 D8(LED–220Ω–GND 연결은 부팅 LOW 조건을 오히려 돕는다). 템플릿에서 DHT_PIN D5, LED_PIN D8, LED_ACTIVE_LOW 0.

### C07. BT(HC-06) + LED + RGB (교재 실험 13-3)
쓰는 곳: TPL_D2_BT_RGB_PWM

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| HC-06 TXD → RX | D6 | GPIO12 | 디지털 |
| HC-06 RXD ← TX | D7 | GPIO13 | 디지털 |
| 외부 LED | D5 | GPIO14 | PWM/출력 |
| RGB R | D1 | GPIO5 | PWM/출력 |
| RGB G | D2 | GPIO4 | PWM/출력 |
| RGB B | D3 | GPIO0 | PWM/출력 |
| TMP36 | A0 | A0 | 아날로그 |

- 남는 핀: D0, D4, D8
- 부팅핀: D3(GPIO0) 부팅 시 HIGH 필요
- 템플릿 설정: TPL_D2_BT_RGB_PWM 그대로 (LED_PIN D5, RGB D1/D2/D3). TMP36: USE_TMP36 1 + GET TMP
- 주의: 교재 그림 13.25 그대로. 여기에 LCD를 더하면 RGB를 D8/D4/D3 등으로 옮겨야 함(D4 사용 시 온보드 LED 같이 켜짐).

### C08. UART(보드 간) + I2C LCD
쓰는 곳: TPL_D3_UART_Calc_B, TPL_02

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| UART RX ← 상대 TX | D6 | GPIO12 | 디지털 |
| UART TX → 상대 RX | D5 | GPIO14 | 디지털 |
| GND ↔ 상대 GND | - | - | 전원 |
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |

- 남는 핀: D0, D3, D4, D7, D8, A0
- 부팅핀: 사용 안 함
- 템플릿 설정: TPL_02_UART_Master → USE_LCD 1 (또는 TPL_D3_UART_Calc_B)
- 주의: LoRa와 같은 D5/D6 → LoRa 문제의 핀표를 그대로 재사용 가능. 두 보드 GND 연결 필수. UART_BAUD 두 보드 동일.

### C09. I2C LCD + RGB + 터치 (통신 없음/시리얼)
쓰는 곳: 5장 터치 + 4장 RGB + 10장 LCD

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |
| RGB R | D5 | GPIO14 | PWM/출력 |
| RGB G | D6 | GPIO12 | PWM/출력 |
| RGB B | D7 | GPIO13 | PWM/출력 |
| 터치 (교재 핀) | D4 | GPIO2 | 입력(인터럽트 가능) |

- 남는 핀: D0, D3, D8, A0
- 부팅핀: D4(GPIO2) 부팅 시 HIGH 필요
- 템플릿 설정: TPL_01_Serial_Master → USE_LCD 1, USE_RGB 1, RGB_R_PIN D5, RGB_G_PIN D6, RGB_B_PIN D7, USE_TOUCH 1, TOUCH_PIN D4, USE_LED 0, USE_PWM 0
- 주의: 통신 모듈이 없으면 RGB를 부팅핀이 아닌 D5/D6/D7에 두는 게 가장 안전. LoRa를 추가하면 C02 배치로 바꾼다.

### C10. NFC(RC522) + I2C LCD + LED
쓰는 곳: 11장 NFC 응용 + LCD

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| RC522 SCK | D5 | GPIO14 | 버스 |
| RC522 MISO | D6 | GPIO12 | 버스 |
| RC522 MOSI | D7 | GPIO13 | 버스 |
| RC522 SDA(SS) | D8 | GPIO15 | 디지털 |
| RC522 RST | D0 | GPIO16 | 디지털 |
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |
| LED (온보드 또는 외부, PWM 가능) | D4 | GPIO2 | PWM/출력 |
| (선택) 두 번째 LED | D3 | GPIO0 | PWM/출력 |

- 남는 핀: A0
- 부팅핀: D8(GPIO15) 부팅 시 LOW 필요, D4(GPIO2) 부팅 시 HIGH 필요, D3(GPIO0) 부팅 시 HIGH 필요
- 템플릿 설정: TPL_01(또는 통신 템플릿) → USE_LCD 1, USE_LED 1 (LED_PIN D4 기본) + BLOCKS.md "입력-RC522 UID" 블록 (LoRa/UART 템플릿은 C05 참고)
- 주의: RC522 RST는 교재 D0(강의 캡처는 D4) — LED와 겹치지 않게 D0 유지. LED를 D4 외부로 쓰면 온보드 LED와 함께 켜지고(부논리 반대), 부팅 HIGH 조건 때문에 D4·D3의 LED는 "핀–LED–GND"보다 "3V3–220Ω–LED–핀"(LOW=켜짐, 코드에서 LED_ACTIVE_LOW 1) 연결이 안전 (특히 빨강 LED는 순방향 전압이 낮아 핀–LED–GND면 부팅 시 D3를 LOW로 끌어내릴 수 있음).

### C11. 서보 + 가변저항 + I2C LCD (+LoRa)
쓰는 곳: 7장 서보 응용

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| 서보 신호 (attach 500,2400) | D7 | GPIO13 | PWM/출력 |
| 가변저항 | A0 | A0 | 아날로그 |
| LCD SCL | D1 | GPIO5 | 버스 |
| LCD SDA | D2 | GPIO4 | 버스 |
| (선택) LoRa RX | D6 | GPIO12 | 디지털 |
| (선택) LoRa TX | D5 | GPIO14 | 디지털 |

- 남는 핀: D0, D3, D4, D8
- 부팅핀: 사용 안 함
- 템플릿 설정: 아무 템플릿 → USE_SERVO 1 (SERVO_PIN D7 기본), USE_POT 1, USE_LCD 1
- 주의: 서보 전원: 교재 회로는 3V, 강의 p.9는 5V 표기 — 3V에서 떨리거나 힘이 약하면 VV/VU(USB 5V)로. 서보와 DHT·HC-06 TX는 모두 D7 기본 → 같이 쓰면 하나를 옮긴다.

### C12. DeepSleep + DHT22 + LoRa
쓰는 곳: 15장 수면 + 14장 LoRa (주기 측정·전송)

| 장치 | 핀 | GPIO | 비고 |
|---|---|---|---|
| D0 ↔ RST (타이머 깨우기, 업로드 후 연결) | D0 | GPIO16 | 디지털 |
| LoRa RX | D6 | GPIO12 | 디지털 |
| LoRa TX | D5 | GPIO14 | 디지털 |
| DHT22 DATA | D7 | GPIO13 | 입력(풀업 필요) |
| (선택) 외부 깨우기 터치 S → RST | - | - | RST |

- 남는 핀: D1, D2, D3, D4(온보드 LED), D8, A0
- 부팅핀: 사용 안 함
- 템플릿 설정: TPL_04_B → USE_DHT 1 + BLOCKS.md "수면-DeepSleep" 블록. setup 끝에서 값 전송 후 goDeepSleep(초) (loop는 실행되지 않음)
- 주의: D0은 깨우기 전용(다른 장치 금지). 깨어나면 setup()부터 다시 → setup에서 loraSetup() → DHT 읽기 → loraSend → ESP.deepSleep(). 업로드할 때는 D0–RST 선을 뺀다. 수면 중에도 RYLR896은 전원이 들어가 있음.

## 3. LORA_PROTOCOL §5와의 관계 (검수 2026-12-05: 모순 없음으로 정리)

- DHT22 자리 (LoRa + LCD + RGB): §5·PIN_MAP·이 문서(C03) 모두 **DHT22 = D4, 터치 = D0(폴링)** 으로 통일. 예전 "D0 + 10kΩ 풀업" 안내는 틀림 — 코어 3.1.2 `pinMode()`는 GPIO16에서 `INPUT_PULLUP`을 처리하지 않아(코어 core_esp8266_wiring_digital.cpp 확인) DHT 라이브러리가 핀을 OUTPUT LOW로 둔 채 읽으므로 외부 풀업이 있어도 항상 실패한다.
- LoRa + NFC: §5도 "LED를 D0에 쓰면 RC522 RST→3V3, `RST_PIN 255`"로 고쳐져 있어 C05와 같다. (`MFRC522::UNUSED_PIN` = 255 — 컴파일에 쓴 MFRC522 1.4.12 소스에서 확인, `PCD_Init()`이 이때 소프트 리셋 사용)
- 같은 열에서 D7(외부 LED·DHT22·서보)이 겹치는 경우: §5에 "둘 이상 쓰면 외부 LED→D8, DHT22→D4(터치 D0 폴링)" 문구가 있음.

## 4. 배선 전 체크
1. 템플릿 업로드 → 시리얼 모니터 115200 → `[핀 경고]`가 없는지 확인.
2. 업로드가 안 되거나 부팅이 안 되면 D3/D4/D8에 연결한 선을 잠시 빼고 리셋 (부팅핀).
3. LoRa·HC-06·LCD·센서 VCC는 **3V3** (RYLR896 5V 금지). 서보는 교재 3V(강의 5V 표기) — 떨리면 VV/VU(USB 5V).
4. 보드 간 UART는 GND 공통 필수, TX↔RX 교차.
