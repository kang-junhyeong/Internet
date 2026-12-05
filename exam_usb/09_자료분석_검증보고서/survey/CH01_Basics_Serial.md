# CH01 사물인터넷과 ESP8266 NodeMCU 개발 보드 (개발환경·아두이노 문법·Serial/String) 조사 보고서

## 0. 조사 대상
- 강의 PDF 1: `[1주] 사물인터넷및실습_개발환경구축및시리얼통신.pdf`, 총 22p, **p.1~22 전부 확인** (페이지 이미지 렌더링 + `_text` 대조)
- 강의 PDF 2: `[교과운영]사물인터넷및실습(2026년2학기).pdf`, **총 14p**(지시서에는 13p로 되어 있으나 실제 14p), **p.1~14 전부 확인**
- 교재: 김한종 『ESP8266과 MQTT 통신으로 만드는 사물인터넷 세상』(도서출판 가람, 머리말 2025년 11월)
  - 앞부분(표지·머리말·차례): PDF p001~p008 (인쇄 쪽수 2, III~VIII) 전부 확인
  - 제1장 사물인터넷과 ESP8266 NodeMCU 개발 보드: 인쇄 쪽수 1~41 = PDF p009~p049 (오프셋 +8 일치) **전부 확인**
    - 1.1 사물인터넷(IoT) p.1 / 1.2 ESP8266 NodeMCU 보드(디바이스) p.3 / 1.3 개발환경 구축하기 p.11 / 1.4 아두이노 문법 p.18
  - 교재 `_text` 파일(`사물인터넷_기울기 보정.txt`)은 0바이트 → 교재 코드는 이미지 판독만으로 전사

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **IoT 정의**: "사람, 사물, 데이터 등 모든 것을 인터넷으로 연결하여 정보의 생성·수집·처리·활용을 통해 부가가치를 생성"하는 기술. 예전엔 무선 근거리 통신 → 최근엔 클라우드 플랫폼 포함 유무선 원거리 통신까지.
- **IoT 5대 구성요소 S-D-N-P-S**: Sensor–Device–Network–Platform–Service. 교과 대응: 센서 / ESP8266 NodeMCU(D) / WiFi(N) / 무료 클라우드 MQTT 브로커 mosquitto(P) / 스마트폰 MQTT Dashboard(S). 메시지 전송 프로토콜 MQTT(발행-구독, TCP/IP), 비교 대상 CoAP(RESTful, UDP).
- **용어**: ESP8266 = Espressif의 WiFi 내장 32비트 MCU / NodeMCU = ESP8266 위의 펌웨어(Lua) / ESP8266 NodeMCU = MCU+USB+아두이노 IDE 지원 개발보드. 교재 보드 = **ESP-12F NodeMCU (1.0, V2, CP2102)**. V3는 CH340(V2가 더 신뢰성 높음).
- **표 1.1 보드 종류**: 0.9/V1/ESP-12, 1.0/V2/ESP-12E 또는 12F, 1.0/V3/ESP-12E 또는 12F.
- **표 1.2 V2 주요 특징**: 802.11 b/g/n, 2.412~2.484GHz, STA/AP/STA+AP, 32-bit RISC, Flash 4MB, SRAM 64KB, 80MHz, 동작 3.3V, 입력 7~12V, I/O 핀당 12mA, CP2102, Micro USB, 디지털 I/O 11, PWM 11, 아날로그 입력 1개(10비트), Serial·SPI·I2C. "11개 디지털 I/O 중 9개만 I/O, 2개는 Serial용", "가장 중요한 제한: 아날로그 입력 1개".
- **핀 규칙(교재 p.9 강조)**: GPIO 1,3 = 시리얼 / **GPIO 6~11 = 플래시 메모리용으로 사용 불가** / **GPIO16(D0) = 수면모드 Wake용, 인터럽트 불가** / 코드에서 GPIO 번호 또는 D0~D8·A0 라벨 모두 사용 가능.
- **온보드 LED**: 파란색, **D4(GPIO2)**, `LED_BUILTIN`, **부논리(LOW=켜짐, HIGH=꺼짐)**. IDE 도구 메뉴 "Builtin Led: 2".
- **전원**: USB 사용 시 Vin 핀 출력 V2=4.7V(5V 센서 가능), V3=1.4V(불가) / Vin 외부전원 7~12V / 동작전압 2.5~3.6V / LM1117 3.3V 600mA 레귤레이터. RST 핀 LOW → 리셋.
- **HIGH/LOW 판정(교재 p.19)**: 입력 시 2.31V 이상 HIGH, 0.99V 이하 LOW / 출력 HIGH=3.3V, LOW=0V. INPUT / OUTPUT / INPUT_PULLUP(내부 풀업). true=0이 아닌 값, false=0.
- **시리얼(빨간 강조)**: "시리얼 통신이라고 하면 통산 UART 통신을 의미", UART = Universal Asynchronous Receiver and Transmitter, **TX·RX 2선 범용 비동기식 직렬 통신**. "ESP8266은 1개의 하드웨어 시리얼, 즉 1개의 UART: UART0"(강의) — **UART0 = Serial 객체, TX=GPIO1, RX=GPIO3**, USB-시리얼 변환칩(CP2102) 경유.
- **시리얼 사용 2조건**: ① 송수신 선 연결(USB, TX↔RX 교차) ② **통신속도 동일 설정** — 보드 `Serial.begin(속도)` = IDE 시리얼 모니터 속도 (300~2000000 보드율). 버퍼 사용: 송신 `Serial.print()/println()`, 수신 `Serial.read()`.
- **시리얼 모니터 구성**: 바탕화면 / 텍스트 입력상자 / 줄바꿈 옵션(No line ending, 새줄, 캐리지리턴, Both NL & CR) / 전송속도. **NL(LF)=0x0A='\n'(줄 바꿈), CR=0x0D='\r'(줄의 맨 처음으로)**. `println`은 데이터 + '\r' + '\n'.
- **함수 원형(강의 표, 교재 동일)**:
  - `void Serial.begin(speed)`, `void Serial.begin(speed, config)` — speed long(bps), config 기본 SERIAL_8N1
  - `int Serial.available(void)` — 수신 버퍼 바이트 수 (교재: 버퍼 64바이트)
  - `int Serial.read(void)` — 첫 바이트, 읽으면 버퍼에서 삭제, 없으면 -1
  - `String Serial.readStringUntil(terminator)` — 종료문자 **전까지** 반환
  - `long Serial.print(val)` / `print(val, format)` — BIN/OCT/DEC/HEX, `F("...")` 플래시; `long Serial.println(val)` — 반환: 전송 바이트 수
  - `int Serial.write(val|str|buf,len)` — 바이너리 전송(교재만)
  - `int String.indexOf(value[, from])` — 위치, 없으면 **-1**
  - `String.substring(from[, to])` — **시작 인덱스 포함, 끝 인덱스 미포함**
  - `String.toInt(void)` — 정수 변환, 정수로 시작 안 하면 0 (강의: long / 교재: int)
  - `int String.length(void)` — 널 제외 길이, 빈 문자열 0 (교재만)
  - `toCharArray(char *buffer, unsigned int bufferSize[, index])`, `c_str()` → const char*, 문자배열→String은 `(String)p` 캐스팅/생성자
  - 시간: `unsigned long millis()`(약 50일 오버플로), `micros()`(약 70분), `void delay(ms)`, `void delayMicroseconds(us)`
- **아두이노 구조**: main() 없음, setup() 1회(파워업/리셋 후), loop() 무한 반복 (= C의 main(){setup(); while(1){loop();}}).
- **강의·교재 Ch1에 없는 String 함수**: toFloat, trim, charAt, parseInt, readString 등은 **1주 강의·교재 1장에 등장하지 않음**. 계산기(calculator) 예제도 없음.

### NodeMCU 핀 배치표 (강의 p.11 그림 + 교재 그림 1.6 / 표 1.3 종합)
| 보드 라벨 | GPIO | 부가 기능(그림 라벨) | 교재 표 1.3 비고 |
|---|---|---|---|
| D0 | GPIO16 | USER, WAKE | 수면모드 깨우기 용, **인터럽트 불가** |
| D1 | GPIO5 | SCL | SCL(I2C) – 소프트웨어 구현 |
| D2 | GPIO4 | SDA | SDA(I2C) – 소프트웨어 구현 |
| D3 | GPIO0 | FLASH | (비고 없음) |
| D4 | GPIO2 | TXD1 | 파란색 온보드 LED(부논리), LED_BUILTIN |
| D5 | GPIO14 | HSCLK | SPI(SCLK) |
| D6 | GPIO12 | HMISO | SPI(MISO) |
| D7 | GPIO13 | HMOSI, CTS0 | SPI(MOSI) |
| D8 | GPIO15 | HCS, RTS0 | SPI(CS) |
| RX | GPIO3 | RXD0 | 시리얼(UART) 통신 용 |
| TX | GPIO1 | TXD0 | 시리얼(UART) 통신 용 |
| A0 | ADC0 | TOUT | 아날로그 입력, 10비트 ADC, 출력 불가 |
| SD3/SD2/SD1/CMD/SD0/CLK | GPIO10/9/8/11/7/6 | SDD3, SDD2, SDD1(MOSI), SDCMD(CS), SDD0(MISO), SDCLK(SCLK) | GPIO 6~11 플래시용 사용 불가 |
| 기타 | – | 3.3V, GND, EN(CH_PD), RST, VIN, RSV×2 | |
- 강의 p.11 그림에서 **D4(GPIO2/TXD1)** 와 **RX(GPIO3/RXD0)·TX(GPIO1/TXD0)** 가 빨간 점선으로 강조됨(UART0 핀 + UART1 TX 핀).
- **부트(스트래핑) 핀**: 강의·교재 1장 모두 **언급 없음**. (참고·원문 외 일반지식: GPIO0(D3)·GPIO2(D4)는 부팅 시 HIGH, GPIO15(D8)는 LOW여야 정상 부팅 → 이 핀들에 풀다운/풀업 부품 연결 시 주의.)

### 개발환경 구축 절차 (강의 p.3~8 = 교재 p.11~17)
1. 아두이노 IDE 미설치 시 먼저 설치 (빨간 밑줄 강조). 교재·강의 화면: **Arduino IDE 2.3.2** (실험 화면 일부 2.3.4)
2. **파일 > 기본 설정** → "추가적인 보드 관리자 URLs"에 **`http://arduino.esp8266.com/stable/package_esp8266com_index.json`** 입력 → 확인 (화면엔 쉼표 뒤 `https://dl.espressif...`/`https://espressif.git...` 추가 URL도 보임)
3. 보드 매니저 아이콘 → "ESP8266" 검색 → **"esp8266 by ESP8266 Community"** 최신 버전 설치 (화면: **3.1.2 설치됨**)
4. **도구 > 보드 > ESP8266(esp8266) > NodeMCU 1.0 (ESP-12E Module)** 선택
5. **도구 > 포트 > 연결된 포트** (사용자마다 다름: 강의 COM7, 교재 COM9)
6. 업로드(→ 화살표) 클릭 → "업로드 완료" (출력창: Writing ... Hash of data verified. Leaving... Hard resetting via RTS pin...)
- 도구 메뉴 기본값(화면): Upload Speed "115200", Debug port "Disabled", Flash Size "4MB (FS:2MB OTA:~1019KB)", C++ Exceptions "Disabled (new aborts on oom)", lwIP Variant "v2 Lower Memory", Builtin Led "2", Debug Level "None", MMU "32KB cache + 32KB IRAM (balanced)", Non-32-Bit Access "Use pgm_read macros for IRAM/PROGMEM", SSL Support "All SSL ciphers (most compatible)"

## 2. 실습 목록
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH01-01 | 개발환경 설치 확인용 온보드 LED 점멸(ESP8266_LED) | 강의 p.5 / 교재 그림 1.11 p.13 | NodeMCU 1.0(ESP-12E/12F) | 없음 | 온보드 LED D4(GPIO2) | pinMode, digitalWrite, Serial.println, delay | 일부(1~14행), `CH01-01_ESP8266_LED_lec.txt` (교재 동일) | 아니오 | 동작 확인용 하트비트 LED |
| CH01-02 | 실험 1-1 개발환경 테스트(Blink 예제) | 교재 p.14~17 | NodeMCU | 없음 | LED_BUILTIN(D4) | pinMode, digitalWrite, delay | 일부(16~38행), `CH01-02_Blink_book.txt` | 아니오 | 1초 점멸 |
| CH01-03 | 업로드 화면 예(WebServer_HelloWorld_Modified 단편) | 강의 p.8 | NodeMCU | (ESP8266WebServer/WiFi 계열 추정, 화면엔 미표시) | – | server.available, client.connected/available/read | 일부(67~81행), `CH01-03_WebServerHelloWorld_fragment_lec.txt` | WiFi | 2장 웹서버 |
| CH01-04 | 시리얼 모니터 명령으로 LED 제어(SerialMonitor_LED) 화면 | 강의 p.13~14,16 / 교재 그림 1.21~1.22 p.28~29 | NodeMCU | 없음 | LED_BUILTIN | indexOf("LED ON"/"LED OFF"), digitalWrite | 일부(1~13행), `CH01-04_SerialMonitor_LED_fragment_lec.txt` (교재 동일, 전체는 CH04-03) | 아니오 | 문자열 명령 파싱 |
| CH01-05 | 문자 배열 → String 변환(ChArraytoString) | 강의 p.15 / 교재 p.25 코드박스, 그림 1.23 p.30 | NodeMCU | 없음 | – | (String) 캐스팅, + 결합, Serial.println | 강의: 일부(1~14행) `CH01-05_ChArrayToString_lec.txt` / 교재 p.25: 조각 완전 `CH01-05_ChArrayToString_book.txt` (그림 1.23은 강의와 동일) | 아니오 | 메시지 조립 |
| CH01-06 | 스케치 기본 구조(C 관점) | 교재 그림 1.18 p.18 | – | – | – | setup, loop | 완전 `CH01-06_SketchStructure_book.txt` | 아니오 | – |
| CH01-07 | 배열·문자 배열 예 | 교재 p.22 | – | – | – | 배열, char[] | 완전(조각) `CH01-07_ArrayCharArray_book.txt` | 아니오 | – |
| CH01-08 | String 객체 사용·결합 예 | 교재 p.23 | – | – | – | substring(1), toInt(), += | 완전(조각, 원문 오류 포함) `CH01-08_StringObject_book.txt` | 아니오 | 숫자 문자열 변환 |
| CH01-09 | 실험 1-2 바이트 값 2/8/10/16진수 표현 | 교재 p.33 | NodeMCU | 없음 | – | Serial.print, println(num, BIN/OCT/DEC/HEX) | 완전 `CH01-09_NumberFormat_BIN_OCT_DEC_HEX_book.txt` | 아니오 | 진법 변환 출력 |
| CH01-10 | 실험 1-3 String 배열 출력(LedColor) | 교재 p.34 | NodeMCU | 없음 | – | String[], for, boolean 플래그 1회 실행 | 완전 `CH01-10_StringArray_LedColor_book.txt` | 아니오 | 1회 실행 패턴 |
| CH01-11 | 실험 1-4 문자열 파싱 "@TMP#25!" | 교재 p.35 | NodeMCU | 없음 | – | indexOf('@','#','!'), substring(s+1,e) | 완전 `CH01-11_StringParse_indexOf_substring_book.txt` | 아니오 | **프레임 파싱(LoRa/BT 수신 메시지 분해)** |
| CH01-12 | 실험 1-5 String → 문자 배열 | 교재 p.36 | NodeMCU | 없음 | – | length(), toCharArray(buf, len+1), strlen | 완전 `CH01-12_StringToCharArray_book.txt` | 아니오 | MQTT publish용 char[] 변환 |
| CH01-13 | 실험 1-6 delay()로 5초마다 1~10 출력 | 교재 p.37 | NodeMCU | 없음 | – | delay(5000), ++num | 완전 `CH01-13_DelayCount_book.txt` | 아니오 | 블로킹 타이밍 |
| CH01-14 | 실험 1-7 millis()로 5초마다 1~10 출력 | 교재 p.38~39 | NodeMCU | 없음 | – | millis() - lastTime > 5000 | 완전 `CH01-14_MillisCount_book.txt` | 아니오 | **논블로킹 주기 작업(통신과 병행)** |
| CH01-15 | 실험 1-8 시리얼 모니터 → NodeMCU 수신(read 누적) | 교재 p.39~40 | NodeMCU | 없음 | – | available, read, '\n' 판정, += , length | 완전 `CH01-15_SerialRead_Accumulate_book.txt` | 아니오 | 명령 수신 |
| CH01-16 | 실험 1-9 시리얼 수신(readStringUntil) | 교재 p.41 | NodeMCU | 없음 | – | readStringUntil('\n') | 완전 `CH01-16_SerialReadStringUntil_book.txt` | 아니오 | 명령 수신(간결형) |

## 3. 실습별 상세

### CH01-01 개발환경 설치 확인용 온보드 LED 점멸 (ESP8266_LED)
- 강의 p.5 보드 매니저 설치 화면 우측 코드(교재 그림 1.11과 동일 캡처). 동작: LOW로 온보드 LED 켬 + "온보드 LED ON, 오프보드 LED OFF" 출력, 2초 후 HIGH로 끔 + "온보드 LED OFF, 오프보드 LED ON".
- 회로: 온보드 LED = D4(GPIO2) (외부 연결 없음). "오프보드 LED" 문구가 있으나 보이는 범위(1~14행)에 외부 LED 핀 코드 없음 → 15행 이후 미확인.
- 시리얼 115200.
- 주석이 LOW=켬, HIGH=끔 → 부논리와 일치(정상).

### CH01-02 실험 1-1 Blink
- 요구사항: 파일/예제/01.Basics/Blink 선택 → 보드(NodeMCU 1.0 (ESP-12E Module)), 포트(COM9) 설정 → 업로드 → "D4(GPIO2) 핀에 연결된 파란색 온보드 LED가 1초 간격으로 ON, OFF 반복" 확인하면 개발환경 구축 완료.
- 의심점: 예제 주석 "turn the LED on (HIGH is the voltage level)"은 AVR 기준 — ESP8266 온보드 LED는 부논리라 실제로는 HIGH에서 꺼짐(동작 결과(1초 점멸)는 동일).

### CH01-03 WebServer HelloWorld 단편 (강의 p.8)
- "업로드 버튼 클릭 → 업로드 완료" 설명용 스크린샷일 뿐, 1주 범위 실습 아님. 67~81행만 판독. `client`, `server`, `request` 선언부 미표시.

### CH01-04 SerialMonitor_LED (강의 p.13~16, 교재 p.28~29)
- 시리얼 모니터 구성 설명용 화면. 문자열에 "LED ON"이 있으면 LED_BUILTIN LOW(켜기), "LED OFF"가 있으면 (14행 잘림). 화면 모니터 설정: **Both NL & CR, 115200 baud, COM10**.
- 전체 코드는 1주 자료/교재 1장에 없음 → 교재 4장 실험 4-3(ESP8266_SerialMonitor_LEDCtrl) 참조.

### CH01-05 문자 배열 → String (ChArraytoString)
- 코드: `char *p="korea"; char q[]="tech"; String a=(String)p; String b=(String)q; Serial.println(a+b+(String)100);`
- 강의 p.15 강조: `Serial.begin(115200)`과 모니터 "115200 baud" **"속도를 일치"** (빨간 박스·화살표).
- 출력 캡처: 첫 줄 깨진 문자(부팅 로그), `korea`, `tech`, `koreatech100`. ※ 보이는 코드로는 `koreatech100` 한 줄만 나와야 함 — 캡처와 코드 불일치(원문 그대로).
- 교재 p.25 본문 박스는 setup 없는 5줄 조각(별도 파일).

### CH01-06~08 문법 예제 조각 (교재 p.18, 22, 23)
- p.23 String 예: `msg.substring(1)` → "oreatech", `toInt()+200` → 300 의도.
- **원문 오류**: `String masg1="100";` 선언 후 `msg1.toInt()` 사용(변수명 불일치 → 컴파일 오류), `fruit + = "apple";`(+와 = 사이 공백 → 컴파일 오류, 올바른 형태 `+=`), 인쇄본 굽은 따옴표. p.22 for문 `i` 미선언.

### CH01-09 실험 1-2 진법 출력
- `unsigned char num=158;` → 결과 캡처: BIN : 10011110 / OCT : 236 / DEC : 158 / HEX : 9E. setup()에서 한 번만 출력. 115200bps.
- 교재 p.31 표: `Serial.print(78, BIN)`→"1001110", OCT→"116", DEC→"78", HEX→"4E", `Serial.print(F("Hello World"))`.

### CH01-10 실험 1-3 String 배열
- `String LedColor[]={"NO","Red(R)","Green(G)","Blue(B)"}`, `doorStatus` 플래그로 loop에서 1회만 출력. 결과: NO / Red(R) / Green(G) / Blue(B). 모니터 "새 줄".
- 제목 오타 "Sting".

### CH01-11 실험 1-4 문자열 파싱 (핵심)
- `rcvMsg="@TMP#25!"` → indexOf: @=0, #=4, !=7 → `substring(startChP+1,middleChP)`="TMP", `substring(middleChP+1,endChP)`="25". 결과 캡처 일치.
- 제목이 실험 1-3과 동일("Sting 객체를 활용한 문자 출력") — 원문 오타/중복.
- 시험 응용: "@명령#값!" 형식 프레임 → 시작/구분/종료 문자 위치로 분해 후 `toInt()` 변환 → LoRa/BT 수신 데이터 처리에 그대로 사용 가능.

### CH01-12 실험 1-5 toCharArray
- `p.toCharArray(payLoad, p.length()+1)` — 널 문자 추가를 위해 +1 (굵은 글씨 강조). 결과: String 출력 : Koreatech / String 길이 출력 : 9 / 문자 배열 출력 : Koreatech / 문자 배열 길이 출력 : 9.

### CH01-13 / CH01-14 실험 1-6 delay vs 1-7 millis
- 둘 다 5초 간격 1~10 출력 후 정지. 1-6: delay(5000)는 "차단함수"(프로세서가 멈춤). 1-7: `millis() - lastTime > 5000` — "프로세서가 멈추어서는 일이 없이 계속적으로 어떤 일을 수행할 수 있게 됨". 1-7 첫 출력은 부팅 후 약 5초 뒤.
- 결과 캡처: "Delay 함수 사용"/"millis 함수 사용" 후 1~10.

### CH01-15 실험 1-8 Serial.read() 누적 수신
- 요구사항(원문): 시리얼 모니터 줄바꿈 옵션 **"새줄"**, 통신속도 115200, 입력상자에 "Koreatech" 입력 → 수신 버퍼에 쌓인 데이터를 `Serial.read()`로 1바이트씩 String에 넣고, '\n'이면 출력.
- 결과: ` 수신 문자열 :Koreatech` / ` 수신 문자열 길이 :9`.
- 주의: "Both NL & CR"로 두면 '\r'이 문자열에 포함되어 길이 10, 비교 실패 원인 → 시험 시 줄바꿈 옵션 확인 또는 `trim()` 필요(원문엔 trim 없음).

### CH01-16 실험 1-9 readStringUntil
- `Serial.readStringUntil('\n')` — 종료문자 앞까지 반환. 결과는 1-8과 동일.
- 참고(원문 외): readStringUntil은 기본 타임아웃 1000ms까지 대기.

### 강의 PDF ↔ 교재 차이점
| 항목 | 강의 | 교재 |
|---|---|---|
| ESP8266 UART 수 | "1개의 하드웨어 시리얼, 즉 1개의 UART: UART0" (p.10) | "두 개의 하드웨어 시리얼 즉 두 개의 포트(UART)... 다른 하나는 송신만, TXD1(GPIO2)" (p.27) |
| Serial.begin 가능 속도 | 300 ~ 115200 (12종) | 300 ~ 2000000 (230400, 250000, 460800, 500000, 921600, 1000000, 2000000 추가) |
| String.toInt 반환형 | long | int |
| String.length / Serial.write / print(val,format) 표 | 없음 | 있음 |
| Serial.available 버퍼 | 언급 없음 | 64바이트 |
| 포트 예 | COM7 (모니터 화면 COM10) | COM9 (모니터 화면 COM7) |
| 실험 1-1~1-9 코드 | 없음 (스크린샷 단편만) | 전체 코드 |

### 원본 오류·구버전·ESP8266 주의점
1. 가능한 속도 목록의 **"38200"**(강의·교재 모두) → 표준은 38400.
2. config 목록 **"SERIAL_8OE2"**(강의) → SERIAL_8O2 오타.
3. 교재 p.23 `masg1`/`msg1` 불일치, `fruit + = "apple"` 공백 → 컴파일 오류.
4. 교재 그림 1.8 라벨 "On Board Led **D0 Pin**" ↔ 본문 "D4(GPIO2)". (원문 외 참고: NodeMCU 보드에는 GPIO16(D0) 쪽 LED가 별도로 있는 경우가 많음.)
5. 교재 표 1.3에서 RX(GPIO3)가 "출력(Output)" 열에 "Rx(수신)", TX(GPIO1)가 "입력(Input)" 열에 "Tx(송신)"으로 들어가 열 배치가 뒤바뀐 형태. D0 "인터럽트 불가"가 입력 열에 있음.
6. 교재 p.28 "[그림 2.21]" → 그림 1.21 오기. 실험 1-3·1-4 제목 "Sting" 오타 및 중복.
7. Blink 예제 주석(HIGH=on)은 ESP8266 부논리와 반대.
8. 교재 Arduino.h 경로(`.../arduino/avr/cores/...`)는 AVR용 — ESP8266 코어와 무관.
9. 교재 64바이트 수신 버퍼 기술 — (원문 외 참고) ESP8266 코어 HardwareSerial 기본 RX 버퍼는 256바이트.
10. 모든 시리얼 캡처 첫 줄 깨진 문자 = ESP8266 부트로더가 74880bps로 출력하는 부팅 로그(원문은 설명 없음).

## 4. 과제/연습문제/도전과제
- 1주 강의 PDF·교재 1장에 "과제", "실습 과제", "연습문제", "도전과제" 표기 **없음**. 실험 1-1 ~ 1-9만 존재.
- 교과운영 자료: "실습수업시간: 실습 수행, 과제 수행 및 수업실습평가 (No Report !!!)", "Get it done during class".

## 5. 시험 대비 메모
- 강조(빨간 글씨/박스): 아두이노 IDE 먼저 설치, 보드 매니저 URL, **NodeMCU 1.0 (ESP-12E Module)** 선택, 포트는 사용자마다 다름, Serial 객체 = UART0, TX=GPIO1/RX=GPIO3, **보드와 시리얼 모니터 속도 일치**, 줄바꿈 옵션 '\n'(0x0A)/'\r'(0x0D), indexOf -1, substring 끝 인덱스 미포함, toInt는 정수로 시작해야 함.
- 실기 대비 USB 준비물: ① 보드 매니저 URL 및 보드 선택 경로 메모(인터넷 불가 → **esp8266 코어 3.1.2 오프라인 설치 상태** 사전 확인 필요), ② `@...#...!` 파싱(CH01-11) + `readStringUntil('\n')`(CH01-16) + `millis()` 논블로킹(CH01-14) 조합은 LoRa(RYLR896 AT 응답 "+RCV=..." 파싱), 블루투스, 12장 시리얼 제어와 바로 결합 가능.
- LoRa 모듈을 SoftwareSerial로 쓸 경우 GPIO 6~11 사용 금지, D0는 인터럽트 불가(SoftwareSerial RX에 부적합), D3/D4/D8은 부팅 핀(원문 외 참고) → RX/TX 핀 선택 시 주의. HW Serial(GPIO1/3)은 USB 업로드·모니터와 공유.
- 온보드 LED(D4=GPIO2)는 TXD1과 공유, 부논리 — 상태 표시 LED로 즉시 활용 가능.
- 줄바꿈 옵션을 "새줄"로 맞추는 것이 교재 실험 1-8의 전제. Both NL & CR이면 '\r' 잔존 → 문자열 비교 시 `trim()` 고려.

## 6. 미확인 목록
| 위치 | 사유 |
|---|---|
| 강의 p.5 / 교재 그림 1.11 ESP8266_LED 15행 이후 | 스크린샷 화면 밖 (외부 "오프보드 LED" 핀 정의 여부 미확인) |
| 강의 p.8 WebServer 스케치 1~66행, 82행 이후 | 스크린샷 화면 밖 |
| 강의 p.13 / 교재 그림 1.22 SerialMonitor_LED 14행 | 하단 잘림으로 판독불가 (15행 이후 화면 밖) |
| 강의 p.15 / 교재 그림 1.23 ChArraytoString 14행 이후(loop 본문) | 화면 밖 |
| 교재 그림 1.13·1.16 Blink 1~15행, 16행 일부 | 화면 밖/잘림 (표준 예제 헤더로 추정되나 미확인) |
| 교재 그림 1.20·1.21 내 축소 IDE 화면 코드 | 해상도 부족으로 판독 불가 (다른 그림과 같은 스케치로 보임) |

## 7. 교과운영 요약 (`[교과운영]사물인터넷및실습(2026년2학기).pdf`, 14p)
- 교과명: 사물인터넷및실습 (IoT & Lab.), 한국기술교육대학교, 담당 김한종 교수(연구실 A404), 조교 "2명(?)". (연락처는 원문 p.2 참조)
- **교재**: "ESP8266과 MQTT 통신으로 만드는 사물인터넷 세상" (김한종 저, 가람) — "ESP8266을 이용하여 센서 및 무선통신 모듈 제어". 강의노트: lms.koreatech.ac.kr. "강의노트 및 교재를 활용하여 실습 수행".
- **교과목표**: IoT 5요소(S-D-N-P-S) 모두 학습. 디바이스 ESP8266 NodeMCU, 센서·직렬 인터페이스(I2C, SPI)·무선통신 모듈(블루투스, LoRa) 제어, MQTT로 플랫폼 서버 전송, 스마트폰 앱으로 모니터링·제어.
- **운영**: 블렌디드 학습 + NCS 기반. 이론 합반, 실습 분반, **성적은 합반으로 부여**(빨간 밑줄). 학생: 동영상 선행 학습 → 이론시간 심화학습·질의응답 → 실습시간 실습·과제 수행 및 수업실습평가(No Report). 교수: 이론시간 질의응답 및 차주 강의 요약, 실습시간 과제 출제 및 수업실습평가 → "학생 주도로 교과 운영". 진행: **화요일 실습, 수요일 다음 주 강의 요약, 다음 주 월요일까지 온라인 강의 청취**.
- **NCS**: 직무 임베디드SW엔지니어링, 능력단위 2001020325_19v2 "오픈 플랫폼 활용" 3수준 120시간. 요소 ① 오픈 플랫폼 개발 환경 구축하기(19v2.1, 수행준거 1.6) ② 오픈 플랫폼 디바이스 제어하기(19v2.2, 수행준거 2.1~2.4: C언어 SW 구현, 네트워크 기술 적용, 컴파일 오류·경고 제거). 체크리스트: 아우누리 → 학사 → NCS 학사 → 체크리스트 입력.
- **성적**: 중간시험 25 / 기말시험 25 / **기말실습평가 25** / 수업실습평가 12 (No Report) / 출석 13 (온라인 7: 지각(80% 이하)·결석(35% 이하) → 결석 -1, 지각 -0.5 / 오프라인 6: 결석(출석 부를 때 없으면)·지각(50분 이전) → 결석 -1, 지각 -0.5).
- **1주 할 일**: 화(9/1) 실습환경구축 실습, 수(9/2) 이론시간 2주 강의 요약, 9/7(월) 23:00까지 2주 온라인 강의 청취.
- **주차별 온라인 강의 계획서 (p.14) ↔ 강의 PDF ↔ 교재 장** (PDF·교재 대응은 제목 기준 추정)

| 주차 | 회차명 | 재생시간 | 학습기간 (마감 11:00) | 출석인정 | 강의 PDF | 교재 장 |
|---|---|---|---|---|---|---|
| 1 | 교과개요 및 개발환경구축 | – | – | – | [교과운영], [1주] 개발환경구축및시리얼통신 | 1장 |
| 2 | 사물인터넷과 ESP8266MCU | 40:18 | 2026.9.1~9.7 | 9.8 | [2주] ESP8266 NodeMCU | 2장 WiFi |
| 3 | MQTT 프로토콜 | 46:51 | 9.9~9.14 | 9.15 | [3주] MQTT 프로토콜 | 3장 |
| 4 | MQTT통신을 이용한 디지털 출력 제어 | 37:08 | 9.16~9.21 | 9.22 | [4주] 디지털출력 | 4장 |
| 5 | MQTT통신을 이용한 디지털 입력 제어 | 37:39 | 9.23~9.28 | 9.29 | [5주] 디지털입력 | 5장 |
| 6 | MQTT통신을 이용한 아날로그 입력 제어 | 44:54 | 9.30~10.5 | 10.6 | [6주] 아날로그입력 | 6장 |
| 7 | MQTT통신을 이용한 아날로그 출력 제어 | 36:44 | 10.7~10.12 | 10.13 | [7주] 아날로그출력, [7주차 추가] RGB LED | 7장 |
| 8 | 중간고사 | – | – | – | – | – |
| 9 | MQTT통신과 NodeMCU 하드웨어 인터럽트 | 36:19 | 10.14~10.26 | 10.27 | [9주] 하드웨어인터럽트 | 8장 |
| 10 | MQTT통신과 NodeMCU 타이머 인터럽트 | 39:29 | 10.28~11.2 | 11.3 | [10주] 타이머인터럽트 | 9장 |
| 11 | MQTT통신과 NodeMCU I2C통신 | 52:47 | 11.4~11.9 | 11.10 | [11주] I2C통신 | 10장 |
| 12 | MQTT통신과 NodeMCU 시리얼통신 | 37:01 | 11.11~11.16 | 11.17 | [12주] 시리얼통신_BT | 12장(+13장 BT) |
| 13 | MQTT통신 및 LoRa통신 | 53:37 | 11.18~11.23 | 11.24 | [13주] LoRa | 14장 |
| 14 | MQTT통신 및 NodeMCU 수면모드 | 41:26 | 11.25~11.30 | 12.1 | [14주] 수면모드 | 15장 |
| 15 | 실습평가 및 기말고사 | – | – | – | – | – |

- 교재 11장(SPI RFID/NFC)은 주차 계획표에 대응 회차 없음. 시험 관련 원문 메모는 성적 배점(기말실습평가 25점)과 15주 "실습평가 및 기말고사" 외 별도 출제 범위 언급 없음.
