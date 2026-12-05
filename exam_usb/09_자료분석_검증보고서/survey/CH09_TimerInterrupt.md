# CH09 ESP8266 NodeMCU 타이머 인터럽트를 활용한 센서 제어 조사 보고서

## 0. 조사 대상
- **강의 PDF**: `[10주] 사물인터넷및실습_타이머인터럽트.pdf`, 총 33쪽, **p.1~33 전부 확인**(PDF를 페이지 이미지로 렌더링해 판독, `_text/[10주] ...txt`로 코드 기호 대조)
  - 표지 제목: "[MQTT 통신과 NodeMCU 타이머 인터럽트를 이용한 센서 제어] - NodeMCU 타이머 인터럽트 활용"
- **교재**: 제9장 "ESP8266 NodeMCU 타이머 인터럽트를 활용한 센서 제어"
  - 9.1 인터럽트 / 9.2 타이머 인터럽트 / 9.3 NodeMCU 타이머 인터럽트를 사용한 제어 실습(실험 9-1~9-6) / 9.4 MQTT 프로토콜을 사용하여 NodeMCU 타이머 인터럽트 제어 실습(실험 9-7)
  - 인쇄 쪽수 **233~259쪽** = PDF **p241~p267** (오프셋 +8 일치). 요청 범위 p268(교재 260쪽)은 **제10장 I2C 첫 쪽**이라 9장 범위 밖(확인만 함).
  - 교재 대조 텍스트(`_text/사물인터넷_기울기 보정.txt`)는 **0바이트(빈 파일)** → 교재 코드는 스캔 이미지로만 판독.
- **요청된 특별 확인 항목 결과 요약**
  - 교수님은 **Ticker 라이브러리(attach / attach_ms / detach)**와 **하드웨어 Timer1(timer1_attachInterrupt / timer1_enable / timer1_write / timer1_disable)** 두 가지를 모두 사용.
  - **`once()`/`once_ms()`, `os_timer_*`는 강의·교재 어디에도 나오지 않음.**
  - **DHT22는 9장에 나오지 않음.** 사용된 부품은 SEN0171 PIR, 일반 LED, 캐소드 공통형 3색 RGB LED, 220Ω 저항뿐.
  - LED 깜박임(실험 9-1), RGB 순차 점등(9-4, 9-5), PIR+10초 타이머(9-2, 9-3, 9-7), 스톱워치(9-6).

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **인터럽트**: 외부 장치(**하드웨어 인터럽트**)나 내부의 어떤 변화(**타이머 인터럽트**)에 의해 예외 상황이 발생하면 **프로그램 실행을 멈추고 그 변화에 대응하는 다른 프로그램을 처리**할 수 있도록 하는 것. (강의 p.3 빨간 글씨)
- **인터럽트 처리 과정**: 프로그램 실행 중 비동기적으로 인터럽트 발생 → 미리 지정된 위치로 분기 → **인터럽트 서비스 루틴(ISR)** 실행 → 끝나면 분기 전 위치로 복귀해 하던 작업을 계속함. (그림: 프로그램 → 프로그램 중단/ISR 이동 → 인터럽트 처리 → 프로그램 복귀)
- **타이머(timer)**: **일종의 시계**. 시간을 측정해 원하는 시간에 원하는 동작을 할 수 있게 해 줌. 모든 CPU(MCU)에 **타이머(/카운터)라는 하드웨어가 내장**되어 있음. 정확한 시간을 재는 핵심 소자는 **크리스탈(수정발진기)**. 크리스탈은 일정 주기의 클럭을 만들고, CPU가 이 클럭을 세어 시간을 잼. (예) 10Hz 크리스탈은 1초에 10번 진동하므로 10번을 세면 1초.
- **클럭 1개당 시간**: 아두이노 메가2560 = 16MHz → 1/16000000 = **0.0000000625초**, **ESP8266 NodeMCU = 80MHz → 1/80000000 = 0.0000000125초**.
- **타이머를 쓰는 이유**: `delay()`는 **차단(blocking) 함수**라서 정해진 시간 동안 다른 작업을 할 수 없음. 타이머는 별도의 카운터 로직이 동작하므로 **프로그램에 영향을 주지 않고** 원하는 시간에 원하는 동작을 할 수 있음. 예: `millis()`는 프로그램 시작 후 지난 시간을 **ms 단위로 반환**.
- **타이머 인터럽트**: 타이머로 인터럽트를 발생시키는 것. ESP8266은 하드웨어 인터럽트 외에 **80MHz 내부 클럭을 쓰는 타이머**로 원하는 시간에 ISR을 호출할 수 있음.
- **★ESP8266 하드웨어 타이머는 Timer0, Timer1 두 개. Timer0은 WiFi 기능이 사용하므로 사용자가 쓸 수 있는 것은 Timer1 하나뿐.** 충돌을 막으려면 3rd party 라이브러리인 **Ticker 라이브러리**를 쓰는 것이 좋고, Ticker는 타이머와 같은 기능을 함. (강의 p.6, p.10)
- **Ticker 대신 하드웨어 Timer1을 쓰면 정확한 타이밍을 얻고, 마이크로초(us) 단위 타이머 인터럽트가 가능.** (강의 p.10, 교재 p.238)
- **Ticker 설치**: 라이브러리 매니저에서 "Ticker" 검색 → 최신 버전 설치(캡처: *Ticker by Stefan Staub 4.4.0*, Arduino IDE 2.3.2).
- **Ticker 함수 원형** (객체 선언 예: `Ticker timer; // Ticker 객체 생성`)

  | 원형 | 기능 | 매개변수 | 반환 |
  |---|---|---|---|
  | `void timer.attach(long period, ISR);` | **초 단위**로 지정된 시간마다 ISR 호출 및 타이머 시작 | period: 초 단위 주기, ISR | void(없음) |
  | `void timer.attach_ms(long period, ISR);` | **ms 단위**로 지정된 시간마다 ISR 호출 및 타이머 시작 | period: ms 단위 주기, ISR | void |
  | `void timer.detach(void)` | **타이머 종료** | 없음 | void |

- **하드웨어 Timer1 함수 원형**

  | 원형 | 기능 | 매개변수 / 값 |
  |---|---|---|
  | `void timer1_attachInterrupt(ISR)` | 지정된 시간마다 ISR 호출(ISR 등록) | ISR |
  | `void timer1_enable(uint8_t divider, uint8_t int_type, uint8_t reload);` | **timer1을 초기화** | divider(분주기): `TIM_DIV1 = 0` //80MHz (1 tick = 1/80 us), `TIM_DIV16 = 1` //5MHz (1 tick = 1/5 us), `TIM_DIV256 = 3` //312.5Khz (1 tick = 3.2us) / int_type: `TIM_EDGE = 0`, `TIM_LEVEL = 1` / reload: `TIM_SINGLE = 0` (강의: 인터럽트 루틴에서 타이머를 다시 시작하려면 새 값을 써야 함, 교재: 한 번만 실행 후 정지), `TIM_LOOP = 1` (강의: 인터럽트 시 카운터는 동일한 값으로 다시 시작, 교재: 타이머가 자동으로 다시 시작) |
  | `void timer1_disable(void)` | **타이머 해제** | 없음 |
  | `void timer1_write(uint32_t ticks)` | **타이머 주기 값 설정 및 타이머 시작** | ticks: 타이머 주기 값 (**최대 틱 값 8388607**) |

  - 모두 반환값 void. `TIM_DIV256`이 **2가 아니라 3**인 점 주의(빈칸 문제 후보).
- **★틱 계산(교재 p.238 본문)**: "분주기를 사용하여 80MHz 클럭 속도를 늦출 수 있음. **16분주를 하면 5MHz**로 낮출 수 있고 **5000000개를 카운트하면 1초**가 됨." → `timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP); timer1_write(5000000);` = 1초 주기. 실험 9-6: `timer1_write(50000)` = **10ms**(5MHz 클럭을 50000개 카운트).
  - 공식: **ticks = 원하는 주기(초) × (80,000,000 / 분주비)**. (아래 표의 계산값 중 원문에 나온 것은 5,000,000=1s, 50,000=10ms 두 개뿐. 나머지는 조사자 계산)

  | 분주 | 클럭 | 1 tick | 최대 주기(8388607 ticks) | 예시 |
  |---|---|---|---|---|
  | TIM_DIV1 | 80MHz | 0.0125us | 약 0.105초 | 1ms = 80,000 |
  | TIM_DIV16 | 5MHz | 0.2us | **약 1.68초** | 1s = 5,000,000 / 0.5s = 2,500,000 / 100ms = 500,000 / 10ms = 50,000 / 1ms = 5,000 |
  | TIM_DIV256 | 312.5kHz | 3.2us | 약 26.8초 | 1s = 312,500 / 2s = 625,000 / 10s = 3,125,000 |

  - **DIV16으로는 2초 이상 주기 불가**(10,000,000 > 8,388,607) → 2초 주기는 DIV256(625,000) 또는 1초 ISR을 2번 세기.
- **ISR 형태**: 강의 `ICACHE_RAM_ATTR void ISR이름 () { [인터럽트 처리 프로그램] }` / 교재 `void IRAM_ATTR ISR이름 () { ... }`. 교재 설명: **IRAM_ATTR는 ESP8266에서 인터럽트 핸들러 함수의 실행 속도를 최적화하기 위해 IRAM(Instruction RAM)에 저장하는 속성**. 인터럽트 함수가 플래시 메모리가 아닌 IRAM(고속 실행 메모리)에 저장되어 더 빠르게 실행됨.
- **PIR 인터럽트 모드**: PIR은 움직임을 감지하면 출력 핀이 **LOW→HIGH**로 바뀌므로 하드웨어 인터럽트를 **RISING**(LOW에서 HIGH로 이동)에서 발생하도록 설정.

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH09-01 | Ticker 타이머를 이용한 LED 깜박임 제어 | 강의 [실습1] p.15~16 / 교재 실험 9-1 p.239~240 | LED, 220Ω | Ticker.h | LED → D5(GPIO14), 정논리 | `blinker.attach(2, changeState)`, `digitalWrite(ledPin, !digitalRead(ledPin))` | 전체 / `CH09-01_TickerLEDBlink_lec.txt`, `_book.txt` (서로 다름) | 불필요 | 주기 바꾸기, attach_ms, 여러 Ticker로 LED 여러 개 |
| CH09-02 | PIR(하드웨어 인터럽트) + Ticker 타이머로 LED 10초 켜기 | 강의 [실습2] p.17~18 / 교재 실험 9-2 p.240~242 | SEN0171 PIR, LED, 220Ω | Ticker.h | LED → D5(GPIO14), PIR 출력 → D4(GPIO2), PIR Vcc → 3V, GND 공통 | `attachInterrupt(..., RISING)`, `timer2.attach(1, printCounter)`, `timer2.detach()` | 전체 / `CH09-02_PIRTicker10s_lec.txt`, `_book.txt` (서로 다름) | 불필요 | 켜짐 시간 변경, 남은 시간 출력, 부저 추가 |
| CH09-03 | PIR + 하드웨어 타이머(Timer1)로 LED 10초 켜기 | 강의 [실습3] p.19~21 / 교재 실험 9-3 p.243~244 | SEN0171 PIR, LED, 220Ω | 없음(코어 내장 timer1_*) | CH09-02와 동일(그림 9.6) | `timer1_attachInterrupt`, `timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP)`, `timer1_write(5000000)`, `timer1_disable()` | 전체 / `CH09-03_PIRHWTimer1_lec.txt`, `_book.txt` (서로 다름, 교재판 컴파일 에러) | 불필요 | 틱 값 계산 응용, us 단위 주기 |
| CH09-04 | 3색 RGB LED 제어(Ticker 1초) | 교재 실험 9-4 p.245~247 (강의 없음) | 캐소드 공통형 3색 RGB LED, 220Ω×3 | Ticker.h | R → D1(GPIO5), G → D2(GPIO4), B → D3(GPIO0), COM → GND, 각 220Ω | `timer2.attach_ms(1000, colorChange)`, `switch` 색 표시 | 전체 / `CH09-04_RGBTicker1s_book.txt` | 불필요 | 색 순서 바꾸기, PWM 혼색(7장 결합) |
| CH09-05 | 3색 RGB LED 제어(Ticker 0.1초 주기, 10회 세서 1초) | 교재 실험 9-5 p.247~249 (강의 없음) | CH09-04와 동일 | Ticker.h | 그림 9.7(CH09-04와 동일) | `timer2.attach_ms(100, colorChange)`, `intCount==10` | 전체 / `CH09-05_RGBTicker100ms_book.txt` | 불필요 | ISR 안에서 횟수 세기 패턴 |
| CH09-06 | 스톱워치 만들기(하드웨어 타이머 10ms) | 교재 실험 9-6 p.249~251 (강의 없음) | NodeMCU만 | 없음(코어 내장) | 없음 | `timer1_write(50000)`, `Serial.readStringUntil('\n')`, `toInt()`, 플래그 패턴 | 전체 / `CH09-06_StopWatchHWTimer10ms_book.txt` | 불필요 | 타이머/카운트다운, LCD 표시(10장 결합) |
| CH09-07 | MQTT 통신을 통한 NodeMCU PIR 동작감지 센서 모니터링(Ticker 이용) | 강의 p.22~33 / 교재 실험 9-7 p.252~259 | SEN0171 PIR, LED, 220Ω, 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi.h, PubSubClient.h, Ticker.h | CH09-02와 동일 | `client.setServer(mqtt_server, 1883)`, `client.publish`, `timer2.attach/detach`, 플래그 3개 | 전체 / `CH09-07_MQTTPIRTicker_lec.txt`, `_book.txt` (서로 다름, 교재판 컴파일 에러) | **필요**(WiFi + test.mosquitto.org) | MQTT 대신 시리얼/LoRa로 상태 전송 |
| CH09-08 | (참고) IDE 캡처 속 코드 조각 | 강의 p.7 / 교재 그림 9.3 p.236 | - | - | - | `pirDurationEnd` 플래그 | 일부 / `CH09-08_IDEScreenshotFragment_lec.txt` | - | 8장 MQTT PIR 코드로 보임(실습 아님) |
| CH09-09 | (개념) delay() vs millis() | 강의 p.5 / 교재 그림 9.2 p.235 | - | - | - | `delay`, `millis` | 일부 / `CH09-09_DelayVsMillis_lec.txt` (교재는 delay(1000)만 다름, 헤더에 기록) | 불필요 | 논블로킹 패턴 |

## 3. 실습별 상세

### CH09-01 Ticker 타이머를 이용한 LED 깜박임 제어
- 요구사항: "LED를 **D5(GPIO14)**에 정논리로 동작하도록 연결", "**Ticker 타이머 인터럽트를 이용하여 2초 마다 LED를 깜박임(On-Off)**".
- 회로(강의 p.15, 그림 9.4): D5 → R 220Ω → LED → GND. 그림에 **온보드 LED(D4, 3.3V 쪽 연결, 부논리)**가 함께 그려져 있음(사용하지는 않음).
- 동작: `blinker.attach(2, changeState)`로 2초마다 ISR에서 `digitalWrite(ledPin, !(digitalRead(ledPin)))`로 반전 → 2초 켜짐/2초 꺼짐. `loop()`는 비어 있음.
- 시리얼 115200(설정만 하고 출력 없음).
- 강의↔교재 차이: 교재는 `void IRAM_ATTR changeState()`, 강의는 속성 없는 `void changeState()`. `ledPin= 14` 띄어쓰기만 다름.
- 주의: ESP8266 코어의 Ticker 콜백은 하드웨어 ISR이 아니라 SDK 소프트웨어 타이머 문맥에서 호출되므로 IRAM_ATTR이 없어도 동작함(조사자 지식, 실기 검증 권장).

### CH09-02 PIR + Ticker 타이머로 LED 10초 켜기
- 요구사항(강의 p.17 / 교재 p.240~241): "ESP8266 NodeMCU 디바이스는 연결된 PIR 센서를 이용하여 **하드웨어 인터럽트 방식으로 움직임을 감지**(출력 핀이 LOW에서 HIGH로 변화) → 하드웨어 인터럽트 모드를 **RISING**에서 발생하도록 설정", "**Ticker 타이머는 1초마다 인터럽트 발생하도록 설정**", "움직임을 감지한 후 **Ticker 타이머 인터럽트를 이용하여 10초 동안 LED를 켬**".
- 그림 9.5: PIR 동작감지 순간 출력 전압이 HIGH로 올라가고 일정 "HIGH 기간" 유지. RISING 에지에서 인터럽트.
- 회로(강의 p.17, 그림 9.6)

  | 부품 핀 | NodeMCU 라벨(GPIO) |
  |---|---|
  | LED(+) ← 220Ω | D5 (GPIO14) |
  | LED(−) | GND |
  | PIR 출력 | D4 (GPIO2) |
  | PIR Vcc | 3V |
  | PIR GND | GND |

- 동작: PIR RISING → `detectsMovement()`(ISR)에서 `motionDetect=true`, `timer2.attach(1, printCounter)`, `count=0`. 1초마다 `printCounter()`가 `count++` 후 "Counter : n" 출력, `count==timeSeconds(10)`이면 `timer2.detach()`, `motionDetect=false`. `loop()`는 `motionDetect`에 따라 LED HIGH/LOW. 10초 안에 다시 감지되면 count가 0으로 리셋되어 10초 연장.
- 시리얼 115200. 원문 캡처(p.18): `Counter : 3`~`6` → `MOTION DETECTED!!!` → `Counter : 1`~`10`.
- 강의↔교재 차이: 강의 `ICACHE_RAM_ATTR void detectsMovement()`, `boolean motionDetect`(volatile 아님), printCounter에 속성 없음, 주석 "저정하는"(오타)·"LED를 오프". 교재 `void IRAM_ATTR detectsMovement()`, `void IRAM_ATTR printCounter()`, `volatile boolean motionDetect`, 주석 "LED 끄기/켜기", `count++; // 타이머 카운터 증가`. 강의판 attachInterrupt 문장이 두 줄로 줄바꿈되어 있음(문법상 문제 없음).
- 의심점:
  - 강의판 ISR 출력 문자열은 `" 움직임 감지!!!"`인데 캡처는 `MOTION DETECTED!!!` → 캡처를 실습3에서 재사용한 것으로 보임.
  - GPIO 인터럽트 ISR 안에서 `Serial.println()`과 `timer2.attach()`를 호출 → ESP8266에서 권장되지 않음(ISR은 짧게, 플래그만 세우는 것이 정석). 수업 코드로는 동작함.
  - `printCounter`가 `detectsMovement`보다 뒤에 정의됨 → .ino 자동 프로토타입 덕분에 컴파일됨(.cpp로 옮기면 선언 필요).
  - **D4(GPIO2)는 부팅 스트래핑 핀**(부팅 시 HIGH여야 함) + 온보드 LED 연결 핀. 전원 인가 순간 PIR 출력이 HIGH면 문제 없지만, 부팅 실패 시 PIR 선을 잠시 빼고 업로드/리셋해 볼 것(조사자 주의사항).

### CH09-03 PIR + 하드웨어 타이머(Timer1)로 LED 10초 켜기
- 요구사항(강의 p.19 / 교재 p.243): "[실습 2]와 동일하나 이번에는 **Ticker 타이머 대신에 하드웨어 타이머를 이용**", "움직임을 감지한 후 하드웨어 타이머 인터럽트를 이용하여 10초 동안 LED를 켬". 회로는 그림 9.6 그대로.
- 동작: `setup()`에서 `timer1_attachInterrupt(printCounter)`로 ISR만 등록. PIR ISR에서 `timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP)` + `timer1_write(5000000)` → **5MHz × 5,000,000 = 1초** 반복. 10회 되면 `timer1_disable()`.
- `#include` 없음: timer1_* 함수와 TIM_* 상수는 ESP8266 Arduino 코어 내장.
- 시리얼 115200, 캡처(p.21)는 CH09-02와 같은 형태.
- 강의↔교재 차이: 교재 **`#define timeSeconds10`** (공백 누락 → `timeSeconds` 미정의로 **컴파일 에러**), `void IRAM_ATTR` 형식, `printCounter`에도 IRAM_ATTR, `volatile boolean motionDetect`, timer1_enable 주석 "16분주, 타이머 반복"(강의: "타이머1 초기화").
- 의심점:
  - 강의판 `printCounter()`는 **진짜 하드웨어 Timer1 ISR인데 IRAM 속성이 없음** → 플래시 접근과 겹치면 크래시 가능. 실습 스케치에서는 `IRAM_ATTR` 붙이는 것을 권장.
  - Timer1 ISR 안에서 `Serial.print` 사용 → ISR에서 시리얼 출력은 위험(출력 버퍼 내용에 따라 블로킹). 플래그 패턴(CH09-06, CH09-07 방식)이 안전.
  - `ICACHE_RAM_ATTR`는 ESP8266 코어 3.x에서 사용 중단 경고(deprecated). `IRAM_ATTR` 사용 권장.

### CH09-04 3색 RGB LED 제어 (Ticker 1초)
- 요구사항(교재 p.245): "3색 RGB LED로 **캐소드 공통형**을 사용하며 **꺼짐→빨간색→초록색→파란색→꺼짐→빨간색→…** 순서로 **1초 간격**으로 순차적으로 반복", "타이머 인터럽트를 사용하여 인터럽트 방식으로 프로그램", "Ticker 타이머를 사용하며 타이머의 발생 주기를 1초로 설정".
- 회로(그림 9.7)

  | RGB LED 핀 | 저항 | NodeMCU 라벨(GPIO) |
  |---|---|---|
  | R | 220Ω | D1 (GPIO5) |
  | G | 220Ω | D2 (GPIO4) |
  | B | 220Ω | D3 (GPIO0) |
  | COM(캐소드) | - | GND |

- 동작: `timer2.attach_ms(1000, colorChange)` → ISR에서 `colorSelect++`, 4가 되면 0. `loop()`에서 `RGBLED_Display(colorSelect)`가 `switch`로 0:끄기, 1:빨강, 2:초록, 3:파랑 출력(digitalWrite만 사용, PWM 아님).
- 스케치명: `ESP8266_Ticker_RGBLEDCtrl_1secTimer`(인쇄 글꼴상 "Isec"처럼 보임).
- 시리얼 출력 없음. 강의 PDF에는 이 실습 없음.
- 주의: 주석 "4의 배수이면 초기화"는 실제로는 `==4`일 때만 초기화(동작상 문제 없음). D3(GPIO0)도 부팅 스트래핑 핀(LOW면 플래시 모드) — 캐소드 공통 LED+220Ω은 대체로 부팅에 지장 없지만 업로드/부팅 이상 시 확인(조사자 주의사항).

### CH09-05 3색 RGB LED 제어하기 (Ticker 0.1초 주기)
- 요구사항(교재 p.247): "[실험 9-4]와 동일하나 이번에는 타이머의 **발생 주기를 0.1초로 설정**", 색은 여전히 1초 간격으로 순환.
- 동작: `timer2.attach_ms(100, colorChange)` → ISR이 `intCount++`, `intCount == 10`(1초)일 때만 `colorSelect` 증가 후 `intCount=0`. ISR 안에서 횟수를 세어 긴 주기를 만드는 패턴.
- 스케치명: `ESP8266_Ticker_RGBLEDCtrl_100msTimer`. 회로·loop·RGBLED_Display는 9-4와 동일.

### CH09-06 스톱워치 만들기 (하드웨어 타이머 이용)
- 요구사항(교재 p.249): "하드웨어 타이머를 이용하여 스톱워치 구현", "스톱워치 시간(**분 값**)을 시리얼 모니터로부터 입력", "시리얼 모니터에서 **줄바꿈 옵션을 "새줄"**로, 통신속도를 **115200**으로 설정", "**폴링방식**으로 수신 버퍼를 체크하고 수신 데이터를 읽어 그 시간까지 스톱워치 동작", "하드웨어 타이머의 인터럽트 주기를 **0.01초(10ms)**로 설정", "시리얼 모니터에 스톱워치 시간 표시 형식: **(분:초.100분의1 => 00:00.00)**".
- 동작: setup에서 `timer1_attachInterrupt(timerISR)` → `timer1_enable(TIM_DIV16, TIM_EDGE, TIM_LOOP)` → `timer1_write(50000)` → **곧바로 `timer1_disable()`**(정지 상태로 대기). 분 값을 입력받으면 `timer1_enable(...)`만 다시 호출하고 `countMS=0`. ISR은 `countMS++`, `timerFlag=true`만 함(**플래그 패턴**). loop에서 `countMS%100`(1/100초), `countMS/100`→초, `%60`→초, `/60`→분 계산 후 `countMS==> mm:ss.cc` 형식으로 출력, `minutes == inputMinute`이면 `timer1_disable()`.
- 입력 예시(조사자 예): 시리얼에 `1` 입력 → ` 수신 문자열 :1` 출력 후 `1==> 00:00.01`, `2==> 00:00.02` … 형태로 출력되다 `01:00.00`에서 정지. (원문에 출력 캡처 없음)
- 스케치명: `ESP8266_StopWatch_HWTimer_10msTimer`.
- 의심점:
  - 재시작 시 `timer1_write()`를 다시 호출하지 않고 `timer1_enable()`만 호출 → 이전에 써 둔 50000(자동 재적재 값)에 의존. 코어 구현상 동작할 것으로 보이나 **첫 주기 정확도는 실기 확인 필요**.
  - 10ms마다 시리얼에 한 줄씩 출력 → 115200bps에서 줄당 약 20자 ≈ 1.7ms라 감당 가능하지만 출력량이 많음.
  - `0`을 입력하면 첫 tick에 바로 정지. 분이 같아지는 순간 멈추므로 표시 마지막 값은 `mm:00.00`.
  - 인쇄본의 `‘\n’`, `“ ”` 굽은 따옴표는 그대로 입력하면 컴파일 에러 → 직선 따옴표로 바꿔 전사함.

### CH09-07 MQTT 통신을 통한 NodeMCU PIR 동작감지 센서 모니터링 (Ticker 이용)
- 요구사항(강의 p.23 / 교재 p.252): "ESP8266 NodeMCU 디바이스에 연결된 PIR 움직임 감지 센서의 출력을 **하드웨어 인터럽트 방식**을 사용하여 움직임을 감지하고, MQTT 프로토콜을 사용하여 **PIR 센서의 상태(움직임 감지) 및 LED 상태(Ticker 타이머를 이용하여 1초 간격으로 10초 동안 LED 켬)**를 대시보드에서 모니터링". 하드웨어는 [실습 2](그림 9.6) 그대로.
- MQTT 네트워크: 브로커 **"test.mosquitto.org"**(또는 "mqtt-dashboard.com"), 포트 **1883**, 클라이언트 = NodeMCU + 대시보드 앱.
- MQTT 동작(강의 p.24 / 교재 p.252~253, 그림 9.8):
  - NodeMCU는 두 토픽을 **발행**만 하고, 대시보드는 두 토픽을 **구독**(NodeMCU 쪽 구독/콜백 없음).
  - 움직임 감지 시: 시리얼에 메시지, 토픽 **"nodeMCU/pirState"**에 "움직임이 감지되었습니다."(코드 실제 문자열은 "**움직임이 감지되었읍니다.**") 발행, **"nodeMCU/ledState"**에 1~10 카운트 값 발행.
  - 10초 도달 시: "nodeMCU/pirState"에 "10초가 지나 LED를 끕니다!!!"(설명문) — 코드 실제 발행 문자열은 **"10초가 지나 LED를 끕니다."**, "nodeMCU/ledState"에 **0** 발행.
- 코드 구조(★ISR↔loop 플래그 패턴):
  - ISR(`detectsMovement`, `printCounter`)은 **플래그(`motionDetection`, `timerProgress`, `timerEnd`)와 count만 바꿈**.
  - `loop()`에서 플래그를 보고 시리얼 출력·LED 제어·`publishMessage()` 실행 후 플래그를 false로 되돌림 → **네트워크(publish)는 ISR이 아니라 loop에서**.
  - `publishMessage(String state, String message)`: `message.toCharArray(publishPayload, message.length()+1)` 후 state가 "pirState"/"ledState"냐에 따라 해당 토픽으로 `client.publish`.
  - `reconnect()`: 클라이언트 ID `"ESP8266Client-" + String(random(0xffff), HEX)`, 실패 시 `client.state()` 출력 후 5초 대기.
- 시리얼 115200. 예상 출력: `Connecting to ...`, `WiFi connected to ...`, `IP address: ...`, `Attempting MQTT connection...test.mosquitto.org`, `connected totest.mosquitto.org`(공백 없음), `MOTION DETECTED!!!`, `Publish message: 움직임이 감지되었읍니다.`, `Publish message: 1`, `Counter : 1`, `Publish message: 1` …, `10초가 지나 LED를 끕니다 !!!`, `Publish message: 10초가 지나 LED를 끕니다.`, `Publish message: 0`.
  - 주의: 감지 직후 ledState "1"을 보내고, 1초 뒤 Counter 1에서 다시 "1"을 보냄(1이 두 번 발행됨).
- MQTT Dashboard 앱 설정(강의 p.30~33 / 교재 p.258~259)

  | 위젯 | Name | MQTT connection | Subscribe topic | 기타 |
  |---|---|---|---|---|
  | Text | PIR상태 | mosquitto.org (MQTT enable) | nodeMCU/pirState | Font size 20, (캡처: Color #6a1b9a, Bold), Show unit disable |
  | Gauge | LED상태_10초 | mosquitto.org (MQTT enable) | nodeMCU/ledState | Min 0, Max 10, Min Step 1, (캡처: Default 0), Type Half top, Fill color 붉은색(캡처 #b71c1c, 배경 #C2E9F7, Width 8), Text Font size 20 (캡처 #2b2b2b, Normal), Show unit disable |

  - 대시보드 화면 제목 "PIR센서 제어", 캡처 예: "움직임이 감지되었습니다." / 게이지 2.
- 강의↔교재 차이: 교재 플래그 3개 `volatile`, ISR `void IRAM_ATTR`(printCounter 포함), **`#define timeSeconds10`(컴파일 에러)**, `"WiFiconnected to "`(공백 누락), `//AP에 의해`(강의 `//DHCP에 의해`), 주석 다수 다름, `=` 앞 공백 없는 스타일. 동작 로직은 동일.
- 의심점:
  - 강의판 플래그가 `volatile`이 아님(ISR과 loop가 공유) → 교재처럼 `volatile` 권장.
  - `publishPayload[50]`: 한글은 UTF-8로 글자당 3바이트. "10초가 지나 LED를 끕니다."는 약 32바이트라 50 안쪽이지만 더 긴 한글 메시지를 넣으면 넘칠 수 있음.
  - 시험장에서는 MQTT 실제 통신 불가 → WiFi 연결 `while` 루프에서 멈춤. 시험용으로는 WiFi/MQTT 부분을 빼고 시리얼(또는 LoRa) 출력으로 바꾼 변형이 필요.
  - `"움직임이 감지되었읍니다."`는 맞춤법상 "습니다"가 맞지만 원문이 "읍니다"임(강의·교재·캡처 모두).

### CH09-08 (참고) IDE 캡처 속 코드 조각
- 강의 p.7 / 교재 그림 9.3: 라이브러리 매니저에 "Ticker by Stefan Staub 4.4.0 설치됨", Arduino IDE 2.3.2, 보드 "NodeMCU 1.0 (ESP-12E Module)", COM10, 115200 baud, "Both NL & CR".
- 스케치 `nodeMCU_mqtt_PIR_Interrupt.ino` 114~127행이 보임: `pirDurationEnd` 플래그, "End Duration!!!", "PIR 하이 기간이 종료되었습니다." → **8장(하드웨어 인터럽트) MQTT PIR 실습 코드**로 보임. 9장 실습 아님.
- ★주의(조사자 분석, 실기 검증 필요): "Ticker by Stefan Staub"은 범용 Arduino용 별도 라이브러리로 API가 다름(`attach()` 없음). 9장 코드의 `attach/attach_ms/detach`는 **ESP8266 Arduino 코어에 내장된 Ticker 라이브러리** API임. 보드가 ESP8266이면 아키텍처가 일치하는 코어 내장 Ticker가 우선 선택되는 것이 일반적이므로, **시험장 PC에 Ticker 라이브러리를 따로 설치하지 않아도 ESP8266 코어만 있으면 컴파일될 가능성이 높음**. 반대로 Stefan Staub 버전이 잡히면 컴파일 에러가 나므로, 에러 메시지에 "Multiple libraries were found for Ticker.h"가 나오면 어느 것이 쓰였는지 확인.

### CH09-09 (개념) delay() vs millis()
- 강의 p.5: (a) `delay(2000); // 2초 동안 정지` — "delay() 함수는 차단 함수로 정해진 시간 동안 다른 작업을 수행 할 수 없고 정해진 시간동안 기다려야 함". (b) `[타이머 이용] if(millis()-time>2000) {...time=millis(); ...}` — "millis() 함수를 사용하면 이 함수를 호출할 때 마다 프로그램이 처음 시작된 이후 경과 한 시간을 밀리 초 단위로 반환".
- 교재 그림 9.2: (a) `delay(1000);`(강의는 2000), (b) 동일.

## 4. 과제/연습문제/도전과제
- 강의 PDF 33쪽과 교재 9장(pp.233~259) 전체에서 **"과제", "연습문제", "도전과제", "실습 과제"로 표시된 항목은 없음.**
- 교재는 실험 9-1~9-7로 구성되며, 강의 PDF에 없는 교재 전용 실험은 **9-4, 9-5(RGB LED), 9-6(스톱워치)**. 수업에서 따로 과제로 내지는 않았으나 시험 변형 문제 소재로 쓰일 수 있음.

## 5. 시험 대비 메모
- **필기 빈칸 후보**: "Timer0은 WiFi 기능에 사용, 사용 가능한 것은 **Timer1** 하나뿐", "충돌 방지를 위해 **Ticker** 라이브러리", "Timer1은 **마이크로초(us)** 단위", "80MHz 1클럭 = **0.0000000125초**", "**16분주 → 5MHz, 5000000개 카운트 = 1초**", TIM_DIV1=0/TIM_DIV16=1/**TIM_DIV256=3**, TIM_EDGE=0/TIM_LEVEL=1, TIM_SINGLE=0/TIM_LOOP=1, timer1_write **최대 8388607**, `attach`=**초**, `attach_ms`=**ms**, `detach`=**타이머 종료**, `timer1_disable`=**타이머 해제**, `timer1_enable`=**timer1 초기화**, `timer1_write`=**주기 값 설정 및 타이머 시작**, PIR은 **RISING**, IRAM_ATTR = **IRAM(Instruction RAM)에 저장해 빠르게 실행**, delay()는 **차단 함수**, millis()는 **ms 단위 경과 시간 반환**.
- **계산 문제 대비**: ticks = 주기(s) × 80MHz/분주비. DIV16에서 1s=5,000,000, 10ms=50,000, 100ms=500,000, 0.5s=2,500,000. DIV16 최대 약 1.68초 → 2초 이상은 DIV256(1s=312,500, 2s=625,000) 또는 ISR 안에서 횟수 세기(9-5 방식).
- **실기 핵심 패턴**: (1) Ticker 주기 실행, (2) 하드웨어 인터럽트에서 타이머 시작 → N초 뒤 정지(9-2/9-3), (3) ISR은 플래그만 세우고 loop에서 처리(9-6, 9-7), (4) ISR 안에서 횟수 세어 긴 주기 만들기(9-5).
- **LoRa 결합 가능성**: CH09-07의 "MQTT publish" 자리를 LoRa 송신으로 바꾸면 됨 — 송신 노드: PIR 감지 시 `"PIR:1"`, 1초마다 카운트, 10초 후 `"PIR:0"` 송신 / 수신 노드: 수신 값으로 LED 또는 RGB 표시. Ticker로 주기적 센서 송신(예: 2초마다 LoRa 패킷)도 응용 가능. ★LoRa 모듈이 SPI 핀(D5~D8)을 쓰면 **D5(GPIO14) LED 핀과 충돌**하므로 LED 핀 변경 필요(13장 핀 배정과 대조할 것).
- **다른 장과 결합**: 8장 하드웨어 인터럽트(attachInterrupt, PIR), 7장 PWM(RGB 혼색), 10장 I2C LCD(스톱워치 표시), 6장 아날로그 입력(Ticker로 주기 샘플링).
- **ESP8266 주의**: GPIO 인터럽트·Timer1 ISR에는 `IRAM_ATTR`(구버전 `ICACHE_RAM_ATTR`) 필수, ISR 안에서 Serial/delay/네트워크 호출 피하기, ISR과 공유 변수는 `volatile`. Timer1은 하나뿐이고 `analogWrite`(PWM)와 `tone()`도 내부적으로 Timer1을 쓸 수 있어(코어 버전에 따라 다름) 동시 사용 시 충돌 가능(조사자 지식, 실기 검증 권장).

## 6. 미확인 목록
- 교재 대조 텍스트 파일(`_text/사물인터넷_기울기 보정.txt`)이 0바이트라 **교재 코드는 이미지 판독만으로 전사**함(문자 대조 불가). 스캔 상태가 좋아 판독 불가 문자는 없음.
- 교재 페이지 경계의 빈 줄 여부(실험 9-2 p.241→242, 9-4 p.246→247, 9-7 p.254→255)는 판단 불가 — 코드 동작과 무관.
- 교재 실험 9-7 ssid/password 자리표시자 별표(*) 개수는 인쇄가 뭉개져 정확히 셀 수 없음.
- 교재 스케치명의 "1" / "I" 글꼴 구분(1secTimer, 100msTimer, 10msTimer로 판단).
- 강의 p.7 IDE 캡처 127행은 화면 하단에서 잘려 일부만 판독.
- 판독 자체가 불가능했던 페이지: **없음** (강의 33/33쪽, 교재 PDF p241~p268 28/28쪽 확인).
