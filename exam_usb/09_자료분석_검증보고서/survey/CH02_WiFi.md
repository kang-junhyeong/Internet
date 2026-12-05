# CH02 ESP8266 NodeMCU 와이파이(WiFi) 통신 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[2주] 사물인터넷및실습_ESP8266 NodeMCU.pdf`, 총 53쪽, **p.1~53 전부 확인** (Read 도구의 PDF 렌더링이 안 돼서(pdftoppm 없음) scratchpad 복사본을 Windows PDF API로 PNG 변환해 페이지마다 이미지로 읽음. 코드 기호는 `_text/[2주]...txt`와 대조)
  - p.1~7 IoT 개요(SDNPS, TCP/IP 5계층) / p.8~17 NodeMCU 하드웨어 / p.18~21 개발환경 / p.22~25 ESP8266WiFi 함수표 / p.26~36 웹서버 실습 / p.37~39 [추가] String 변환 / p.40~47 [추가 내용] WiFi 모드·STA·스캔·SoftAP·TCP 함수표 / p.48~50 NTP / p.51~53 HTTP
- 교재: 제2장 「ESP8266 NodeMCU 와이파이(WiFi) 통신」 (2.1 무선랜(WLAN), 2.2 ESP8266(ESP-12F) NodeMCU WiFi 기능, 2.3 WiFi 네트워크에 ESP8266 NodeMCU 연결, 2.4 HTTP 프로토콜, 2.5 NTP 서버 활용, 2.6 NodeMCU WiFi 기능을 활용한 실습(실험 2-1, 2-2))
  - 인쇄 쪽수 pp.42~65 = PDF p050~p073 (**24쪽 전부 확인**, 쪽수 +8 규칙 일치). p074는 제3장 시작이라 2장이 아님을 확인함
  - 교재 텍스트 추출본(`_text/사물인터넷_기울기 보정.txt`)은 486바이트뿐(사실상 비어 있음) → 교재 코드는 스캔 이미지로만 판독

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **ESP8266** = ESPRESSIF사가 만든 **WiFi 내장 32비트 MCU** / **NodeMCU** = ESP8266 위에서 돌아가는 **펌웨어** (Lua 언어로도 개발 가능) / **ESP8266 NodeMCU** = ESP8266에 USB와 아두이노 IDE 지원을 더한 **모듈** (강의 p.9, p.19). 과목 보드는 **ESP-12F NodeMCU** (p.11)
- 보드 버전(p.12): V1(0.9, ESP-12) / **V2(1.0, ESP-12E/12F, UART 칩 CP2102, 크기가 더 작음)** / **V3(1.0, CH340)**. Vin 핀 전압(USB 연결 시): **V2 4.7V(5V 센서 구동 가능), V3 1.4V(불가)** (p.17)
- V2 사양(p.13): IEEE 802.11 b/g/n, 2.412~2.484GHz, **무선 네트워크 형태 STA/AP/STA+AP**, IPv4·TCP/UDP/FTP/HTTP, 32-bit RISC, 플래시 4MB, SRAM 64KB, **80MHz**, **동작전압 3.3V**(동작 범위 2.5~3.6V, p.17), 입력전압(추천) 7-12V, I/O 핀당 12mA, 디지털 I/O 11, PWM 11, **아날로그 입력 1개(10-bit)**, Serial/SPI/I2C
- ESP-12F 칩: GPIO 17개(GPIO0~16) + ADC0 1개 (p.14). **GPIO 6~11은 플래시 메모리용이라 사용 불가**, 모든 I/O 핀에서 소프트웨어 PWM 가능 (p.16, 빨간 글씨)
- **WiFi 모드** (교재 p.44~45, 강의 p.41): `WiFi.mode(WIFI_MODE)` 기능 "Wi-Fi 모드 설정". 매개변수 **`WIFI_STA`(스테이션 모드) / `WIFI_AP`(AP 모드) / `WIFI_AP_STA`(AP와 스테이션 동시 모드)**
  - STA = 기존 AP/공유기에 접속해 인터넷 사용, 다른 기기와 TCP/IP 통신 / AP = ESP-12F가 WiFi 핫스팟(**SoftAP**) 역할, **다른 기기가 직접 연결(최대 5개 동시 접속, 교재 p.45)** / STA+AP = 두 역할 동시
  - 용어(교재 p.44): **STA(Station)** = WiFi 단말 / **AP(Access Point)** = 802.11 무선랜 인터페이스와 802.3 이더넷 인터페이스를 가진 장비
- WiFi 연결 기능(교재 p.45): 802.11 b/g/n(2.4GHz, 최대 72.2Mbps), TCP/IP 스택 내장, WPA/WPA2, DHCP 클라이언트·서버, 정적/동적 IP, SSID 검색. 송신 출력 최대 +20dBm(약 100m), PCB 안테나
- **라이브러리 `ESP8266WiFi.h`**: 보드 매니저에서 "esp8266 by ESP8266 Community"를 설치하면 함께 설치됨 (교재 p.47). 강의 p.22 제목은 **"ESP8266Wifi.h" (소문자 fi로 표기됨, 실제 include는 `<ESP8266WiFi.h>`)**
- **함수 원형 표 (강의/교재 표 그대로)**

| 함수 | 기능 | 매개변수 | 리턴 |
|---|---|---|---|
| `WiFi.mode(WIFI_MODE)` | Wi-Fi 모드 설정 | WIFI_STA / WIFI_AP / WIFI_AP_STA | (표에 없음) |
| `WiFi.begin(ssid, password)` | 특정 AP에 WiFi 연결 시도 | ssid(Service Set Identifier)=WiFi 네트워크 이름, password=비번 | **void** |
| `WiFi.status()` | WiFi 연결 상태를 반환 | void | **WL_CONNECTED**(연결 성공), **WL_NO_SSID_AVAIL**(SSID를 쓸 수 없음 / 교재: SSID가 없는 경우), **WL_CONNECT_FAILED**(연결 실패), **WL_DISCONNECTED**(연결이 끊긴 경우) |
| `WiFi.localIP()` | DHCP로 할당된 IP 주소 반환 | void | **강의: IPAddress 객체 / 교재 p.47: String** (차이) |
| `WiFi.scanNetworks()` | 주변 AP를 검색해 목록을 메모리에 저장하고 찾은 개수 반환. **동기(블로킹) 방식**, 스캔이 끝날 때까지 대기 | void | **int** (찾은 개수, **-1: 오류**) |
| `WiFi.SSID(i)` / `RSSI(i)` / `channel(i)` / `BSSIDstr(i)` / `encryptionType(i)` / `isHidden(i)` | 스캔 후 인덱스 i(0..n-1)로 읽음: 이름 / 신호 세기(dBm) / 채널(1~13) / MAC(BSSID) / 암호화 방식 / SSID 숨김 여부 | i | (표에 없음) |
| `WiFi.softAP(ssid, pass, channel, hidden, max_conn)` | SoftAP 시작. ESP 보드를 AP로 만들어 다른 기기가 직접 연결 | ssid=AP 이름, pass=비번(**8자 이상이어야 WPA2 활성화**), channel=1~13 **기본값 1**, hidden **기본값 0** (0: SSID 표시, 1: 숨김), max_conn=최대 클라이언트 수(1~8 권장) **기본값 4** | void |
| `WiFi.softAPIP()` | SoftAP일 때 ESP 보드 자신의 IP 반환 | void | IPAddress 객체 (**기본값 192.168.4.1**, 게이트웨이 역할 IP) |
| `WiFiServer server(port)` | 지정 포트로 수신하는 (TCP) 서버 객체 생성 | port (웹서버는 **80**) | 교재: void |
| `server.begin()` | 서버 동작 시작 | void | void |
| `server.available()` | 접속한 클라이언트가 있으면 클라이언트 객체(WiFiClient) 반환 | void | Client object (읽을 데이터가 없으면 false) |
| `WiFiClient client` | 서버에 접속할 (TCP) 클라이언트 객체 생성 | – | – |
| `client.print(data)` / `client.println()` / `client.println(data)` | 클라이언트로 데이터 전송 (println은 캐리지 리턴 '\r'과 줄 바꿈 '\n' 추가) | data | **강의: byte / 교재: int** (보낸 바이트 수) |
| `client.write(data)` | 데이터 전송 | data(바이트 또는 문자) | 강의 byte / 교재 int (쓴 문자 수) |
| `client.available()` | 수신 버퍼에 있는 데이터 개수 반환 | void | int |
| `client.read()` | 수신 버퍼에서 한 문자 읽기 | void | **강의: byte / 교재: int** (없으면 **-1**) |
| `client.flush()` | 아직 읽지 않은 바이트 모두 버림 | void | void |
| `client.stop()` | 서버와 연결 끊기 (교재에만 표 있음) | void | void |

- 강의 p.42~47 함수표의 제목은 "**ESP32** Wi-Fi를 STA/AP 모드로 설정 시", "WiFiServer 클래스는 **ESP32** 보드에서…"라고 적혀 있음 (ESP32 자료를 가져온 것으로 보임). ESP8266WiFi에도 같은 이름의 함수가 있음
- **HTTP** (강의 p.28~29, p.51~53 / 교재 pp.50~54): 클라이언트/서버 모델, **TCP/IP 위에서 포트 80** 사용. 요청 메시지 = **요청라인(메소드 URI 버전) + 헤더 + 공백라인(blank line) + 바디**. 응답 메시지 = **상태라인(버전 상태코드 상태문구, 예 `HTTP/1.1 200 OK`) + 헤더 + 공백라인 + 바디**. 동작 과정 ① TCP 연결 ② HTTP 메시지 전송 ③ 응답 읽기 ④ 연결 닫기 또는 재사용
  - 메소드: **GET(정보 요청, 본문(body) 없음 / 데이터가 주소창에 포함됨)**, POST(등록·추가, 데이터를 body에 넣음), PUT(수정·갱신), DELETE(삭제). URI의 `/` = 루트 디렉터리
  - 상태 코드: 200 OK, 301 Moved Permanently, 400 Bad Request, 401 Unauthorized, 403 Forbidden, 404 Not Found, 500 Internal Server Error (강의 p.53. 교재 p.54는 200/400/403/404만)
  - 교재 p.50: 첫 표준은 HTTP/1.1, 그 뒤 HTTP/2, HTTP/3
- **NTP** (강의 p.48~50 / 교재 pp.55~56): 네트워크에서 시간을 동기화하는 프로토콜, **UDP 포트 123**, 클라이언트-서버 모델. 공개 서버: 한국 **time.kriss.re.kr(KRISS)**, time.bora.net, time.nuri.net, time.kornet.net / 글로벌 **pool.ntp.org**, time.google.com, time.windows.com
  - **`configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);`** → **gmtOffset_sec = 9 * 60 * 60 (= 9 * 3600 = 32400, UTC/GMT+9)**, **daylightOffset_sec = 0**, **ntpServer = "pool.ntp.org"**
  - `time_t rawtime = time(nullptr);` (Unix 타임스탬프, 1970-01-01 00:00:00 UTC부터 센 초) → `struct tm *timeinfo = localtime(&rawtime);`
  - struct tm 함정: **tm_mon 0~11 (0 = 1월) → +1 필요**, **tm_year = 1900년부터 센 햇수 → +1900 필요**, tm_wday 0~6 (0 = 일요일), tm_mday 1~31, tm_yday 0~365
- 강의 [추가] String 변환: `toCharArray(char *buffer, unsigned int bufferSize)` (bufferSize에 NULL 자리가 포함되므로 `str.length()+1`을 줘야 전체가 복사됨), `toCharArray(char *buffer, unsigned int bufferSize, unsigned int index)`, `c_str()` (String을 `const char*` 형식의 NULL로 끝나는 C 문자열로 바꿈)
- 무선랜 표준(교재 표 2.1): 802.11b(WiFi1, 2.4GHz, 11Mbps, 1997), a(WiFi2, 5GHz, 54Mbps), g(WiFi3, 2.4GHz, 54Mbps, 2003), **n(WiFi4, 2.4/5GHz, MIMO, 600Mbps, 2009)**, ac(WiFi5, 6.9Gbps, 2014), ax(WiFi6, 9.6Gbps, 2019). WLAN은 2.4GHz/5GHz ISM 대역을 쓰고 통신거리는 약 100m. 네트워크 형태는 인프라(Infrastructure) 방식과 애드혹(Ad-Hoc, P2P) 방식

## 2. 실습 목록
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH02-01 | 내장 LED 점멸 (개발환경 설치 확인용, ESP8266_LED.ino) | 강의 p.21 (화면 캡처) | ESP8266 NodeMCU (내장 LED) | 없음 | 없음 (LED_BUILTIN = D4/GPIO2, 부논리) | pinMode, digitalWrite, Serial.println | 일부 (1~14행만 보임) `CH02-01_ESP8266_LED_lec.txt` | 불필요 | 동작 확인용 기본 스케치 |
| CH02-02 | NodeMCU 웹서버로 "Hello World!!" + 10초마다 갱신되는 카운터 웹페이지 | 강의 p.26~36 / 교재 실험 2-2 pp.60~65 (PDF p068~p073) | ESP8266 NodeMCU, AP(공유기), PC/스마트폰 브라우저 | ESP8266WiFi.h | 없음 | WiFi.mode(WIFI_STA), WiFi.begin, WiFi.status, WiFi.localIP, WiFiServer(80), server.begin/available, client.connected/available/read/println/print/stop | 전체. 강의 `CH02-02_WebServerHello_lec.txt`, 교재 `CH02-02_WebServerHello_book.txt` (문자열 1곳 등이 달라 둘 다 저장) | **WiFi AP 필요(인터넷 불필요)**. 시험장에서는 SoftAP(192.168.4.1)로 바꿔야 함 | 센서값을 웹에 표시, URL(GET 요청라인) 파싱으로 LED 제어, SoftAP 모드 웹서버 |
| CH02-03 | String → char 배열 변환 `toCharArray()` | 강의 p.37~38 | ESP8266 NodeMCU | 없음 | 없음 | String.toCharArray, length | 전체 `CH02-03_toCharArray_lec.txt` | 불필요 | MQTT/LoRa 송신 버퍼 만들기 (payload를 char[]로) |
| CH02-04 | String → C 문자열 `c_str()` + strcpy | 강의 p.39 | ESP8266 NodeMCU | 없음 (strlen/strcpy는 C 표준) | 없음 | String.c_str, strlen, strcpy | 전체 `CH02-04_c_str_lec.txt` | 불필요 | client.publish(topic, msg.c_str()) 같은 const char* 인자 넘기기 |
| CH02-05 | NTP 서버(pool.ntp.org)에서 날짜·요일·시간을 받아 1초마다 시리얼 출력 | 교재 실험 2-1 pp.57~59 (PDF p065~p067) / 강의 p.48~50 (개념과 조각 코드만) | ESP8266 NodeMCU, AP(공유기) | ESP8266WiFi.h, time.h (보드 패키지 내장. **NTPClient 라이브러리 아님**) | 없음 | configTime, time(nullptr), localtime, struct tm | 교재 전체 `CH02-05_NTP_Time_book.txt`. 조각: 강의 `CH02-05_NTP_snippet_lec.txt`, 교재 `CH02-05_NTP_snippet_book.txt` | **WiFi AP와 인터넷 둘 다 필요** → 시험장에서 실행 불가 | 타임스탬프 로그, 시계 표시. 오프라인이면 millis() 기반 소프트 시계로 대체 |

※ WiFi.scanNetworks(), WiFi.softAP(), WiFi.softAPIP(), WIFI_AP / WIFI_AP_STA 모드는 **강의 p.41~44 함수표에만 있고 예제 코드는 강의·교재 어디에도 없음**. **ESP8266WebServer 라이브러리도 강의·교재 2장에 나오지 않음** (웹서버는 WiFiServer/WiFiClient로 HTTP를 직접 처리).

## 3. 실습별 상세

### CH02-01 내장 LED 점멸 (ESP8266_LED.ino)
- 강의 p.21 "3) 보드 매니저 아이콘을 누른 후 ESP8266을 검색하고 'ESP8266 by ESP8266 Community'에 대한 최신 버전을 선택한 후 설치" 화면 오른쪽 편집기에 보이는 코드. 2초 간격으로 LED_BUILTIN을 LOW(켬)/HIGH(끔)
- 시리얼 115200. 출력 예: `온보드 LED ON, 오프보드 LED OFF` / `온보드 LED OFF, 오프보드 LED ON` (p.35 시리얼 모니터 첫 줄 `13:30:43.820 -> 온보드 LED OFF, 오프보드 LED ON`과 일치)
- 화면에 14행 `delay(2000);`까지만 보이고 loop를 닫는 `}`는 안 보임 → 일부 코드. 1주차(CH01) 실습으로 추정
- 내장 LED는 부논리(LOW = 켜짐), D4 = GPIO2 (강의 p.16)

### CH02-02 NodeMCU 웹서버 Hello World (강의 p.26~36 / 교재 실험 2-2)
- 요구사항(원문): "NodeMCU 보드를 웹 서버로 구동 시킨 뒤 클라이언트인 웹브라우저를 통해서 NodeMCU 웹 서버에 접속하여 웹 서버가 보낸 웹 페이지를 브라우저에 표시". "웹페이지는 'Hello World!!'라는 문자열과 메타태그를 사용하여 **10초마다 웹페이지를 갱신(refresh)** 하도록 하며 갱신될 때마다 값이 1씩 증가하여 표시되도록 함"
- 절차 (1)~(7): (1) HTML로 웹 페이지 작성(아두이노 IDE) (2) NodeMCU에 업로드 (3) NodeMCU를 WiFi에 연결 (4) 웹 서버로 구동 (5) 웹 클라이언트(PC/스마트폰 크롬)에서 웹 페이지 요청 (6) NodeMCU가 응답 전송 (7) 웹 페이지 표시
- **강의 p.27 빨간 박스: "※ 실습시 유의사항 - 실험을 수행하기 위해서는 WiFi 망에 접속하여야 하므로 사용할 AP 이름 및 비번을 알아야 함."**
- 회로 연결: 없음 (보드만 USB 연결)
- 업로드 설정(강의 p.32~34): **도구 > 보드 > ESP8266 > "NodeMCU 1.0 (ESP-12E Module)"**, 포트 COM7(사용자마다 다름), Upload Speed "115200", Flash Size "4MB (FS:2MB OTA:~1019KB)", Builtin Led "2", Arduino IDE 2.3.2, esp8266 보드 패키지 **3.1.2** 설치 화면. 추가 보드 관리자 URL `http://arduino.esp8266.com/stable/package_esp8266com_index.json` (p.20)
- 시리얼 115200. 원문 시리얼 모니터 캡처(강의 p.35, 교재 그림 2.12): `13:31:12.486 -> ...` / `13:31:12.487 -> WiFi connected to **********(가림)` / `IP address: 192.168.35.143` / `Server started`
- 브라우저에 `192.168.35.143` 입력 → 탭 제목 "Welcome Text Webpage", 초록색 "Hello World!!", 빨간색 숫자(캡처에서는 4) (강의 p.36, 교재 그림 2.13·2.14)
- 동작 원리: `server.available()`로 클라이언트를 받고 → 한 글자씩 `request`에 쌓다가 → **'\n'을 받았는데 현재 줄이 비어 있으면(빈 줄 = 요청 헤더 끝)** `parseGetRequest()`(요청 내용을 시리얼에 출력)와 `httpResponse()`(상태라인 + 헤더 + 빈 줄 + HTML) 실행 → `client.stop()`
- `<link rel='icon' href='data:,'>`는 브라우저가 `GET /favicon.ico`를 따로 요청하지 않게 막는 용도 (그래서 카운터가 2씩 오르지 않음). `<meta http-equiv='refresh' content='10'/>`로 10초마다 새로고침
- **강의 ↔ 교재 차이**
  - 시리얼 문자열: 강의 `"WiFi connected to "` / 교재 `"WiFiconnected to "` (교재는 공백 빠짐)
  - 주석: 교재 ssid/password 주석에 "입력" 추가, `int reqCnt=0; // 값을 저장하는 변수 (초기 값 0)` 주석 추가, `currentLineIsBlank= true` 공백 배치 차이
  - 스케치명: 교재 "ES8266_WebServer_Simple"(오타로 보임) / 실행 캡처의 파일명 "ESP8266NodeMCU_WebServer_HelloWorld_Modified.ino"
  - 로직·HTML·포트·속도는 같음
- 원본 코드에서 의심되는 문제·주의점
  - `color='greenor'`는 올바른 색 이름이 아님 (오타로 보임). 화면에는 초록색으로 나옴 (브라우저가 옛 색상 파싱 규칙으로 처리). 그대로 둬도 동작함
  - 강의 p.30 이미지에서 ssid 줄 여는 따옴표가 둥근 따옴표 `“`로 보임. 그대로 복사하면 컴파일 오류가 나므로 직타할 때 주의 (_text 추출본은 `"`)
  - `server.available()`은 ESP8266 코어 3.x에서 deprecated(대신 `server.accept()`)라 경고가 나올 수 있지만 컴파일은 됨 (원문 외 참고)
  - `setup()`이 `setup_wifi()`보다 앞에 있음. 아두이노 IDE가 함수 원형을 자동으로 만들어 줘서 .ino에서는 문제없음
  - `while(client.connected())` 안에 타임아웃이 없음 → 클라이언트가 빈 줄을 안 보내면 무한 대기할 수 있음
  - `WiFi.status() != WL_CONNECTED` 대기 루프에도 타임아웃이 없음 → AP가 없으면 점(.)만 계속 찍힘 (**시험장 주의**)

### CH02-03 toCharArray()
- 원문 설명: 문자열을 문자 배열로 바꾸는 메서드이고 끝에 NULL 종료 문자를 자동으로 붙임. `str.toCharArray(buffer, str.length())` → **"Hell"**(NULL 자리 때문에 4글자만 복사), `str.length()+1` → **"Hello"**
- 시리얼 115200, 출력 예(원문 주석 기준): `Hello 길이 :5` / `Hell` / `Hello`
- 교재 2장에는 없음

### CH02-04 c_str()
- 원문 설명: String을 C 형식의 NULL로 끝나는 문자열로 바꾸고 `const char*` 포인터를 반환. C 라이브러리 함수와 호환됨
- 출력(원문 주석 기준): `Koreatech! 길이 :10` / `koreatech!` / `koreatech!` ← **원문 주석은 소문자 k이지만 실제 출력은 "Koreatech!"** (주석 오류)
- 주의: `c_str()` 포인터는 원래 String이 살아 있는 동안만 유효함 (원문 외 참고)

### CH02-05 NTP 시간 출력 (교재 실험 2-1 ESP8266_NTP_Server)
- 요구사항(원문): "ESP8266 NodeMCU 보드를 NTP 클라이언트로 활용하여 NTP 서버로부터 날짜, 요일, 시간을 가져와 시리얼 모니터에 출력". "NTP 서버("pool.ntp.org")에 시간 동기화를 하고 **1초마다** 날짜, 요일, 시간을 출력". 구성도 그림 2.10 (PC – NodeMCU – 공유기 – 인터넷(클라우드) – NTP Server)
- 회로 연결: 없음
- 시리얼 115200. 출력 형식(코드 기준): `YYYY/M/D (Www) H:MM:SS` (월·일·시는 앞자리 0을 채우지 않고, 분·초만 `if (<10) print("0")`으로 채움). **원문에 실행결과 캡처는 없음**
- 상수: `NTP_server = "pool.ntp.org"`, `GMTOffset = 60 * 60 * 9`, `daylightOffset = 0`, `weekDays[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"}`. 구조체 포인터 변수명 `timeinfor`(교재) / `timeinfo`(강의 조각)
- 라이브러리: `#include <time.h>`와 ESP8266 코어 내장 `configTime()`. **별도 NTP 라이브러리 설치 없음**
- 강의와 차이: 강의에는 완성 스케치가 없고 p.49~50에 `configTime(gmtOffset_sec, daylightOffset_sec, ntpServer)`, `gmtOffset_sec = 9 * 60 * 60`, `time(nullptr)`, `localtime(&rawtime)`, struct tm 조각만 있음. 강의 본문은 "ESP32 디바이스는 NTP 클라이언트로…"라고 ESP32로 서술
- 의심되는 문제·주의점
  - `configTime()` 뒤에 **동기화 완료를 기다리는 코드가 없음** → 처음 몇 초 동안은 `time(nullptr)`이 0 근처라 **1970/1/1 (Thu) 9:00:0x**처럼 출력되다가 동기화 뒤 정상 시간으로 바뀜 (원문 외 분석)
  - **인터넷이 없으면 계속 1970년 기준 시간만 나옴** → 시험장에서는 실행 불가
  - 시험장 WiFi가 없으면 `setup_wifi()`의 while 루프에서 영원히 멈춤

## 4. 과제/연습문제/도전과제
- 강의 PDF 2주차와 교재 2장 어디에도 "과제", "실습 과제", "연습문제", "도전과제"라고 표시된 항목은 **없음** (전 페이지 확인)
- 강의 p.27 "※ 실습시 유의사항 작성"은 과제라기보다 주의사항 (AP 이름/비번을 알아야 함)

## 5. 시험 대비 메모
- **함수표(WiFi.begin/status/localIP, WiFiServer, server.available/begin, WiFiClient, client.print/println/write/available/read/flush)가 강의 p.22~25와 p.42~47에 두 번 나옴** → 빈칸 출제 가능성이 높음. 특히:
  - `WiFi.mode(WIFI_STA | WIFI_AP | WIFI_AP_STA)` (대문자 WIFI, 언더바)
  - `WiFi.status()` 반환값 4개: **WL_CONNECTED / WL_NO_SSID_AVAIL / WL_CONNECT_FAILED / WL_DISCONNECTED** (연결 대기 관용구 `while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }`)
  - `WiFi.localIP()`는 IPAddress (교재는 String이라고 적음. 시험에 나오면 강의 표기 "IPAddress 객체"가 안전할 것으로 보임)
  - `WiFi.scanNetworks()`는 int 반환, 블로킹, -1 = 오류. 인덱스 함수 `WiFi.SSID(i)`, `WiFi.RSSI(i)`(dBm), `WiFi.channel(i)`(1~13), `WiFi.BSSIDstr(i)`, `WiFi.encryptionType(i)`, `WiFi.isHidden(i)`
  - `WiFi.softAP(ssid, pass, channel=1, hidden=0, max_conn=4)`, 비번 8자 이상(WPA2), **`WiFi.softAPIP()` 기본 192.168.4.1**
  - 웹서버 포트 **80**, HTTP 응답 첫 줄 **`HTTP/1.1 200 OK`**, 헤더 뒤 **빈 줄(blank line)**, 요청 끝 판정은 **'\n' && currentLineIsBlank**
  - NTP: **UDP 123**, **pool.ntp.org**, **configTime(9*3600, 0, "pool.ntp.org")**, **tm_year+1900, tm_mon+1**, tm_wday 0 = 일요일
- **시험장(인터넷 없음) 실행 가능 여부**
  - CH02-01, 03, 04: 그대로 가능
  - CH02-02 웹서버: 인터넷은 필요 없지만 AP가 필요함. 시험장에 공유기가 없으면 **`WiFi.mode(WIFI_AP); WiFi.softAP("이름","8자이상비번"); IPAddress ip = WiFi.softAPIP();`(192.168.4.1)로 바꾸고** 스마트폰/PC를 그 AP에 붙여 접속하면 됨 (2단계에서 SoftAP판 작성 권장, 원문에는 없음)
  - CH02-05 NTP: **불가**(인터넷 필요). 대안은 millis() 기반 시계, 또는 다른 NodeMCU가 시간을 보내 주는 구조
- **NodeMCU 2개 결합 아이디어(원문 외 응용)**: 1번 보드 = SoftAP + WiFiServer(80), 2번 보드 = STA로 1번 AP에 접속 + WiFiClient로 `client.connect(192.168.4.1, 80)` → 인터넷 없이 보드끼리 TCP 통신. 수신 문자열을 LoRa(CH13)로 다시 보내는 게이트웨이 구성도 가능. 문자열 → char[] 변환(CH02-03/04)은 LoRa/MQTT 페이로드 처리에 바로 쓰임
- 핀 기본표(강의 p.16, 다른 장 회로의 기준): D0 = GPIO16 (인터럽트 불가, 수면모드 깨우기용) / D1 = GPIO5 SCL / D2 = GPIO4 SDA (I2C는 소프트웨어 구현) / D3 = GPIO0 / **D4 = GPIO2 내장 LED(부논리, LED_BUILTIN)** / D5 = GPIO14 SCLK / D6 = GPIO12 MISO / D7 = GPIO13 MOSI / D8 = GPIO15 CS / RX = GPIO3 / TX = GPIO1 / A0 = ADC0 (10비트)
- 원문 외 참고(ESP8266 코어 기준이며 교재·강의에는 없음. 2단계에서 검증 필요): `WiFi.status()`는 이 밖에도 WL_IDLE_STATUS, WL_SCAN_COMPLETED, WL_CONNECTION_LOST, (3.x) WL_WRONG_PASSWORD를 반환할 수 있음. `WiFi.mode()`에는 WIFI_OFF도 있음. SoftAP 최대 접속 수는 교재 "최대 5개"와 강의 "max_conn 기본 4, 1~8 권장"이 서로 다름

## 6. 미확인 목록
- 강의 p.21: ESP8266_LED.ino 화면이 14행에서 잘려 15행 이후(loop를 닫는 중괄호 등)는 확인 불가 → `/* 판독불가 */` 표시
- 강의 p.31 / 교재 p.63: `"... Hello World!!` 뒤에서 줄이 넘어가 `</font>` 앞 공백 유무 판독 불가 (HTML 표시에는 영향 없음)
- 교재 코드 ssid/password의 `*` 개수는 스캔 해상도 때문에 정확히 세기 어려움 (자리표시 문자라 의미 없음. 10개로 기록)
- 교재 텍스트 추출본이 비어 있어 교재 코드는 기호 대조를 못 함 (이미지 판독만)
- 그 밖의 페이지는 전부 확인함 (강의 53/53, 교재 24/24)
