# CH14 ESP8266 NodeMCU 로라(LoRa) 통신을 활용한 센서 제어 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[13주] 사물인터넷및실습_LoRa.pdf`, 총 50쪽, **p.1~50 전부 확인**
  - Read 도구의 PDF 렌더링(pdftoppm 없음)이 안 돼서 Windows.Data.Pdf로 PNG 렌더링해 확인함(scratchpad `lec13\`). p.12~39, 42~50은 원 해상도 1장씩, p.3~11, 40~41은 축소본(3장 묶음)으로 확인.
  - 대조용 텍스트 `_text/[13주] 사물인터넷및실습_LoRa.txt`와 코드 기호를 대조함.
- 교재: 제14장 "ESP8266 NodeMCU 로라(LoRa) 통신을 활용한 센서 제어"
  - 14.1 LoRa(Long Range) 통신 / 14.2 RYLR896 LoRa 모듈 / 14.3 NodeMCU 시리얼 통신과 LoRa 통신을 활용한 센서 제어 실습(실험 14-1, 14-2, 14-3) / 14.4 MQTT 프로토콜을 사용하여 LoRa 네트워크에서 센서 제어 실습(실험 14-4)
  - 인쇄 쪽수 **402~448**, PDF **p410~p456**. 오프셋(+8) 맞음. p457 = 15장(수면모드) 시작(교재 449쪽)이라 14장 끝은 p456으로 확인함.
  - 47쪽 전부 확인. 이론 쪽은 2쪽 묶음 축소본으로, 코드·시리얼 화면 쪽(p426, 429~430, 432, 435~438, 440~446, 447~448, 451~454, 456)은 원 해상도로 잘라서 확인.
- 교재 14장 "실험에 필요한 부품"(p.402): **LoRa 모듈(RYLR896) 2개, 온습도센서 DHT22 1개**.

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **무선 네트워크 분류**: WPAN(10m 이내, Bluetooth/ZigBee 802.15.x) / WLAN(100m, 최대 9.6Gbps IEEE 802.11ax, WiFi) / WWAN(3G·LTE·5G, 교재만) / **LPWAN = Low Power Wide Area Network**: 저전력 장거리, 데이터 전송 속도는 낮음, **거리 15km 범위, 배터리 수명 10년 이상**.
  - 면허 대역: LTE-M, NB-IoT (KT, LG U+). 3GPP가 제안, 기존 LTE 망 활용, 모듈 가격·사용료가 LoRa보다 높음.
  - 비면허 대역: **LoRa (SKT)**, Sigfox. 전파 도달거리 15km 이상, 전력 매우 적음, 모듈 가격·사용료 낮음.
- **LoRa**: Long Range의 약자. 저전력 장거리(LPWAN) 무선통신 기술(변조 기술). **2012년 Semtech이 프랑스 Cycleo SAS에서 인수**. **15km 이상, 최대 1백만 노드**. 저전력·장거리 조합 때문에 **데이터 전송률은 최대 50Kbps**로 제한(교재: 0.3kbps~50kbps, 대역폭 125/250/500kHz).
  - **ISM(Industrial, Scientific, and Medical Radio Band) 비면허 대역**에서 동작. 유럽 868MHz, 북미 915MHz, **국내 920MHz 대역(920.9~923.3MHz)**.
- **LoRa와 LoRaWAN**: LoRa = Semtech이 가진 물리 계층(PHY) 변조 기술(IEEE 802.15.4a의 CSS에서 파생). LoRaWAN = LoRa 위의 광역 네트워크 프로토콜. 링크 계층(MAC)에 속하고 **LoRa Alliance**가 규정(Class A/B/C).
- **LoRa 네트워크 구조**: 엔드 노드(End Node/센서 노드) → 게이트웨이(Gateway, LoRa AP 역할) → 네트워크 서버(중복 데이터 필터링, 수신 상태가 가장 좋은 게이트웨이 결정) → 응용 서버.
- **CSS(Chirp Spread Spectrum, 첩 대역확산)**: 선형으로 주파수가 바뀌는 첩 신호를 반송파로 사용. up-chirp(주파수 증가) / down-chirp(주파수 감소). 가로폭 = 대역폭(BW), 세로폭(심볼 간격)은 **확산계수 SF(7~12)**로 결정.
  - 심볼 하나에 들어가는 비트 수 = SF. 심볼 하나는 2^SF 칩 → **심볼율 = BW/2^SF = Rc/2^SF**.
  - **SF가 커지면**: 심볼율 감소·심볼 구간 증가, **데이터 전송률(DR) 감소**, **ToA(Time on Air, 전송시간) 증가 → 전력소모 증가**, **통신거리 증가**.
  - KR920 데이터 전송률 표: DR0=SF12/125kHz 250bps, DR1=SF11 440, DR2=SF10 980, DR3=SF9 1760, DR4=SF8 3125, DR5=SF7 5470bps.
- **LoRa 패킷**: Preamble(LoRa 패킷인지 확인, 업 첩 N개, 그림상 8 up-chirps) + Sync message(패킷 시작을 알림, 다운 첩 2개) + Payload + CRC(only in uplink).
- **국내 채널표(KR920-923)**: 중심주파수 920.9~923.3MHz(0.2MHz 간격, 13채널), BW 125kHz, EIRP 엔드디바이스 10dBm(920.9~921.9)/14dBm(922.1~923.3), 게이트웨이 23dBm. 기본 채널 922.1/922.3/922.5MHz(DR0~5).
- **RYLR896 모듈(REYAX)**: **Semtech SX1276 엔진**, 블로킹 내성 우수, 수신 전류 낮음, 고감도, **AT 명령으로 제어(AT 명령은 "\r\n"으로 종료)**, **디폴트 전송률 115200bps**, 127dB 다이나믹 레인지 RSSI, PCB 통합 안테나, **AES128 데이터 암호화**, **국내 920MHz ISM 대역(920.9~923.3MHz)에 맞춰 RF 주파수 설정 가능**. NCC·FCC 인증(교재).
  - **핀**: 1 VDDC **3.3V (3.6V max)** / 2 /NRST 리셋(active LOW) / 3 TXD UART 송신(3.3V 레벨) / 4 RXD UART 수신(3.3V 레벨) / 5 NC / 6 GND.
- **AT 커맨드 사용 순서(강조 박스)**: ① AT+ADDRESS 모듈 주소(송신기·수신기의 ID) ② AT+NETWORKID 네트워크 ID ③ AT+BAND RF 주파수(송신기와 수신기가 같아야 함) ④ AT+PARAMETER RF 파라미터 ⑤ AT+SEND 지정 주소로 데이터 전송.
- **AT 명령 주의사항(박스)**: 모든 AT 명령은 "\r\n"으로 종료 / 명령 끝에 "?"를 붙이면 현재 설정값 확인 / **다음 AT 명령은 모듈이 +OK로 응답할 때까지 기다려야 함**.
- **SoftwareSerial**: NodeMCU는 UART0(TXD0/RXD0: PC 업로드·시리얼 모니터용)과 UART1(송신만, TXD1=GPIO2/D4) 두 개. 시리얼 포트가 더 필요하면 **SoftwareSerial 라이브러리로 소프트웨어 직렬 포트 구현**.
  - `#include <SoftwareSerial.h>` / `SoftwareSerial 객체명(Rx_PIN, Tx_PIN);` → `SoftwareSerial Serial2(12, 14);` / `Serial2.begin(115200);` / `Serial2.read(); Serial2.print(cmd);`
- 교수님 헬퍼 함수 원형: **`String sendData(String command, const int timeout, boolean debug)`**. command를 Serial2로 보내고 timeout(ms) 동안 응답을 모아 String으로 반환, debug가 true면 Serial에 출력. 모든 예제에서 `sendData("AT...\r\n",300,DEBUG)` 형태로 사용(timeout 300ms, `#define DEBUG true`).

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH14-01 | SoftwareSerial 사용법(부분 코드) | 강의 p.24~25 / 교재 p.418 | NodeMCU | SoftwareSerial | RxPin 12=D6, TxPin 14=D5 | SoftwareSerial(), begin, read, print | 일부 / `CH14-01_SoftwareSerialSnippet_lec.txt`, `_book.txt` (교재판은 `#define TxPin14` 오타) | 아니오 | 모든 LoRa 실습의 기본 |
| CH14-02 | [실습 1]/실험 14-1 AT 커맨드를 사용한 LoRa 모듈 설정 변경 (시리얼 모니터↔LoRa 중계) | 강의 p.28~32 / 교재 p.420~425 (스케치 ESP8266_RYLR_ATcommand) | NodeMCU 1, Micro 5pin USB 1, RYLR896(강의 준비물 표엔 2개) | SoftwareSerial | 아래 3장 회로표 | Serial↔Serial2 바이트 중계 | 전체 / `CH14-02_ATcommand_lec.txt`, `_book.txt` (로직 동일, 주석·조판 오타만 다름) | 아니오 | **시험 "시리얼 모니터 두 개로 보드끼리 대화"를 손으로 AT+SEND 쳐서 할 수 있음** |
| CH14-03 | [실습 2]/실험 14-2 엔드 노드: 2초마다 "Welcome to Koreatech N" 송신 | 강의 p.33~35, 39 / 교재 p.425~428, 431 (ESP8266_RYLR_Tx_SimpleMessage) | NodeMCU, RYLR896 | SoftwareSerial | 동일, LoRa 주소 115 | sendData, millis, AT+SEND | 전체 / `CH14-03_TxSimpleMessage_lec.txt`, `_book.txt` (문자열 공백 차이) | 아니오 | 주기 송신 틀(센서값 송신으로 변형) |
| CH14-04 | [실습 2]/실험 14-2 게이트웨이: +RCV 수신·파싱 출력 | 강의 p.33, 36~39 / 교재 p.428~431 (ESP8266_RYLR_Rx_SimpleMessage) | NodeMCU, RYLR896 | SoftwareSerial | 동일, LoRa 주소 116 | readStringUntil('\n'), startsWith, indexOf, substring | 전체 / `CH14-04_RxSimpleMessage_lec.txt`, `_book.txt` ("LoRa Ready" 공백 차이) | 아니오 | +RCV 파싱 → 명령 분기 |
| CH14-05 | 실험 14-3 양방향 전송 — 엔드 노드(DHT22 + 온보드 LED 제어) | 교재 p.431~435 (ESP8266_RYLR_Tx_biDirectionComm) — **강의에 없음** | NodeMCU, RYLR896, **DHT22** | SoftwareSerial, **DHT.h** | LoRa 동일(주소 115), DHT22 DATA→D7(GPIO13), LED_BUILTIN(D4/GPIO2, 부논리) | dht.readHumidity/readTemperature, isnan, rxData 비교 분기 | 전체 / `CH14-05_TxBiDirection_book.txt` | 아니오 | **원격 명령→센서값 회신, 원격 LED 제어** (시험 출제 유력 패턴) |
| CH14-06 | 실험 14-3 양방향 전송 — 게이트웨이(시리얼 모니터 입력을 LoRa로 송신 + 응답 수신) | 교재 p.436~440 (ESP8266_RYLR_Rx_biDirectionComm) — **강의에 없음** | NodeMCU, RYLR896 | SoftwareSerial | LoRa 동일(주소 116) | Serial.readStringUntil('\n'), AT+SEND=115 | 전체 / `CH14-06_RxBiDirection_book.txt` | 아니오 | 시리얼 모니터 채팅/명령 전송 |
| CH14-07 | [MQTT 실습]/실험 14-4 LoRa 엔드 노드 → 게이트웨이 → MQTT 브로커 → 대시보드 | 강의 p.40~50 / 교재 p.440~448 | NodeMCU 2, RYLR896 2, 스마트폰 MQTT Dashboard 앱 | ESP8266WiFi, PubSubClient, SoftwareSerial | LoRa 동일(게이트웨이 116) | setup_wifi, reconnect, publishMessage, client.publish | 전체 / `CH14-07_MqttLoRaGateway_lec.txt`, `_book.txt` (강의판 `inTopic` 미선언 오류). 엔드 노드는 CH14-03 그대로 | **예**(WiFi+MQTT, 시험장에선 불가) | LoRa→MQTT 게이트웨이 |

## 3. 실습별 상세

### 공통 하드웨어 — RYLR896 ↔ NodeMCU 배선 (강의 p.26/30/33, 교재 그림 14.9/14.11/14.26/14.28)
| RYLR896 핀 | 연결 대상 (NodeMCU 라벨(GPIO)) | 비고 |
|---|---|---|
| 1 VDD(VDDC) | **3.3V** | 3.6V max. 5V(VIN) 연결 금지 |
| 2 NRST | 연결 안 함 | active LOW 리셋 |
| 3 TXD (모듈 송신) | **D6 (GPIO12) = RxPin** | 교차 연결 |
| 4 RXD (모듈 수신) | **D5 (GPIO14) = TxPin** | 교차 연결 |
| 5 NC | 연결 안 함 | |
| 6 GND | GND | 회로도에 접지 기호 |
- 강의 p.26 회로도를 확대해서 확인함: 3.3V→VDD, "TxPin D5(GPIO14)"→RxD, "RxPin D6(GPIO12)"→TxD. 교재 p.419: "송수신 선을 교차 연결".
- PC ↔ NodeMCU: USB(하드웨어 Serial, UART0). NodeMCU ↔ LoRa: SoftwareSerial `Serial2(12,14)`. 둘 다 **115200bps**.
- **보드 수**: [실습 1]은 NodeMCU 1대(강의 준비물 표는 LoRa 모듈만 2개로 적혀 있음). [실습 2]/14-3/MQTT는 **NodeMCU 2대 + RYLR896 2개, PC(시리얼 모니터) 각각 연결** — 엔드 노드 **주소 115**, 게이트웨이 **주소 116**. 강의 p.39 화면에서 엔드 노드는 COM10, 게이트웨이는 COM7.
- 설명용 예시(강의 p.27, 교재 그림 14.10): 엔드 노드 주소 60, 게이트웨이 주소 50. 엔드 노드가 `AT+SEND=50,5,HELLO` → 게이트웨이에는 `+RCV=60,5,HELLO,-95,39`. 반대로 게이트웨이가 `AT+SEND=60,5,KOREA` → 엔드 노드에는 `+RCV=50,5,KOREA,-99,40`.

### CH14-01 SoftwareSerial 사용법
- 내용은 1장 참조. 강의/교재 박스 코드는 같지만 **교재 p.418은 `#define TxPin14`(공백 누락 오타)**, 주석 "인스턴스 생성"과 "객체 생성"이 다름.
- 원문에 SoftwareSerial 115200bps 사용에 대한 경고는 **없음**. 모든 실습이 SoftwareSerial 115200을 그대로 씀.

### CH14-02 [실습 1]/실험 14-1 AT 커맨드를 사용한 LoRa 모듈 설정 변경
- 실습 개요(강의 p.29): AT 커맨드로 LoRa 모듈 설정을 바꾸는 방법 학습, LoRa 네트워크를 구성해 엔드 노드에서 게이트웨이로 문자열 보내는 방법 학습.
- 요구사항(강의 p.30 원문): ■ NodeMCU 시리얼 포트(Serial)를 컴퓨터에 연결: **시리얼 모니터 줄바꿈 옵션 "Both NL & CR", 통신속도 115200** ■ 소프트웨어 시리얼로 Tx 핀은 GPIO14(D5), Rx 핀은 GPIO12(D6). **LoRa 모듈 디폴트 전송률은 115200bps** ■ 동작: 시리얼 모니터 입력창에 AT 커맨드를 넣어 NodeMCU로 보내면 NodeMCU가 LoRa 모듈로 전송, LoRa 응답을 받아 시리얼 모니터에 표시.
- 코드 동작: `Serial2.available()>0`이면 한 바이트씩 읽어 `Serial.print(ch)`. `Serial.available()>0`이면 String cmd에 모아 `Serial2.print(cmd)`. 줄바꿈 옵션이 CR+LF라서 cmd 끝에 "\r\n"이 자동으로 붙음 → AT 명령 종료 조건 충족.
- **설정변경 실험 표(강의 p.32 / 교재 p.423)** — 시리얼 모니터에 차례로 입력:

| 입력 | 응답 | 설명 |
|---|---|---|
| AT | +OK | LoRa 모듈 테스트(UART 연결 확인) |
| AT+RESET | +RESET / +READY | 모듈 리셋 |
| AT+PARAMETER=10,7,1,7 | +OK | RF 파라미터 설정 |
| AT+BAND=920900000 | +OK | 국내 920MHz ISM 대역 중 RF 주파수를 920.9MHz로 |
| AT+ADDRESS=115 | +OK | 모듈 주소 115 |
| AT+NETWORKID=6 | +OK | 네트워크 ID 6 |
| (주) 시리얼 모니터 줄바꿈 옵션 "Both NL & CR" | | |

- 교재 시리얼 화면(그림 14.12~14.25, PDF p431~432 확대 판독):
  - 14.12 입력 `AT` → 14.13 `+OK`
  - 14.14 입력 `AT+RESET`(출력창엔 앞의 +OK 남아 있음) → 14.15 **`+RESET�+READY`** (+RESET과 +READY 사이에 깨진 문자 1개가 찍힘)
  - 14.16 `AT+PARAMETER=10,7,1,7` → 14.17 `+OK` / 14.18 `AT+BAND=920900000` → 14.19 `+OK` / 14.20 `AT+ADDRESS=115` → 14.21 `+OK` / 14.22 `AT+NETWORKID=6` → 14.23 `+OK`
  - 설정 확인: 14.24 입력 `AT+BAND?` → 14.25 **`+BAND=920900000`**
- 강의와 교재 차이: 로직 같음. 교재 코드 조판 오타 `voidsetup()`, `voidloop()`, `charch=`(공백 누락).

### CH14-03 [실습 2]/실험 14-2 엔드 노드 (송신, 주소 115)
- 요구사항(강의 p.33 / 교재 p.425~426): ● 엔드 노드에서 **2초마다** 게이트웨이로 문자열 **"Welcome to Koreatech 숫자!"** 전송, **숫자는 1씩 증가** ● **프로그램 안에서 LoRa 모듈을 설정하도록 수정**(실습 1은 손으로 설정) ● LoRa 네트워크: 엔드 노드 주소 **115**, 게이트웨이 주소 **116**, RF 주파수 **920.9MHz**, 네트워크 ID **6**, LoRa 모듈 디폴트 전송률 115200bps, PC 시리얼 모니터 115200bps. 교재 추가 문구: "게이트웨이에서는 문자열을 받아 시리얼 모니터에 출력".
- 동작: setup에서 sendData로 AT, AT+RESET, AT+PARAMETER=10,7,1,7, AT+BAND=920900000, AT+ADDRESS=115, AT+NETWORKID=6 (각 300ms 대기) → "LoRa Ready !!". loop는 `millis()-lastTime > 2000`마다 `++value`, `message="Welcome to Koreatech "+(String)value`, `Serial2.print("AT+SEND=116,"+길이+","+message+"\r\n")`, 같은 문자열을 Serial.println(끝의 \r\n 때문에 모니터에 빈 줄이 하나 더 생김).
- 출력 예(강의 p.39 = 교재 그림 14.27, 엔드 노드 모니터 "새 줄", 115200):
  ```
  AT+SEND=116,22,Welcome to Koreatech 2
  (빈 줄)
  AT+SEND=116,22,Welcome to Koreatech 3
  ...
  AT+SEND=116,22,Welcome to Koreatech 8
  ```
- 차이: **요구사항 문구는 "숫자!"(느낌표)지만 코드엔 느낌표 없음**. **강의 코드 `"Welcome to Koreatech "`(공백 있음, 22바이트) / 교재 코드 `"Welcome to Koreatech"`(공백 없음)**. 교재 그림 14.35도 "Welcome to Koreatech410"(23바이트). 교재 실험 결과 문구는 "22바이트"라고 하고 강의와 같은 그림 14.27을 씀(교재 안에서 서로 안 맞음). 교재 setup 주석 "LoRa모듈과 통신속도를 초기값(115200)으로 설정".
- ESP8266 주의: `value`가 1자리→2자리→3자리로 늘면 길이가 바뀌는데, 코드가 `message.length()`로 계산하므로 문제없음.

### CH14-04 [실습 2]/실험 14-2 게이트웨이 (수신, 주소 116)
- 동작: setup은 주소 116만 다르고 나머지 같음. loop: `Serial2.available()`이면 `rcvString = Serial2.readStringUntil('\n')` → 대시 28개, "수신 데이터 스트링 : "+rcvString, "수신 데이터 스트링 길이 : "+길이 출력 → `startsWith("+RCV=")`이면 콤마 위치로 TxAddress/dataLength/rxData 추출 → "Rx Data (Payload) : "+rxData, 대시 출력. (파싱 세부는 9장)
- **주의**: 이 게이트웨이 코드는 "+RCV="가 아닌 줄(setup 이후의 +OK 등)도 "수신 데이터 스트링 : +OK" 형태로 찍음(길이 출력이 startsWith 검사보다 앞에 있음).
- 출력 예(강의 p.39 / 그림 14.27, 게이트웨이 모니터 "Both NL & CR", 115200, COM7):
  ```
  ----------------------------
  수신 데이터 스트링 : +RCV=115,22,Welcome to Koreatech 6,-38,42
  수신 데이터 스트링 길이 : 42
  Rx Data (Payload) : Welcome to Koreatech 6
  ----------------------------
  ----------------------------
  수신 데이터 스트링 : +RCV=115,22,Welcome to Koreatech 7,-38,42
  수신 데이터 스트링 길이 : 42
  Rx Data (Payload) : Welcome to Koreatech 7
  ----------------------------
  ----------------------------
  수신 데이터 스트링 : +RCV=115,22,Welcome to Koreatech 8,-37,40
  수신 데이터 스트링 길이 : 42
  Rx Data (Payload) : Welcome to Koreatech 8
  ----------------------------
  ```
  - 눈에 보이는 문자열은 41자인데 길이가 42 → **readStringUntil('\n')가 끝의 '\r'을 남김**(모듈 출력이 "\r\n"으로 끝남). 실험 14-3 화면(25/22/58)도 모두 +1이라 이 해석과 맞음.
- 차이: 교재 `"LoRaReady !!"`(공백 없음), 강의 `"LoRa Ready !!"`. 파싱부 주석이 교재에선 별도 줄.

### CH14-05 실험 14-3 양방향 전송 — 엔드 노드 (교재 전용, 주소 115)
- 요구사항(교재 p.431~432 원문): • 게이트웨이에서 엔드 노드의 센서를 제어하고 엔드 노드가 보낸 센서 값을 게이트웨이에 표시하는 양방향 데이터 전송 실험 • LoRa 네트워크: 엔드 노드 115, 게이트웨이 116, RF 920.9MHz, 네트워크 ID 6, LoRa 115200bps, PC 115200bps • **엔드 노드에 DHT22 온습도 센서를 연결하고 D4(GPIO2)의 온보드 LED(LED_BUILTIN 상수로 접근)를 사용** • **게이트웨이는 엔드 노드로 보낼 문자열을 시리얼 모니터에서 받는데, 줄바꿈 옵션을 "새줄"로 설정** • 게이트웨이 모니터에 **"DHT"** 입력 → 엔드 노드가 온습도를 읽어 게이트웨이로 전송 → 게이트웨이는 온도·습도를 모니터에 출력 • **"LED ON"** → 엔드 노드 온보드 LED 켜짐 • **"LED OFF"** → LED 꺼짐.
- 회로(그림 14.28, 확대 판독):

| 부품 핀 | NodeMCU |
|---|---|
| DHT22 1 전원 | 3.3V |
| DHT22 2 출력(DATA) | **D7 (GPIO13)** |
| DHT22 3 NC | - |
| DHT22 4 GND | GND |
| 온보드 LED | D4 (GPIO2), 3.3V 쪽에 연결(부논리: LOW=켜짐) |
| RYLR896 | 공통 배선표와 같음(D5/D6/3.3V/GND) |

- 코드 요점: `#include "DHT.h"`, `const int DHTPin=13;`, `#define DHTType DHT22`, `DHT dht(DHTPin, DHTType);`, setup에서 `pinMode(DHTPin, INPUT)`, `Serial.println("DHT22 test!")`, `dht.begin()`, `pinMode(LED_BUILTIN, OUTPUT)`, `digitalWrite(LED_BUILTIN, HIGH)`(끄기). loop에서 +RCV 파싱 후 `rxData == "DHT"`면 습도·온도를 읽고 `isnan` 검사(실패 시 "DHT 센서 읽기 실패 !"를 찍고 return), `tempHumidString="<Temperature: "+(String) temp+" / "+"Humidity: "+(String) humid+">"`를 `AT+SEND=116,...`으로 보낸 뒤 `delay(500)` "전송완료를 위해 대기". `"LED ON"`이면 LOW, `"LED OFF"`면 HIGH.
- 출력 예(엔드 노드 모니터 "Both NL & CR"):
  - 그림 14.30: `수신 데이터 스트링 : +RCV=116,6,LED ON,-44,42` / `수신 데이터 스트링 길이 : 25` / `Rx Data : LED ON`
  - 그림 14.32: … `수신 데이터 스트링 : +RCV=116,3,DHT,-50,40` / `수신 데이터 스트링 길이 : 22` / `Rx Data : DHT` / 대시 / `AT+SEND=116,38,<Temperature: 24.70 / Humidity: 31.50>`
  - **화면은 "Rx Data :"인데 코드는 "Rx Data (Payload) : "** → 화면이 다른 판 코드에서 찍힌 것으로 보임.
- 라이브러리: DHT sensor library(Adafruit, "DHT.h"). 버전 언급 없음. `(String) temp`는 소수 둘째 자리까지("24.70").

### CH14-06 실험 14-3 양방향 전송 — 게이트웨이 (교재 전용, 주소 116)
- 코드 요점: loop 앞부분 `while(Serial.available())` → `String command=Serial.readStringUntil('\n')` → `Serial.println(command)` → `Serial2.print("AT+SEND=115,"+(String)command.length()+","+command+"\r\n")` → `delay(300)` → 대시 / 같은 AT 문자열 `Serial.print` / 대시. 뒷부분은 +RCV 수신 파싱(startsWith 검사 **안에서** 출력하는 판).
- 출력 예(게이트웨이 모니터 **"새 줄"**, 115200):
  - 그림 14.29: `LED ON` / 대시 / `AT+SEND=115,6,LED ON` / 대시
  - 그림 14.31: 대시 / `DHT` / 대시 / `AT+SEND=115,3,DHT` / 대시 / 대시 / `수신 데이터 스트링 : +RCV=115,38,<Temperature: 24.70 / Humidity: 31.50>,-37,43` / `수신 데이터 스트링 길이 : 58` / `Rx Data : <Temperature: 24.70 / Humidity: 31.50>` / 대시
  - 교재 본문 p.439의 "AT + SEND = 115,6,DHT"는 **오기**(화면은 115,3,DHT가 맞음).
- **"새 줄" 옵션이 꼭 필요한 이유(원문은 이유 설명 없이 지시만 함, 분석)**: "Both NL & CR"이면 readStringUntil('\n') 결과에 '\r'이 남아 command="LED ON\r"(7바이트) → 엔드 노드 rxData도 "LED ON\r" → `rxData == "LED ON"` 비교 실패.

### CH14-07 [MQTT 실습]/실험 14-4 LoRa → MQTT 대시보드
- 실습 개요(강의 p.41): LoRa 네트워크 엔드 노드에서 게이트웨이로 문자열을 보내고, 게이트웨이는 MQTT로 MQTT 네트워크 클라이언트인 대시보드에 문자열 전송. LoRa 네트워크는 [실습 2]와 같음. MQTT 브로커: 무료 **"test.mosquitto.org"**(또는 **"mqtt-dashboard.com"**). MQTT 클라이언트: NodeMCU와 대시보드 앱.
- MQTT 동작(강의 p.42): 엔드 노드가 2초마다 "Welcome to Koreatech 숫자!" 전송 → LoRa 게이트웨이 NodeMCU가 MQTT 클라이언트가 됨 → **수신 문자열을 페이로드로 해서 토픽 "nodeMCU/LoRa/Text"를 발행** → 대시보드가 구독해 문자 출력. (그림의 "Payload:hello world #숫자"는 다른 장 그림을 재활용한 것으로 보임)
- 엔드 노드: [실습 2] 엔드 노드 프로그램 그대로(강의 p.43 / 교재 p.442).
- 게이트웨이 코드: 1883 포트, `outTopicText = "nodeMCU/LoRa/Text"`, `char publishPayload[50]`, `publishMessage("text", rxData)` → `message.toCharArray(publishPayload, message.length()+1)` → `client.publish(outTopicText, publishPayload)`. clientId = "ESP8266Client-"+random(0xffff) HEX.
- 대시보드(강의 p.49~50 / 교재 p.447): Text widget. Name "수신 메시지"(교재 "LoRa+MQTT 문자수신"), MQTT enable, MQTT connection mosquitto.org, Subscribe to topic **nodeMCU/LoRa/Text**, Font size 18, (Color #000000, Font style Bold — 화면), Show unit disable. **강의 p.50 화면에는 "nodeMCU/LoRA/Text"(A 대문자)로 입력돼 있어 코드 토픽과 다름(MQTT 토픽은 대소문자를 구분함)**.
- 출력 예(교재 그림 14.35): 엔드 노드 `AT+SEND=116,23,Welcome to Koreatech407` … `410`. 게이트웨이:
  ```
  [로라 통신을 통한 수신 데이터 스트링]
  +RCV=115,23,Welcome to Koreatech410,-44,43
  Rx Data (Payload) : Welcome to Koreatech410

  [MQTT 메시지 전송 프로토콜을 사용하여 브로커에 메시지 전송]
  Publish message: Welcome to Koreatech410
  ----------------------------
  ```
  대시보드(그림 14.34): "Welcome to Koreatech410".
- 차이·오류: **강의판 reconnect()의 `client.subscribe(inTopic);` — inTopic 미선언이라 컴파일 오류**(교재판엔 이 줄 없음). 강의판은 mqtt-dashboard.com, 교재판은 test.mosquitto.org인데 대시보드는 mosquitto.org에 연결(강의판은 브로커가 서로 다름). 교재 조판 `StringsendData(`, `"WiFiconnected to "`. 시험장에선 MQTT를 실제로 못 쓰므로 참고용.

## 4. 과제/연습문제/도전과제
- 강의 PDF·교재 14장 어디에도 "과제", "실습 과제", "연습문제", "도전과제"라는 이름의 항목은 **없음**(50쪽 + 47쪽 전부 확인).
- 대신 따라 하는 실습/실험 4개: [실습 1]/실험 14-1, [실습 2]/실험 14-2, (교재 전용) 실험 14-3 양방향, [MQTT 실습]/실험 14-4.
- 실습 2 요구사항의 "숫자!" 느낌표는 코드에 빠져 있음 → 시험에서 "요구사항대로" 하라고 하면 `"Welcome to Koreatech "+(String)value+"!"`로 써야 할 수 있음(분석).

## 5. 시험 대비 메모
- **"시리얼 모니터 창 두 개로 보드끼리 대화"를 해결하는 방법 세 가지(원본 코드 기준)**
  1. CH14-02(ATcommand)를 두 보드에 모두 올리고, 각 모니터("Both NL & CR", 115200)에 손으로 `AT+ADDRESS=115` / `AT+ADDRESS=116`, `AT+NETWORKID=6`, `AT+BAND=920900000`, `AT+PARAMETER=10,7,1,7`을 입력한 뒤 `AT+SEND=116,5,HELLO` 입력 → 상대 모니터에 `+RCV=115,5,HELLO,RSSI,SNR`가 찍힘. 코드 수정 없이 가능.
  2. CH14-06(게이트웨이 biDirection) 구조: 모니터("새 줄")에서 한 줄 입력 → 자동으로 `AT+SEND=상대주소,길이,문자열` 전송. 두 보드 모두에 넣고 주소만 바꾸면(115↔116) 양방향 채팅이 됨.
  3. CH14-03/04: 한쪽은 주기 송신, 다른 쪽은 수신 파싱.
- **꼭 맞춰야 하는 값**: 두 모듈의 **NETWORKID 같게(6)**, **BAND 같게(920900000)**, **PARAMETER 같게(10,7,1,7)**, **ADDRESS는 서로 다르게(115/116)**, AT+SEND의 첫 인자는 **상대방 주소**(0이면 모든 주소로 브로드캐스트). 교재: "동일한 NETWORKID를 설정해야만 서로 통신할 수 있음. 지정된 수신자 주소가 다른 그룹에 속하면 서로 통신할 수 없음. 권장 값 1~15".
- **줄바꿈 옵션**: 손으로 AT 명령 입력 → **"Both NL & CR"**(빨간 글씨로 반복 강조). 코드가 "\r\n"을 직접 붙이고 readStringUntil('\n')로 읽는 경우(14-3 게이트웨이) → **"새 줄"**. 원리는 3장 CH14-06 분석 참고.
- **배선 실수 주의**: 모듈 TXD→D6(RxPin 12), RXD→D5(TxPin 14), VDD는 **3.3V**(최대 3.6V).
- 빨간 글씨/박스로 강조된 것: "AT 명령은 \r\n으로 종료", "디폴트 전송률 115200bps", "국내 920MHz ISM 대역(920.9~923.3MHz)", "RF 주파수 송수신 동일", "<데이터 길이> 최대 240바이트", "시리얼 모니터 줄바꿈 Both NL & CR", "프로그램 안에서 LoRa 모듈을 설정하도록 수정".
- 필기 빈칸 후보: LPWAN 정의/15km/10년, LoRa=Semtech/2012/Cycleo, 50Kbps, 1백만 노드, ISM, 868/915/920.9~923.3MHz, CSS·up/down chirp, SF 7~12와 SF가 커질 때 영향 4가지, 심볼율=BW/2^SF, Preamble/Sync 역할, SX1276, AES128, 127dB RSSI, UART0/UART1(UART1은 송신만), +ERR 코드 의미.
- **다른 장과 묶기**: 14-3의 "명령 문자열 → 센서 읽기/액추에이터 제어 → 결과 회신" 틀에 다른 장 부품(LED, 버튼, 가변저항 analogRead A0, 서보 등)을 끼워 넣는 응용이 나오기 쉬움. 단 **D5/D6(GPIO14/12)은 LoRa가 쓰고, D4(GPIO2)는 온보드 LED, D7(GPIO13)은 14-3에서 DHT22**가 씀. 다른 장 회로와 핀이 겹치는지 확인할 것. A0(아날로그)은 비어 있음.
- 패킷 길이: 모듈은 240바이트 이하만 보냄(+ERR=13). publishPayload[50]이라 MQTT 게이트웨이는 49자를 넘는 페이로드에서 버퍼 오버플로가 날 수 있음.

## 6. 미확인 목록
- 없음(강의 50쪽, 교재 47쪽 모두 판독). 아래만 불확실:
  - 교재 코드의 `Serial.println("-----...")` 대시 개수: 스캔상 약 28개로 판독(강의 텍스트는 정확히 28개).
  - 강의 p.47 `readStringUntil('\n’)`의 닫는 따옴표가 이미지에서 곡선(’)처럼 보임. 텍스트 추출본은 ASCII '로 나옴. 실제 슬라이드 원본 문자 확인 불가 → USB 코드엔 ASCII로.
  - 교재 ssid/password의 별표 개수(원문도 가림 처리).

## 7. 원본 코드 오류·주의점 종합
1. **강의 CH14-07 `client.subscribe(inTopic);` — inTopic 미선언 → 컴파일 오류.** 이 줄을 지우거나 `const char* inTopic=...`를 선언해야 함.
2. 교재 CH14-01 `#define TxPin14`(공백 누락) → TxPin 미정의 컴파일 오류.
3. 교재 조판 공백 누락: `voidsetup()`, `voidloop()`, `charch=`(CH14-02), `StringsendData(`(CH14-07), `"WiFiconnected to "`. 교재 코드는 전부 “ ” 곡선 따옴표와 〈 〉로 인쇄돼 있음 → 그대로 타이핑하면 안 됨.
4. 요구사항 "Welcome to Koreatech 숫자!" vs 코드엔 느낌표 없음. 강의/교재 간 공백 유무가 다름(22 vs 23바이트).
5. 강의 p.17 AT+BAND 예: 설명은 "주파수를 868500000Hz로 설정"인데 명령은 `AT + BAND = 920900000`(교재는 "920900000Hz로 설정"으로 고쳐져 있음). 기본값 표기 "RYLY89x"는 RYLR89x의 오타.
6. 강의/교재 AT+CRFOP 예 `AT + CRFOP = 10]` — 뒤의 `]`는 오타.
7. 교재 p.439 "AT + SEND = 115,6,DHT" → 실제는 115,3,DHT.
8. 교재 그림 14.30~14.32의 "Rx Data :" vs 코드 "Rx Data (Payload) : ".
9. 강의 p.50 대시보드 토픽 "nodeMCU/LoRA/Text" vs 코드 "nodeMCU/LoRa/Text".
10. +RCV 파싱이 콤마 기준이라 **페이로드에 콤마가 있으면 rxData가 잘림**(9장). 14-3의 tempHumidString은 일부러 콤마 대신 " / "를 쓴 형식.
11. `readStringUntil('\n')` 결과 끝에 '\r'이 남음(길이 +1). rxData는 콤마 사이라 영향 없지만 SNR(마지막 필드)을 뽑으면 '\r'이 붙음 → `trim()` 필요.
12. sendData는 고정 300ms 동안 기다림(busy-wait). AT+RESET 뒤 +READY가 300ms 안에 안 오면 다음 응답과 섞일 수 있음. 교재 그림 14.15 `+RESET�+READY`의 깨진 바이트는 리셋 중 SoftwareSerial 수신 잡음으로 추정.
13. ESP8266 SoftwareSerial 115200은 원문에 경고 없음. 수신 중 다른 작업(WiFi 등)이 길면 문자가 빠질 수 있음(일반론, 원문 근거 없음).
14. 강의 [실습 1] 준비물 표: NodeMCU 1개, LoRa 모듈 2개 — 실습 1에 필요한 건 1세트, 실습 2부터 2세트.

## 8. AT 명령 전체 표
(출처: 강의 p.14~23, 교재 p.413~417. 모든 명령은 "\r\n"으로 끝남. "?"를 붙이면 조회. 다음 명령은 +OK를 받은 뒤에)

| # | 명령(구문) | 매개변수·범위 | 기본값 | 예 | 응답 | 조회(?) 응답 |
|---|---|---|---|---|---|---|
| 1 | `AT` | - | - | `AT` | `+OK` | - |
| 2 | `AT+RESET` | 소프트웨어 리셋 | - | `AT+RESET` | `+RESET` 다음 `+READY` | - |
| 3 | `AT+MODE=<매개변수>` | 0: 송신 및 수신 모드 / 1: 수면 모드 | 0 | `AT+MODE=1`(수면모드 설정) | `+OK` | `AT+MODE?` → `+MODE=1` |
| 4 | `AT+IPR=<속도>` | UART 속도 300, 1200, 4800, 9600, 19200, 28800, 38400, 57600, 115200 | **115200** | `AT+IPR=9600` | `+OK` | `AT+IPR?` → `+IPR=9600` |
| 5 | `AT+PARAMETER=<확산계수>,<대역폭>,<부호율>,<프리앰블>` | SF 7~12 / BW 코드 0~9 / CR 1~4 / Preamble 4~7 | SF 12, BW 7(125kHz), CR 1, Preamble 4 | `AT+PARAMETER=7,3,4,5` (SF7, 20.8kHz, CR4, 프리앰블5) / **실습값 `AT+PARAMETER=10,7,1,7`** | `+OK` | `AT+PARAMETER?` → `+PARAMETER=7,3,4,5` |
| 6 | `AT+BAND=<매개변수>` | RF 주파수(Hz). 470000000(기본값: RYLR40x), 915000000(기본값: RYLR89x) | 915000000 | **`AT+BAND=920900000`** | `+OK` | `AT+BAND?` → `+BAND=920900000` |
| 7 | `AT+ADDRESS=<주소>` | 0~65535 | 0 | `AT+ADDRESS=120` / 실습 115, 116 | `+OK` | `AT+ADDRESS?` → `+ADDRESS=120` |
| 8 | `AT+NETWORKID=<네트워크 ID>` | 0~16. "0"은 LoRa 공용 ID라 구별용으로 권장 안 함(교재: 권장 1~15) | 0 | `AT+NETWORKID=6` | `+OK` | `AT+NETWORKID?` → `+NETWORK=6` (응답 이름이 NETWORK) |
| 9 | `AT+CPIN=<암호>` (강의에만 있음) | 32자 AES128 암호, 00000000000000000000000000000001 ~ FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF. 같은 암호끼리만 데이터를 인식, 다시 설정하면 이전 암호는 사라짐 | - | `AT+CPIN=FABC0002EEDCAA90FABC0002EEDCAA90` | `+OK` | `AT+CPIN?` → `+CPIN=FABC0002EEDCAA90FABC0002EEDCAA90` |
| 10 | `AT+CRFOP=<전원>` | RF 출력 0~15 (15:15dBm … 01:1dBm, 00:0dBm) | 15 (15dBm) | `AT+CRFOP=10` (원문 `10]` 오타) | `+OK` | `AT+CRFOP?` → `+CRFOP=10` |
| 11 | `AT+SEND=<수신 주소>,<데이터 길이>,<데이터>` | 수신 주소 0~65535(**0이면 모든 주소로 전송**), 길이 **최대 240바이트**, 데이터 ASCII | - | `AT+SEND=50,5,HELLO` / 실습 `AT+SEND=116,22,Welcome to Koreatech 2` | `+OK` | `AT+SEND?` → `+SEND=50,5,HELLO` |
| 12 | `+RCV=<송신기주소>,<길이>,<데이터>,<RSSI>,<SNR>` (수신 시 모듈이 자동으로 출력) | 주소=송신기 주소 ID, 길이=데이터 길이, RSSI=수신 신호 강도, SNR=신호 대 잡음비 | - | `+RCV=50,5,HELLO,-99,40` (ID 50이 보낸 5바이트 HELLO, RSSI -99dBm, SNR 40) | - | - |
| 13 | `AT+VER?` | 펌웨어 버전 | - | `AT+VER?` | `+VER=RYLR406_Vx.x.x`(RYLR40x) / `+VER=RYLR89C_Vx.x.x`(RYLR89x) | - |
| 14 | `AT+FACTORY` | 모든 매개변수를 제조사 기본값으로: BAND 915MHz, UART 115200, SF 12, BW 125kHz, 코딩 속도(CR) 1, 프리앰블 길이 4, 네트워크 ID 0, CRFOP 15 | - | `AT+FACTORY` | `+FACTORY` | - |
| 15 | 기타 메시지(교재만) | After RESET | - | - | `+READY` | - |

- **AT+PARAMETER 대역폭 코드**: 0: 7.8kHz(권장 사양 이상 권장) / 1: 10.4kHz(권장 사양 이상 권장) / 2: 15.6kHz / 3: 20.8kHz / 4: 31.25kHz / 5: 41.7kHz / 6: 62.5kHz / **7: 125kHz(기본값)** / 8: 250kHz / 9: 500kHz.
- **AT+PARAMETER 필드 의미**(강의 p.16 오른쪽 메모 + 교재 p.412):
  - `<확산계수 SF>` 7~12: SF가 클수록 감도가 좋아지지만 전송 시간이 길어짐 → 심볼율↓·심볼 구간↑, DR↓, ToA↑→전력소모↑, 통신거리↑.
  - `<대역폭 BW>`: 125kHz 사용(KR920 표).
  - `<부호율 CR(Coding Rate)>` 1~4: **CR = 4/(4+CR)**, CR=1이면 R=4/5. 1로 두면 코딩 속도가 가장 빠름.
  - `<프리앰블(Programmed Preamble)>` 4~7: 프리앰블 코드가 크면 데이터를 잃을 가능성이 줄어듦. 일반적으로 전송 시간이 허락하면 10을 넘게 설정할 수 있음(교재 원문. 표의 범위 4~7과 서로 안 맞음).
  - **실습값 `10,7,1,7` = SF10, BW 125kHz, CR 4/5, 프리앰블 7.** 송신기와 수신기가 같은 값이어야 함.
- 교재 p.412: AT+SEND 사용 시 "모듈 프로그램 때문에 페이로드가 실제 데이터 길이보다 8바이트 늘어남".
- **오류 결과 코드**(강의 p.23 / 교재 p.417):

| 응답 | 의미 |
|---|---|
| +ERR=1 | AT 명령 끝에 "enter" 또는 0x0D 0x0A 없음 (줄바꿈 옵션이 Both NL & CR가 아니면 발생) |
| +ERR=2 | AT 명령의 헤드가 "AT" 문자열이 아님 |
| +ERR=3 | AT 명령에 "=" 기호가 없음 |
| +ERR=4 | 알 수 없는 명령 |
| +ERR=10 | TX 시간 초과 |
| +ERR=11 | RX 시간 초과 |
| +ERR=12 | CRC 오류 |
| +ERR=13 | 240바이트 이상의 TX 데이터 |
| +ERR=15 | 오류를 알 수 없음 |

- 강의/교재 차이: 교재엔 AT+CPIN이 없음(번호 9=CRFOP, 10=SEND, 12=+RCV로 11번이 빠짐), "15. 기타 메시지 After RESET → +READY" 추가, 오류 코드가 16번.

## 9. +RCV 파싱 로직 분석
원본(강의 p.38, CH14-04/05/06/07 모두 같은 로직):
```cpp
rcvString = Serial2.readStringUntil('\n');
if(rcvString.startsWith("+RCV=")) {
  int fstCommaPosi=rcvString.indexOf(",");                                        // 첫번째 콤마 위치
  String TxAddress = rcvString.substring(rcvString.indexOf("=")+1,fstCommaPosi);  // 송신기 주소 ID
  int sndCommaPosi=rcvString.indexOf(",", fstCommaPosi+1);                        // 두번째 콤마 위치
  String dataLength = rcvString.substring(fstCommaPosi+1,sndCommaPosi);           // 데이터 길이
  int thirdCommaPosi=rcvString.indexOf(",", sndCommaPosi+1);                      // 세번째 콤마 위치
  String rxData = rcvString.substring(sndCommaPosi+1,thirdCommaPosi);             // 수신 데이터
  Serial.println("Rx Data (Payload) : "+rxData);
}
```
- 실제 예로 따라가 보기: `rcvString = "+RCV=115,22,Welcome to Koreatech 6,-38,42\r"` (length 42)
  - `indexOf("=")` = 4 → TxAddress = substring(5, 8) = **"115"** (fstCommaPosi = 8)
  - sndCommaPosi = indexOf(",", 9) = 11 → dataLength = substring(9, 11) = **"22"**
  - thirdCommaPosi = indexOf(",", 12) = 34 → rxData = substring(12, 34) = **"Welcome to Koreatech 6"** (22자)
  - 남은 ",-38,42\r" = RSSI -38, SNR 42는 **원본 코드에서 추출하지 않음**.
- Arduino String 함수: `indexOf(str)` / `indexOf(str, from)`는 처음 나오는 위치(없으면 -1). `substring(from, to)`는 to 미포함. `startsWith("+RCV=")`로 +OK/+ERR 등 다른 응답을 걸러냄. `readStringUntil('\n')`은 '\n'을 버리고 그 앞까지 반환하는데, 모듈은 "\r\n"으로 끝내므로 **끝에 '\r'이 남음**(화면의 길이 42/25/22/58이 모두 보이는 글자 수+1).
- 한계(분석):
  1. 페이로드에 콤마가 있으면 thirdCommaPosi가 페이로드 안을 가리켜 rxData가 잘림. 해결책: `int len = dataLength.toInt(); rxData = rcvString.substring(sndCommaPosi+1, sndCommaPosi+1+len);` (원문엔 없음).
  2. RSSI/SNR이 필요하면 `lastIndexOf(",")`로 SNR을 잘라내고 `trim()`으로 '\r' 제거(원문엔 없음).
  3. `if(Serial2.available())` 안에서 readStringUntil은 기본 타임아웃 1000ms까지 기다림(줄이 덜 들어와도 최대 1초 블로킹).
  4. 명령 비교는 rxData 전체가 같아야 함(`rxData == "LED ON"`). 송신 쪽 문자열에 '\r'이나 공백이 섞이면 비교 실패 → 14-3 게이트웨이 "새 줄" 조건과 연결됨.
- 송신 쪽 대응 형식: `Serial2.print("AT+SEND=" + 상대주소 + "," + (String)msg.length() + "," + msg + "\r\n");` — 길이는 반드시 `msg.length()`로 계산(바이트 수. 한글은 UTF-8이라 한 글자가 3바이트).
