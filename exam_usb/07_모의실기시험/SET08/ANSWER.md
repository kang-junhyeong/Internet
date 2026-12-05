# SET08 정답 해설 — [자체] 모의시험 정답(자체 작성)

| 문제 | 스케치 폴더 | 보드 | 주소 | 컴파일 |
|---|---|---|---|---|
| 1 | `S08_P1_A_Gateway` | A (인증 서버 + LCD) | 116 | 컴파일 성공 (esp8266 3.1.2) |
| 1 | `S08_P1_B_EndNode` | B (RC522 + LED, LoRa D3/D4) | 115 | 컴파일 성공 |
| 2 | `S08_P2_BH1750_LCD` | 단독 | – | 컴파일 성공 |

검증 상태: 모두 **실제 하드웨어 검증 필요**.

## 1. 배선

### 문제1 보드 A (116)
| 부품 | 연결 |
|---|---|
| RYLR896 | VDD-3V3, GND-GND, **TXD-D6, RXD-D5** (표준) |
| I2C LCD | SCL-D1, SDA-D2, VCC-VIN, GND-GND |

### 문제1 보드 B (115) — 핀 재배치
| 부품 | 부품 핀 | NodeMCU | 비고 |
|---|---|---|---|
| RYLR896 | TXD / RXD | **D3(GPIO0) / D4(GPIO2)** | `#define RxPin 0`, `#define TxPin 2` |
| RYLR896 | VDD / GND | 3V3 / GND | |
| RC522 | SDA(SS) | D8(GPIO15) | 부팅 시 LOW 필요 핀 |
| RC522 | SCK / MOSI / MISO | D5 / D7 / D6 | SPI 고정 |
| RC522 | RST | **3V3 직결** | 코드 `RST_PIN 255` |
| RC522 | 3.3V / GND | 3V3 / GND | 5V 금지 |
| LED | (+)-220Ω | D0(GPIO16) | 켜기/끄기만 (PWM 불가) |

### 문제2
| 부품 | 연결 |
|---|---|
| BH1750 | VCC-3V3, GND-GND, SCL-D1, SDA-D2, ADD-GND |
| I2C LCD | VCC-VIN, GND-GND, SCL-D1, SDA-D2 (BH1750과 같은 줄에 병렬) |
| LED | (+)-220Ω-D5, (-)-GND |

## 2. 예상 화면 (문제1)
```
[A 모니터 116]                                [B 모니터 115]
LoRa Ready !!                                  LoRa Ready !!
등록 UID 2개: A1B2C3D4 11223344                카드를 태그하세요...
명령: LIST / ADD / DEL <UID> / STAT
                                               카드 UID : A1B2C3D4
[수신] @UID#A1B2C3D4! (RSSI -40)               [송신] @UID#A1B2C3D4!
Access Granted !!!! (A1B2C3D4)
[송신] @AUTH#OK!                               [수신] @AUTH#OK! (RSSI -41)
                                               → 승인: LED 3초 켜짐
                                               카드 UID : 0A11FF20
[수신] @UID#0A11FF20! (RSSI -40)               [송신] @UID#0A11FF20!
Access Denied !!!! (0A11FF20)  → 등록하려면 ADD
[송신] @AUTH#NO!                               [수신] @AUTH#NO! (RSSI -41)
                                               → 거부: LED 5번 깜빡임
> ADD
0A11FF20 등록 (3개)
                                               카드 UID : 0A11FF20 → ... → [수신] @AUTH#OK! → 승인
> STAT
승인 2회 / 거부 1회
```
A LCD: `UID:A1B2C3D4` / `GRANTED` → `UID:0A11FF20` / `DENIED` → `ADD 0A11FF20` / `Total 3` → `OK:2 NO:1` / `Reg:3`

## 3. 예상 화면 (문제2)
```
조도 모니터 시작. 임계값 100 lx (TH n 으로 변경, ? 로 확인)
lux : 350.83                       LCD: Lux: 350.8 / BRIGHT TH:100
lux : 12.50
[변화] BRIGHT → DARK (lux 12.50) LED ON          LCD: Lux: 12.5 / DARK   TH:100
> 임계값 200 lx                     (TH 200 입력)
```

## 4. 핵심 포인트
- **핀 충돌 해결이 이 문제의 핵심**: RC522(SPI)는 D5~D8 고정 → LoRa는 D3/D4, LED는 D0, RC522 RST는 3V3.
- UID 문자열: `String(byte, HEX)` 는 `0x0A → "A"` → `if (b < 0x10) tagID += "0";` 로 2자리.
- B 는 송신 후 `waitAuth()` 안에서 `yield()` 하며 최대 3초 대기 (WDT 리셋 방지).
- A 등록 목록은 `String regUid[MAX_UID]` + `regCount` — 삭제 시 뒤 항목을 한 칸씩 당김.
- 문제2: setup 에서 측정 모드 한 번 설정 → 주기마다 `requestFrom(0x23, 2)`. `Wire.available() < 2` 이면 실패 처리 (교재의 `while` 무한 대기 방지).

## 5. 자주 하는 실수
1. B 에서 LoRa 를 D5/D6 그대로 둠 → RC522 와 충돌, 둘 다 동작 안 함.
2. B 부팅 실패(GPIO0/2/15 스트래핑) → LoRa TXD 선을 빼고 RST, 부팅 후 연결.
3. RC522 를 5V 에 연결 → 모듈 손상. 반드시 3V3.
4. A `regUid[]` 에 소문자/0 빠진 UID 입력 → 항상 Denied. B 모니터에 찍힌 값을 그대로 복사.
5. LED 를 D4(온보드)로 표시 → D4 는 LoRa TX 라 깜빡임이 섞임.
6. 문제2에서 LCD 에 이전 숫자가 남음(`350.8` → `12.58`) → 공백으로 지우기.
7. BH1750 ADD 핀 미연결 시 주소가 불안정 → GND 고정(0x23).
