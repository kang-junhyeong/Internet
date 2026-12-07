#include <ESP8266WiFi.h>   // ESP8266WiFi 라이브러리 삽입
#include <PubSubClient.h>  // MQTT 클라이언트 라이브러리 삽입
#include <SPI.h>           // SPI 라이브러리 삽입
#include <MFRC522.h>       // RFID 리더 MFRC522 라이브러리 삽입

#define RST_PIN 16  // MFRC522 RST에 연결된 핀 번호 변수 정의 (D0, GPIO16)
#define SS_PIN 15   // MFRC522 SS에 연결된 핀 번호 변수 정의 (D8, GPIO15)

// WiFi 설정 (실제 환경에 맞게 입력)
const char* ssid = "YOUR_WIFI_SSID";          // WiFi 네트워크 이름
const char* password = "YOUR_WIFI_PASSWORD";  // WiFi 네트워크 비번

// MQTT 브로커 및 토픽 설정
const char* mqtt_server = "test.mosquitto.org";  // MQTT 브로커
const char* nfcIdTopic = "nodeMCU/nfcId";        // RFID UID 발행 토픽
const char* nfcValueTopic = "nodeMCU/nfcValue";  // RFID 저장 값 발행 토픽
char publishPayload[50];                         // MQTT 메시지 전송 버퍼

WiFiClient espClient;
PubSubClient client(espClient);
MFRC522 mfrc522(SS_PIN, RST_PIN);  // MFRC522 객체 생성
MFRC522::MIFARE_Key key;           // MIFARE 보안 키 구조체

int block = 2;                    // 쓰고 읽으려는 블록 위치 번호
unsigned char readBlockData[18];  // 블록 데이터 버퍼 (16B 데이터 + 2B CRC)
char choice;                      // 기능 입력 값 (1~3)
unsigned int rfidNumData = 0;     // 태그에 쓰거나 읽은 값을 저장하는 변수


void setup() {
  Serial.begin(115200);  // 시리얼 통신 초기화
  SPI.begin();           // SPI 인터페이스 초기화
  mfrc522.PCD_Init();    // RFID 리더기 초기화

  setup_wifi();                         // WiFi 연결
  client.setServer(mqtt_server, 1883);  // MQTT 브로커 설정

  Serial.println("=========================================");
  Serial.println("1. 태그 블록에 데이터 쓰기");
  Serial.println("2. 태그 블록 지우기");
  Serial.println("3. 태그 정보 시리얼 모니터에 출력");
  Serial.println();
  Serial.println("==> 수행하고자 하는 기능을 시리얼 모니터에 입력(1~3)");
  Serial.println("=========================================");

  // 보안 키 기본값(0xFF 6바이트) 초기화
  for (byte i = 0; i < 6; i++) {
    key.keyByte[i] = 0xFF;
  }
}

void loop() {
  // MQTT 브로커 연결 유지
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // 시리얼 모니터 명령 수신
  if (Serial.available()) {
    choice = Serial.read();
    if (choice != '1' && choice != '2' && choice != '3') return;

    Serial.print("\n태그를 대주세요 !!! ");
  }

  // 새로운 태그 감지 확인
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }

  // 태그 UID 읽기 확인
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // 3번 선택 시 태그 덤프 출력 후 복귀
  if (choice == '3') {
    mfrc522.PICC_DumpToSerial(&(mfrc522.uid));
    return;
  }

  Serial.println("태그 선택 됨");

  // 데이터 쓰기 전 블록 읽기
  Serial.print("데이터를 쓰기 전에 블록을 읽기 (4바이트) : ");
  readBlock(block, readBlockData);
  BlockTorfidNumData();  // 하위 4바이트를 정수로 변환
  blockDataDisplay_4Byte();

  if (choice == '1') {
    rfidNumData += 100;  // 100 증가
  } else if (choice == '2') {
    rfidNumData = 0;  // 0으로 초기화
  }

  // 인식된 카드 UID 문자열 추출
  String tagID = "";
  for (int i = 0; i < 4; i++) {
    tagID.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  tagID.toUpperCase();

  // UID MQTT 토픽 발행
  Serial.print("Publish message: ");
  String tagIDString = tagID + " 님이 태깅하셨읍니다.";
  Serial.println(tagIDString);
  tagIDString.toCharArray(publishPayload, tagIDString.length() + 1);
  client.publish(nfcIdTopic, publishPayload);
  delay(200);

  // 태그 데이터 값 MQTT 토픽 발행
  Serial.print("Publish message: ");
  String rfidNumDataString = (String)rfidNumData;
  Serial.println(rfidNumDataString);
  rfidNumDataString.toCharArray(publishPayload, rfidNumDataString.length() + 1);
  client.publish(nfcValueTopic, publishPayload);

  // 연산된 정수값을 블록 데이터에 반영 후 카드에 쓰기
  rfidNumDataToBlock();
  writeBlock(block, readBlockData);

  // 데이터 쓴 후 블록 되읽기
  Serial.print("데이터를 쓴 후 블록을 읽기 (4바이트) : ");
  readBlock(block, readBlockData);
  blockDataDisplay_4Byte();

  mfrc522.PICC_HaltA();       // 읽기 중단
  mfrc522.PCD_StopCrypto1();  // 암호화 통신 종료
  Serial.println("----------------- Completion !!");
}

// WiFi 연결 함수
void setup_wifi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("WiFi connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// MQTT 재연결 함수
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    Serial.println(mqtt_server);

    // 중복 방지를 위한 랜덤 클라이언트 ID 생성
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.print("connected to ");
      Serial.println(mqtt_server);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// 정수 데이터를 4바이트 배열로 변환
void rfidNumDataToBlock(void) {
  unsigned int copyrfidNumData = rfidNumData;
  for (int i = 0; i < 4; i++) {
    readBlockData[15 - i] = (byte)(copyrfidNumData & 0xFF);
    copyrfidNumData >>= 8;
  }
}

// 4바이트 배열 데이터를 정수로 변환
void BlockTorfidNumData(void) {
  unsigned int num = 0;
  for (int i = 0; i < 4; i++) {
    num += readBlockData[15 - i] * (0x01 << (8 * i));
  }
  rfidNumData = num;
}

// 블록 쓰기 함수
int writeBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum = blockNumber / 4;
  int trailerBlock = sectorNum * 4 + 3;

  if (blockNumber % 4 == 3) {
    Serial.print(blockNumber);
    Serial.println(" 은 트레일러(trailer) 블록 임");
    return 2;
  }

  Serial.print(blockNumber);
  Serial.println(" 은 데이터 블록 임 ");

  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed: ");
    return 3;
  }

  status = mfrc522.MIFARE_Write(blockNumber, arrayAddress, 16);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("MIFARE_Write() failed: ");
    return 4;
  }

  return 0;
}

// 하위 4바이트 데이터 출력 함수
void blockDataDisplay_4Byte() {
  for (int j = 3; j >= 0; j--) {
    Serial.print(readBlockData[15 - j]);
    Serial.print(" ");
  }
  Serial.println(" => " + (String)rfidNumData);
}

// 블록 읽기 함수
int readBlock(int blockNumber, unsigned char arrayAddress[]) {
  int sectorNum = blockNumber / 4;
  int trailerBlock = sectorNum * 4 + 3;

  byte status = mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, trailerBlock, &key, &(mfrc522.uid));
  if (status != MFRC522::STATUS_OK) {
    Serial.print("PCD_Authenticate() failed (read): ");
    return 3;
  }

  byte buffersize = 18;
  status = mfrc522.MIFARE_Read(blockNumber, arrayAddress, &buffersize);
  if (status != MFRC522::STATUS_OK) {
    Serial.print("MIFARE_read() failed: ");
    return 4;
  }

  return 0;
}