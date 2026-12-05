# CH03 MQTT 사물인터넷 망 구축 및 맛보기 조사 보고서

## 0. 조사 대상
- 강의 PDF: `[3주] 사물인터넷및실습_MQTT 프로토콜.pdf`, 총 65쪽, **p.1~65 전부 확인**
  - 읽은 방법: Read 도구의 PDF 렌더링이 안 돼서(pdftoppm 없음) scratchpad의 `render_pdf.ps1`로 1600px PNG를 만들어 이미지로 확인함. 개념 슬라이드는 4장씩 묶어 보고, 코드·표 슬라이드(p.12, 14, 40~42, 46, 49)는 한 장씩 봄. p.28 IDE 캡처는 4000px로 다시 렌더링해 확대 판독함.
  - 코드 기호는 `_text/[3주] 사물인터넷및실습_MQTT 프로토콜.txt`와 대조함(이 텍스트에는 한글이 빠져 있음).
  - p.13은 p.12(패킷 유형 표), p.15는 p.14(CONNECT 패킷)와 같은 내용임(중복 슬라이드).
  - 구성: p.1~34 이론(MQTT 개요·용어·QoS·패킷·PubSubClient API), p.35~50 실습(실험 1~4), p.51~65 "[추가 내용]"(QoS 그림 보충, PubSubClient 특징, IoT MQTT Panel 앱)
- 교재: 제3장 「MQTT 사물인터넷 망 구축 및 맛보기」, 3.1 MQTT 프로토콜 / 3.2 MQTT 송수신 패킷 / 3.3 PubSubClient 라이브러리 / 3.4 MQTT 사물인터넷 네트워크 구축 / 3.5 MQTT 프로토콜을 사용하여 클라이언트 간 문자 전송 실습
  - 인쇄 쪽수 p.66~107 = PDF p074~p115, **42쪽 전부 확인**. 쪽수 오프셋 +8이 맞음(p074에 66쪽이 인쇄되어 있음). p116(108쪽)부터 제4장 「ESP8266 NodeMCU 디지털 출력 제어」가 시작되므로 3장은 107쪽에서 끝남.

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **MQTT** = Message Queueing Telemetry Transport. **IBM이 1999년에 개발**했고 **2016년에 국제 표준화**됨. **TCP/IP 위에서 동작하는 발행-구독(Publish-Subscribe) 기반 메시지 송수신 프로토콜**로, M2M과 IoT에서 대표적으로 쓰임(강의 p.3, 빨간 밑줄). 메모리가 작은 기기에서도 구현할 수 있고 통신 부하가 적은 **푸시 기술 기반**의 가볍고 간편한 프로토콜임. Facebook Messenger가 MQTT를 채택함.
- 트위터에 비유하면 **팔로우(follow) = 구독(subscribe)**, **트윗(tweet) = 발행(publish)**, 사용자 = 클라이언트(강의 p.4~6 / 교재 그림 3.1).
- 용어(강의 p.7~8 / 교재 p.67~69)
  - **클라이언트**: MQTT 네트워크에 접속하는 디바이스. 발행과 구독 두 가지 동작을 함.
  - **브로커**: 서버 역할을 하는 장치(프로그램). 메시지를 모아 필요한 클라이언트에게 보내는 **중계 서버**임. ActiveMQ, Apollo, IBM Message Sight, JoramMQ, **Mosquitto**, RabbitMQ, Solace Message Routers 등이 있으며, 수업에서는 Mosquitto를 씀.
  - **토픽/페이로드**: 메시지는 토픽(메시지 이름이나 주제)과 페이로드(메시지 내용)로 구분됨. 토픽은 **슬래시(/)로 나눈 계층 구조**임. 예: `myhome/firstFloor/livingRoom/temperature`, 페이로드 `26`.
  - 토픽 작성 규칙(교재 p.68에만 있음): 와일드카드 `#`은 토픽 끝에만 쓸 수 있고 모든 하위 토픽을 가리킴(`myhome/#`). 최상위 토픽을 `/`로 시작하지 않음(나쁜 예 `/home/sensor/humid`). 토픽 이름에 공백을 쓰지 않음.
  - **발행(publish)**: 클라이언트가 브로커에게 메시지(토픽+페이로드)를 보내는 것. **구독(subscribe)**: 관심 있는 토픽을 브로커에게 알리는 것.
- 브로커와 포트(강의 p.9 / 교재 p.89): 무료 브로커 **"test.mosquitto.org"**를 씀. 다른 선택지로 **"mqtt-dashboard.com"**과 "iot.eclipse.org"가 있음. 암호화하지 않으면 **1883 포트**, 암호화하면 **8883 포트**를 씀.
- **QoS 3단계**(강의 p.11):
  - **레벨 0 (At most once)**: 한 번만 보냄(Fire and Forget). 전달 여부를 확인하지 않아 메시지가 사라질 수 있음.
  - **레벨 1 (At least once)**: 최소 한 번은 전달됨. 핸드셰이킹 과정을 추적하지 않아 중복 전송될 수 있음. PUBACK을 받을 때까지 다시 보냄.
  - **레벨 2 (Exactly once)**: 4단계 확인 과정(PUBLISH→PUBREC→PUBREL→PUBCOMP)을 거쳐 중복 없이 정확히 한 번 전달됨.
  - 레벨이 높을수록 메시지를 잃을 위험은 줄지만 처리 부하가 급격히 늘어남.
- **MQTT Control Packet 구조**(강의 p.12): 고정 헤더(바이트 1 = Message Type 4비트 + Flags 4비트, 바이트 2~ = Remaining Length 1~4바이트) + 가변 헤더(선택) + 페이로드(선택). 교재 p.70은 "2바이트 고정 헤더"라고 씀.
- **패킷 유형 표**(강의 p.12 / 교재 표 3.1)

| 패킷 | 값 | 방향 | 플래그(bit3~0) | 첫 바이트(교재) |
|---|---|---|---|---|
| Reserved | 0000(0) | - | - | |
| CONNECT | 0001(1) | C→S | 0000 | 0x10 |
| CONNACK | 0010(2) | S→C | 0000 | 0x20 |
| PUBLISH | 0011(3) | 양방향 | DUP, QoS(2비트), RETAIN | 0x3? |
| PUBACK | 0100(4) | 양방향 | 0000 | 0x40 |
| PUBREC | 0101(5) | 양방향 | 0000 | 0x50 |
| PUBREL | 0110(6) | 양방향 | 0010 | 0x62 |
| PUBCOMP | 0111(7) | 양방향 | 0000 | 0x70 |
| SUBSCRIBE | 1000(8) | C→S | 0010 | 0x82 |
| SUBACK | 1001(9) | S→C | 0000 | 0x90 |
| UNSUBSCRIBE | 1010(10) | C→S | 0010 | |
| UNSUBACK | 1011(11) | S→C | 0000 | |
| PINGREQ | 1100(12) | C→S | 0000 | |
| PINGRESP | 1101(13) | S→C | 0000 | |
| DISCONNECT | 1110(14) | C→S | 0000 | |
| Reserved | 1111(15) | - | - | |

- **CONNECT 패킷**(강의 p.14 / 교재 p.72~73): 예시는 Client ID가 "PYTON1"이고 Clean Session이 True인 경우임. 바이트 순서: `0x10`(헤더), `0x13`(남은 길이 19), `0x00 0x04 'M''Q''T''T'`, 버전 바이트 `0x04`(3.1.1. 5.0이면 `0x05`), Connect Flags `0x02`, Keep Alive `0x00 0x3c`(60초), 페이로드 길이 `0x00 0x07`, 그 뒤 ClientID.
  - Connect Flags: bit7 User name, bit6 Password, bit5 Will Retain, bit4~3 Will QoS, bit2 Will Flag, bit1 Clean Session, bit0 Reserved.
  - **Keep Alive**: 브로커에게 신호를 보낼 최대 시간(초 단위). 클라이언트는 연결을 유지하려고 주기적으로 **PINGREQ**를 보냄. PINGREQ가 오지 않으면 브로커는 연결을 끊고, 필요하면 **Will 메시지**를 다른 클라이언트에게 보냄.
  - **Will 메시지**: 클라이언트가 비정상적으로 끊긴 것을 감지해 다른 클라이언트에게 알림으로써 시스템의 안정성과 신뢰성을 유지하는 데 쓰임.
  - 페이로드 필드(교재): Client ID(필수), Will Topic, Will Message, User Name, Password(나머지는 선택).
- **CONNACK**(강의 p.16 / 교재 p.74): 가변 헤더 2바이트(Flags, Return code)이고 페이로드는 없음.
  - SP(Session Present) = 1이면 서버에 이전 세션 상태가 저장되어 있음. 0이면 새 세션임.
  - Return code: 0 연결 승인, 1 프로토콜 버전 불일치, 2 클라이언트 식별자 거부, 3 서버 사용 불가, 4 잘못된 사용자 이름 또는 비밀번호, 5 인증 실패.
- SUBSCRIBE는 가변 헤더에 Packet Id(2바이트), 페이로드에 Topic Filter와 QoS가 들어감. 패킷 하나로 여러 토픽을 구독할 수 있음.
- SUBACK은 Packet Id(2바이트)와 Return code(1바이트)로 이루어짐. 코드는 0x00/0x01/0x02가 성공(최대 QoS 0/1/2), 0x80이 실패임.
- PUBLISH 고정 헤더 플래그: **DUP(bit3)** 0이면 처음 전송, 1이면 중복(재)전송. **QoS(bit2~1)** 00=0, 01=1, 10=2, 11=예약. **RETAIN(bit0)** 1이면 브로커가 메시지를 저장했다가 마지막으로 저장된 메시지를 새 구독자에게 전달함. 가변 헤더는 Topic Name과 Packet Id(Packet Id는 QoS 1, 2일 때만)임. 페이로드는 브로커가 해석하지 않음.
- PUBACK, PUBREC, PUBREL, PUBCOMP는 모두 Packet Id 2바이트만 있고 페이로드는 없음.
- **PubSubClient 라이브러리**(강의 p.28, 55 / 교재 3.3절): 라이브러리 매니저에서 "PubSubClient"를 검색해 **"PubSubClient by Nick O'Leary"** 최신 버전을 설치함(캡처에서 PubSubClient 버전 번호는 읽을 수 없음). 이 라이브러리는 직접 TCP 소켓을 열지 않고 외부 네트워크 클라이언트 객체(WiFiClient, EthernetClient)를 받아서 동작함.
  - 특징: **MQTT 3.1.1을 지원**. **발행은 QoS 0만 가능하고 QoS 1, 2는 지원하지 않음**. 구독은 QoS 0 또는 1. **페이로드 최대 256바이트**(기본값이며 바꿀 수 있음). 비동기 콜백 함수로 메시지를 받음. 메모리를 적게 씀.
- **PubSubClient API**(강의 p.29~34 / 교재 p.86~88). 표 원문은 `original_code/CH03/CH03-00_PubSubClient_API_lec.txt`에 있음.
  - `PubSubClient client(espClient)`: MQTT 클라이언트 인스턴스를 만듦. 예: `WiFiClient espClient;`
  - `boolean client.connect(clientID, [username, password], [willTopic, willQoS, willRetain, willMessage], [cleanSession])`: 성공하면 true, 실패하면 false. username이나 password가 NULL이면 사용하지 않음.
  - `void client.disconnect()`
  - `boolean client.publish(topic, payload, [length], [retained])`: retained가 true면 보존, false면 보존하지 않음.
  - `boolean client.subscribe(topic, [qos])`
  - `boolean client.loop()`: 수신 메시지를 처리하고 연결을 유지함. 연결이 끊기면 false를 반환함.
  - `boolean client.connected()`
  - `int client.state()`: **-4** MQTT_CONNECTION_TIMEOUT, **-3** MQTT_CONNECTION_LOST, **-2** MQTT_CONNECT_FAILED, **-1** MQTT_DISCONNECTED, **0** MQTT_CONNECTED, **1** MQTT_CONNECT_BAD_PROTOCOL, **2** MQTT_CONNECT_BAD_CLIENT_ID, **3** MQTT_CONNECT_UNAVAILABLE, **4** MQTT_CONNECT_BAD_CREDENTIALS, **5** MQTT_CONNECT_UNAUTHORIZED
  - `PubSubClient* client.setCallback(callback)`: 구독한 토픽에 새 메시지가 오면 호출할 콜백 함수를 지정함. 콜백 형식은 **`void callback(const char[] topic, byte* payload, unsigned int length)`**(topic = 도착한 토픽, payload = 메시지 페이로드(byte[]), length = 페이로드 길이).
  - 표에는 없지만 실습 코드에서 쓰는 함수: `client.setServer(mqtt_server, 1883)`, `client.setKeepAlive(20)`

## 2. 실습 목록

| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH03-00 | PubSubClient API 표(참고) | 강의 p.29~34, 57 / 교재 p.86~88 | - | PubSubClient.h | - | connect, publish, subscribe, loop, connected, state, setCallback | 일부(원형만) `CH03-00_PubSubClient_API_lec.txt` | - | 콜백 원형과 state 코드 해석 |
| CH03-01 | MQTT로 NodeMCU(발행자)에서 대시보드 앱·MQTTBox(구독자)로 문자 전송 | 강의 p.35~44 (실습 1~3) / 교재 [실험 3-1] p.96~102 | ESP8266 NodeMCU 1.0 (ESP-12E), 안드로이드 "MQTT dashboard" 앱(Lapetov), PC MQTTBox | ESP8266WiFi.h, PubSubClient.h | 없음(외부 부품 없음) | setup_wifi, client.setServer, client.connected, reconnect, client.loop, millis, String.toCharArray, client.publish | 전체 `CH03-01_mqttText_lec.txt`, `CH03-01_mqttText_book.txt`(주석과 문자열 일부가 달라 둘 다 저장) | 예(WiFi STA + 브로커 test.mosquitto.org:1883) | 2초 주기 발행, publishMessage(topicKind, msg) 분기 구조, reconnect와 랜덤 ClientID |
| CH03-02 | MQTT 문자 전송 + Will 메시지 | 강의 p.45~50 (실습 4) / 교재 [실험 3-2] p.103~107 | 위와 같음 | 위와 같음 | 없음 | 위 함수 + client.setKeepAlive(20), client.connect(id, willTopic, willQos, willRetain, willMessage) | 전체 `CH03-02_mqttTextWill_lec.txt`, `CH03-02_mqttTextWill_book.txt`(교재에 오타 있음). 일부 `CH03-02_willMsgIncluded_ideShot_lec.txt`(교수님 IDE 캡처 1~14행) | 예 | 이상 종료 알림(상대 보드 끊김 감지), Keep Alive |
| CH03-03 | IoT MQTT Panel 앱으로 대시보드 구성(문자 수신 + LED 스위치) | 강의 p.58~65 ([추가 내용]) / 교재 없음 | 스마트폰 "IoT MQTT Panel" 앱(Rahul Kundu). 결과 화면 토픽이 ESP32/... | - | - | - | **없음**(이 실습용 보드 코드는 강의·교재 어디에도 없음) | 예 | 토픽 `ESP32/Text`(Text Log), `ESP32/LED`(Switch, on=1, off=0) |

## 3. 실습별 상세

### CH03-00 PubSubClient API (참고)
- 위 1장 API 항목과 같음. 강의와 교재의 표 내용이 같고, 교재는 publish/subscribe의 topic과 payload 설명에 "(문자배열)"을 덧붙였음.
- 강의 p.57은 `WiFiClient espClient; // Wi-Fi 네트워크를 통한 TCP 클라이언트 객체 생성 (네트워크 클라이언트)`, `PubSubClient client(espClient); // 생성된 TCP 클라이언트를 이용해 MQTT 클라이언트 인스턴스 생성`이라고 설명하고, "espClient라는 이름의 TCP 클라이언트 객체를 생성하고 생성된 TCP 클라이언트를 이용하여 MQTT 클라이언트 인스턴스를 생성"을 빨간 글씨로 강조함.
- 참고(원문 밖의 지식): 콜백 원형의 `const char[] topic`은 C++ 매개변수 문법으로 쓸 수 없음. 실제 PubSubClient(2.8)의 콜백 원형은 `void callback(char* topic, byte* payload, unsigned int length)`임. 2단계에서 콜백을 작성할 때는 실제 원형을 써야 함.

### CH03-01 MQTT 문자 전송 (NodeMCU → 대시보드, MQTTBox)
- **요구사항**(강의 p.36, 39 / 교재 p.96~97)
  - 실습 개요: "MQTT 프로토콜을 사용하여 ESP8266 NodeMCU 디바이스에서 안드로이드 스마트폰 MQTT 대시보드로 메시지를 전송하는 방법에 대하여 학습"
  - 교재 판: "1개의 발행자 클라이언트(NodeMCU)가 2개의 구독자 클라이언트(대시보드 앱과 MQTTBOX 앱)에게 문자 전송"
  - NodeMCU 발행 토픽: NodeMCU 클라이언트는 발행자가 되어 **2초마다 토픽 "nodeMCU/Text"에 페이로드 "hello world #숫자"를 MQTT 브로커에게 발행**함. 숫자는 2초마다 1씩 늘어남.
  - 대시보드 구독 토픽: 대시보드(와 MQTTBOX)는 구독자가 되어 토픽 "nodeMCU/Text"를 구독하고, 메시지를 받으면 페이로드를 대시보드에 출력함.
- **네트워크 구성**: 브로커 test.mosquitto.org(강의 p.36 본문은 "test.mosquito.org"라는 오타. 또는 "mqtt-dashboard.com"). 클라이언트는 NodeMCU, 스마트폰 MQTT Dashboard 앱, (교재만) PC MQTTBox.
- **회로**: 외부 부품이나 핀 연결이 없음. NodeMCU 보드를 USB로 연결하기만 함.
- **시리얼**: 115200bps. 출력 형식은 `Publish message: hello world 1`, `hello world 2` …
  - IDE 캡처(강의 p.28, 56 / 교재 그림 3.16)의 시리얼 모니터에는 "Publish message: hello world 575~579"가 찍혀 있음. 설정은 115200 baud, Both NL & CR, 보드 NodeMCU 1.0 (ESP-12E Module), COM10, Arduino IDE 2.3.2.
- **WiFi와 MQTT 흐름**: `setup_wifi()`가 `WiFi.mode(WIFI_STA)` → `WiFi.begin` → `WL_CONNECTED`가 될 때까지 0.5초마다 "."을 찍고 → IP를 출력함. 그다음 `client.setServer(mqtt_server, 1883)`를 부름.
  - `loop()`: 연결이 끊겼으면 `reconnect()`를 부르고, `client.loop()`를 돌린 뒤, `millis()`로 2000ms마다 `++value`를 하고 `String msgString="hello world "+(String)value;`를 만들어 `publishMessage("text",msgString)`를 부름.
  - `publishMessage()`: `message.toCharArray(publishPayload, message.length()+1)`로 char[50]에 복사하고, 시리얼에 출력한 뒤, topicKind가 "text"이면 `client.publish(outTopicText, publishPayload)`를 부름.
  - `reconnect()`: 연결될 때까지 while로 반복함. ClientID는 `"ESP8266Client-" + String(random(0xffff), HEX)`. 성공하면 "connected to" + 서버 이름을, 실패하면 `"failed, rc="` + `client.state()` + `" try again in 5 seconds"`를 찍고 5초 기다림.
- **대시보드 앱 설정**(강의 p.37~38, 43~44 / 교재 p.92~95, 100~101)
  - Play 스토어에서 "mqtt dashboard"(개발자 Lapetov)를 검색해 설치함. 교재는 다른 다운로드 경로로 https://mqtt-dashboard.softonic.kr/android 를 줌.
  - MQTT connection 등록(교재 그림 3.25, 3.26)

| Name | Client ID | 브로커 | Port | 프로토콜 |
|---|---|---|---|---|
| Mosquitto.org | Client-965481 | test.mosquitto.org | 1883 | TCP |
| Mqtt dashboard | Client-15949 | mqtt-dashboard.com | 1883 | TCP |

  - 대시보드 이름은 "문자수신"(교재 그림 3.28에서는 "문자수신실험")이고, **Text 위젯**을 씀. 설정값: Name **수신문자열**, MQTT enable **enable**, MQTT connection **mosquitto.org**, Subscribe to topic **nodeMCU/Text**, Font size **20**, Color #6a1b9a(캡처), Font style Bold(캡처), Show unit **disable**.
  - 결과 화면에는 "hello world #503"이 표시됨.
- **MQTTBox 설정**(교재만, p.90~92, 102)
  - Microsoft Store에서 받음: https://apps.microsoft.com/detail/9nblggh55jzg?hl=ko-KR&gl=KR
  - Create MQTT Client에서 클라이언트 이름(예: PCTextRcv)을 정하고, 프로토콜은 "mqtt/tcp", 호스트는 "test.mosquitto.org" 또는 "mqtt-dashboard.com"으로 설정한 뒤 Save를 누름. 화면에 "NOT CONNECTED"가 "CONNECTED"로 바뀌면 됨.
  - Topic to subscribe는 `nodeMCU/Text`이고, 그림 3.20의 QoS는 "1 - Atleast Once"임. 수신 창에는 "hello world 478 … qos: 0, retain: false, topic: nodeMCU/Text" 형식으로 표시됨.
  - 그림 3.19 캡처는 본문과 달리 Protocol이 "ws", Host가 mqtt-dashboard.com, KeepAlive가 10, Reconnect Period가 1000ms로 보임.
- **강의 PDF와 교재 코드 차이**(로직은 같음)

| 항목 | 강의 p.40~42 | 교재 p.98~100 |
|---|---|---|
| PubSubClient include 주석 | `// MQTT로 Pub/Sub를 하는 라이브러리 삽입` | `// MQTT 클라이언트 라이브러리 삽입` |
| ssid/password | `ssid = "…"`, `password =  "…"` | `ssid ="…"`, `password ="…"` |
| WiFiClient 줄 | 주석 없음 | `// 네트워크 클라이언트로 WiFiClient 객체를 생성` |
| publishPayload 주석 | `(char)` | `(문자배열)` |
| publishMessage 비교식 | `if (topicKind == "text" )` | `if (topicKind== "text" )` |
| publish 주석 | `// 토픽 발행(토픽에 대한 메시지 발행)` | `// 토픽에 대한 메시지 발행` |
| **시리얼 문자열** | `"WiFi connected to "` | **`"WiFiconnected to "`**(공백 빠짐) |
| localIP 주석 | `//DHCP에 의해 ESP 모듈에 할당된 IP 출력` | `//AP에 의해 …` |
| clientId 줄 | `String clientId = …`, `clientId += …` | `String clientId= …`, `clientId+= …` |
| else 위치 | `} else {` | `}` 다음 줄에 `else {` |

- **원본 코드 오류 의심, ESP8266 주의점**
  - 페이로드 문자열 불일치: 설명과 그림(강의 p.9, 39, 43, 50 / 교재 그림 3.34, 3.35)은 "hello world **#**숫자"(예: `hello world #503`, `hello world #3`)인데, 코드는 `"hello world "+(String)value`라서 실제 출력은 `hello world 503`처럼 `#`이 없음. IDE 캡처 출력("hello world 575")은 코드 쪽과 같음.
  - `setup_wifi()`와 `reconnect()`가 `setup()`이나 `loop()`보다 아래에 정의되어 있음. Arduino IDE는 함수 원형을 자동으로 만들어 주므로 .ino에서는 컴파일됨. .cpp로 옮길 때는 원형 선언이 필요함.
  - `char publishPayload[50]`인데 `toCharArray(…, message.length()+1)`를 그대로 넘김. 메시지가 49자를 넘으면 toCharArray가 버퍼 크기 제한 없이 쓸 수 있으니 주의해야 함(이 실습의 메시지는 짧아서 문제없음).
  - `random(0xffff)`를 `randomSeed()` 없이 씀. 원문에는 문제 언급이 없지만, ESP8266의 random()이 하드웨어 RNG를 쓰는지는 이번 조사로 확인하지 못함. 공용 브로커에서 여러 학생의 ClientID가 겹치면 서로 연결을 끊게 됨.
  - 강의 p.40, 46 이미지에서 ssid 줄의 여는 따옴표가 둥근 따옴표(“)로 보임. PPT를 그대로 복사하면 컴파일 오류가 날 수 있음. 교재 인쇄본은 따옴표가 전부 둥근 따옴표이고 `#include`도 꺾쇠 모양 괄호(〈 〉)로 조판되어 있어서 그대로 칠 수 없음.

### CH03-02 MQTT 문자 전송 + Will 메시지
- **요구사항**(강의 p.45 / 교재 p.103): [실험 3-1]과 같고, 다음 내용이 추가됨.
  - "발행자 클라이언트인 NodeMCU에서 비정상적인 종료(예, 예기치 않게 전원이 꺼짐)시에 Will 메시지가 가입자에게 전달되도록 브로커와 연결 시(CONNECT) Will 메시지를 브로커에게 전달"
  - "브로커는 클라이언트의 비정상적인 종료를 감지하고 Will 메시지를 구독 클라이언트에게 발행하여 Will 메시지가 대시보드 클라이언트에 나타남"(빨간 글씨)
- **코드에서 추가된 부분**(강의 빨간 글씨 / 교재 굵은 글씨)
  - `const char* willTopic = "nodeMCU/Text";`
  - `const int willQos = 1;`
  - `const boolean willRetain = true;`
  - `const char* willMessage = "Client disconnected abnormally (nodeMCU status offline)";`
  - `setup()`에 `client.setKeepAlive(20);  // Keep-alive 값을 20초로 설정` 추가
  - `reconnect()`에 `Serial.print("ClientID :"); Serial.println(clientId);` 추가, 그리고 `client.connect(clientId.c_str(), willTopic,willQos,willRetain,willMessage)`로 바꿈
- **확인 방법**(교재 p.107): 이전 실습의 대시보드를 그대로 씀. NodeMCU 전원을 끄면(USB 케이블을 뽑으면) Text 위젯에 "Client disconnected abnormally (nodeMCU status offline)"이 뜸(강의 p.50 / 교재 그림 3.36).
- **강의 PDF와 교재 차이**: 위 CH03-01 표의 차이가 모두 그대로 있고, 추가로 다음이 다름.
  - 교재 p.104의 `const booleanwillRetain= true;`는 **공백이 빠져 컴파일 오류**가 남.
  - 교재의 willMessage는 `"…(nodeMCUstatus offline)"`으로 공백이 빠짐. 그림 3.36에는 공백이 있는 문자열이 표시되므로 강의 판이 맞음.
  - 교재의 Will 블록 주석은 `// ----…----Will 메시지 설정`, 강의는 `// Will 메시지 설정`임.
  - 교재는 `while(!client.connected())`로 공백이 없음.
- **교수님 실제 스케치 캡처**(강의 p.28, 56 / 교재 그림 3.16): 파일명 `nodeMCU_mqtt_Text_willMsgIncluded.ino`
  - 7행 `//const char* mqtt_server = "test.mosquitto.org";`는 주석 처리되어 있고, 8행 `const char* mqtt_server = "mqtt-dashboard.com";`을 실제로 씀.
  - 14행 `//const char* willTopic = "nodeMCU/status";`가 주석 처리되어 보임. Will 토픽을 따로 nodeMCU/status로 두는 판이 있었던 것으로 보임.
  - 캡처에 실제 SSID와 비밀번호가 보임. 1~14행만 보이며 `CH03-02_willMsgIncluded_ideShot_lec.txt`에 저장함.
- **주의점**
  - willRetain=true이고 Will 토픽이 데이터 토픽(nodeMCU/Text)과 같음. 그래서 "offline" 메시지가 브로커에 retained로 남고, 이후 정상 발행(retain=false)으로는 지워지지 않음. 새로 구독하는 클라이언트는 연결하자마자 이전 offline 메시지를 받게 됨. 원문에는 이 점에 대한 언급이 없음.
  - `setKeepAlive()`는 PubSubClient 2.8 이상에 있음. 기본 Keep Alive는 15초(원문 밖 지식).
  - 강의 p.14 Clean Session 설명이 앞뒤가 맞지 않음. 첫 줄은 "유지(1)할지 또는 새로운 세션시작(0)"인데 아래 항목은 "1: 기존 세션 상태 삭제, 0: 이전 세션 상태 유지"임. 교재 p.73은 "유지(0) / 새로운 세션 시작(1)"으로 고쳐져 있고, 교재 쪽이 표준과 맞음.

### CH03-03 IoT MQTT Panel 앱 (강의 [추가 내용] p.58~65)
- Play 스토어에서 "iot mqtt panel"(Rahul Kundu)을 검색해 설치함.
- Connection 설정: Connection name `mqtt-dashboard`, Client ID `ESP32-khj90801183`, Broker address `mqtt-dashboard.com`, Port 1883, Network protocol TCP.
- Add Dashboard에서 이름을 "문자전송 및 LED 제어"로 하고 "Set as connection home"을 체크함.
- 패널 추가
  - **Text Log**: Panel name "수신문자열", Topic `ESP32/Text`, Show last message only 체크, QoS 0, Text size 20px.
  - **Switch**: Panel name "LED 제어", Topic `ESP32/LED`, Payload on `1`, Payload off `0`.
- 실행 결과에는 "수신문자열: ESP32/Text  hello world 13"과 LED 제어 스위치 ON 화면이 나옴.
- 이 실습에 쓴 보드 코드는 3장 강의와 교재에 없음. 토픽 이름으로 보아 ESP32용이고, 구독(subscribe)과 콜백을 쓰는 LED 제어 코드는 후속 장에 있을 것으로 보임(이번 조사 범위 밖).

## 4. 과제/연습문제/도전과제
- 3장 강의 PDF와 교재 3장에는 "과제", "실습 과제", "연습", "도전과제"로 표시된 항목이 **없음**.
- 강의의 실습 항목은 "1. MQTT dashboard App 설치", "2. 사용가능한 widget 항목", "3. MQTT 동작", "4. MQTT 동작 (Will 메시지 추가)"의 네 가지이고, 교재 실험은 [실험 3-1]과 [실험 3-2] 두 개뿐임.

## 5. 시험 대비 메모
- **3장 코드에는 subscribe(), setCallback(), callback() 구현이 없음.** 발행만 하는 예제 두 개뿐이고, 콜백은 원형만 나옴(강의 p.34 / 교재 p.88). 따라서 "payload(byte*)를 String으로 바꾸는 콜백 파싱 패턴"은 3장에 없으므로 후속 장(4장 이후, MQTT LED 제어 등) 조사에서 가져와야 함. 작년 기출(MQTT 2보드 계산기)에 필요한 구독과 콜백 파싱은 3장만으로는 만들 수 없음.
- 다른 장과 LoRa로 다시 쓸 수 있는 교수님 고유 패턴(전문은 원본 코드 파일 참조)
  1. `setup_wifi()` 표준 블록
  2. `if (!client.connected()) reconnect(); client.loop();` 구조와, `reconnect()`의 `"ESP8266Client-" + String(random(0xffff), HEX)` 및 실패 시 `client.state()` 출력 후 5초 재시도
  3. `if (millis() - lastTime > 2000) { lastTime = millis(); ... }` 비차단 주기 실행
  4. `publishMessage(String topicKind, String message)`가 `toCharArray`로 char[]에 복사한 뒤 topicKind에 따라 토픽을 골라 발행하는 구조. LoRa에서는 `client.publish` 대신 `LoRa.beginPacket()/print()/endPacket()`을 쓰면 같은 구조를 유지할 수 있음.
  5. 메시지 조립은 `"hello world "+(String)value` 방식
- 빈칸 및 필기 예상 문항
  - MQTT 풀네임, IBM 1999년 개발, 2016년 국제 표준화, TCP/IP 위의 발행-구독, 푸시 기술
  - 브로커, 클라이언트, 토픽, 페이로드, 발행, 구독의 정의와 트위터 비유
  - 포트 1883/8883, test.mosquitto.org, mqtt-dashboard.com
  - QoS 0/1/2의 영문 이름(At most once / At least once / Exactly once)과 QoS 2의 4단계(PUBLISH, PUBREC, PUBREL, PUBCOMP)
  - 패킷 유형 번호표, PUBLISH 플래그(DUP, QoS, RETAIN), CONNECT의 Keep Alive, Will, Clean Session
  - state() 반환 코드(-4~5), connect() 매개변수 순서
  - PubSubClient 특징: 발행은 QoS 0만, 구독은 QoS 0/1, 256바이트, MQTT 3.1.1, Nick O'Leary
- Will 메시지와 Keep Alive는 두 보드 통신에서 상대 보드의 이상 종료를 감지하는 개념으로 이어 쓸 수 있음. LoRa 실습에서는 하트비트와 타임아웃으로 흉내 낼 수 있음(추정).
- 교재 그림 3.29의 대시보드 목록에 "LoRa+MQTT 문자수신표시", "LoRa+MQTT+LED제어", "대시보드와 IDE 시리얼모니터간 채팅", "PWM을 이용한 LED밝기 제어", "RFID/NFC제어", "온습도모니터링" 등이 있음. 교수님이 LoRa와 MQTT를 결합한 실습을 운영했다는 단서임(13~14장 조사와 대조 필요).
- 실습 보드는 NodeMCU 1.0 (ESP-12E Module)이고 시리얼은 115200bps임. 3장에는 외부 부품과 핀 사용이 없음.

## 6. 미확인 목록
- 강의 p.28, p.56 / 교재 p.86 그림 3.16: IDE 캡처 속 스케치의 15행 이후는 화면 밖이라 확인할 수 없음. 1~14행만 전사함.
- 교재 그림 3.20, 3.35(MQTTBox 수신 창): "length"와 "Raw payload" 숫자열이 흐려서 정확히 읽을 수 없음. 판독할 필요가 없는 부분이라 생략함.
- 교재 p.98, p.104 코드의 `// 토픽설정-----` 대시 개수는 스캔으로 정확히 셀 수 없음(주석이라 기능에 영향 없음). 강의 판은 대조 텍스트 기준 24개임.
- 그 밖에 판독하지 못한 페이지는 없음.
