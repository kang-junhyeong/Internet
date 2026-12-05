/*
 * ==================================================================
 * 코드명   : CH11_05_MQTT_nfcMonitor
 * 분류     : [수업] 교재 실험 11-5 기반 (자리표시자 변경 외 원문 그대로)
 * 구현 기능: 실험 11-4(블록 2 하위 4바이트 +100/0/덤프)와 같고, 태깅한 UID 와 새 값을 MQTT 로 발행
 *            nodeMCU/nfcId  ← "<UID> 님이 태깅하셨읍니다." / nodeMCU/nfcValue ← 새 값
 * 장/주차  : 11장 SPI·RFID/NFC / 11주
 * 출처     : 교재 p.332~341 (실험 11-5), original_code/CH11/CH11-05_MQTT_nfcMonitor_book.txt
 * 준비 부품: NodeMCU 1, RFID-RC522 1, MIFARE 태그, (스마트폰 MQTT Dashboard 앱 Text 위젯 2개)
 * 라이브러리: ESP8266WiFi(코어 내장), PubSubClient, SPI(코어 내장), MFRC522
 * 핀 연결  : RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12), RST-D0(GPIO16), 3.3V-3V, GND-GND
 * 시리얼   : 115200 bps, 줄 끝 "No line ending"
 * 입력 예시: 1  (전송 후 태그를 댐)
 * 예상 출력: Publish message: 76F6E01F 님이 태깅하셨읍니다. / Publish message: 700 / ...
 * 인터넷   : 필요 — 시험장 실행 불가 (WiFi + test.mosquitto.org:1883). setup_wifi() 에서 접속될 때까지 멈춤.
 *            시험에서는 CH11_04 를 쓰거나 MQTT 부분을 LoRa/시리얼 출력으로 바꿀 것.
 * 수정할 곳: [시험 수정 구간] 검색 → ssid/password, 브로커, 토픽
 * 원본 대비: ssid/password "***********" → "your_ssid"/"your_password". 그 외 원문 그대로.
 *            (toCharArray 는 원본부터 length()+1 로 올바름)
 *            ※ UID 문자열은 0 채움 없음(원본) — 0x0A → "A". 정확한 표기는 _EXTRA_자체제작/CH11_X01 참고.
 *            ※ 발행이 블록 쓰기 "전"에 이루어짐(쓰기 실패해도 새 값 발행) — 원본 동작.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2, 2026-12-05) / 실제 하드웨어 검증 필요
 * ==================================================================
 */
#include <ESP8266WiFi.h>  // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h> // MQTT 클라이언트 라이브러리 삽입
#include <SPI.h>          // SPI 라이브러리 삽입
#include <MFRC522.h>      // RFID 리더 MFRC522 라이브러리 삽입

// ===== [시험 수정 구간] =====
#define RST_PIN  16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN   15  // MFRC522 SS에 연결된 핀 번호 변수 정의  (D8, GPIO15)
const char* ssid = "your_ssid";         //WiFi 네트워크 이름
const char* password = "your_password"; // WiFi 네트워크 비번
const char* mqtt_server = "test.mosquitto.org"; //mqtt 브로커
// 토픽설정------------------------
const char* nfcIdTopic = "nodeMCU/nfcId";       // 클라이언트 발행 토픽
const char* nfcValueTopic = "nodeMCU/nfcValue"; // 클라이언트 발행 토픽
// ===== [수정 구간 끝] =====

WiFiClient espClient; // 네트워크 클라이언트로 WiFiClient 객체 생성
PubSubClient client(espClient); // 생성된 TCP 클라이언트를 이용하여 MQTT 클라이언트 인스턴스 생성
char publishPayload[50]; // 발행 메시지 페이로드를 저장하는 변수

MFRC522 mfrc522(SS_PIN, RST_PIN); // MFRC522 객체 생성
MFRC522::MIFARE_Key key; //MFRC522 클래스 내부에 정의된 구조체에 대한 인스턴스 생성

int block = 2; // 쓰고 읽으려는 블록 위치 번호
unsigned char blockContent[16]; // 블록 위치에 쓸 16 바이트를 저장하는 변수

//블록에 데이터를 쓰기전, 쓴후 읽어들여 저장하는 변수
// (18바이트 필요 16바이트 데이터+2바이트 CRC)
unsigned char readBlockData[18];
char choice;  // 수행하고자 하는 기능 입력 값(1~3)
unsigned int rfidNumData = 0; // rfid 태그에 쓰거나 읽은 값을 저장하는 변수 정의

// 초기화, 메뉴 출력, 키 설정, WiFi·MQTT 설정
void setup() {
  Serial.begin(115200);     // 시리얼 모니터와 시리얼 개방, 통신속도 설정
  SPI.begin();              // SPI 인터페이스 초기화
  mfrc522.PCD_Init();       // MFRC522 RFID 리더기 초기화
  Serial.println("===============================================");
  Serial.println("1. 태그 블록에 데이터 쓰기");
  Serial.println("2. 태그 블록 지우기");
  Serial.println("3. 태그 정보 시리얼 모니터에 출력");
  Serial.println("");
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)");
  Serial.println("===============================================");

  // 읽기와 쓰기 기능을 수행하기 위한 보안 키로 6바이트가 0xFF로 초기화
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF; // keyByte는 MIFARE_Key struct에 정의되어 있음
  }
  setup_wifi(); // wifi 설정함수 호출
  client.setServer(mqtt_server, 1883); // MQTT 서버 연결 정보 등록
}

// MQTT 유지 + 메뉴/태그 처리 + 발행
void loop() {
  if (!client.connected()) {  // 클라이언트가 서버에 연결되어 있는지 확인
    reconnect(); // 연결되어 있지 않으면 연결 시도
  }
  client.loop(); //클라이언트가 수신 메시지를 처리하고 서버에 연결 유지

  if (Serial.available()) { //수신 버퍼에 수신 데이터가 있는지 확인
    choice = Serial.read(); //수신 버퍼에서 1바이트 읽어오기
    if (choice != '1' && choice != '2' && choice != '3') return;

    Serial.print("\n태그를 대주세요 !!!   ");
  }

  if ( ! mfrc522.PICC_IsNewCardPresent()) { // 새로운 태그가 감지되었는지 확인
    return ; // 새로운 카드가 아니면 loop 함수의 시작으로 돌아감
  }

  // 태그(PICC)의 UID와 SAK을 읽을 수 있는지 확인
  if ( ! mfrc522.PICC_ReadCardSerial()) { // PICC의 UID와 SAK을 읽을 수 있는지 확인
    return ; // 읽을 수 없으면 loop 함수의 시작으로 돌아감
  }

  if (choice == '3') {
    // 태그 정보(UID, SAK, 타입, 데이터 블록)들을 시리얼 모니터에 출력
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return; // loop 함수의 시작으로 돌아감
  }

  Serial.println("태그 선택 됨"); // 문자열 출력

  Serial.print("데이터를 쓰기 전에 블록을 읽기 (4바이트) : ");
  readBlock(block, readBlockData); // 블록 읽기
  BlockTorfidNumData(); // 하위 4 바이트(int)에 해당하는 정수 값 결정하는 함수 호출
  blockDataDisplay_4Byte();

  if (choice == '1') {
    rfidNumData += 100; // 100증가
  }
  else if (choice == '2') {
    rfidNumData = 0; // 0으로 초기화
  }

  String tagID = ""; // 새로 읽어 들일 UID를 저장하는 변수
  for (int i = 0; i < 4 ; i++) {  // 4바이트의 UID
    tagID.concat(String(mfrc522.uid.uidByte[i], HEX)); //16진수로 변환하여 문자열에 추가
  }
  tagID.toUpperCase(); // 대문자로 변환

  Serial.print("Publish message: ");
  String tagIDString = tagID + " 님이 태깅하셨읍니다.";
  Serial.println(tagIDString);
  //String을 문자배열로 변환
  tagIDString.toCharArray(publishPayload, tagIDString.length() + 1);
  client.publish(nfcIdTopic, publishPayload); // 토픽 발행
  delay(200);

  Serial.print("Publish message: ");
  String rfidNumDataString = (String)rfidNumData;
  Serial.println(rfidNumDataString);
  // String을 문자배열로 변환
  rfidNumDataString.toCharArray(publishPayload, rfidNumDataString.length() + 1);
  client.publish(nfcValueTopic, publishPayload); // 토픽 발행

  rfidNumDataToBlock(); // 정수값을 하위 4바이트에 저장하는 함수 호출
  writeBlock(block, readBlockData); // 블록 위치에 16바이트를 쓰는 함수 호출

  Serial.print("데이터를 쓴 후 블록을 읽기 (4바이트) : ");
  readBlock(block, readBlockData); // 블록을 되읽기
  blockDataDisplay_4Byte();

  mfrc522.PICC_HaltA();  // 읽기 중단
  mfrc522.PCD_StopCrypto1(); // PCD가 인증된 상태에서 나감
  Serial.println("---------------- Completion !!"); // 문자열 출력
}

// WiFi AP 접속 (접속될 때까지 대기)
void setup_wifi() {
  delay(10); // 10ms 대기
  WiFi.mode(WIFI_STA); // WiFi를 STA 모드로 설정
  WiFi.begin(ssid, password); // WiFi 연결 시도
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  while (WiFi.status() != WL_CONNECTED) {  // 접속될 때까지 대기
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected to ");
  Serial.println(ssid); // WiFi 네트워크 이름 출력
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); //AP에 의해 ESP 모듈에 할당된 IP 출력
}

// MQTT 브로커 재접속
void reconnect() {
  while (!client.connected()) { // 클라이언트가 서버에 연결되어 있는지 확인
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-"; // 클라이언트 Id
    clientId += String(random(0xffff), HEX); // 클라이언트 Id에 램덤 숫자 추가
    if (client.connect(clientId.c_str())) { // 클라이언트 연결을 성공하였다면
      Serial.print("connected to");
      Serial.println(mqtt_server);
    }
    else {
      Serial.print("failed, rc=");
      Serial.print(client.state()); // 연결 실패에 대한 클라이언트의 현재 상태를 출력
      Serial.println(" try again in 5 seconds");
      delay(5000); // 재시도하기 전 5초 대기
    }
  }
}

// 정수 rfidNumData → readBlockData[12~15]
void rfidNumDataToBlock(void) {
  unsigned int copyrfidNumData = rfidNumData;

  for (int i = 0; i < 4; i++) { // 4번 반복
    readBlockData[15 - i] = (byte) (copyrfidNumData & 0xFF); //4바이트의 각 값을 결정
    copyrfidNumData >>= 8; // 다음 바이트를 위해 우측으로 8번 쉬프트
  }
}

// readBlockData[12~15] → 정수 rfidNumData
void BlockTorfidNumData(void) {
  unsigned int num = 0;

  for (int i = 0; i < 4; i++) { // 4번 반복 (int에 해당하는 4바이트)
    num += readBlockData[15 - i] * (0x01 << 8 * i); // 4바이트에 해당하는 정수값 결정
  }
  rfidNumData = num; // 정수 값을 rfidNumData에 저장
}

// 블록에 16바이트 쓰기
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int  sectorNum =  blockNumber / 4;   // 블록에 대한 섹터 번호
  int  trailerBlock = sectorNum * 4 + 3;  // 블록에 대한 트레일러 블록 위치
  if (blockNumber % 4 == 3) {  // 블록이 트레일러 블록 인지 확인
    Serial.print(blockNumber);
    Serial.println(" 은 트레일러(trailer) 블록 임");
    return 2;
  }
  Serial.print(blockNumber);
  Serial.println(" 은 데이터 블록 임 ");

  // 블록 쓰기를 위해 인증 수행
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) { // 인증에 성공하였는지 확인
    Serial.print("PCD_Authenticate() failed: ");
    return 3; //return "3" as error message
  }

  // 해당 블록 위치에 데이터 쓰기
  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) { //데이터 쓰기에 성공하였는지 확인
    Serial.print("MIFARE_Write() failed: ");
    return 4; // return "4" as error message
  }
  return 0;
}

// 하위 4바이트 출력
void blockDataDisplay_4Byte() {
  for (int j = 3 ; j >= 0 ; j--) {  // 블록 내용을 시리얼 모니터에 출력
    Serial.print(readBlockData[15 - j]); // 각 바이트를 10진수로 출력
    Serial.print(" ");
  }
  Serial.println(" => " + (String)rfidNumData);
}

// 블록 16바이트 읽기
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int  sectorNum =  blockNumber / 4;  // 블록에 대한 섹터 번호
  int trailerBlock = sectorNum * 4 + 3; // 블록에 대한 트레일러 블록 위치

  // 블록 읽기를 위해 인증 수행
  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {  // 인증에 성공하였는지 확인
    Serial.print("PCD_Authenticate() failed (read): ");
    return 3; //return "3" as error message
  }

  // 해당 블록 위치에서 데이터 읽기
  byte buffersize = 18; // 읽기 버퍼 크기를 저장하는 변수 선언
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &buffersize);
  if (status != MFRC522::STATUS_OK) { //데이터 읽기에 성공하였는지 확인
    Serial.print("MIFARE_read() failed: ");
    return 4; //return "4" as error message
  }
  return 0;
}
