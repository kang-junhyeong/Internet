/*
 * ==================================================================
 * 코드명   : L08_01_NFCAuth_B_EndNode
 * 분류     : [자체] 보충/응용 (교재 실험 11-2 UID 읽기 + 실험 14-3 LoRa 구조 결합)
 * 구현 기능: RC522로 카드 UID 읽기 → "@UID#XXXXXXXX!" 를 게이트웨이(116)로 송신 →
 *            "@AUTH#OK!" 받으면 LED 2초 켜기, "@AUTH#NO!" 받으면 LED 3번 깜빡임, 3초 무응답이면 [타임아웃]
 * 장/주차  : 11장 SPI/NFC + 14장 LoRa / 12주·13주
 * 출처     : original_code/CH11/CH11-02_MyUidReg_book.txt (PICC_IsNewCardPresent, ReadCardSerial,
 *            uidByte HEX 변환, toUpperCase, PICC_HaltA), original_code/CH14/CH14-05_TxBiDirection_book.txt
 * 준비 부품: NodeMCU 1, RYLR896 1, RC522 모듈 1, 카드/태그, LED 1 + 220Ω
 * 라이브러리: SoftwareSerial, SPI (코어 내장), MFRC522
 * 핀 연결  : ★ LORA_PROTOCOL §5 "LoRa + NFC" 배치 — RC522가 D5/D6/D7을 쓰므로 LoRa를 D3/D4로 이동
 *            RYLR896 VDD-3V3, GND-GND, TXD-D3(GPIO0), RXD-D4(GPIO2)
 *            RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12),
 *                  RST-3V3 (★교재는 D0 — 여기서는 D0를 LED에 쓰므로 RST를 3V3에 직접 연결), 3.3V-3V3, GND-GND
 *            LED (+)-220Ω-D0(GPIO16), (-)-GND   (온보드 LED(D4)는 LoRa TX라 사용 불가)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: (카드를 리더기에 태그)
 * 예상 출력:
 *   [B 모니터]                            [A 모니터]
 *   LoRa Ready !!                          LoRa Ready !!
 *   카드를 태그하세요...                     등록 UID 2개
 *   카드 UID : A1B2C3D4
 *   [송신] @UID#A1B2C3D4!                  [수신] @UID#A1B2C3D4! (RSSI -40)
 *                                          Access Granted !!!!  [송신] @AUTH#OK!
 *   [수신] @AUTH#OK! → 승인: LED 2초 켜짐
 *   카드 UID : 0A11FF20
 *   [송신] @UID#0A11FF20!                  [수신] @UID#0A11FF20! (RSSI -41)
 *                                          Access Denied !!!!   [송신] @AUTH#NO!
 *   [수신] @AUTH#NO! → 거부: LED 3번 깜빡임   (A에서 ADD 입력하면 이 UID 등록)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LED 핀, 응답 대기 시간
 * 원본 대비: 교재는 String(byte, HEX)로 앞자리 0이 빠짐(0x0A → "A") → 여기서는 2자리로 맞춤("0A").
 *            교재 방식 UID와 비교해야 하면 UID_PAD_ZERO를 false로.
 *            LoRa 핀: RxPin 12/TxPin 14 → RxPin 0(D3)/TxPin 2(D4) 로 변경 (나머지 공통 블록 동일)
 * 주의     : D3(GPIO0)·D4(GPIO2)는 부팅 시 HIGH여야 함 — LoRa TXD/RXD는 평소 HIGH라 OK.
 *            D8(GPIO15)는 부팅 시 LOW여야 함 — RC522 SS 연결은 보통 문제없음. 부팅 실패 시 SS 선을 뺐다가 리셋.
 *            LoRa 송신 때 온보드 LED(GPIO2)가 깜빡이는 것은 정상.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B = 엔드노드, 카드 리더)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A = 게이트웨이, 인증 서버)
#define NETWORK_ID   6       // 두 보드 동일

#define LED_PIN      D0      // 결과 표시 LED (GPIO16, 디지털 출력만 가능)
#define SS_PIN       15      // D8 RC522 SDA(SS)
#define RST_PIN      255     // RC522 RST 미사용(255 = MFRC522::UNUSED_PIN) → RST는 3V3에 직접 연결
#define UID_PAD_ZERO true    // true: 바이트마다 2자리(0A) / false: 교재 방식(A)
const unsigned long AUTH_TIMEOUT = 3000;  // 인증 응답 대기(ms)

const char FRAME_START = '@';
const char FRAME_SEP   = '#';
const char FRAME_END   = '!';
// ===== [수정 구간 끝] =====

#include <SoftwareSerial.h>
#include <SPI.h>
#include <MFRC522.h>
#define RxPin 0              // ★ D3(GPIO0) ← LoRa TXD  (NFC 결합 배치)
#define TxPin 2              // ★ D4(GPIO2) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin);
#define DEBUG true
String rcvString = "";
int rxAddress = 0;
int rxRSSI = 0;
int rxSNR = 0;

MFRC522 mfrc522(SS_PIN, RST_PIN);   // MFRC522 객체 생성
String frameCmd = "";
String frameVal = "";

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";
  Serial2.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (Serial2.available()) {
      char c = Serial2.read();
      response += c;
    }
  }
  if (debug) {
    Serial.print(response);
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);
  sendData("AT+RESET\r\n", 300, DEBUG);
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);
  Serial.println("LoRa Ready !!");
}

// 상대에게 문자열 전송 (+OK 응답은 수신부에서 무시됨)
void loraSend(int toAddr, String msg) {
  Serial2.print("AT+SEND=" + String(toAddr) + "," + String(msg.length()) + "," + msg + "\r\n");
  Serial.println("[송신] " + msg);
  delay(300);
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();
  if (!rcvString.startsWith("+RCV=")) return "";
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();
  int len = rcvString.substring(c1 + 1, c2).toInt();
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기 / 해석
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + FRAME_SEP + val + FRAME_END;
}
bool parseFrame(String data) {
  int s = data.indexOf(FRAME_START);
  int p = data.indexOf(FRAME_SEP, s + 1);
  int e = data.lastIndexOf(FRAME_END);
  if (s < 0 || p < 0 || e < p) return false;
  frameCmd = data.substring(s + 1, p);
  frameVal = data.substring(p + 1, e);
  frameCmd.trim();
  frameVal.trim();
  return true;
}

// 카드 UID 4바이트를 16진수 대문자 문자열로 (교재 실험 11-2 방식 + 0 채우기)
String readUid() {
  String tagID = "";
  for (int i = 0; i < 4; i++) {
    if (UID_PAD_ZERO && mfrc522.uid.uidByte[i] < 0x10) tagID += "0";
    tagID.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  tagID.toUpperCase();
  return tagID;
}

// 인증 결과 대기 (최대 AUTH_TIMEOUT). 돌려주는 값: "OK" / "NO" / "" (타임아웃)
String waitAuth() {
  unsigned long start = millis();
  while (millis() - start < AUTH_TIMEOUT) {
    String rx = loraReceive();
    if (rx.length() > 0) {
      Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
      if (parseFrame(rx) && frameCmd == "AUTH") return frameVal;
    }
    yield();                                   // 긴 대기 중 WDT 리셋 방지
  }
  return "";
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);                  // LED 끄기
  loraSetup();
  SPI.begin();                                 // SPI 초기화
  mfrc522.PCD_Init();                          // RC522 초기화 (RST 미사용 → 소프트 리셋)
  Serial.println("카드를 태그하세요...");
}

void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;   // 새 카드 없음
  if (!mfrc522.PICC_ReadCardSerial()) return;     // UID 읽기 실패

  String uid = readUid();
  mfrc522.PICC_HaltA();                           // 읽기 중단
  Serial.println("카드 UID : " + uid);

  loraSend(PEER_ADDRESS, makeFrame("UID", uid));
  String result = waitAuth();

  // ===== [시험 수정 구간: 결과 표시] =====
  if (result == "OK") {
    Serial.println("→ 승인: LED 2초 켜짐");
    digitalWrite(LED_PIN, HIGH);
    delay(2000);
    digitalWrite(LED_PIN, LOW);
  } else if (result == "NO") {
    Serial.println("→ 거부: LED 3번 깜빡임");
    for (int i = 0; i < 3; i++) {
      digitalWrite(LED_PIN, HIGH); delay(200);
      digitalWrite(LED_PIN, LOW);  delay(200);
    }
  } else {
    Serial.println("[타임아웃] 게이트웨이 응답 없음 (주소/NETWORKID/배선 확인)");
  }
  // ===== [결과 표시 끝] =====
}
