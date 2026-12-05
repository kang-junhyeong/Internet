# SET05 정답 해설

> [자체] 모의시험 정답(자체 작성). 모든 스케치: 컴파일 성공(esp8266 3.1.2) / **실제 하드웨어 검증 필요**.

| 문제 | 스케치 폴더 | 보드 |
|---|---|---|
| 1 | `S05_P1_A_Gateway` | A 501 (모니터링 + 경보 LED) |
| 1 | `S05_P1_B_EndNode` | B 502 (DHT22 + 가변저항) |
| 2 | `S05_P2_DeepSleepPotLog` | 보드 1개 |

## 1. 배선표

### A (501)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| 경보 LED (+) → 220Ω / (−) | D7 / GND |

### B (502)
| 부품 핀 | NodeMCU |
|---|---|
| RYLR896 VDD / GND / TXD / RXD | 3V3 / GND / D6 / D5 |
| DHT22 VCC / DATA / GND | 3V3 / D7 / GND |
| 가변저항 가운데 / 양끝 | A0 / 3V3, GND |

### 문제 2
| 부품 핀 | NodeMCU |
|---|---|
| 가변저항 가운데 / 양끝 | A0 / 3V3, GND |
| LED (+) → 220Ω / (−) | D5 / GND |
| 점퍼선 | D0 ↔ RST (**업로드가 끝난 뒤** 연결) |

## 2. 예상 모니터 화면

### 문제 1
```
[A 모니터]                                         [B 모니터]
LoRa Ready !!                                      LoRa Ready !!
[A] 명령: PERIOD n / STOP / ...                    [B] 5초마다 전송 시작
[#1] T=24.5C H=40.1% POT=512 (RSSI -40)            [송신] SEQ=1,T=24.5,H=40.1,POT=512
[#2] T=24.5C H=40.1% POT=812 (RSSI -41)            [송신] SEQ=2,T=24.5,H=40.1,POT=812
ALARM ON (POT 812 >= 700)          ← D7 LED ON
[#3] T=24.6C H=40.0% POT=300 (RSSI -40)            [송신] SEQ=3,...
ALARM OFF
PERIOD 10
[송신] SET PERIOD=10                               [수신] SET PERIOD=10 (RSSI -40)
                                                   주기 = 10초
[수신] ACK PERIOD=10 → 주기 변경 확인: 10초         [송신] ACK PERIOD=10
STOP
[송신] STOP                                        [수신] STOP (RSSI -40)
                                                   전송 정지
[수신] ACK STOP                                    [송신] ACK STOP
NOW
[송신] NOW                                         [송신] SEQ=4,T=24.6,H=40.0,POT=300
[#4] T=24.6C H=40.0% POT=300 (RSSI -40)
START
...                                                전송 시작 → [송신] ACK START
POTTH 900
POT 임계값 = 900
(B 전원 끔, 10초 주기 → 32초 후)
LINK LOST
```

### 문제 2 (D0–RST 연결 후)
```
==== BOOT #1 ====
리셋 원인: External System          (첫 실행은 전원 인가/리셋)
POT=512 (50%) 변화=(첫 측정)
3초 동안 입력 대기 (s=깨어있기, c=횟수초기화)
20초 동안 깊은 수면
(20초 후, 깨어날 때 깨진 글자 몇 개는 정상 — 부트로더 74880bps 출력)
==== BOOT #2 ====
리셋 원인: Deep-Sleep Wake
POT=545 (53%) 변화=+33
3초 동안 입력 대기 (s=깨어있기, c=횟수초기화)
s
깨어 있음 모드 — g 입력 시 수면
POT=545 (53%)
POT=600 (58%)
g
20초 동안 깊은 수면
```
※ 첫 실행의 리셋 원인 문자열은 보드/전원 방식에 따라 `Power On` 또는 `External System` 등으로 다를 수 있음.

## 3. 자주 하는 실수
1. 메시지 파싱에서 `indexOf("T=")` → `POT=` 안의 `T=`가 먼저 걸릴 수 있음. 앞에 콤마를 붙여 `",T="` 로 찾기.
2. 경보 출력을 매 수신마다 반복 → "상태가 바뀔 때 한 번" 요구 위반. 이전 상태 변수(`alarmOn`)와 비교.
3. B가 `delay(5000)` 으로 주기를 만들면 그동안 A 명령을 못 받음 → `millis()` 사용.
4. 주기 변경 후 `lastTime` 갱신을 안 하면 첫 전송 간격이 어긋남(치명적이진 않음).
5. LoRa는 반이중 — A 명령과 B 주기 전송이 같은 순간이면 충돌로 명령이 사라질 수 있음 → ACK가 안 오면 다시 입력.
6. DHT22 읽기(약 250ms) 중에는 SoftwareSerial 수신이 흔들릴 수 있음. 명령이 가끔 안 먹으면 재입력.
7. 문제 2: D0–RST를 연결한 채 업로드 → 업로드 실패. 업로드 후 연결.
8. 문제 2: 부팅 횟수를 일반 전역변수에 저장 → 깨어날 때마다 1. **RTC 메모리**(`ESP.rtcUserMemoryRead/Write`) 사용.
9. 문제 2: `ESP.deepSleep(20)` 처럼 초 단위로 쓰면 20µs → 곧바로 재부팅. 단위는 **마이크로초**(20e6).
10. 문제 2: 수면 직전 `delay(100)` 없으면 마지막 출력이 잘림.
