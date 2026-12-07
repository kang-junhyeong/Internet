# STUDY_GUIDE.md — 기말 실기 최종 대비 가이드

> 작성일: 2026-12-07 · 시험: 2026-12-09(수) 13:30 · 대상: exam_usb 활용 실습 검증
>
> ⚠ **이 USB의 모든 코드는 esp8266 3.1.2 컴파일 성공만 확인됨. 실제 하드웨어 검증은 직접 해야 한다.**
> 각 단계에서 "정상 출력"이 나오면 ✅ 체크. 안 나오면 → `exam_usb/08_오류해결/README.md` §증상.

---

## 목차

1. [시험장 최초 5분 체크리스트](#0-시험장-최초-5분)
2. [오늘(12/7) — 핵심 코드·부품 검증 순서](#오늘-127--핵심-코드부품-검증)
3. [내일(12/8) — 실전 모의시험 3세트](#내일-128--실전-모의시험)
4. [핵심 코드 15선 — 파일·배선·수정 구간](#핵심-코드-15선)
5. [문제 키워드 → 파일 맵](#문제-키워드--파일-맵)
6. [LoRa 수정 구간 위치 요약](#lora-수정-구간-위치-요약)
7. [자주 쓰는 배선 카드](#자주-쓰는-배선-카드)

---

## 0. 시험장 최초 5분

> `exam_usb/00_시험장_빠른참조/START_HERE.txt` 열어서 같이 보기

```
[ ] 도구 > 보드 = "NodeMCU 1.0 (ESP-12E Module)"
[ ] 보드 A, B USB 연결 → COM 번호 메모 (A=COM___, B=COM___)
[ ] 시리얼 모니터: 115200 baud, 줄 끝 "새 줄"
    └ AT 직접 입력 시만 "Both NL & CR"
[ ] IDE 창 2개: 파일 > 새 창 → 창마다 다른 COM
[ ] 라이브러리 확인: DHT, LiquidCrystal_I2C, MFRC522
    → exam_usb/00_시험장_빠른참조/LIBRARY_CHECKLIST.md
```

---

## 오늘 (12/7) — 핵심 코드·부품 검증

총 3시간 30분 목표. 각 단계는 ✅ 체크 후 다음으로.

---

### 1단계 — 개발환경 확인 (20분)

#### 준비물
- NodeMCU 2개, USB 케이블 2개

#### 체크
```
[ ] 보드 A에 Blink 예제 업로드 → 온보드 LED(D4) 깜빡임
[ ] 보드 B에 Blink 예제 업로드 → 같은 확인
[ ] 두 COM 포트에서 시리얼 모니터 동시 열기 → 각자 출력 보임
[ ] 컴파일 테스트: exam_usb/10_주차별_참조/CH01_Serial/CH01_Serial.ino 열어서 컴파일만
```

---

### 2단계 — LoRa 기본 통신 (40분)

> **회로는 한 번 연결 후 3·4단계까지 그대로 유지.**

#### 배선 (보드 A, 보드 B 동일)
| LoRa 모듈 핀 | NodeMCU |
|---|---|
| TXD | D6 (GPIO12) |
| RXD | D5 (GPIO14) |
| VDD | 3V3 (**5V 절대 금지**) |
| GND | GND |

#### 2-1. AT 설정 확인 ★ 가장 먼저

**파일**: `exam_usb/04_LoRa_집중대비/01_기본송수신/L01_00_ATConfigCheck/`
> ⚠ 폴더 안에 `L01_00_ATConfigCheck.ino` 가 있는지 확인 후 열기

**보드 A, B 모두 동일 코드 업로드**

정상 출력 (시리얼 모니터, 115200):
```
+OK
+RESET
+READY
+OK   ← PARAMETER
+OK   ← BAND
+OK   ← ADDRESS
+OK   ← NETWORKID
LoRa Ready !!
```

```
[ ] 보드 A LoRa Ready !! 확인
[ ] 보드 B LoRa Ready !! 확인
```

#### 2-2. 양방향 채팅

**파일**: `exam_usb/04_LoRa_집중대비/01_기본송수신/L01_02_Chat/`
> A와 B 같은 파일 (두 보드 모두 같은 스케치). 파일 안 주소 확인: A=116, B=115

```
[ ] A 모니터에 "hello" 입력 → B 모니터에 "[From 116] hello" 출력
[ ] B 모니터에 "world" 입력 → A 모니터에 "[From 115] world" 출력
```

---

### 3단계 — LoRa 복합 실습 (90분)

> LoRa 배선 유지. 엔드노드(B)에 부품 추가하면서 진행.

#### 3-1. 사칙연산 계산기 (25분)

**파일**:
- 보드 A(게이트웨이): `exam_usb/04_LoRa_집중대비/03_계산기/L03_02_Calc4Op_A_Gateway/`
- 보드 B(엔드노드): `exam_usb/04_LoRa_집중대비/03_계산기/L03_02_Calc4Op_B_EndNode/`

> 반드시 같은 번호끼리 (A_Gateway ↔ B_EndNode). 주소 `[시험 수정 구간]` 에서 A=116, B=115 확인.

정상 동작:
```
A 모니터에 "12+34" 입력
→ A: [송신] 12+34
→ B: [수신] 12+34 → 계산: 12 + 34 = 46 → [송신] RES=46
→ A: 결과: 12+34 = 46
```

```
[ ] 덧셈 12+34 = 46
[ ] 나눗셈 7/2 = 3.50 (소수)
[ ] 음수 -3*-2 = 6
[ ] 0나누기 7/0 → ERR=DIV0
```

#### 3-2. 계산 결과 LCD 출력 (20분)

> 보드 B에 LCD 추가 (LoRa 배선 유지).
> **LCD는 D1(SCL), D2(SDA) 사용 → RGB를 함께 쓸 경우 R=D7, G=D8, B=D3으로 이동**

**LCD 배선** (보드 B):
| LCD 핀 | NodeMCU |
|---|---|
| SCL | D1 (GPIO5) |
| SDA | D2 (GPIO4) |
| VCC | 3V3 (흐리면 VIN/5V도 시도) |
| GND | GND |

**파일**:
- 보드 A: `exam_usb/04_LoRa_집중대비/03_계산기/L03_07_CalcLcdB_A_Gateway/`
- 보드 B: `exam_usb/04_LoRa_집중대비/03_계산기/L03_07_CalcLcdB_B_EndNode/`

```
[ ] B LCD 1행: 계산식 (12+34)
[ ] B LCD 2행: = 46
[ ] 오류 시 ERR: DIV0 LCD 출력
```

#### 3-3. DHT22 온습도 측정 요청·응답 (20분)

> 보드 B에 DHT22 추가 (LoRa + LCD 유지).
> **핀: D7(GPIO13) — D6은 LoRa RxPin이므로 사용 금지**

**DHT22 배선** (보드 B):
| DHT22 핀 | NodeMCU |
|---|---|
| DATA | D7 (GPIO13) |
| VCC | 3V3 |
| GND | GND |

**파일**:
- 보드 A: `exam_usb/04_LoRa_집중대비/05_센서측정/L05_01_TempHumi_A_Gateway/`
- 보드 B: `exam_usb/04_LoRa_집중대비/05_센서측정/L05_01_TempHumi_B_EndNode/`

```
[ ] A 모니터에 "GET TEMP" → B DHT22 읽어 온도 회신
[ ] A 모니터에 "GET HUMI" → 습도 회신
[ ] DHT 오류 시 "DHT 센서 읽기 실패 !" 출력 (NaN 체크)
```

#### 3-4. 과제 14주(1) 완전 재현 ★★★ (25분)

> 현재 상태: 보드 B = LoRa + LCD + DHT22
> **보드 B에 RGB LED 추가** (LCD D1/D2 충돌 → R=D7, G=D8, B=D3)
> **보드 A에 터치스위치 추가** (D4)

**RGB 배선** (보드 B):
| RGB 다리 | NodeMCU | 저항 |
|---|---|---|
| R (빨강) | D7 (GPIO13) | 220Ω 직렬 |
| G (초록) | D8 (GPIO15) | 220Ω 직렬 |
| B (파랑) | D3 (GPIO0) | 220Ω 직렬 |
| 공통(긴다리) | GND | — |

> ⚠ D8(GPIO15)은 부팅 핀 (LOW 필요). 업로드 실패 시 RGB 선 잠시 빼고 RST.

**터치스위치 배선** (보드 A):
| 터치 핀 | NodeMCU |
|---|---|
| S (신호) | D4 (GPIO2) |
| V (전원) | 3V3 |
| G (접지) | GND |

**파일**:
- 보드 A(게이트웨이 1184): `exam_usb/03_실제수업_과제/T14_LoRa_Touch_LCD_RGB/T14_01_A_Gateway_Poll/`
- 보드 B(엔드노드 1183): `exam_usb/03_실제수업_과제/T14_LoRa_Touch_LCD_RGB/T14_01_B_EndNode/`

**수정 구간** (두 파일 모두 `[시험 수정 구간]` 검색):
```cpp
// A 파일:
#define MY_ADDRESS   1184
#define PEER_ADDRESS 1183
#define TOUCH_PIN 2  // D4

// B 파일:
#define MY_ADDRESS   1183
#define PEER_ADDRESS 1184
// LCD 주소 0x27, RGB 핀 D7/D8/D3 확인
```

채점 기준:
```
[ ] 두 보드 LoRa Ready !! 출력
[ ] 터치 1회 → 카운트 1 증가 → B에 전송
[ ] B: LCD "Count: 1", RGB 꺼짐→R→G→B→꺼짐 (n%4)
[ ] B 모니터에 "reset" 입력 → 카운트 0, LED 꺼짐, A에 reset 전송
[ ] A: 카운트 0 초기화 → 다음 터치 1부터
```

---

### 4단계 — 기타 부품 검증 (60분)

> **이 단계는 보드 1개(A 또는 B 중 하나)로 순서대로 진행. 한 보드에 부품 꽂고 → 확인 → 다음 부품으로.**

#### 4-1. LCD 단독 출력 (5분)

**파일**: `exam_usb/10_주차별_참조/CH10_I2C_LCD/CH10_I2C_LCD.ino`
**활성 패턴**: 패턴 A (파일 열면 바로 compilable, `/*` 없는 부분)

배선: LCD SCL=D1, SDA=D2
```
[ ] "0 0 Hello" 입력 → LCD (0,0)에 Hello 출력
[ ] LCD 글자 없으면: 뒤판 가변저항 돌리기 or 주소 0x27→0x3F
```

#### 4-2. DHT22 온습도 단독 (5분)

**파일**: `exam_usb/10_주차별_참조/CH06_AnalogSensor/CH06_AnalogSensor.ino`
**활성 패턴**: 패턴 A (DHT22 2초 주기)

배선: DATA=D7(GPIO13)
```
[ ] 2초마다 "온도: 24.5 °C  습도: 40.1 %" 출력
[ ] NaN 출력 시: 핀 번호 확인(D7=13), DHT22 타입 확인, 2초 간격 확인
```

#### 4-3. RGB LED (5분)

**파일**: `exam_usb/10_주차별_참조/CH04_LED_RGB/CH04_LED_RGB.ino`
**활성 패턴**: 패턴 A (시리얼 0~4 입력)

배선: R=D1(5), G=D2(4), B=D3(0), 공통=GND, 각 220Ω
```
[ ] "1" 입력 → 빨강
[ ] "2" 입력 → 초록
[ ] "3" 입력 → 파랑
[ ] "0" 입력 → 꺼짐
```

#### 4-4. 하드웨어 인터럽트 + Timer1 (10분)

**파일**: `exam_usb/10_주차별_참조/CH08_HWInterrupt/CH08_HWInterrupt.ino`
**활성 패턴**: 패턴 A (FALLING 인터럽트 RGB 순환)
**패턴 D 필요 시**: 파일 안 패턴 D (`/*` 주석 풀기) — CHANGE + Timer1

배선: 터치=D4(GPIO2), RGB R=D1, G=D2, B=D3
```
[ ] 패턴 A: 터치 누를 때마다 색 순환 (꺼짐→R→G→B→꺼짐)
[ ] 패턴 D 필요 시: 누르는 동안 1초마다 색 변경, 떼면 즉시 꺼짐
```

#### 4-5. NFC/RFID (10분)

> RC522는 D5~D8 사용 → **LoRa와 핀 충돌**. 이 항목은 LoRa 없이 단독으로만.

**파일**: `exam_usb/10_주차별_참조/CH11_SPI_NFC/CH11_SPI_NFC.ino`
**활성 패턴**: 패턴 A (UID 읽기 + 블록 R/W 메뉴)

배선:
| RC522 | NodeMCU |
|---|---|
| SDA(SS) | D8 (GPIO15) |
| SCK | D5 (GPIO14) |
| MOSI | D7 (GPIO13) |
| MISO | D6 (GPIO12) |
| RST | D0 (GPIO16) |
| 3V3 | 3V3 (**5V 금지**) |
| GND | GND |

```
[ ] 카드 갖다 대기 → UID 출력
[ ] "1" 입력 (쓰기) → "블록 2 쓰기 성공"
[ ] "3" 입력 (읽기) → 블록 2 데이터 출력
```

#### 4-6. Deep Sleep (10분)

> D0↔RST 연결은 **업로드 완료 후에만** 한다 (연결 중 업로드 불가).

**파일**: `exam_usb/10_주차별_참조/CH15_Sleep/CH15_Sleep.ino`
**활성 패턴**: 패턴 A (N번 DHT 읽고 30초 수면)

배선: DHT22=D7, 그리고 **업로드 후** D0↔RST 점퍼 연결
```
[ ] DHT 5회 출력 → "Deep Sleep 시작" → 30초 후 자동 재부팅 → 다시 5회
[ ] 업로드 중에 D0-RST 선 꽂으면 업로드 실패 → 선 빼고 업로드 → 완료 후 꽂기
```

---

## 내일 (12/8) — 실전 모의시험

> 정답 코드(`ANSWER.md`, `S##_P*` 폴더)는 보지 않고 문제만 읽고 시작.
> 목표 시간 안에 못 풀면 → 풀이 전략 확인 → 재시도.

---

### 모의시험 A — SET10 (가장 현실적) ★★★

**파일**: `exam_usb/07_모의실기시험/SET10/PROBLEM.md`

| 문제 | 내용 | 목표 시간 |
|---|---|---|
| 문제1 | 과제14 그대로 (터치카운트→LCD+RGB, reset) | 40분 |
| 문제2 | 시리얼 LCD 위치 지정 출력 + GetLight/GetTemp/GetHumi | 35분 |

**포인트**:
- 문제1: 주소 1183/1184만 바꾸면 과제14 그대로
- 문제2: "문자열 행 열" 1-based 파싱 → `CH10_I2C_LCD.ino` 패턴 E (또는 `T12_02_Serial_LCD_TextRowCol`)
- 정답 위치: `SET10/S10_P1_*/` , `S10_P2_LCD_TextSensor/`

---

### 모의시험 B — SET01 (작년 기출 유사) ★★★

**파일**: `exam_usb/07_모의실기시험/SET01/PROBLEM.md`

| 문제 | 내용 | 목표 시간 |
|---|---|---|
| 문제1 | LoRa 양방향 계산기 + B 보드 LCD (사칙, 음수, 실수, 타임아웃) | 55분 |
| 문제2 | 가변저항→PWM 4단계 메뉴 (시리얼 명령 0/1/2/3/?) | 30분 |

**포인트**:
- 문제1 시작: `04_LoRa_집중대비/03_계산기/L03_07_CalcLcdB_A_Gateway` + `_B_EndNode`
  - 양방향(B→A)이 추가 요구사항 → `L03_08_CalcLcdBoth_*` 참고
- 문제2: `05_기타_복합응용/01_입출력/IO05_PotPWMLED` 또는 `IO07_PotStagedOutput`
- 정답 위치: `SET01/S01_P1_*/` , `S01_P2_PotPWMMenu/`

---

### 모의시험 C — SET07 (계산기 변형 + 타이머) ★★☆

**파일**: `exam_usb/07_모의실기시험/SET07/PROBLEM.md`

| 문제 | 내용 | 목표 시간 |
|---|---|---|
| 문제1 | LoRa 계산기 + LCD + HIST 명령 + 3초 타임아웃 (`@CALC#식!` 프레임) | 60분 |
| 문제2 | PIR 감지→LED 타이머 조명 + LCD 카운트다운 | 35분 |

**포인트**:
- 문제1 시작: `04_LoRa_집중대비/03_계산기/L03_06_CalcLcdA_*` (LCD A 보드)
  - 프레임 `@CALC#!` → `L03_04_CalcFrame_*` 의 `makeFrame()/parseFrame()` 참고
  - HIST → `L03_05_CalcHistory_*` 참고
- 문제2: `05_기타_복합응용/02_인터럽트_타이머/IT09_PIRTickerLCD` 또는 CH09+CH10 조합
- 정답 위치: `SET07/S07_P1_*/`, `S07_P2_PIRTimerLCD/`

---

## 핵심 코드 15선

> 실제 하드웨어 검증: 오늘(12/7) 실습에서 ✅ 표시. 미검증은 그대로.

| # | 파일 경로 | 활성 패턴 | 목적 | 수정 구간 |
|---|---|---|---|---|
| 1 | `04_LoRa_집중대비/01_기본송수신/L01_00_ATConfigCheck/` | — | LoRa 모듈 첫 연결 확인 | 주소, NETWORKID |
| 2 | `04_LoRa_집중대비/01_기본송수신/L01_02_Chat/` | — | 양방향 채팅 | 주소 |
| 3 | `04_LoRa_집중대비/03_계산기/L03_02_Calc4Op_A_Gateway/` | — | 계산기 A 보드 | 주소, 출력 문구 |
| 4 | `04_LoRa_집중대비/03_계산기/L03_02_Calc4Op_B_EndNode/` | — | 계산기 B 보드 | 주소 |
| 5 | `04_LoRa_집중대비/03_계산기/L03_07_CalcLcdB_A_Gateway/` | — | 계산기 A + B LCD | 주소, LCD 주소 |
| 6 | `04_LoRa_집중대비/03_계산기/L03_07_CalcLcdB_B_EndNode/` | — | 계산기 B + LCD 출력 | 주소, LCD핀 |
| 7 | `03_실제수업_과제/T14_LoRa_Touch_LCD_RGB/T14_01_A_Gateway_Poll/` | — | 과제14 게이트웨이 | 주소 1184, 터치핀 D4 |
| 8 | `03_실제수업_과제/T14_LoRa_Touch_LCD_RGB/T14_01_B_EndNode/` | — | 과제14 엔드노드 | 주소 1183, RGB핀 D7/D8/D3 |
| 9 | `10_주차별_참조/CH14_LoRa/CH14_LoRa.ino` | 패턴 D+E | 양방향 DHT/LED 제어 | 명령 처리 구간 |
| 10 | `10_주차별_참조/CH10_I2C_LCD/CH10_I2C_LCD.ino` | 패턴 A(0-based)<br>패턴 E(1-based) | LCD 위치 출력 | LCD 주소 0x27 |
| 11 | `10_주차별_참조/CH06_AnalogSensor/CH06_AnalogSensor.ino` | 패턴 A | DHT22 단독 측정 | DHTPin=13(D7) |
| 12 | `10_주차별_참조/CH04_LED_RGB/CH04_LED_RGB.ino` | 패턴 A | RGB 시리얼 제어 | 핀 D1/D2/D3 |
| 13 | `10_주차별_참조/CH08_HWInterrupt/CH08_HWInterrupt.ino` | 패턴 A(FALLING)<br>패턴 D(CHANGE+Timer1) | 인터럽트+타이머 | 터치핀, RGB핀 |
| 14 | `10_주차별_참조/CH11_SPI_NFC/CH11_SPI_NFC.ino` | 패턴 A | NFC UID + 블록 R/W | WRITE_BLOCK, writeData |
| 15 | `10_주차별_참조/CH15_Sleep/CH15_Sleep.ino` | 패턴 A | DHT N회 → 수면 | 수면 시간, 측정 횟수 |

---

## 문제 키워드 → 파일 맵

> 문제에서 이 단어가 보이면 → 이 파일 열기

| 문제 키워드 | 열 파일 | 패턴 |
|---|---|---|
| LoRa 계산기, 사칙연산 | `L03_02_Calc4Op` A+B | — |
| LoRa 계산기 + LCD | `L03_07_CalcLcdB` A+B | — |
| LoRa 계산기 양방향 LCD | `L03_08_CalcLcdBoth` A+B | — |
| 계산기 프레임 `@CMD#VAL!` | `L03_04_CalcFrame` A+B | — |
| 과제14, 터치카운트, 1183/1184, reset | `T14_01_A_Gateway_Poll` + `T14_01_B_EndNode` | — |
| LoRa + DHT22 요청·응답 | `L05_01_TempHumi` A+B | — |
| LoRa + 모든 센서 | `L05_15_AllInOne` A+B | — |
| LoRa + RGB 제어 | `L04_02_RGBControl` A+B | — |
| LoRa + LCD 출력 | `L06_01_LcdText` A+B | — |
| AT 터미널, 직접 명령 | `CH14_LoRa.ino` 패턴 A | A |
| 양방향 엔드노드 DHT | `CH14_LoRa.ino` 패턴 D | D |
| 양방향 게이트웨이 | `CH14_LoRa.ino` 패턴 E | E |
| LCD 위치 지정 출력 (0-based, 열 행) | `CH10_I2C_LCD.ino` | 패턴 A |
| LCD 위치 지정 출력 (1-based, 문자열 행 열) | `CH10_I2C_LCD.ino` | 패턴 E |
| GetLight/GetTemp/GetHumi + LCD | `CH10_I2C_LCD.ino` 패턴 E 또는 `T12_02_Serial_LCD_TextRowCol` | E |
| DHT22 단독 측정 | `CH06_AnalogSensor.ino` | 패턴 A |
| TMP36 온도 | `CH06_AnalogSensor.ino` | 패턴 B |
| 조도센서 BH1750 | `CH06_AnalogSensor.ino` | 패턴 D |
| RGB PWM, analogWrite | `CH07_PWM_Servo.ino` | 패턴 D |
| 서보모터 | `CH07_PWM_Servo.ino` | 패턴 A |
| 터치 FALLING 인터럽트 | `CH08_HWInterrupt.ino` | 패턴 A |
| CHANGE 인터럽트 + Timer1, 1초마다 색 | `CH08_HWInterrupt.ino` | 패턴 D |
| Ticker 타이머 | `CH09_Timer.ino` | 패턴 A/B |
| NFC, RFID, UID, 블록 쓰기 | `CH11_SPI_NFC.ino` | 패턴 A |
| NFC + NTP 날짜/시간 | `CH11_SPI_NFC.ino` | 패턴 D |
| 블루투스 HC-06, !CMD@VAL# | `CH13_Bluetooth.ino` | 패턴 B |
| Deep Sleep, 깊은 수면 | `CH15_Sleep.ino` | 패턴 A |
| 보드 간 UART (SoftwareSerial) | `CH12_UART.ino` | 패턴 A |

---

## LoRa 수정 구간 위치 요약

> `CH14_LoRa.ino` 기준. 다른 LoRa 파일도 같은 구조.

### 1. 주소·NETWORKID (반드시 수정)
```cpp
// CH14_LoRa.ino 라인 45~49
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115    // ← 내 보드 주소
#define PEER_ADDRESS 116    // ← 상대 보드 주소
#define NETWORK_ID   6      // ← 두 보드 같아야
// ===== [수정 구간 끝] =====
```

### 2. 패턴 활성화 방법
```
패턴 A (기본 활성): setup()/loop() 그대로 사용
패턴 D~I (비활성): 파일 안에서 필요한 패턴의 /* ... */ 제거
                   + 패턴 A의 setup()/loop()를 /* ... */ 로 감싸기

또는 더 쉬운 방법:
→ 04_LoRa_집중대비/ 에서 목적에 맞는 독립 파일 직접 열기
```

### 3. 명령 처리 (패턴 D 엔드노드 기준)
```cpp
// CH14_LoRa.ino 라인 221~233
// ===== [시험 수정 구간: 명령 처리] =====
if (rx == "DHT") {
  // ← 여기에 센서 읽기 + loraSend() 추가
} else if (rx == "LED ON") {
  // ← LED 제어
}
// ===== [수정 구간 끝] =====
```

### 4. 과제14 주소 오버라이드 (패턴 H/I)
```cpp
// 패턴 H (엔드노드 1183) 라인 407~414
#undef MY_ADDRESS
#undef PEER_ADDRESS
#define MY_ADDRESS   1183   // ← 시험 번호로 교체
#define PEER_ADDRESS 1184
```

---

## 자주 쓰는 배선 카드

> 더 자세한 내용: `exam_usb/00_시험장_빠른참조/WIRING_GUIDE.md`

### LoRa RYLR896 (필수 암기)
```
모듈 TXD → NodeMCU D6 (GPIO12)
모듈 RXD → NodeMCU D5 (GPIO14)
모듈 VDD → NodeMCU 3V3  ← 5V 절대 금지!
모듈 GND → NodeMCU GND
코드: SoftwareSerial Serial2(12, 14);  // (RxPin=D6, TxPin=D5)
```

### 과제14 엔드노드 핀 배치 (LCD+LoRa 충돌 해결)
```
LoRa:  TXD→D6, RXD→D5
LCD:   SCL→D1, SDA→D2
RGB:   R→D7, G→D8, B→D3  ← LCD가 D1/D2 차지해서 이동
터치:  → 게이트웨이 보드 D4 (엔드노드 아님)
```

### I2C LCD 주소 모를 때
```
1. CH10_01_I2C_Scanner 업로드 → 모니터에서 주소 확인
   파일: exam_usb/02_교재_강의_기본실습/CH10_I2C_LCD/ 안에 스캐너 있음
2. 보통 0x27, 아니면 0x3F
3. 글자 보이는데 흐리면: LCD 뒷면 파란 가변저항 돌리기
```

### 업로드 실패 시
```
1. 그 COM 포트 시리얼 모니터 닫기
2. D3·D4·D8에 연결된 선 잠시 빼기
3. D0↔RST 연결했으면 반드시 빼기
4. 그래도 안 되면: IDE 재시작 or USB 재삽입
```

---

*이 가이드는 exam_usb의 실제 파일 구조와 코드를 기반으로 작성됨.*
*모든 코드는 컴파일 성공 확인. 실제 하드웨어 동작은 오늘(12/7) 직접 검증 필요.*
