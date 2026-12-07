# 00. 표준 배선 마스터 (NodeMCU ESP8266)

> 이 파일의 핀 배치를 기준으로 10_주차별_참조 모든 스케치가 작성됨.
> 시험장에서 여러 기능을 조합할 때 이 표를 기준으로 배선.

## 1. 핀 배치 요약

| 핀 (NodeMCU) | GPIO | 역할 | 연결 대상 | 비고 |
|---|---|---|---|---|
| D0 | GPIO16 | RGB B | LED 파랑 양극 | PWM 불가, DeepSleep 깨우기용(§예외) |
| D1 | GPIO5  | I2C SCL | LCD, BH1750 | |
| D2 | GPIO4  | I2C SDA | LCD, BH1750 | |
| D3 | GPIO0  | 예비 | — | 부팅 시 HIGH 필요, 풀업 |
| D4 | GPIO2  | DHT22 / 터치 / PIR | DHT22 DATA, 터치/PIR OUT | 부팅 시 HIGH, 온보드 LED(부논리) |
| D5 | GPIO14 | LoRa RXD ← TxPin | LoRa 모듈 RXD | |
| D6 | GPIO12 | LoRa TXD → RxPin | LoRa 모듈 TXD | BT와 충돌(§예외) |
| D7 | GPIO13 | RGB R / 서보 | LED 빨강 양극 or 서보 신호 | 서보+RGB 동시 불가(§예외) |
| D8 | GPIO15 | RGB G | LED 초록 양극 | 부팅 시 LOW 필요(공통음극=OFF=LOW, 안전) |
| A0 | ADC | TMP36 / 가변저항 | 아날로그 센서 | 0~3.3V, ESP8266 최대 1V 주의(분압 필요) |

## 2. 물리 배선 (부품별)

> 연결하기 전 반드시 보드에 인쇄된 핀 레이블을 확인한다.
> 모듈형 부품은 기판 레이블 기준; 단품 부품은 아래 방향 설명 기준.

---

### NodeMCU ESP8266 (참조)
```
보드 위쪽 USB 커넥터 기준, 왼쪽 열(위→아래):
  A0  D0  D5  D6  D7  D8  RX  TX  GND  3V3  EN  RST  GND  VIN

오른쪽 열(위→아래):
  D1  D2  D3  D4  3V3 GND

핀 번호 대조:
  D0=GPIO16  D1=GPIO5   D2=GPIO4   D3=GPIO0
  D4=GPIO2   D5=GPIO14  D6=GPIO12  D7=GPIO13  D8=GPIO15
  A0=ADC(0~1V, NodeMCU 보드 내부 분압기로 3.3V 허용)
```

---

### 단색 LED (5mm)
```
긴 다리 = 양극(Anode), 짧은 다리 = 음극(Cathode)
LED 본체 가장자리 중 평평한 면 쪽이 음극

  양극(긴 다리)   → 220Ω 저항 → D5(GPIO14)
  음극(짧은 다리) → GND
```

---

### RGB LED 5mm (공통음극)
```
다리 4개 중 가장 긴 다리 = 공통 음극(GND)
가장 긴 다리를 왼쪽에서 2번째로 놓을 때 (일반적 R-GND-G-B 배열):

  1번(R 양극)            → 220Ω 저항 → D7(GPIO13)
  2번(GND, 가장 긴 다리) → GND
  3번(G 양극)            → 220Ω 저항 → D8(GPIO15)
  4번(B 양극)            → 220Ω 저항 → D0(GPIO16)

[주의] 제조사별 핀 순서 다를 수 있음; 가장 긴 다리(공통 음극)로 방향 확인
```

---

### DHT22 단품 (4핀)
```
격자무늬 센서 면이 나를 바라보도록 세울 때, 왼쪽부터:

  1번(VCC)  → 3.3V + 10kΩ 풀업 저항(VCC↔DATA 사이)
  2번(DATA) → D4(GPIO2)
  3번(NC)   → 연결 안 함
  4번(GND)  → GND

모듈형(3핀)이면: 모듈 레이블(VCC / DATA / GND) 기준으로 연결
```

---

### TMP36 온도 센서
```
평평한 면이 나를 바라보고 다리가 아래로 향하도록 놓을 때, 왼쪽부터:

  1번(+Vs)  → 3.3V
  2번(Vout) → A0
  3번(GND)  → GND

[주의] NodeMCU 보드 ADC는 내부 분압기(220kΩ/100kΩ) 포함 → 3.3V 직접 연결 가능
```

---

### 가변저항 (3핀)
```
노브가 위를 향하고 단자가 나를 바라볼 때, 왼쪽부터:

  왼쪽 단자           → 3.3V
  가운데 단자(와이퍼) → A0
  오른쪽 단자         → GND

[주의] NodeMCU 보드 ADC는 내부 분압기 포함 → 3.3V 직접 연결 가능
```

---

### BH1750 조도 센서 모듈
```
모듈 기판 핀 레이블 기준:

  VCC  → 3.3V
  GND  → GND
  SCL  → D1(GPIO5)
  SDA  → D2(GPIO4)
  ADDR → GND (I2C 주소 0x23) / ADDR → VCC이면 0x5C
```

---

### I2C LCD 16×2 (주소 0x27)
```
뒷면 I2C 어댑터의 4핀 커넥터, 왼쪽부터:

  GND → GND
  VCC → 5V (NodeMCU VIN 또는 외부 5V)  ← 3.3V 불가한 경우 있음
  SDA → D2(GPIO4)
  SCL → D1(GPIO5)

[주의] 대부분의 I2C LCD 모듈은 5V 전원 필요; SDA/SCL은 3.3V 신호 허용
```

---

### LoRa RYLR896 (보드 A·B 동일)
```
모듈 기판 핀 레이블 기준 (안테나 반대쪽에 핀 배치):

  VDD  → 3.3V
  RXD  → D5(GPIO14)  ← NodeMCU TxPin (교차 연결)
  TXD  → D6(GPIO12)  → NodeMCU RxPin (교차 연결)
  GND  → GND
  NRST → 연결 안 함
  NC   → 연결 안 함

AT 설정: AT+PARAMETER=10,7,1,7 / AT+BAND=920900000 / AT+NETWORKID=6
주소: B(엔드노드)=115, C(게이트웨이)=116
```

---

### 서보모터 (SG90)
```
커넥터 케이블 색상 기준:

  갈색(또는 검정)  → GND
  빨강            → 5V (NodeMCU VIN 또는 외부 5V)
  주황(또는 노랑)  → D7(GPIO13)

[주의] RGB R=D7과 충돌; 서보 사용 시 RGB R 미연결
```

---

### RC522 RFID 모듈
```
모듈 기판 핀 레이블 기준 (5V 절대 금지 — 3.3V 전용):

  3.3V → 3.3V
  RST  → D0(GPIO16)
  GND  → GND
  IRQ  → 연결 안 함
  MISO → D6(GPIO12)
  MOSI → D7(GPIO13)
  SCK  → D5(GPIO14)
  NSS  → D8(GPIO15)
```

---

### HC-06 Bluetooth 모듈
```
모듈 기판 핀 레이블 기준:

  VCC → 3.3V (또는 5V, 모듈 사양 확인)
  GND → GND
  TXD → D6(GPIO12)  ← NodeMCU RxPin (교차 연결)
  RXD → D7(GPIO13)  → NodeMCU TxPin (교차 연결)

[주의] LoRa D6과 충돌; 시험에서 LoRa 사용 시 BT 미연결
```

---

### 터치센서 모듈
```
모듈 기판 핀 레이블 기준:

  VCC → 3.3V
  GND → GND
  OUT → D4(GPIO2)

출력: 터치=HIGH, 비터치=LOW (모듈마다 다를 수 있음)
```

---

### PIR 모션 센서
```
모듈 기판 핀 레이블 기준:

  VCC → 5V (또는 3.3V, 모듈 스펙 확인)
  GND → GND
  OUT → D4(GPIO2)

출력: 감지=HIGH, 미감지=LOW
```

---

### 자석 스위치 (리드 스위치)
```
모듈형: 기판 레이블 기준
  VCC → 3.3V  |  GND → GND  |  OUT → D4(GPIO2)

단품: 극성 없음
  한쪽 → D4(GPIO2), INPUT_PULLUP 모드  |  다른 쪽 → GND
```

---

### 능동 부저
```
극성 있음: + 표시(또는 긴 다리) → GPIO 핀  |  - → GND
수동 부저: 극성 없음 → 한쪽 GPIO, 다른 쪽 GND
```

---

### MPU-6050 가속도/자이로 모듈
```
모듈 기판 핀 레이블 기준:

  VCC → 3.3V
  GND → GND
  SCL → D1(GPIO5)
  SDA → D2(GPIO4)
  AD0 → GND (I2C 주소 0x68) / VCC이면 0x69
  INT → 연결 안 함 (인터럽트 사용 시 연결)
```

## 3. 충돌표 & 예외

| 상황 | 충돌 내용 | 해결책 |
|---|---|---|
| 서보 + RGB | 서보 신호=D7, RGB R=D7 | 서보만 사용 시 RGB 제외; 둘 다 필요 시 RGB R을 D3으로 이동 |
| DeepSleep + RGB B | D0↔RST 연결(DeepSleep 복귀), RGB B=D0 | Sleep 사용 시 RGB B 제거; B핀을 D3으로 이동 |
| SPI(NFC) + LoRa/RGB | SPI: SCK=D5, MISO=D6, MOSI=D7, SS=D8 | SPI와 LoRa/RGB 동시 사용 불가 |
| Bluetooth + LoRa | HC-06 TX→D6, LoRa TXD→D6 | 동시 사용 불가, 시험에서 LoRa 우선 |
| Bluetooth + RGB R | HC-06 RxPin(ESP TxPin)=D7, RGB R=D7 | 동시 사용 불가 |
| D4 + DHT22 | GPIO2 = 온보드 LED(부논리). DHT22 idles HIGH → 부팅 간섭 미미 | 사용 가능하나 부팅 직후 1~2초 delay 추가 권장 |
| D8 + 부팅 | GPIO15 부팅 시 LOW 필요. RGB G=D8 (공통음극=꺼짐=LOW) | 부팅 시 꺼진 상태(LOW)이므로 안전 |

## 4. 코드 선언 스니펫 (복사용)

```cpp
// RGB LED
int rLedPin = 13; // D7
int gLedPin = 15; // D8
int bLedPin = 16; // D0

// DHT22
#define DHTPIN 2    // D4
#define DHTTYPE DHT22

// 터치/PIR
int touchPin = 2;   // D4

// LoRa
#define RxPin 12    // D6 ← LoRa TXD
#define TxPin 14    // D5 → LoRa RXD

// I2C (자동, Wire.begin() 호출 시 D1/D2 사용)
// LCD: LiquidCrystal_I2C lcd(0x27, 16, 2);
// BH1750: BH1750 lightMeter; (Wire 사용)
```

## 5. 각 챕터별 사용 핀

| 챕터 | 주요 부품 | 핀 |
|---|---|---|
| CH01 | LED(단색) | D5 |
| CH02 | LED(단색) | D5 |
| CH03 | LED+버튼 | D5, D7 |
| CH04 | RGB LED | R=D7, G=D8, B=D0 |
| CH05 | 터치/PIR | D4 |
| CH06 | DHT22, TMP36 | D4(DHT22), A0(TMP36) |
| CH07 | 서보 | D7 |
| CH08 | 인터럽트+RGB | D4(인터럽트), R=D7, G=D8, B=D0 |
| CH09 | 타이머+RGB | R=D7, G=D8, B=D0 |
| CH10 | LCD+DHT22/BH1750 | SCL=D1, SDA=D2, D4(DHT22) |
| CH11 | SPI/NFC | D5(CLK), D6(MISO), D7(MOSI), D8(SS) ⚠️예외 |
| CH12 | UART/GPS | D6(RX), D7(TX) |
| CH13 | Bluetooth | D6(RX), D7(TX) ⚠️RGB R(D7)과 충돌 |
| CH14 | LoRa | D6(RxPin), D5(TxPin) |
| CH15 | Sleep | D0(DeepSleep) ⚠️RGB B 불가 |
