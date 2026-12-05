# 08_종합제어 — LoRa + NFC / 센서→원격 장치 / 명령 라우터 / 깊은 수면 / 통합 시스템

> 분류: 모두 **[자체]** (교재 7·8·9·10·11·14·15장 + 과제 10·14·15주를 이 USB용으로 결합한 코드, 교재 원본 아님)
> 공통 규격: `../LORA_PROTOCOL.md` (주소 A=116 / B=115, NETWORK_ID 6, 공통 코드 블록, 프레임 `@CMD#VAL!`)
> 컴파일: 14개 모두 **컴파일 성공** (esp8266 3.1.2, nodemcuv2) / 실제 하드웨어 검증 필요

## 쌍 표

| # | A 스케치 | B 스케치 | A 주소 | B 주소 | 메시지 형식 (A→B / B→A) | 줄끝 | 필요 부품 |
|---|---|---|---|---|---|---|---|
| 1 | `L08_01_NFCAuth_A_Gateway` | `L08_01_NFCAuth_B_EndNode` | 116 | 115 | `@AUTH#OK!` `@AUTH#NO!` / `@UID#A1B2C3D4!` | 새 줄 | B: RC522, LED(D0), **LoRa를 D3/D4로** |
| 2 | `L08_02_SensorCtrl_A_Gateway` | `L08_02_SensorCtrl_B_EndNode` | 116 | 115 | `@STATE#PWM=512,RGB=GREEN!` / `@SENS#가변저항,온도!` | 새 줄 | A: LED(D7)+RGB(D1/D2/D3) · B: 가변저항(A0)+DHT22(D7) |
| 3 | `L08_03_CmdRouter_A_Gateway` | `L08_03_CmdRouter_B_EndNode` | 116 | 115 | `@GET#TEMP|HUMI|POT!` `@LED#1!` `@RGB#255,0,0!` `@PWM#512!` `@SERVO#90!` `@STATUS#0!` / `@TEMP#..!` `@HUMI#..!` `@POT#..!` `@ACK#명령=값!` `@STATUS#T=..,H=..,POT=..,LED=..,RGB=r/g/b,PWM=..,SV=..!` `@ERR#RANGE|CMD|DHT|FRAME!` | 새 줄 | B: RGB(D1/D2/D3), PWM LED(D8), 서보(D7), DHT22(D4), 가변저항(A0), 온보드 LED2(D0) |
| 4 | `L08_04_DeepSleepTimer_A_Gateway` | `L08_04_DeepSleepTimer_B_EndNode` | 116 | 115 | `@ACK#DATA!` / `@DATA#T,H,POT!` (`@DATA#ERR,ERR,POT!`) | 새 줄 | B: DHT22(D7), 가변저항(A0), **D0↔RST 점퍼** |
| 5 | `L08_05_DeepSleepExtWake_A_Gateway` | `L08_05_DeepSleepExtWake_B_EndNode` | 116 | 115 | `@ACK#WAKE!` / `@WAKE#T,H,DS|EXT|PWR!` | 새 줄 | B: DHT22(D7), **터치 S→RST** |
| 6 | `L08_06_FullSystem_A_Gateway` | `L08_06_FullSystem_B_EndNode` | 116 | 115 | `@GET#DHT!` `@LED#0|1!` `@RGB#r,g,b!` `@STATUS#0!` / `@DHT#t,h!` `@ACK#LED=n!` `@ACK#RGB=r,g,b!` `@STATUS#T=,H=,LED=,RGB=r/g/b,TCH=!` `@TOUCH#n!`(푸시) `@ERR#..!` | 새 줄 | A: I2C LCD(D1/D2) · B: DHT22(D7), RGB(D1/D2/D3), LED(D0), 터치(D4) |
| 7 | `L08_07_Task14Int_A_Gateway` | `L08_07_Task14Int_B_EndNode` | **1184** | **1183** | 평문 숫자 `3` / 평문 `reset` (과제 14주 그대로) | 새 줄 | A: 터치(D4) (+수면 시 D0↔RST) · B: I2C LCD(D1/D2), RGB(**D7/D8/D3**) |

LoRa 배선: RYLR896 VDD-3V3, GND-GND, **TXD-D6(GPIO12), RXD-D5(GPIO14)** — 단 **1번 B만 TXD-D3(GPIO0), RXD-D4(GPIO2)** (RC522가 D5/D6/D7 사용).

## 어떤 문제에 쓰나

| # | 이런 문제가 나오면 | 핵심 |
|---|---|---|
| 1 | "카드를 태그하면 UID를 LoRa로 보내 게이트웨이가 승인/거부", "등록 카드면 LED 켜기" (11장+14장) | B: 실험 11-2 UID 읽기 → `@UID#..!` · A: 등록 목록 비교 → `Access Granted !!!!` + `@AUTH#OK!`. A 시리얼 `ADD`로 마지막 카드 등록 |
| 2 | "엔드노드 가변저항으로 게이트웨이 LED 밝기 제어", "온도에 따라 상대 보드 RGB 색" | 센서는 B, 장치는 A. A가 결과를 `@STATE`로 되돌려 줌 → 양쪽 모니터 모두 확인 가능 |
| 3 | "게이트웨이 시리얼 명령으로 엔드노드의 여러 센서/장치를 제어하라"(종합 제어) | A가 `명령 값` → `@명령#값!` 자동 변환, B의 `routeCommand()`가 장치별 분기. 범위 검사·STATUS 요약 |
| 4 | **과제 15주 + LoRa**: "N초마다 깨어나 센서값을 보내고 다시 잠드는 센서노드" | B는 setup에서 전부 처리 → `ESP.deepSleep(SLEEP_SEC*1000000ULL)`. A는 수신 간격(초) 출력. `SLEEP_SEC` 40 = 과제 15주 |
| 5 | "터치(버튼)로 깨워서 한 번 측정·전송 후 무기한 수면" (실험 15-2 + LoRa) | 터치 S→RST, `ESP.deepSleep(0)`. 손을 뗄 때(RST 상승에지) 깨어남 |
| 6 | "양방향 통합 시스템: 게이트웨이 LCD+메뉴, 엔드노드 센서+RGB+LED+터치" | 함수 `receiveFrame()/processFrame()/sendFrame()/showLCD()` 로 나눔(**이 이름들은 자체 제작, 교재 아님**). B는 터치 시 `@TOUCH#n!` 푸시 |
| 7 | **과제 14주 그대로 + 인터럽트**: 게이트웨이 터치(HIGH→LOW)마다 숫자 전송, 엔드노드 LCD+RGB, 엔드노드 `reset` | 주소 1184/1183(전화번호로 수정), 평문 페이로드. 터치는 `attachInterrupt(FALLING)`. 선택: `USE_SLEEP true` → 무입력 IDLE_SEC 후 과제 15주식 타이머 수면 |

## 주의사항 (시험장)
- **1번 핀 충돌 해결**: `LORA_PROTOCOL.md` §5 표에는 RC522 RST=D0와 "LED 1개는 D0"가 함께 적혀 있음 → 이 코드는 **RC522 RST를 3V3에 직접 연결**하고(코드에서 `RST_PIN 255` = 미사용, 라이브러리가 소프트 리셋) D0를 LED로 사용. 온보드 LED(D4)는 LoRa TX라 송신 때마다 깜빡임(정상).
- 1번 UID 문자열: 교재는 `String(byte, HEX)`라 앞 0이 빠짐(0x0A → "A"). 이 코드는 2자리("0A")로 맞춤 → 교재 방식이 필요하면 B의 `UID_PAD_ZERO false`.
- **깊은 수면(4·5·7번)**: 잠든 동안 LoRa 수신 불가(A가 보낸 명령은 사라짐). 깨어나면 RAM이 지워지고 setup부터 다시 실행. `ESP.deepSleep` 단위는 µs.
  D0↔RST 점퍼는 **업로드한 후에** 연결, 다시 업로드할 때는 빼기. 4번은 D0가 깨우기용이라 DHT22는 D7.
- 5번 깨어난 이유(`DS/EXT/PWR`)는 참고용 — RST로 깨워도 `Deep-Sleep Wake`(5)로 나올 수 있음(survey CH15 주의). `ESP.getResetInfoPtr()`와 7번의 RTC 메모리(`ESP.rtcUserMemoryWrite/Read`)는 **교재에 없는 기능**.
- 4·5번: A의 ACK가 유실되면 B가 1회 재전송 → A에서 같은 값이 두 번 찍힐 수 있음(정상).
- 3번 B: DHT22는 D4(GPIO2) — (검수 수정) D0(GPIO16)는 코어 3.1.2에서 `pinMode(16, INPUT_PULLUP)`이 무시되어 DHT 라이브러리가 데이터선을 놓지 못함 → 항상 NaN. 그래서 DHT를 D4로, LED 명령은 D0 온보드 LED2(부논리)로 옮김. D8(PWM LED)은 부팅 시 LOW여야 하므로 LED는 저항 거쳐 GND로.
- 6번 B LED는 D0 → ON/OFF만 가능(PWM 불가). RGB는 `analogWriteRange(255)`.
- 7번 B RGB는 LoRa+LCD+RGB 배치(R=D7, G=D8, B=D3). 과제 14주의 NETWORK_ID "6,7,8"은 분반 값 — 두 보드 같게.
- 모든 ISR: `IRAM_ATTR` + `volatile`, ISR 안에서 Serial/LoRa/delay 금지(플래그만).

## 확인 필요 / 미검증
- 14개 모두 실제 보드 미검증. 특히 SoftwareSerial을 GPIO0/GPIO2(1번 B)에서 115200으로 쓰는 것, DHT22를 GPIO2(3번 B, 온보드 LED와 공유)에서 읽는 것은 실기 전 확인 권장.
