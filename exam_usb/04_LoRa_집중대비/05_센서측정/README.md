# 05_센서측정 — LoRa 센서 요청/응답·푸시 A/B 쌍 (15쌍, 30개 스케치)

> 분류: 전부 **[자체]** (교재 실험 14-3 · 6장 · 5장 · 10장 원본 코드를 응용한 자체 제작 코드)
> 규격: `../LORA_PROTOCOL.md` (주소 A=116 / B=115, NETWORKID 6, LoRa TXD-D6 · RXD-D5, 프레임 `@CMD#VAL!`)
> 컴파일: 30개 모두 **컴파일 성공** (esp8266 3.1.2, nodemcuv2) / **실제 하드웨어 검증 필요**
> 인터넷: 30개 모두 불필요 · 시리얼 115200 bps · 줄 끝 **"새 줄"** 권장 (Both NL & CR도 trim으로 동작)

## 1. 쌍 표

| # | A 스케치 (116, 입력·표시) | B 스케치 (115, 센서) | 메시지 (A→B / B→A) | 줄끝 | 필요 부품 (B / A) |
|---|---|---|---|---|---|
| 01 | `L05_01_Temp_A_Gateway` | `L05_01_Temp_B_EndNode` | `@GET#TEMP!` / `@TEMP#24.5!` | 새 줄 | DHT22(D7) / – |
| 02 | `L05_02_DHTBook_A_Gateway` | `L05_02_DHTBook_B_EndNode` | 평문 `DHT`, `LED ON`, `LED OFF` / `<Temperature: 24.70 / Humidity: 31.50>` (교재 문자열) | 새 줄 | DHT22(D7), 온보드 LED / – |
| 03 | `L05_03_Humi_A_Gateway` | `L05_03_Humi_B_EndNode` | `@GET#HUMI!` / `@HUMI#40.1!` | 새 줄 | DHT22(D7) / – |
| 04 | `L05_04_TempHumi_A_Gateway` | `L05_04_TempHumi_B_EndNode` | `@GET#TEMP!`·`HUMI`·`TEMPHUMI`(=ALL, 1/2/3) / `@TEMPHUMI#24.5,40.1!` | 새 줄 | DHT22(D7) / – |
| 05 | `L05_05_GetFrame13_A_Gateway` | `L05_05_GetFrame13_B_EndNode` | `!GET@dhtTEMP#` / `!dhtTEMP@24.5#`, `!GET@dhtHUMI#` / `!dhtHUMI@40.1#`, `dhtTEMPHUMI`, `tmp36TEMP`, 과제6 평문 `dhtTemp` 등 | 새 줄 | DHT22(D7), (TMP36 A0) / – |
| 06 | `L05_06_TMP36_A_Gateway` | `L05_06_TMP36_B_EndNode` | `@GET#TMP36!` / `@TMP36#22.9!`, `RAW` / `@RAW#226,0.729!` | 새 줄 | TMP36(A0) / – |
| 07 | `L05_07_Light_A_Gateway` | `L05_07_Light_B_EndNode` | `@GET#LIGHT!` / `@LIGHT#123.3!` (없으면 `@ERR#NOSENSOR!`), A에서 `AUTO 5` 자동요청 | 새 줄 | BH1750(D1/D2, 원시 Wire 0x23) / – |
| 08 | `L05_08_PIRPush_A_Gateway` | `L05_08_PIRPush_B_EndNode` | B 푸시 `@PIR#1!`/`@PIR#0!` (에지), A `PIR` 요청 | 새 줄 | PIR SEN0171(D4) / 온보드 LED(D4) |
| 09 | `L05_09_TouchPush_A_Gateway` | `L05_09_TouchPush_B_EndNode` | B 푸시 `@TOUCH#상태,횟수!`, A `TOUCH`, `RESET`(`@RESET#0!`) | 새 줄 | 터치/버튼(D4) / 온보드 LED |
| 10 | `L05_10_Pot_A_Gateway` | `L05_10_Pot_B_EndNode` | B 푸시 `@POT#512!`(주기+변화), A `POT`, `INT 2`(`@INT#2000!`), `DELTA 30` → `@ACK#..!` | 새 줄 | 가변저항(A0) / – |
| 11 | `L05_11_Telemetry_A_Gateway` | `L05_11_Telemetry_B_EndNode` | B 주기 `@TEL#millis,T,H,A0,LUX,PIR!` (없는 값 `-`), A `NOW`, `INT 10`, `STAT`, `CLR` | 새 줄 | DHT22·BH1750·A0·PIR(있는 것만) / – |
| 12 | `L05_12_LCDView_A_Gateway` | `L05_12_LCDView_B_EndNode` | B 3초 푸시 `@TEMPHUMI#24.5,40.1!` + 요청 응답 | 새 줄 | DHT22(D7) / **I2C LCD(D1/D2, 0x27)** |
| 13 | `L05_13_Threshold_A_Gateway` | `L05_13_Threshold_B_EndNode` | A `TH 28` → `@SET#28!` / `@TH#28.0!`, B 경보 `@ALARM#29.1!`·`@NORMAL#27.5!`, `STATUS` | 새 줄 | DHT22(D7), RGB(D1/D2/D3), 온보드 LED / 온보드 LED |
| 14 | `L05_14_ThresholdLocal_A_Gateway` | `L05_14_ThresholdLocal_B_EndNode` | B 2초 푸시 `@TEMP#28.4!`, A 내부 기준 `TH 28` → **A의 LED** ON/OFF | 새 줄 | DHT22(D7) / 온보드 LED(또는 D7 외부 LED) |
| 15 | `L05_15_AllInOne_A_Gateway` | `L05_15_AllInOne_B_EndNode` | `@GET#TEMP/HUMI/TEMPHUMI/LIGHT/POT/TMP36/PIR/ALL/LIST!` / `@ALL#T=..,H=..,LUX=..,POT=..,PIR=..!`, 미연결 `@ERR#NOSENSOR!` | 새 줄 | 있는 센서만(USE_xxx) / – |

공통: 모든 쌍 LoRa RYLR896 VDD-3V3, GND, **TXD-D6, RXD-D5**. 주소·NETWORKID·프레임 문자는 각 스케치 맨 위 `[시험 수정 구간]`.

## 2. 어떤 문제에 쓰나

| 시험 문제 표현 | 쓸 쌍 | 고칠 곳 |
|---|---|---|
| "게이트웨이에서 요청하면 엔드노드가 온도(습도)를 보내라" | 01 / 03 | `CMD_TEMP`(명령 이름), 소수 자릿수 |
| "교재 실험 14-3처럼 DHT 입력 → 온습도 문자열" | 02 (원본 그대로판은 `02_교재_강의_기본실습/CH14_LoRa/CH14_05·06`) | 없음 |
| "온도·습도를 한 번에 / 1,2,3 메뉴로" | 04 | `VALUE_SEP`, 명령 이름 |
| "`!GET@dhtTEMP#` → `!dhtTEMP@값#`" (과제 13주 프레임), "dhtTemp/dhtHumi/dhtTempHumi/tmp36Temp" (과제 6주) | 05 | 프레임 문자 `! @ #`, 센서명 문자열 |
| "TMP36 온도를 LoRa로" | 06 | `SAMPLES`(1이면 교재 그대로) |
| "조도(BH1750) 값을 LoRa로" | 07 | 센서 주소(ADDR=VCC면 0x5C) |
| "PIR 감지되면 상대 보드에 알리고 LED 켜기" | 08 | PIR 핀, A의 LED 핀/논리 |
| "터치(버튼) 누를 때마다 횟수를 상대에게 전송 / reset" (과제 14주 구조) | 09 | 에지 `choice`, `PUSH_EVERY_CHANGE`, `PRESSED_LEVEL` |
| "가변저항 값을 주기적으로/변할 때/요청 시 전송" | 10 | `POT_INTERVAL`, `POT_DELTA` |
| "N초마다 모든 센서 값을 보내고 게이트웨이에서 표/최대최소" | 11 | `TELE_INTERVAL`, `USE_xxx`, `A0_MODE` |
| "받은 온습도를 LCD에 표시(°C)" | 12 | LCD 주소 0x27/0x3F, `PUSH_INTERVAL` |
| "게이트웨이에서 기준온도 설정, 엔드노드가 초과 시 LED/RGB + 경보" | 13 | `threshold`, `HYST`, RGB 핀 |
| "엔드노드 온도가 기준을 넘으면 게이트웨이 LED 켜기" | 14 | `threshold`, A의 `LED_PIN` |
| "요청하는 센서 값을 하나의 노드가 응답" / 센서 일부만 있을 때 | 15 | `USE_DHT/USE_LIGHT/USE_PIR`, `A0_MODE` |

LCD에 과제 13주 형식("SENSOR : dhtTEMP / VALUE : 26°C")으로 표시해야 하면 05의 A 출력 부분 + 12의 `lcdLine()`/`(char)223` 을 합친다 (LCD 전용 쌍은 `../06_LCD/`).

## 3. 공통 동작 (모든 B)
- **DHT 최소 간격 2초**: `updateDHT()` 가 2초 안에 다시 불리면 직전 값을 재사용 (`DHT_MIN_INTERVAL`, 2000 미만 금지).
- **DHT NaN** → `@ERR#DHT!` (05는 `!ERR@DHT#`). **범위 밖**(T<-40, T>80, H<0, H>100) → `@ERR#DHTRANGE!`. 02(교재형)도 NaN이면 `@ERR#DHT!` 회신(교재 원본은 무응답).
- 모르는 요청 → `@ERR#UNKNOWN!`. 센서 미연결(07·15) → `@ERR#NOSENSOR!`.
- 요청은 `@GET#TEMP!` · `TEMP` · `temp` · `GET TEMP` 모두 같은 뜻 (`requestItem()`).
- B 모니터에 명령을 치면 **로컬 테스트**(응답 문자열만 출력, 송신 안 함) — A 없이 센서 확인용 (01~07, 15).
- A는 요청 후 **3초** 응답 없으면 1회 재전송 → `[타임아웃]` 출력 (`REPLY_TIMEOUT`, `MAX_RETRY`).
- 수신은 길이 필드 기반 `loraReceive()` → 데이터에 콤마가 있어도 안전 (`24.5,40.1`).

## 4. 핀 충돌 메모 (LORA_PROTOCOL §5)
- LoRa가 D5/D6 사용 → DHT22는 **D7**. B에 **LCD + RGB를 함께** 달면 RGB가 D7/D8/D3 → DHT는 **D4**(`DHT_PIN D4`, 터치/PIR는 D0 폴링). ⛔ D0(GPIO16)은 INPUT_PULLUP 미지원이라 DHT 라이브러리가 항상 실패 (LoRa 검수 수정).
- 13의 RGB는 LoRa 단독 결합 표준 **R=D1, G=D2, B=D3** (LCD를 같이 쓰면 D1/D2가 I2C라 RGB를 D7/D8/D3로, DHT를 D4로 — D0 금지).
- PIR·터치는 **D4**(온보드 LED와 같은 핀 → B 온보드 LED가 입력에 따라 같이 변함, 정상). D4는 부팅 때 HIGH여야 하므로 **리셋/업로드 순간 PIR 출력이 LOW로 붙잡으면 부팅 실패 가능** → PIR OUT을 잠시 빼거나 `PIR_PIN D7`로.
- A0는 하나뿐 → 가변저항과 TMP36 동시 사용 불가 (11·15의 `A0_MODE`).

## 5. DHT22 이상값(예: 140.7°C / 54.0%) 점검 — 짧게
이전에 **140.7°C / 54.0%** 같은 비정상값이 관찰됨. 이 폴더 B 스케치는 범위 밖 값을 `@ERR#DHTRANGE!`로 막지만, 원인은 아래 순서로 확인:
1. **`DHTType`** — 흰색 DHT22(AM2302)면 `DHT22`, 파란색 DHT11이면 `DHT11`. 타입이 틀리면 온도가 터무니없이 나옴(가장 흔한 원인).
2. **배선** — DATA 핀이 `DHT_PIN`(D7)과 일치하는지, 핀 순서(VCC-DATA-NC-GND), 헐거운 점퍼.
3. **전원 3.3V** 와 GND 공통, 긴 선이면 5V(Vin) 사용 검토(DATA는 3.3V 레벨 확인).
4. **풀업 저항** — 센서 단품이면 DATA–VCC 사이 4.7k~10kΩ (모듈형은 내장).
5. **읽기 간격 2초 이상** — 너무 자주 읽으면 직전값/오류.
6. **라이브러리** — Adafruit "DHT sensor library" + "Adafruit Unified Sensor" (설치본 그대로 사용, 다른 DHT 라이브러리와 중복 설치 금지).
자세한 절차: `../../08_오류해결/` (추후 작성).

## 6. 시험장 사용 순서
1. 두 보드에서 `../01_기본송수신`의 AT 확인 스케치로 `+OK`·주소 확인.
2. 문제에 맞는 쌍을 위 표에서 고름 → 각 `.ino` 의 `[시험 수정 구간]` 수정 (주소/NETWORK_ID/명령 이름/핀).
3. A=116, B=115 업로드 → 창 2개(각 COM 포트) 열고 A 모니터에 명령 입력.
4. `[타임아웃]` 이면 주소·NETWORKID·TX/RX 교차·3.3V 확인 (`../../08_오류해결/`).
