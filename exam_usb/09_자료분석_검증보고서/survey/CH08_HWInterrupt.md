# CH08 ESP8266 NodeMCU 하드웨어 인터럽트를 활용한 센서 제어 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[9주] 사물인터넷및실습_하드웨어인터럽트.pdf`, 총 31쪽, **p.1~31 전부 확인** (Read 도구의 PDF 렌더링이 안 돼서(pdftoppm 없음) scratchpad의 `render_pdf.ps1`로 쪽마다 PNG를 만들어 이미지로 확인했고, `_text/[9주] ...txt`와 코드 기호를 대조함)
  - 구성: p.1 표지 / p.2 "하드웨어 인터럽트" 간지 / p.3~11 개념 / p.12 간지 "NodeMCU 하드웨어 인터럽트를 이용한 센서 제어" / p.13~20 실습 1~3 / p.21 간지 "MQTT 통신을 통한 NodeMCU PIR 동작감지 센서 모니터링" / p.22~31 MQTT 실습과 대시보드
- 교재: 제8장 "ESP8266 NodeMCU 하드웨어 인터럽트를 활용한 센서 제어"
  - 8.1 인터럽트 / 8.2 하드웨어 인터럽트(또는 외부 인터럽트) / 8.3 NodeMCU 하드웨어 인터럽트를 사용한 제어 실습(실험 8-1~8-4) / 8.4 MQTT 프로토콜을 사용하여 NodeMCU 하드웨어 인터럽트 제어 실습(실험 8-5)
  - 인쇄 쪽수 **211~232쪽 = PDF p219~p240** (오프셋 +8 맞음). 지시된 범위는 p220~p240이었지만 장 표지와 부품표가 p219(211쪽)에 있어서 함께 확인함. p241(233쪽)이 제9장 표지라서 8장은 p240에서 끝남.
  - 교재 텍스트 파일(`_text/사물인터넷_기울기 보정.txt`)은 486바이트로 사실상 비어 있어 대조하지 못함 → 교재 코드는 스캔 이미지로만 전사함

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **외부 입력 변화를 감지하는 두 가지 프로그램 방식**: ① **폴링(polling)** ② **인터럽트(interrupt)**
  - 비유(강의 p.3 / 교재 p.212): 폴링은 음식점 주인이 정기적으로(TV를 보며 수시로) 문을 쳐다보며 손님이 왔는지 확인하는 것. 인터럽트는 문에 종을 달아 두고 종이 울리면 확인하는 것.
  - 폴링: `digitalRead()`·`analogRead()`로 입력 값을 **정기적으로 읽어** 변화를 감지하고 처리
- **인터럽트 정의**(강의 p.5 빨간 글씨): MCU가 프로그램을 실행하는 중에 **외부 장치(하드웨어 인터럽트)나 내부의 어떤 변화(타이머 인터럽트)에 의해 예외 상황이 발생**하면 **프로그램 실행을 정지하고 변화에 대응하는 다른 프로그램을 처리**하게 하는 것. 즉 인터럽트를 쓰면 **핀 값을 계속 확인할 필요가 없음**.
- **처리 과정**(강의 p.6 / 교재 p.214 그림 8.4): 프로그램 실행 중에 비동기적으로 인터럽트 발생 → 미리 정한 위치로 분기 → **인터럽트 서비스 루틴(ISR: Interrupt Service Routine)** 실행 → 끝나면 분기하기 전 위치로 **복귀**해 작업을 계속함 (그림 용어: 프로그램 중단·ISR 이동 → 인터럽트 처리 → 프로그램 복귀)
- **ISR 규칙**(강의 p.7 빨간·파란 글씨, 교재 p.216):
  1. ISR 안에서는 **delay() 함수가 작동하지 않음**
  2. ISR은 **매개변수를 가질 수 없고 반환값도 없음** (교재: "대부분 다른 기능이 없고 제한된 기능을 가지는 특별한 종류")
  3. ISR은 **가능한 한 짧고 빠르게 처리**해야 함
  4. ISR에서 값이 바뀌는 변수는 **반드시 volatile 형식으로 선언** (교재: "컴파일러에게 이를 알려주기 위해")
- **인터럽트의 종류**(강의 p.8 표 / 교재 p.214~215)

  | 종류 | 설명 |
  |---|---|
  | 외부 인터럽트(또는 하드웨어 인터럽트) | **MCU 핀으로 입력되는 외부 신호**에 의해 발생 (예: 외부 스위치 동작) |
  | 타이머 인터럽트 | **MCU 내부에 시간을 설정**해 정해진 시간마다 주기적으로 발생 (→ 9장) |
  | UART 인터럽트 | **시리얼 통신인 UART 통신**에서 외부에서 입력된 데이터가 **UART 수신 버퍼에 채워지면** 발생 |
- **하드웨어 인터럽트**(강의 p.9 밑줄 / 교재 p.215): **특정 I/O 핀의 입력 상태 변화**를 감지해 인터럽트를 발생시키는 것, 즉 **외부 입력에 의해 인터럽트가 발생**하는 것이라서 외부 인터럽트라고도 함. NodeMCU는 **D1~D8의 8개** 핀을 지원함.
- **사용할 수 있는 핀 표**(강의 p.9 / 교재 표 8.1 p.215, 장 표지 그림 8.1 p.211)

  | 보드 라벨 | D0 | D1 | D2 | D3 | D4 | D5 | D6 | D7 | D8 |
  |---|---|---|---|---|---|---|---|---|---|
  | GPIO | **GPIO16** | GPIO5 | GPIO4 | GPIO0 | GPIO2 | GPIO14 | GPIO12 | GPIO13 | GPIO15 |
  | 입력(Input) | **인터럽트 불가** | O | O | O | O | O | O | O | O |
- **함수 원형**(강의 p.10~11 / 교재 p.216~217). 표 제목은 원문이 `attachinterrupt` / `detachinterrupt`(소문자 i)이고 코드에서는 `attachInterrupt`를 씀
  - `void attachInterrupt(digitalPinToInterrupt(pin), ISR, mode)`: 하드웨어 인터럽트 설정 함수이고 리턴 값은 void
    - pin: 사용할 GPIO 핀 번호 (강의 초록 밑줄: **GPIO16을 제외한 모든 GPIO에서 인터럽트를 지원**)
    - ISR: 인터럽트가 발생하면 호출되는 ISR 함수
    - mode: 인터럽트 발생 모드 정의. **LOW**: 해당 핀이 Low level / **CHANGE**: 값이 변할 때(LOW to HIGH, HIGH to LOW) / **RISING**: 상승에지(LOW to HIGH) / **FALLING**: 하강에지(HIGH to LOW). 원문 표에 **HIGH 모드는 없음** (4개뿐)
    - 교재: "3개의 인자를 가지며 첫 번째 인자는 사용할 GPIO 핀 번호, 두 번째는 분기될 ISR, 세 번째는 인터럽트 발생 모드"
  - `void detachInterrupt(digitalPinToInterrupt(pin))`: 지정된 인터럽트를 해제하고 리턴 값은 void
  - (교재에만 있음) `void interrupts()`: 전체 인터럽트를 활성화하는 함수. noInterrupts()로 비활성화한 인터럽트를 다시 활성화함. 매개변수와 리턴은 void
  - (교재에만 있음) `void noInterrupts()`: 전체 인터럽트를 비활성화하는 함수
- **ISR 형태** (강의와 교재가 다름)
  - 강의 p.10: `ICACHE_RAM_ATTR void ISR이름 () { [인터럽트 처리 프로그램] }`
  - 교재 p.216~217: `void IRAM_ATTR ISR이름 () { ... }`. 설명: "IRAM_ATTR은 ESP8266에서 인터럽트 핸들러 함수의 실행 속도를 최적화하기 위해 **IRAM(Instruction RAM)**에 저장하는 속성(Attribute)", "인터럽트 함수가 **플래시 메모리가 아닌 IRAM(고속 실행 메모리)**에 저장되어 보다 빠르게 실행될 수 있도록 함"
- **디바운싱**: 강의와 교재 어디에도 **디바운싱 코드는 없음**(millis 기반 포함). 터치스위치 FALLING ISR(실험 8-4)도 디바운스 없이 횟수만 셈.
- **인터럽트 횟수 세기**: 실험 8-4의 `volatile int touchInputNum` → ISR에서 `touchInputNum++`를 하고 4가 되면 0으로 초기화
- **PIR 동작 원리**(강의 p.14·18 / 교재 그림 8.5·8.7): 움직임을 감지하면 출력 핀이 LOW→HIGH로 바뀌고, **출력 지연 시간(HIGH 기간)**이 지나면 HIGH→LOW로 돌아옴
- **자석스위치**(강의 p.4~5 / 교재 그림 8.2~8.3): 붙어 있으면 ON이 되어 LOW, 떨어져 있으면 OFF가 되어 HIGH(3V-220Ω 풀업, D5(GPIO14)). 개념 설명에만 쓰이고 완성된 실습 코드는 없음.
- **터치스위치**(교재 그림 8.9): 터치가 없으면 HIGH, 있으면 LOW → **FALLING** 모드

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH08-00 | ISR 형태·함수 원형(문법) | 강의 p.10~11 / 교재 216~217쪽 | - | - | - | attachInterrupt, detachInterrupt, interrupts, noInterrupts | 일부(템플릿) `CH08-00_ISRForm_lec.txt`, `CH08-00_ISRForm_book.txt` | X | 모든 인터럽트 스케치의 뼈대 |
| CH08-01 | 자석스위치 문 열림/닫힘(폴링 방식 예) | 강의 p.4 / 교재 212쪽 그림 8.2 | 자석스위치, 220Ω, (교재: LED) | - | 자석스위치 → D5(GPIO14), 3V-220Ω 풀업, GND | digitalRead | 일부(loop만) `CH08-01_DoorPolling_lec.txt`, `CH08-01_DoorPolling_book.txt` | X | 문 열림 감지 |
| CH08-02 | 자석스위치(인터럽트 방식 개념) | 강의 p.5 / 교재 213쪽 그림 8.3 | 자석스위치, 220Ω | - | 위와 같음 | ISR doorChange(본문 생략) | 일부(개념도) `CH08-02_DoorInterrupt_lec.txt`, `CH08-02_DoorInterrupt_book.txt` | X | 자석스위치 + CHANGE 인터럽트로 응용 |
| CH08-03 | [실습 1]/[실험 8-1] PIR 움직임 감지 문자 출력(폴링) | 강의 p.13~15 / 교재 218~219쪽 (ESP8266_PIR_Polling) | NodeMCU, Micro 5pin USB, **SEN0171 PIR 동작감지 센서** | - | PIR 출력 → D4(GPIO2), Vcc → 3V, GND → GND | digitalRead, 에지 검출(last/current) | 전체 `CH08-03_PIRPolling_lec.txt`, `CH08-03_PIRPolling_book.txt`(공백만 다름) | X | 폴링으로 에지 검출 |
| CH08-04 | [실습 2]/[실험 8-2] PIR 움직임 감지 문자 출력(인터럽트, RISING) | 강의 p.16~17 / 교재 219~220쪽 (ESP8266_PIR_ExtINT) | SEN0171 PIR | - | 위와 같음 | attachInterrupt(..., RISING), ICACHE_RAM_ATTR / IRAM_ATTR | 전체 `CH08-04_PIRExtINT_lec.txt`, `CH08-04_PIRExtINT_book.txt` | X | 침입 감지 |
| CH08-05 | [실습 3]/[실험 8-3] PIR 감지 문자 출력 + HIGH 동안 LED 켜기(CHANGE) | 강의 p.18~20 / 교재 220~222쪽 | SEN0171 PIR, LED, 220Ω | - | PIR 출력 → D4(GPIO2), LED: D5(GPIO14) → 220Ω → LED → GND | attachInterrupt(..., CHANGE), ISR 안에서 digitalRead로 RISING/FALLING 구분 | 전체 `CH08-05_PIRChangeLED_lec.txt`, `CH08-05_PIRChangeLED_book.txt` | X | 감지 지속시간 동안 출력 |
| CH08-06 | [실험 8-4] 터치스위치로 3색 RGB LED 순차 켜기(FALLING) | 교재 223~225쪽 (**교재 전용**, 강의 없음) | 터치스위치 **IM120710023**, **캐소드 공통형** 3색 RGB LED, 220Ω ×3 | - | 터치 S → D4(GPIO2), V → 3V, R(그림 표기)→GND / RGB R ← 220Ω ← D1(GPIO5), G ← 220Ω ← D2(GPIO4), B ← 220Ω ← D3(GPIO0), COM → GND | attachInterrupt(..., FALLING), volatile 카운터, switch | 전체 `CH08-06_TouchRGB_book.txt` | X | 버튼 횟수 세기, 상태 순환 |
| CH08-07 | MQTT로 PIR 상태와 LED 상태 대시보드 모니터링(인터럽트) | 강의 p.21~31 / 교재 226~232쪽 [실험 8-5] | 실습 3과 같은 H/W(그림 8.8) | ESP8266WiFi.h, PubSubClient.h | 실습 3과 같음 | ISR에서 플래그 세팅 → loop에서 publish, client.setServer(…,1883), client.publish | 전체 `CH08-07_MQTT_PIR_lec.txt`, `CH08-07_MQTT_PIR_book.txt` | **O** (시험장에서는 MQTT 불가) | ISR 플래그 패턴 → LoRa 송신으로 대체 가능 |

## 3. 실습별 상세

### CH08-00 ISR 형태·함수 원형
- 강의 p.10은 `ICACHE_RAM_ATTR void ISR 이름 () {`, 교재 p.217은 `void IRAM_ATTR ISR이름 () {`로 **속성 키워드와 위치가 다름**.
- 교재만 interrupts()/noInterrupts() 표를 실음. 강의에는 attach/detach만 있음.
- 강의 p.10 pin 설명: "사용할 GPIO 핀 번호 (GPIO16을 제외한 모든 GPIO에서 인터럽트를 지원)". 교재 표는 "사용할 GPIO 핀 번호"까지만 적혀 있음.

### CH08-01 / CH08-02 자석스위치 폴링·인터럽트 개념 예
- 요구(원문): "자석스위치가 떨어져 있으면 '문이 열렸습니다'를 출력하고 붙어 있으면 '문이 닫혔습니다'를 출력하는 경우"
- 회로(강의 p.4~5)

  | 부품 핀 | NodeMCU |
  |---|---|
  | 자석스위치 한쪽 + 220Ω 풀업 | D5(GPIO14), 220Ω 반대쪽 → 3V |
  | 자석스위치 다른 쪽 | GND |
- 파형 주석: 붙어 있으면 ON이 되어 LOW, 떨어져 있으면 OFF가 되어 HIGH
- 인터럽트판(p.5)은 `void doorChange(void){ ......... }` ISR과 함께 loop의 `boolean doorStatus=digitalRead(doorPin);` 줄을 **취소선**으로 지우고 "읽어올 필요가 없음"이라고 표시함. attachInterrupt 호출이나 doorPin 선언은 없음 → 실행되지 않는 개념도.
- 강의와 교재 차이: 교재 코드에는 `digitalWrite(ledPin,HIGH); // LED(3번)에 HIGH 출력(LED 켜기)` / `digitalWrite(ledPin,LOW); ...` 줄이 추가되어 있음. "3번"은 원문 표기로, 어느 핀인지는 설명 없음.

### CH08-03 [실습 1]/[실험 8-1] PIR 폴링
- 요구(원문): "움직임이 감지되면 출력 핀이 LOW에서 HIGH로 변화", "출력 핀을 읽어 **이전 값이 LOW이고 현재 값이 HIGH인 순간을 감지**하고 문자 출력"(교재: "'움직임 감지 !!!'라고 문자열 출력")
- 준비물(강의 p.13): NodeMCU 개발보드 1, Micro 5pin USB 1, SEN0171 PIR 동작감지 센서 1, LED 1, 220Ω 저항 1
- 회로(강의 p.14 / 교재 그림 8.6)

  | PIR 핀 | NodeMCU |
  |---|---|
  | 출력 | D4(GPIO2) |
  | Vcc | 3V |
  | GND | GND |
- 시리얼 115200. 캡처(강의 p.15)는 `MOTION DETECTED!!!` 5줄이고 "line ending 없음", "115200 보드레이트"로 설정되어 있음. **코드가 출력하는 `" 움직임 감지!!!"`와 맞지 않음**(다른 버전 코드로 찍은 캡처로 보임).
- 강의와 교재 차이: `motionSensorPin = 2`(강의) / `motionSensorPin= 2`(교재). 공백만 다르고 로직은 같음. 교재 스케치 이름은 **ESP8266_PIR_Polling**.

### CH08-04 [실습 2]/[실험 8-2] PIR 인터럽트(RISING)
- 요구(원문): "움직임이 감지되면 출력 핀이 LOW에서 HIGH로 변화", "하드웨어 인터럽트 모드는 RISING(핀이 LOW에서 HIGH로 이동)에서 발생"
- 회로는 CH08-03과 같음. 시리얼 115200, 캡처(p.17)는 `MOTION DETECTED!!!` 5줄(역시 코드 문자열과 불일치).
- ISR `detectsMovement()` 안에서 `Serial.println(" 움직임 감지!!!")`를 호출하고 loop()는 비어 있음.
- 강의와 교재 차이: **`ICACHE_RAM_ATTR void detectsMovement()`(강의) / `void IRAM_ATTR detectsMovement()`(교재)**. 교재 스케치 이름은 **ESP8266_PIR_ExtINT**.

### CH08-05 [실습 3]/[실험 8-3] PIR + LED (CHANGE)
- 요구(원문): "움직임이 감지되면 출력 핀이 LOW에서 HIGH로 변화 → 문자 출력 및 LED 켜기", "출력 지연 시간 후 출력 핀은 HIGH에서 LOW로 변화 → 문자 출력 및 LED 끄기"
  - "하드웨어 인터럽트 모드는 CHANGE(핀이 HIGH에서 LOW로 또는 LOW에서 HIGH)에서 발생"
  - "인터럽트가 RISING에서 발생하였는지 FALLING에서 발생하였는지 알기 위해 D4(GPIO2) 핀 값을 읽음"
  - "핀 값이 HIGH이면 RISING에서 발생한 것이므로 움직임 감지("MOTION DETECTED!!!") 문자 출력 및 LED 켜기", "핀 값이 LOW이면 FALLING에서 발생한 것이므로 출력지연시간이 끝났음("End Duration!!!")을 알리는 문자를 출력하고 LED 끄기" (강의 p.19 설명 문구는 영문, 코드 문자열은 한글)
- 회로(강의 p.18 / 교재 그림 8.8)

  | 부품 핀 | NodeMCU |
  |---|---|
  | PIR 출력 | D4(GPIO2) |
  | PIR Vcc | 3V |
  | PIR GND | GND |
  | LED 애노드(220Ω 경유) | D5(GPIO14) |
  | LED 캐소드 | GND |
- 시리얼 115200, 캡처(p.20, "Both NL & CR")는 `MOTION DETECTED!!!` / `End Duration!!!`가 번갈아 3회
- 강의와 교재 차이

  | 항목 | 강의 p.20 | 교재 p.222 |
  |---|---|---|
  | ISR 속성 | `ICACHE_RAM_ATTR void` | `void IRAM_ATTR` |
  | RISING 문자열 | `" 움직임 감지!!!"`(앞 공백) | `"움직임 감지!!!"` |
  | FALLING 문자열 | `"출력시간종료!!!"` | `"출력시간 종료!!!"` |
  | attachInterrupt 위 주석 | `// 하드웨어 ISR (RISING 모드)` ← **주석 오류** | `// 하드웨어 ISR (CHANGE 모드)` |
  | LED off 주석 | `// LED off` | `// LED 끄기` |
- 교재는 "5장의 [실험 5-4]는 폴링 방식을 사용한 것이니 비교해 보세요"라고 덧붙임.

### CH08-06 [실험 8-4] 터치스위치 → RGB LED 순차 점등 (교재 전용)
- 요구(원문): "캐소드 공통형 3색 RGB LED를 연결하고 터치스위치 입력이 발생할 때마다 끄기→빨간색→초록색→파란색→끄기→빨간색→.... 순서로 순차적으로 반복"
  - "터치센서를 누르면 [그림 8.9]와 같이 터치스위치는 HIGH에서 LOW로 변화"(터치가 없으면 HIGH, 있으면 LOW)
  - "[실험 5-2]에서는 폴링 방식으로 프로그램하였고 이번에는 인터럽트 방식으로 프로그램", "인터럽트 발생 모드를 'FALLING'에서 발생하도록 설정"
- 회로(교재 그림 8.10, p.223)

  | 부품 핀 | NodeMCU |
  |---|---|
  | 터치스위치 S | D4(GPIO2) |
  | 터치스위치 V | 3V |
  | 터치스위치 R(그림 표기 그대로, GND 라인에 연결) | GND |
  | RGB B (220Ω) | D3(GPIO0) |
  | RGB G (220Ω) | D2(GPIO4) |
  | RGB R (220Ω) | D1(GPIO5) |
  | RGB COM | GND |
- 부품(장 표지 p.211): SEN0171 PIR 1, 터치스위치 IM120710023 1, 캐소드 공통형 3색 RGB LED 1, LED 1, 220Ω 저항 4
- 핵심: `volatile int touchInputNum=0;` → ISR `void IRAM_ATTR touchOccur(void)`에서 `touchInputNum++`, `if(touchInputNum == 4) touchInputNum=0;` → loop에서 `RGBLED_Display(touchInputNum)`로 switch 0~3
- Serial.begin이 없음(시리얼 출력도 없음). 디바운스 없음.
- ISR 정의(`touchOccur`)가 setup()보다 뒤에 있음. Arduino IDE가 프로토타입을 자동으로 만들어 주므로 .ino에서는 컴파일되지만, 일반 .cpp에서는 선언이 먼저 있어야 함.

### CH08-07 MQTT PIR 모니터링 (실험 8-5)
- 요구(원문, 강의 p.22~23 / 교재 p.226~227)
  - "ESP8266 NodeMCU 디바이스에 연결된 PIR 움직임 감지 센서의 출력을 하드웨어 인터럽트 방식을 사용하여 움직임을 감지하고, MQTT 프로토콜을 사용하여 PIR 센서의 상태 및 LED 상태를 대시보드에서 모니터링", "이전 [실습 3]과 동일하며 동일한 H/W 사용"
  - 브로커: 무료 MQTT 브로커 "test.mosquitto.org"(또는 "mqtt-dashboard.com"). 클라이언트: NodeMCU 디바이스와 대시보드 앱
  - NodeMCU 발행 토픽: 움직임이 감지되면 시리얼 출력과 LED ON, `nodeMCU/pirState`에 "움직임이 감지되었습니다.", `nodeMCU/ledState`에 "1"을 발행. HIGH 지속시간이 끝나면 `nodeMCU/pirState`에 "PIR HIGH 기간이 종료되었습니다.", `nodeMCU/ledState`에 "0"을 발행
  - 대시보드 구독: pirState는 text로 표시하고, ledState는 LED 상태를 시각적으로 표시
  - ※ 설명문은 "…습니다"/"PIR HIGH 기간…"인데 **실제 코드 페이로드는 "움직임이 감지되었읍니다." / "PIR 하이 기간이 종료되었읍니다."**("읍니다" 표기, 대시보드 캡처도 "읍니다")
- 회로: [실습 3]/그림 8.8과 같음(PIR → D4(GPIO2), LED → D5(GPIO14))
- MQTT: 포트 1883, `client.setServer(mqtt_server, 1883)`, clientId = `"ESP8266Client-"` + `String(random(0xffff), HEX)`, publishPayload[50], 재접속 실패 시 5초 대기
- 동작 구조: **ISR은 플래그만 세팅**(motionDetection / pirDurationEnd) → loop에서 플래그를 확인한 뒤 Serial 출력, LED, publishMessage 2회를 하고 플래그를 false로 되돌림 (실습 2·3과 달리 ISR 안에서 Serial을 쓰지 않음)
- 대시보드(MQTT Dash 앱, 강의 p.28~31 / 교재 p.231~232)

  | 위젯 | Name | MQTT connection | Subscribe topic | 기타 |
  |---|---|---|---|---|
  | Text | PIR상태 | mosquitto.org (enable) | nodeMCU/pirState | Font size 20, Show unit disable (캡처: Color #6a1b9a, Bold) |
  | Gauge | LED상태 | mosquitto.org (enable) | nodeMCU/ledState | Min 0, Max 1, Min step 1, Type Half top, Fill color 붉은색(캡처 #b71c1c, 배경 #C2E9F7, Width 8, Default value 50), Font size 20 (캡처 #2b2b2b Normal), Show unit disable |
  - 대시보드 화면 제목: "PIR센서 제어"
- 강의와 교재 차이

  | 항목 | 강의 p.24~27 | 교재 p.228~231 |
  |---|---|---|
  | 플래그 선언 | `boolean motionDetection=false;` / `boolean pirDurationEnd=false;` (**volatile 없음**) | `volatile boolean ...` |
  | ISR 속성 | `ICACHE_RAM_ATTR void detectsMovement()` | `void IRAM_ATTR detectsMovement()` |
  | WiFi 연결 출력 | `"WiFi connected to "` | `"WiFiconnected to "`(공백 누락) |
  | localIP 주석 | `//DHCP에 의해 ...` | `//AP에 의해 ...` |
  | PubSubClient include 주석 | MQTT로 Pub/Sub를 하는 라이브러리 | MQTT 클라이언트 라이브러리 |
  | publishMessage 비교 | `if (state == "pirState" )` | `if(state=="pirState" )` |
  | LED off 주석 | `// LED off` | `// LED 끄기` |

## 4. 과제/연습문제/도전과제
- 강의 PDF와 교재 8장 어디에도 "과제", "실습 과제", "연습문제", "도전과제"라는 항목은 **없음**.
- 비교 학습을 권하는 문구만 있음: 교재 p.221 "5장의 [실험 5-4]는 폴링 방식을 사용한 것이니 비교해 보세요.", 교재 p.223 "[실험 5-2]에서는 폴링 방식으로 프로그램하였고 이번에는 인터럽트 방식으로 프로그램"

## 5. 시험 대비 메모
- **필기 빈칸 후보**: 폴링/인터럽트의 정의와 비유(문의 종), ISR(Interrupt Service Routine)의 4가지 규칙(delay 불가, 매개변수·반환 없음, 짧고 빠르게, volatile), 인터럽트 3종(외부/하드웨어, 타이머, UART)과 각 설명, **GPIO16(D0) 인터럽트 불가 → D1~D8의 8개**, attachInterrupt 3개 인자와 4개 모드(LOW/CHANGE/RISING/FALLING), detachInterrupt, IRAM_ATTR = IRAM(Instruction RAM, 고속 실행 메모리)에 저장해 플래시보다 빠르게 실행, interrupts()/noInterrupts()(교재)
- **실기 핵심 패턴**: (1) RISING 단순 감지, (2) CHANGE + ISR 안에서 `digitalRead`로 상승/하강 구분, (3) FALLING + `volatile` 카운터 mod N 상태 순환, (4) **ISR은 플래그만 세팅하고 loop에서 처리**(MQTT 실습 구조). 시험장에서 MQTT 통신은 할 수 없으므로 (4)의 publish 부분을 **LoRa 송신**이나 시리얼 출력으로 바꾸는 결합 문제가 나올 가능성이 높음 (예: PIR 인터럽트 감지 → LoRa로 상대 NodeMCU에 "MOTION" 전송 → 수신측 LED).
- **USB용 스케치 작성 시 권장**(원본과는 별도로): ISR은 `IRAM_ATTR`로 쓰고(교재 방식), ISR에서 바꾸는 변수는 `volatile`, ISR 안에서 Serial이나 delay는 쓰지 않고 플래그 방식을 쓸 것. 버튼·터치를 쓴다면 millis 기반 디바운스를 직접 추가해야 함(원본에 없음).
- **핀 충돌 주의**: 실습에서 PIR과 터치 입력을 모두 D4(GPIO2)에 연결함. LoRa 모듈과 같이 쓸 때 LoRa가 쓰는 핀(13장 조사 결과 참고)과 D4/D5가 겹치는지 확인할 것. D3(GPIO0)·D4(GPIO2)·D8(GPIO15)는 부팅 스트래핑 핀이고, GPIO2에는 보드 내장 LED(ESP-12)도 연결되어 있음(일반 지식, 교재 언급 없음).
- 9장(타이머 인터럽트)은 9.1에서 이 장의 인터럽트 내용을 요약하고 시작하므로, 개념 문제가 9장과 묶여 나올 수 있음.

### 원본 코드의 의심 오류·구버전 API·ESP8266 주의점
1. **`ICACHE_RAM_ATTR`(강의)**: ESP8266 Arduino Core 3.x에서는 deprecated라 경고가 나고 `IRAM_ATTR` 사용을 권장함. 아직 컴파일은 됨. 속성을 아예 빼면 Core 2.6 이후부터는 attachInterrupt 시점에 "ISR not in IRAM!"으로 리셋됨(일반 지식).
2. **강의 MQTT 코드는 ISR에서 바꾸는 플래그에 `volatile`이 없음** → 강의 p.7의 원칙과 어긋남. 교재는 volatile을 붙임.
3. **ISR 안에서 `Serial.println` 호출**(실습 2·3, 실험 8-2·8-3): ESP8266에서는 ISR 안의 Serial이 권장되지 않음(긴 처리, WDT·크래시 위험). 원문 그대로 둠.
4. 강의 실습 3 setup 주석이 "(RISING 모드)"인데 실제 인자는 CHANGE → 주석 오류.
5. 시리얼 캡처(MOTION DETECTED!!!/End Duration!!!)와 실습 1~3 코드의 한글 문자열이 맞지 않음.
6. 교재 MQTT `"WiFiconnected to "`는 공백 누락(오탈자).
7. 모드 `LOW`: 원문 표에는 있지만 ESP8266 코어에서는 레벨 인터럽트 상수가 `ONLOW`/`ONHIGH`이고, `LOW`(=0)를 넘기면 인터럽트가 걸리지 않을 수 있음(일반 지식, 확인 필요). 시험 실습에서는 RISING/FALLING/CHANGE만 쓰는 편이 안전함.
8. 실험 8-4는 디바운스가 없어서 한 번 터치에 여러 번 카운트될 수 있음. ISR이 setup보다 뒤에 정의되어 있음(.ino 자동 프로토타입에 의존).
9. 실험 8-4 그림에서 터치스위치 세 번째 핀이 "R"로 표기되어 있지만 GND 라인에 연결됨. G의 오식으로 보이며 원문 그대로 기록함.

## 6. 미확인 목록
- 교재 실험 8-5의 ssid/password 별표 개수(PDF p236): 스캔 해상도 때문에 정확한 개수를 세지 못함(동작에는 영향 없음, 12개로 적음).
- 교재 코드 전체(PDF p220~p240): `_text`의 교재 텍스트가 비어 있어서 텍스트로 대조하지 못하고 이미지 판독만 함. 판독이 안 된 문자는 없음.
- 교재 그림 8.2·8.3의 "LED(3번)": 어느 핀을 뜻하는지 본문에 설명이 없음.
- 그 외 판독할 수 없었던 페이지는 없음.
