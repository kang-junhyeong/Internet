# CH11 ESP8266 NodeMCU SPI 통신을 이용한 RFID/NFC 센서 제어 조사 보고서

## 0. 조사 대상
- **강의 자료**: `pdf/[11주] 사물인터넷및실습_SPI 통신_NFC.pptx` (PowerPoint, PDF 아님). 슬라이드 **총 19장**, 1~19 전부 확인함.
  - 읽은 방법: scratchpad(`...\scratchpad\pptx_spi\x\`)에 복사한 뒤 압축 해제, `ppt/slides/slideN.xml`의 `<a:t>` 텍스트를 추출하고, `ppt/media/image*.png` 15개 가운데 내용이 있는 이미지(7~15)를 모두 눈으로 확인함. image1~4는 슬라이드 레이아웃(배경) 이미지, image5·6은 꾸밈 요소(200바이트 안팎)임.
  - 아래 "강의 p."는 슬라이드 번호를 뜻함.
  - 슬라이드 머리말 번호가 "7.1. SPI 통신"(슬라이드 2~4), "8.1. RFID/NFC 통신"(슬라이드 5~19)으로 되어 있어 교재의 11.x 번호와 맞지 않음. 다른 교재나 강의에서 가져온 번호로 보임.
  - **강의 자료에 텍스트로 된 코드는 없음.** 코드는 슬라이드 14의 라이브러리 설치 화면 캡처(image15)에 일부만 보임. 실습 슬라이드도 없음(개념, 배선, 함수표뿐).
  - `_text/` 폴더에 11주 SPI 자료의 대조용 txt가 없음. 있는 것은 `[11주] 사물인터넷및실습_I2C통신.txt`뿐이며 이 장과는 다른 자료임.
- **교재**: 제11장 "ESP8266 NodeMCU SPI 통신을 이용한 RFID/NFC 센서 제어"
  - 11.1 RFID/NFC 통신 / 11.2 RFID/NFC 통신 태그와 리더 / 11.3 ESP8266 NodeMCU SPI 통신 / 11.4 NodeMCU SPI 통신을 사용한 RFID/NFC 제어 실습(실험 11-1~11-4) / 11.5 MQTT 통신을 사용하여 RFID/NFC 태그 값 모니터링 실습(실험 11-5)
  - 인쇄 쪽수 **295~341쪽** = PDF **p303~p349**(오프셋 +8 맞음). 47쪽 모두 확인함. p350부터는 제12장(시리얼 통신)이 시작됨.
  - 교재 대조용 txt(`_text/사물인터넷_기울기 보정.txt`)는 **0바이트**여서 대조할 수 없었음. 코드는 모두 스캔 이미지를 보고 옮겨 적음.

## 1. 핵심 개념 요약 (필기·빈칸 대비)
- **RFID**(Radio Frequency IDentification): 무선 주파수로 대상을 식별하는 기술. 태그(안테나+칩)에 정보를 저장하고 리더로 인식함. 바코드와 달리 접촉하거나 조준선을 맞출 필요가 없음. 단점은 **보안에 취약**하다는 점(같은 주파수 판독기만 있으면 위치 추적·정보 수집이 가능).
- **NFC**(Near Field Communication, 근거리 무선통신): RFID 기술의 하나. **13.56MHz** 대역의 비접촉식 통신. 통신 거리가 짧아 보안이 우수하고 가격이 저렴함. 사용자가 **직접 터치**해야 함.
- **RFID 시스템 구성**(표 11.1): 태그(안테나·칩·정보, 능동형(내부전원)/수동형(리더 전원), 라벨형·카드형·밴드형·메탈·원형) / 안테나 / 리더(판독기, 고정형·이동형·휴대형) / 서버(호스트).
- **동작 원리**: 리더 코일이 전자기장을 만들면 태그 코일이 전류를 유도함. 이 전류로 태그에 전원을 공급하고 리더 정보도 전달함. 태그 내부 회로는 2가지(정류회로 → DC 전원, 포락선 검파 회로 → 디지털 신호)이며, 태그는 변조로 응답함.
- **MIFARE 태그 특징**(표 11.2): Mifare 프로토콜, 수동(Passive)형, **1K바이트 EEPROM**(암호화), 처리부 있음, **13.56MHz**, 동작 거리 **1~2cm**. 실습에서는 카드형과 열쇠고리형을 씀.
- **1K EEPROM 구조**: **16섹터 × 4블록 × 16바이트**, 블록 번호 **0~63**(총 64블록). 각 섹터의 4번째 블록(3, 7, 11, … 63)이 **섹터 트레일러**이며 Key A(6B) + Access Bits(4B) + Key B(6B)로 구성됨. 블록 0은 Manufacturer Block(UID 포함). 출고 시 **Key A·Key B = 0xFF**. 블록에 접근할 때마다 해당 섹터의 키로 인증해야 함.
- **태그 정보**(표 11.3): Card UID(**4바이트**), SAK(Select Acknowledge, "SAK=0x80이면 Mifare 1KB"라고 쓰여 있으나 오류임, §3 참고), PICC type, Mifare 1KB.
- 용어: **PCD** = Proximity Coupling Device(리더), **PICC** = Proximity Integrated Circuit(Card)(태그). 강의 슬라이드 15에는 "Pxoximity"라는 오타가 있음.
- **RC522 리더 모듈**(표 11.4): 칩 MFRC522, 13.56MHz, 인터페이스 **SPI(기본)**/I2C/UART, 전송 속도 최대 **10Mbit/s**, 구동 전원 **3.3V**. 핀은 SDA(=SPI CS/SS), SCK, MOSI, MISO, IRQ, GND, RST, 3.3V.
- **SPI**: 모토롤라가 개발한 직렬 통신. 마스터 1개와 슬레이브 여러 개로 구성되며 **전이중(Full Duplex)** 방식임. 신호는 **MOSI, SCK, MISO, CS(SS)** 4가지. 마스터는 MOSI·SCK·CS를 출력하고 MISO를 입력받음. 슬레이브마다 별도의 SS선으로 선택함(SS는 active-low, 강의에서는 SS 위에 줄을 그어 표기함).
- **SPI와 I2C 비교**(표 11.6): 속도 고속/저속, 방식 양방향/단방향 직렬, 풀업 불필요/필요, 회선 4선/2선, 슬레이브 선택 CS(SS)선/SDA로 보내는 (7비트) 주소.
- **NodeMCU SPI 핀**(그림 11.8): **D5=GPIO14 SCK**, **D6=GPIO12 MISO**, **D7=GPIO13 MOSI**, **D8=GPIO15 CS(SS)**(HSPI). 표의 비고에는 D5가 "SCL (Clock)"이라고 오기되어 있음. NodeMCU가 마스터, RC522가 슬레이브임.
- **라이브러리**: Arduino 라이브러리 매니저에서 "MFRC522"를 검색해 **"MFRC522 by GithubCommunity"**(캡처 속 버전 **1.4.11**)를 설치함. `#include <SPI.h>`, `#include <MFRC522.h>`.
- **MFRC522 함수 원형**(강의 슬라이드 15~19 = 교재 p.305~307):
  - `MFRC522(byte chipSelectPin, byte resetPin)`: 생성자. CS 핀과 리셋 핀을 받음.
  - `void setSPIConfig(void)`: SPI 설정 및 초기화(실습 코드에서는 쓰지 않음).
  - `void PCD_Init(void)`: 리더 초기화(SPI 설정, 모듈 재설정, 기본 설정 적용).
  - `bool PICC_IsNewCardPresent(void)`: 새 태그가 감지되면 true.
  - `void PICC_DumpToSerial(Uid *uid)`: UID, SAK, 타입, 데이터 블록 전체를 시리얼로 출력.
  - `StatusCode PICC_HaltA(void)`: PICC 읽기 중단. 0=STATUS_OK, 1=STATUS_ERROR.
  - `bool PICC_ReadCardSerial(void)`: UID와 SAK을 읽어 `mfrc522.uid`에 저장. `typedef struct { byte size; byte uidByte[10]; byte sak; } Uid;` (size는 4, 7 또는 10)
  - `StatusCode PCD_Authenticate(byte command, byte blockAddr, MIFARE_Key *key, Uid *uid)`: command는 `PICC_CMD_MF_AUTH_KEY_A` 또는 `_KEY_B`. blockAddr는 0~63. key는 6바이트(기본 0xFFFFFFFFFFFF), `typedef struct { byte keyByte[MF_KEY_SIZE]; } MIFARE_Key;`.
  - `StatusCode MIFARE_Write(byte blockAddr, byte *buffer, byte bufferSize)`: 16바이트 쓰기. bufferSize는 항상 16. 먼저 인증해야 함.
  - `StatusCode MIFARE_Read(byte blockAddr, byte *buffer, byte *bufferSize)`: buffer는 **최소 18바이트**(데이터 16 + CRC 2), *bufferSize는 18 이상으로 설정해야 함. 먼저 인증해야 함.
  - 코드에서만 쓰이는 함수: `PCD_DumpVersionToSerial()`(펌웨어 버전 출력), `PCD_StopCrypto1()`(인증 상태 해제).

## 2. 실습 목록
| ID | 실습명 | 출처(강의 p./교재 쪽) | 사용 부품(모델명) | 라이브러리 | 핀 연결 | 핵심 함수 | 원본 코드 | MQTT/WiFi 필요 | 응용 가능 기능 |
|---|---|---|---|---|---|---|---|---|---|
| CH11-01 | RFID/NFC 태그의 UID, 타입, 데이터 블록을 읽어 시리얼 모니터에 출력 (실험 11-1) | 강의 슬라이드 13(배선), 14(코드 캡처 일부) / 교재 p.308~311 (PDF p316~319) | RFID-RC522 리더(MFRC522 칩), MIFARE 1K 카드형·열쇠고리형 태그 | SPI.h, MFRC522.h (GithubCommunity 1.4.11) | SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), IRQ-NC, GND-GND, RST-D0(GPIO16), 3.3V-3V. 강의 캡처 코드만 RST=2(D4) | PCD_Init, PCD_DumpVersionToSerial, PICC_IsNewCardPresent, PICC_ReadCardSerial, PICC_DumpToSerial | 교재 전체: `CH11-01_rfidTagDataRead_book.txt` / 강의 일부(캡처, 1~23행): `CH11-01_TagRead_lec.txt` | 불필요 | UID 확인 도구(다른 실습에서 등록할 UID를 알아낼 때) |
| CH11-02 | 태그 UID로 접속 제어(마스터 태그 등록 후 Access Granted/Denied) (실험 11-2) | 교재 p.312~314 (PDF p320~322) | RC522, MIFARE 태그 2개 이상 | SPI.h, MFRC522.h | 11-1과 같음(그림 11.10) | PICC_IsNewCardPresent, PICC_ReadCardSerial, uid.uidByte[i], String(…, HEX), concat, toUpperCase, PICC_HaltA | 교재 전체: `CH11-02_MyUidReg_book.txt` | 불필요 | 등록 카드 비교, 도어락, LED/부저 반응 추가, LoRa로 출입 이벤트 전송 |
| CH11-03 | 시리얼로 받은 값(1~3)에 따라 블록 2에 "Welcome Arduino"를 쓰기/지우기/덤프 (실험 11-3) | 교재 p.315~323 (PDF p323~331) | RC522, MIFARE 1K 태그 | SPI.h, MFRC522.h | 11-1과 같음(그림 11.15, USB 시리얼 추가) | MIFARE_Key, PCD_Authenticate(KEY_A), MIFARE_Write, MIFARE_Read, PICC_HaltA, PCD_StopCrypto1, memcpy/memset, Serial.write | 교재 전체: `CH11-03_StringWriteRead_book.txt` | 불필요 | 태그에 문자열 저장(이름, 메모), 블록 읽기/쓰기 |
| CH11-04 | 블록 2의 하위 4바이트를 정수로 쓰기: 1=+100, 2=0으로 초기화, 3=덤프 (실험 11-4) | 교재 p.323~331 (PDF p331~339) | RC522, MIFARE 1K 태그 | SPI.h, MFRC522.h | 11-1과 같음(그림 11.15) | 11-3 함수 + 바이트↔정수 변환(시프트), Serial.print(byte) | 교재 전체: `CH11-04_DataUpdate_book.txt` | 불필요 | 선불카드/포인트 적립·차감, 출석 횟수 카운트 |
| CH11-05 | MQTT로 태그 UID와 저장값 모니터링 (실험 11-5) | 교재 p.332~341 (PDF p340~349) | RC522, MIFARE 태그, (스마트폰 MQTT Dashboard 앱) | ESP8266WiFi.h, PubSubClient.h, SPI.h, MFRC522.h | 11-1과 같음(그림 11.15) | 11-4 함수 + setup_wifi, reconnect, client.publish | 교재 전체: `CH11-05_MQTT_nfcMonitor_book.txt` | **필요**(WiFi, test.mosquitto.org:1883) | MQTT를 LoRa 전송으로 바꿔 수신 측에 UID/값 표시 |

## 3. 실습별 상세

### CH11-01 RFID/NFC 태그에서 UID, 타입, 데이터 블록을 읽어 시리얼 모니터에 출력
- **요구사항**(교재 원문): "RFID 태그를 리더에 근접시켜 태그 정보를 읽어 들인 후 시리얼 모니터에 출력", "태그 정보로 UID, SAK, 타입, 데이터 블록을 시리얼 모니터에 출력". 스케치명은 `ESP8266_RC522_rfidTagDataRead`.
- **회로 연결표**(강의 슬라이드 13 = 교재 그림 11.9/11.10)

| RC522 핀 | NodeMCU 라벨(GPIO) |
|---|---|
| SDA (=SS, SPI CS) | D8 (GPIO15) |
| SCK | D5 (GPIO14) |
| MOSI | D7 (GPIO13) |
| MISO | D6 (GPIO12) |
| IRQ | NC (연결 안 함) |
| GND | GND |
| RST | D0 (GPIO16) |
| 3.3V | 3V(3.3V) — 5V 금지(구동 3.3V) |

- 시리얼 속도는 **115200**. 시작 메시지는 `Scan PICC to see UID, SAK, type, and data blocks...`.
- **출력 예시**(그림 11.11): `Card UID: 97 70 5A D3` / `Card SAK: 08` / `PICC type: MIFARE 1KB` / `Sector Block 0 1 2 … 15 AccessBits` 다음에 섹터 15부터 0까지 블록 덤프가 이어짐. 트레일러 블록은 `00 00 00 00 00 00 FF 07 80 69 FF FF FF FF FF FF [ 0 0 1 ]`, 데이터 블록은 `00 … 00 [ 0 0 0 ]`. 블록 0(그림 11.17)은 `97 70 5A D3 6E 08 04 00 62 63 64 65 66 67 68 69`.
  - 교재 설명: 트레일러의 Key A가 00으로 보이는 것은 "암호화되어 이렇게 보이는 것"이고 Key B는 모두 FF임.
- 태그를 너무 일찍 떼면 그림 11.12처럼 `MIFARE_Read() failed: The CRC_A does not match.`, `PCD_Authenticate() failed: Timeout in communication.`이 출력됨(교재 설명은 "PICC_HaltA()가 실행되며 Timeout 메시지").
- **강의와 교재의 차이**
  - 강의 슬라이드 14의 코드 캡처(교재 p.305에도 같은 캡처가 "그림 11.9"로 실림)는 스케치 이름이 `ESP8266_SPI_MFRC522_Tag_Read.ino`이고 **`#define RST_PIN 2 // (D4, GPIO2)`**임. 반면 배선도(강의 슬라이드 13, 교재 그림 11.9·11.10)와 교재 실습 코드는 **RST = 16 (D0, GPIO16)**. 시험에서는 배선과 코드의 RST 핀을 반드시 일치시켜야 함.
  - 캡처의 주석은 "MFRC522 모듈 초기화"/"객체 생성", 교재는 "MFRC522 RFID 리더기 초기화"/"인스턴스 생성"으로 다름. 둘 다 1~23행까지의 코드 로직은 같음.
- **원본 오류·주의**
  - 교재 그림 11.9라는 캡션이 p.304(배선도)와 p.305(라이브러리 캡처) 두 곳에 중복으로 붙어 있음.
  - 표 11.3과 p.310 본문의 "SAK = 0x80이면 Mifare 1KB"는 **오류**임. 출력 캡처에서는 `Card SAK: 08`이며, MIFARE Classic 1K의 SAK는 **0x08**임.
  - D8(GPIO15)은 부팅 시 LOW여야 하는 스트래핑 핀임. RC522 SDA에 연결하는 것은 일반적인 방법이지만, 부팅이 안 되면 배선을 확인할 것.

### CH11-02 RFID/NFC 태그의 UID를 사용하여 접속 제어
- **요구사항**(원문): "하나의 RFID 태그의 UID를 마스터 태그로 등록", "등록된 태그를 리더 주위에 근접시키면 "Access Granted !!!" 라는 메시지를 시리얼 모니터에 출력", "등록되지 않은 태그를 … "Access Denied !!!" … 출력", "[그림 11.10]의 회로를 사용". 스케치명은 `ESP8266_RC522_MyUidReg`.
- **동작**: setup()에서 `Tag Registration is necessary !!!`를 출력한 뒤 `while(!successReg) successReg=myTagRegister();`로 첫 태그가 들어올 때까지 기다리고, 첫 태그를 등록하면 `registered Tag : 97705AD3`을 출력함. loop()는 새 태그의 UID 4바이트를 HEX 문자열로 만들어 대문자로 바꾼 뒤 `tagID == myTag`인지 비교함.
- **UID를 String으로 만드는 원문 코드**: `for(int i=0; i<4 ; i++) { myTag.concat(String(mfrc522.uid.uidByte[i], HEX)); } myTag.toUpperCase();`
- **출력 예시**(그림 11.13): 부팅 쓰레기 문자 / `Tag Registration is necessary !!!` / `registered Tag : 97705AD3` / `----…---- !!` / `Access Granted !!!!` / `----…---- !!` / `Access Denied !!!!`
- 회로는 11-1과 같음. 시리얼 속도는 115200.
- **원본 오류·주의**
  - `String(byte, HEX)`는 **앞자리 0을 채우지 않음**. 0x0A는 "A"가 되어 UID 길이가 달라지고, 경우에 따라 서로 다른 UID가 같은 문자열이 될 수도 있음. 예시 UID(97 70 5A D3)는 모든 바이트가 0x10 이상이라 문제가 드러나지 않았음. 응용할 때는 `if (b < 0x10) s += "0";`을 넣는 것이 안전함(원본에는 없음).
  - `uid.size`를 쓰지 않고 4바이트로 고정함. 7바이트 UID 태그는 일부만 비교됨.
  - `boolean myTagRegister(void)` 안의 두 번째 `return ;`은 반환값이 없는 return임(bool 함수인데 값이 없음). G++에서는 기본적으로 "return-statement with no value" **컴파일 오류**이고, `-fpermissive` 옵션이 있을 때만 경고로 바뀜. 실제 보드 패키지에서 컴파일되는지는 확인하지 못했음. 응용 코드에서는 `return 0;`으로 고칠 것. 주석 "loop 함수의 시작으로 감"도 실제 동작(함수 반환)과 맞지 않음.
  - 요구사항 본문은 "!!!"(3개)인데 코드와 출력은 "!!!!"(4개)임.
  - 등록 직후 같은 태그를 계속 대고 있으면 PICC_HaltA 상태이므로 바로 다시 인식되지는 않음. 태그를 뗐다가 다시 대야 함.
  - LED·부저 반응은 **원문에 없음**(이 장 전체에 LED/부저 코드 없음).

### CH11-03 시리얼 모니터로부터 수신한 값에 따라 데이터를 RFID 태그에 쓰고 지우기
- **요구사항**(원문): 시리얼 모니터 줄바꿈 옵션을 **"No line ending"**, 속도를 **115200**으로 설정하고 숫자 1~3을 입력함.

| 값 | 동작 |
|---|---|
| 1 | 태그 두 번째 블록(block 2)에 새 16바이트 데이터 "Welcome Arduino"를 쓰기 |
| 2 | 블록 2 지우기(아스키 값 0을 16바이트 쓰기) |
| 3 | 태그 정보를 시리얼 모니터에 출력 |

  - 쓰기 전에 16바이트를 읽어 출력하고, 쓴 뒤 다시 읽어 출력해 제대로 써졌는지 확인함. 초기값은 0x00 16개(아스키로 표시하면 공백).
- 스케치명은 `ESP8266_RC522_StringWriteRead`. 회로는 그림 11.15(11-1과 같고 PC USB 연결이 추가로 그려져 있음).
- **보안 키**: `MFRC522::MIFARE_Key key;`이며 setup()에서 `key.keyByte[i] = 0xFF` 6바이트로 설정함. **인증은 Key A**(`MFRC522::PICC_CMD_MF_AUTH_KEY_A`)로 하고, 대상은 해당 섹터의 트레일러 블록(`sectorNum*4 + 3`)임.
- writeBlock은 트레일러 블록(blockNumber%4==3)이면 쓰기를 거부함(return 2). 반환값은 인증 실패 3, 쓰기 실패 4, 성공 0.
- readBlock은 `byte buffersize = 18;`로 `MIFARE_Read(blockNumber, arrayAddress, &buffersize)`를 호출함.
- **출력 예시**: 그림 11.16은 메뉴(`1. 태그 블록에 데이터 쓰기` / `2. 태그 블록 지우기` / `3. 태그 정보 시리얼 모니터에 출력` / `==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)`). 그림 11.18은 `태그를 대주세요 !!!   태그 선택 됨` / `데이터를 쓰기 전에 블록을 읽기 : (공백)` / `2 은 데이터 블록 임` / `데이터를 쓴 후 블록을 읽기 : Welcome Arduino` / `---------------- Completion !!`. 그림 11.19는 덤프에서 블록 2가 `57 65 6C 63 6F 6D 65 20 41 72 64 75 69 6E 6F 00`으로 나옴. 그림 11.20은 2를 입력했을 때 쓰기 전 "Welcome Arduino", 쓴 후 공백.
- **원본 오류·주의**
  - **코드와 출력 캡처가 다름**: 출력에는 `태그 선택 됨`이 찍혀 있지만 11-3 코드에는 `Serial.println("태그 선택 됨");`이 없음(11-4와 11-5 코드에는 있음).
  - p.315의 그림 캡션이 "그림 8.14"로 되어 있음(본문은 그림 11.14로 참조함). 다른 책 번호가 남은 것으로 보임.
  - `"Welcome Arduino"`는 15글자 + NUL = 16바이트라 `memcpy(..., sizeof(blockContent))`가 정확히 맞음. 문자열을 바꿀 때 16바이트를 넘거나 모자라면 주의해야 함(짧은 문자열을 memcpy 16으로 복사하면 리터럴 범위를 넘어 읽게 됨).
  - writeBlock/readBlock의 반환값을 호출부에서 확인하지 않음. 인증에 실패해도 "쓴 후 읽기"가 그대로 출력됨.
  - `byte status = mfrc522.PCD_Authenticate(...)`: 반환형 StatusCode(enum : byte)를 byte에 저장함. 동작에는 문제없음.
  - writeBlock, readBlock, blockDataDisplay를 loop() 뒤에 정의했음. Arduino IDE가 프로토타입을 자동 생성하므로 컴파일은 됨.
  - 메뉴에서 입력을 받은 뒤에는 `choice`가 유지되므로, 같은 기능이 다음 태그에도 계속 적용됨.

### CH11-04 시리얼 모니터로부터 수신한 값에 따라 RFID 태그 값 관리
- **요구사항**(원문): No line ending, 115200 설정. 1이면 "태그 두 번째 블록(block 2)의 하위 4바이트를 정수형(int)으로 사용하며 태깅할 때 마다 100씩 증가하여 쓰기", 2이면 "하위 4바이트 값을 정수값 0으로 초기화", 3이면 "태그 정보 시리얼 모니터에 출력". 태그를 댈 때마다 현재 값을 읽어 출력하고, 100을 더한 다음 값을 쓰고, 다시 읽어 확인함.
- 스케치명은 `ESP8266_RC522_DataUpdate`. 회로는 그림 11.15.
- **하위 4바이트 = 블록의 byte 12~15**이며 빅엔디언으로 저장함(byte15가 최하위 바이트).
  - 정수를 블록으로 옮기는 `rfidNumDataToBlock()`: `readBlockData[15-i] = (byte)(copy & 0xFF); copy >>= 8;`
  - 블록을 정수로 옮기는 `BlockTorfidNumData()`: `num += readBlockData[15-i] * (0x01 << 8*i);`
  - 쓰기는 `writeBlock(block, readBlockData)`로, 방금 읽은 16바이트에서 하위 4바이트만 바꿔 다시 씀(앞의 12바이트는 보존됨).
- **출력 예시**: 그림 11.22는 `데이터를 쓰기 전에 블록을 읽기 (4바이트) : 0 0 3 32  => 800` / `2 은 데이터 블록 임` / `데이터를 쓴 후 블록을 읽기 (4바이트) : 0 0 0 0  => 0`. 그림 11.23~25는 0 → 100 → 200 → 300(`0 0 1 44 => 300`). 그림 11.26은 덤프에서 블록 2가 `32 30 32 35 2F 32 2F 37 00 00 00 00 00 00 01 2C`(앞 8바이트는 다른 실험에서 남은 "2025/2/7")로 나옴.
- **원본 오류·주의**
  - blockDataDisplay_4Byte의 주석은 "각 바이트를 ASCII로 출력"이지만 실제로는 `Serial.print(byte)`라서 **10진수로 출력**됨.
  - `0x01 << 8*i`는 int 시프트임. i=3이면 1<<24로 문제없음(32비트 int).
  - 11-3과 같이 인증/쓰기 실패를 확인하지 않음. 쓰기 전 readBlock이 실패하면 readBlockData에 이전 값이 남은 채로 계산됨.
  - `blockContent[16]`은 선언만 하고 쓰지 않음.

### CH11-05 MQTT 통신을 사용하여 RFID/NFC 태그 값 모니터링
- **개요**(원문): "[실험 11-4]와 동일하나 이번 실습에서는 태깅한 NFC 태그의 UID 값과 태그에 저장된 값을 대시보드에서 모니터링".
- **브로커**: test.mosquitto.org(또는 mqtt-dashboard.com), 포트 1883. clientId는 `"ESP8266Client-" + String(random(0xffff), HEX)`.
- **토픽**
  - 발행 `nodeMCU/nfcId`: 페이로드는 `"<UID> 님이 태깅하셨읍니다."`. 교재 본문은 "UID값 님이 태깅하셨습니다."라고 썼지만 코드는 "셨읍니다"임.
  - 발행 `nodeMCU/nfcValue`: 페이로드는 **새로 쓸 값**(+100 또는 0을 적용한 rfidNumData).
  - 구독은 대시보드 앱만 함(NodeMCU는 구독 없음, callback 없음).
- **대시보드**: MQTT Dashboard 앱의 Text 위젯 2개. "RFID/NFC 태그 UID"(topic nodeMCU/nfcId, 폰트 20, Show unit disable)와 "RFID/NFC 태그 저장 값"(topic nodeMCU/nfcValue). 그림 11.28 예시는 `76F6E01F 님이 태깅하셨읍니다.` / `700`.
- 하드웨어는 그림 11.15의 구성을 그대로 씀. ssid/password는 교재에서 `***********`로 가려져 있음.
- `char publishPayload[50];`에 `toCharArray(publishPayload, s.length()+1)`로 넣어 `client.publish(topic, publishPayload)`로 발행함. 두 발행 사이에 `delay(200)`이 있음.
- **원본 오류·주의**
  - 발행은 블록에 쓰기 **전**에 함. 쓰기에 실패해도 새 값이 발행됨.
  - 한글 페이로드는 UTF-8 기준으로 "님이 태깅하셨읍니다." 하나에 약 28바이트임. UID 8자를 더해도 50바이트 안에 들어가지만 여유가 크지 않음.
  - 시험장에서는 **MQTT 실제 통신이 불가**하므로 setup_wifi()의 무한 대기(`while (WiFi.status() != WL_CONNECTED)`) 때문에 **setup()에서 멈춤**. 이 코드를 그대로 쓰면 안 되고, WiFi/MQTT 부분을 빼거나 LoRa 전송으로 바꿔야 함.

## 4. 과제/연습문제/도전과제
- 강의 PPTX(슬라이드 1~19)와 교재 11장(PDF p303~p349) 어디에도 "과제", "실습 과제", "연습", "도전" 항목은 **없음**. 실험 11-1~11-5만 있음.

## 5. 시험 대비 메모
- **핀 충돌(가장 중요)**: RC522 SPI는 **D5(SCK)·D6(MISO)·D7(MOSI)·D8(SS)**를 하드웨어 SPI 핀으로 고정 사용함(바꿀 수 없음). 그런데 **LoRa 모듈은 D5/D6을 SoftwareSerial로 사용**하므로 **RC522와 LoRa를 한 NodeMCU에서 같이 쓰면 D5/D6이 충돌함.**
  - 대책 1: LoRa SoftwareSerial을 SPI와 겹치지 않는 핀으로 옮김. 후보는 D1(GPIO5)/D2(GPIO4). D3(GPIO0)/D4(GPIO2)는 부팅 스트래핑 핀이라 주의해야 하고, D4에는 내장 LED가 있음. D0(GPIO16)은 RC522 RST가 쓰고 있음.
  - 대책 2: RC522 RST를 D0에서 다른 핀으로 바꾸고 D0을 비우는 방법도 있음(강의 캡처는 RST=D4(GPIO2)). RST 핀은 `#define RST_PIN`만 바꾸면 됨.
  - 대책 3: NodeMCU가 2개이므로 **1번 보드 = RC522 + LoRa 송신, 2번 보드 = LoRa 수신 + 표시/액추에이터**로 나누는 구성이 자연스러움. 단, 1번 보드에서도 LoRa 핀은 D5/D6이 아닌 핀으로 옮겨야 함.
  - SoftwareSerial은 아무 GPIO에서나 동작하지만(RX에 GPIO16은 사용 불가), SPI 핀은 고정임.
- 남은 GPIO 정리(RC522 + RST=D0 기준): 사용 중은 D0, D5, D6, D7, D8. 자유로운 핀은 D1, D2, (D3, D4 주의), A0, (RX/TX는 시리얼 모니터와 충돌).
- **결합 예상 문제**: 등록된 카드를 대면 LED ON 또는 부저, 미등록이면 다른 반응(LED/부저는 원문에 없으므로 4·5장의 디지털 출력 코드와 결합). UID나 저장값을 LoRa로 보내 다른 보드에서 출력. 11-4의 포인트 적립을 LoRa로 보고. 버튼(5장) 입력으로 등록 모드 전환.
- **UID를 String으로 만들 때 앞자리 0이 빠지는 문제**를 응용 코드에서 보완할 것(§3 CH11-02).
- 함수 빈칸 대비: `PICC_IsNewCardPresent()` → `PICC_ReadCardSerial()` → `mfrc522.uid.uidByte[i]` → `PICC_HaltA()` 순서. 블록 접근은 `PCD_Authenticate(KEY_A, trailerBlock, &key, &uid)` → `MIFARE_Read/Write` → `PCD_StopCrypto1()`. MIFARE_Read 버퍼는 18바이트, Write는 16바이트. 기본 키는 0xFF×6. 트레일러 블록은 `sector*4+3`.
- 시리얼 모니터 설정은 115200 baud. 메뉴 입력은 **No line ending**(줄바꿈 문자가 들어가면 `else return`으로 무시되긴 하지만 교재 지시는 No line ending).
- 강의 자료의 오기(시험 서술형에 나오면 주의): 슬라이드 12의 RC522 특징에 "지원버전 : EDR Bluetooth 2.0"이 들어가 있음(블루투스 슬라이드에서 복사된 것으로 보이는 오류, 교재 표 11.4에는 없고 교재는 "SPI(기본), I2C, UART"). 슬라이드 4와 교재 그림 11.8의 D5 비고 "SCL (Clock)"은 SCK의 오기. 슬라이드 15의 "FRC522"는 MFRC522의 오타. 슬라이드 3의 I2C 슬레이브 선택은 "SDA선으로 전송되는 7비트 슬레이브주소"(교재는 "7비트" 없음).

## 6. 미확인 목록
| 위치 | 사유 |
|---|---|
| 강의 슬라이드 14 코드 캡처(image15) 24행 이후, 각 행 오른쪽 끝 | 캡처 범위 밖이라 잘림. 내용은 교재 실험 11-1 코드와 같을 것으로 추정되나 확인할 수 없음 |
| 교재 코드 중 `"----…---- !!"`, `"====…===="`, `"---- Completion !!"`, `// 토픽설정----` 의 대시/등호 개수 | 스캔 해상도로는 정확한 개수를 셀 수 없음. 원본 코드 파일에 "근사"로 표시함(기능에는 영향 없음) |
| 교재 코드 전체의 기호 대조 | 교재 대조용 txt가 0바이트이고, 11주 SPI 강의용 `_text` 파일도 없어 이미지 판독만으로 전사함 |
