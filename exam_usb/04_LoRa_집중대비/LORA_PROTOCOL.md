# LORA_PROTOCOL.md — LoRa 집중대비 공통 규격 (자체 설계 문서)

> [확정] = 강의/교재에서 확인한 사실 · [자체] = 이 USB를 위해 정한 규칙 (교재 원본 아님)
> 근거: `09_자료분석_검증보고서/survey/CH14_LoRa.md`, `original_code/CH14/`, `survey/TASKS.md`(14.png)

## 1. 모듈과 기본 설정 [확정]
- REYAX **RYLR896** (SX1276), **UART AT 명령** 방식 (SPI LoRa 아님 — LoRa.h/SX127x 라이브러리 쓰지 않음)
- 배선: VDD→3V3(최대 3.6V, 5V 금지), GND→GND, **모듈 TXD→D6(GPIO12)**, **모듈 RXD→D5(GPIO14)**, NRST·NC 미연결
- 코드: `#include <SoftwareSerial.h>` / `#define RxPin 12` / `#define TxPin 14` / `SoftwareSerial Serial2(RxPin, TxPin);` / `Serial2.begin(115200);`
- setup 설정 순서 (교수님 `sendData(cmd, 300, DEBUG)`):
  `AT` → `AT+RESET` → `AT+PARAMETER=10,7,1,7` → `AT+BAND=920900000` → `AT+ADDRESS=<내주소>` → `AT+NETWORKID=6`
- 송신: `Serial2.print("AT+SEND=" + 상대주소 + "," + 데이터길이 + "," + 데이터 + "\r\n");` → 모듈 응답 `+OK`
- 수신: `+RCV=<보낸주소>,<길이>,<데이터>,<RSSI>,<SNR>` + `\r\n`
- 두 모듈은 **BAND, PARAMETER, NETWORKID가 같아야** 통신. ADDRESS는 달라야 함.
- 시리얼 모니터: 115200. **AT 명령을 손으로 칠 때는 "Both NL & CR"**, 코드에서 `readStringUntil('\n')`으로 명령을 받을 때는 **"새 줄"** 권장 (아래 trim 규칙 적용 시 둘 다 동작).

## 2. 주소 규칙 [자체, 교재 실험 14-3 기준]
| 역할 | 기본 주소 | 설명 |
|---|---|---|
| **A 보드 = 게이트웨이/명령측** | **116** | 사용자가 시리얼 모니터로 명령 입력, 결과 출력 |
| **B 보드 = 엔드노드/실행측** | **115** | 명령 처리(센서·LED·계산), 결과 회신 |
| NETWORKID | 6 | 과제 14주는 "6,7,8"(분반별로 추정) — 두 보드 동일하게 |
- 모든 스케치의 `[시험 수정 구간]`에 `MY_ADDRESS`, `PEER_ADDRESS`, `NETWORK_ID` 상수를 둔다.
- 과제 14주처럼 전화번호 주소(엔드노드 1183, 게이트웨이 1184)를 요구하면 이 상수만 바꾼다. (RYLR896 주소 범위 0~65535)

## 3. 공통 코드 블록 [자체, 교수님 구조 확장]
모든 LoRa 스케치는 아래 블록을 **그대로 복사**해 사용 (함수명 통일 → 시험장에서 검색 쉬움):
```cpp
// ===== [시험 수정 구간] =====
#define MY_ADDRESS   116     // 내 LoRa 주소
#define PEER_ADDRESS 115     // 상대 LoRa 주소
#define NETWORK_ID   6       // 두 보드 동일
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#define RxPin 12             // D6(GPIO12) ← LoRa TXD
#define TxPin 14             // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;          // 마지막 수신 메시지의 보낸 주소 (loraReceive가 채움)
int rxRSSI = 0;             // 마지막 수신 RSSI
int rxSNR = 0;              // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) { ... 원본 그대로 ... }

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);   // 전송 완료 대기 (교재 300~500ms). 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전 (교수님 원본은 세 번째 콤마 기준 → 데이터에 콤마 있으면 잘림)
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소 (전역 int)
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  // RSSI, SNR (필요 시)
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}
```
- 교수님 원본 파싱(세 콤마 indexOf)도 `[수업]` 코드에는 그대로 유지. `[자체]` 코드는 위 `loraReceive()` 사용.
- 루프 구조: `String rx = loraReceive(); if (rx.length() > 0) processRx(rx);` + `if (Serial.available()) { String cmd = Serial.readStringUntil('\n'); cmd.trim(); ... }`
- **송신 직후 바로 다음 AT 명령을 보내지 말 것** (`delay(300)` 또는 +OK 대기). 응답 측(B)도 수신 처리 후 `loraSend()`.
- 왕복 지연: SF10/125kHz에서 20바이트 ≈ 0.3~0.4초 → 요청~응답 ≈ 1초. **타임아웃 3000ms** 권장.

## 4. 메시지(payload) 형식 [자체]
시험 문제 요구에 맞춰 고르되, 기본은 **교재 12·13장 프레임**을 따른다.
| 형식 | 예 (A→B 요청) | 예 (B→A 응답) | 쓰는 곳 |
|---|---|---|---|
| 평문 (교재 14-3) | `DHT`, `LED ON`, `LED OFF` | `<Temperature: 24.70 / Humidity: 31.50>` | 교재 그대로 문제 |
| **프레임 `@CMD#VAL!`** (교재 12·13장) | `@LED#1!`, `@PWM#512!`, `@GET#TEMP!`, `@CALC#12+34!` | `@TEMP#24.5!`, `@RES#46!`, `@ERR#DIV0!` | 기본 표준 |
| 프레임 `!CMD@VAL#` (과제 13주) | `!LED@ON#`, `!LEDPWM@512#`, `!GET@dhtTEMP#` | `!dhtTEMP@24.5#` | 과제 13 스타일 문제 |
| 계산식 | `12+34`, `-3.5*2`, `7/0` | `RES=46`, `ERR=DIV0` | 계산기 |
| CSV | `ADD,12,34` | `OK,46` | 계산기 변형 (데이터에 콤마 → loraReceive 필수) |
| 숫자 | `3` (터치 카운트) | `reset` | 과제 14주 |
- 프레임 문자는 `[시험 수정 구간]`에 `FRAME_START`, `FRAME_SEP`, `FRAME_END`로 두어 바꿀 수 있게 한다.
- 응답에는 가능하면 명령 이름을 되돌려 준다 (`@TEMP#24.5!`) → A 측이 무엇에 대한 응답인지 판단.
- ACK 방식: B가 실행 후 `@ACK#LED!` 회신, A는 3초 안에 ACK 없으면 `[타임아웃]` 출력 후 1회 재전송.

## 5. LoRa 결합 표준 핀 배치 [자체] — LoRa가 D5/D6 사용
| 장치 | LoRa 단독 결합 | LoRa + I2C LCD | LoRa + LCD + RGB | LoRa + NFC(RC522) |
|---|---|---|---|---|
| LoRa RX/TX | D6/D5 | D6/D5 | D6/D5 | **D3(GPIO0)/D4(GPIO2)** 로 이동 |
| I2C LCD SCL/SDA | – | D1/D2 | D1/D2 | D1/D2 |
| RGB LED R/G/B | D1/D2/D3 (교재) | D7/D8/D3 | **D7/D8/D3** | (불가 — 핀 부족. LED 1개는 D0: 이때 RC522 RST는 3V3에 연결하고 `RST_PIN 255`) |
| 외부 LED(PWM) | D7 (D5는 LoRa) | D7 | – | – |
| 온보드 LED | D4 (부논리) | D4 | D4 | 사용 불가(D4=LoRa TX) |
| 터치/버튼/PIR | D4 (FALLING/RISING 인터럽트) | D4 | D4 (RGB와 별도) | (D0를 LED로 쓰면 없음) |
| DHT22 | D7 (교재 14-3) | D7 | **D4** (D7은 RGB R) → 이때 터치/PIR는 **D0 폴링**(인터럽트 불가). ⛔ **DHT22를 D0(GPIO16)에 두면 동작 안 함** (LoRa 검수: 코어 3.1.2는 GPIO16의 INPUT_PULLUP을 무시해 DHT 라이브러리가 OUTPUT LOW 상태로 남음 → 외부 풀업이 있어도 항상 NaN) | – |
| 서보 | D7 | D7 | D0 불가(PWM 없음) → 생략 | – |
| 가변저항/TMP36 | A0 | A0 | A0 | A0 |
| RC522 | – | – | – | SS=D8 SCK=D5 MOSI=D7 MISO=D6 RST=D0 (D0를 LED에 쓰면 RST→3V3, `RST_PIN 255` — L08_01) |
- D3(GPIO0)·D4(GPIO2)는 부팅 시 HIGH, D8(GPIO15)는 LOW여야 부팅 → 해당 핀 연결 장치는 부팅(리셋) 순간 그 레벨을 방해하지 않아야 함. 터치센서(평소 HIGH)는 D4 OK, 리셋 중 터치 금지.
- GPIO16(D0): 인터럽트 불가, PWM은 이 USB에서 사용 안 함(코어 3.1.2는 소프트 PWM 가능하나 교재 범위 밖), 내부 풀업 없음(코어가 `INPUT_PULLUP`을 무시하고 직전 OUTPUT 상태를 유지) → **DHT22·1-Wire처럼 INPUT_PULLUP을 쓰는 라이브러리 금지**, 단순 digitalWrite/digitalRead(LED, 폴링 입력)만 사용.
- 표는 장치별 "기본 자리"이다. **같은 열에서 한 핀이 여러 번 나오면 동시에 쓰지 않는다** (검수 추가): 외부 LED·DHT22·서보가 모두 D7 → 둘 이상 쓰면 외부 LED는 D8(핀–220Ω–LED–GND), DHT22는 D4(터치는 D0 폴링). **DHT22를 D0에 두지 말 것**(GPIO16은 INPUT_PULLUP 미지원 → DHT 라이브러리가 항상 실패). 터치를 D4에 달면 온보드 LED(D4)는 쓰지 않는다.
- 위 배치를 벗어나면 헤더 `핀 연결`에 정확히 기록.

## 6. A/B 스케치 쌍 규칙 [자체]
- 폴더명: `L<분류번호>_<기능>_A_Gateway`, `L<분류번호>_<기능>_B_EndNode` (예: `L03_01_CalcAdd_A_Gateway`, `L03_01_CalcAdd_B_EndNode`)
- 각 분류 폴더 README에 **쌍 표** (A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 형식 | 시리얼 줄끝 설정 | 필요 부품) 작성
- 헤더 "입력 예시/예상 출력"에 **양쪽 시리얼 모니터 화면 예**를 적는다:
  ```
  [A 모니터] > 12+34          [B 모니터] [수신] 12+34 (RSSI -40)
             [송신] 12+34                 계산: 12 + 34 = 46
             [수신] RES=46                [송신] RES=46
             결과: 46
  ```
- A·B 프로토콜이 일치하는지(명령 이름, 프레임 문자, 주소) 작성 후 서로 대조.

## 7. 시험장 체크 순서
1. 두 보드에 `L01_00_ATConfigCheck` 업로드 → 각 모듈 `+OK`, 주소/NETWORKID 확인
2. `L01_..._Chat` (대칭 채팅) 양쪽 업로드 → 창 2개에서 문자 왕복 확인
3. 문제 유형에 맞는 A/B 쌍 선택 → `[시험 수정 구간]` 수정 → 업로드
4. 안 되면 `08_오류해결/` 참조 (+ERR 코드, 주소/NETWORKID 불일치, 배선 TX/RX 교차, 3.3V)
