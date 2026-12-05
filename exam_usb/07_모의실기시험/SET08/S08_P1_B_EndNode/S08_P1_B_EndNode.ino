/*
 * ==================================================================
 * 코드명   : S08_P1_B_EndNode
 * 분류     : [자체] 모의시험 정답(자체 작성) — SET08 문제1 B 보드(카드 리더) [예상]
 * 구현 기능: RC522로 카드 UID(4바이트, 8자리 대문자 16진수) 읽기 → "@UID#XXXXXXXX!" 를 A(116)로 송신
 *            → "@AUTH#OK!" : LED(D0) 3초 켜기 / "@AUTH#NO!" : LED 0.2초 간격 5번 깜빡임
 *            → 3초 무응답 : "[타임아웃]" 출력, LED 1초 1번
 *            같은 카드를 계속 대고 있어도 2초 안 재전송 금지
 * 장/주차  : 11장 SPI/NFC(12주) + 14장 LoRa(13주)
 * 출처     : 교재 실험 11-2 (PICC_IsNewCardPresent, PICC_ReadCardSerial, uidByte → HEX, PICC_HaltA),
 *            LORA_PROTOCOL.md §3·§5("LoRa + NFC" → LoRa D3/D4 이동), L08_01_NFCAuth_B_EndNode 구조 참고
 * 준비 부품: NodeMCU 1, RYLR896 1, RC522 1, 카드/태그, LED 1 + 220Ω   (상대 보드: S08_P1_A_Gateway)
 * 라이브러리: SoftwareSerial, SPI(코어 내장), MFRC522
 * 핀 연결  : ★ RC522가 SPI(D5/D6/D7/D8)를 쓰므로 LoRa를 D3/D4로 이동
 *            RYLR896 VDD-3V3, GND-GND, TXD-D3(GPIO0), RXD-D4(GPIO2)
 *            RC522 SDA(SS)-D8(GPIO15), SCK-D5(GPIO14), MOSI-D7(GPIO13), MISO-D6(GPIO12),
 *                  RST-3V3 직결(★ D0는 LED에 사용), 3.3V-3V3, GND-GND
 *            LED (+)-220Ω-D0(GPIO16), (-)-GND   (온보드 LED D4는 LoRa TX라 사용 불가)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 주소     : 이 보드 115 / 상대 116 / NETWORKID 6
 * 메시지   : B→A "@UID#A1B2C3D4!"  /  A→B "@AUTH#OK!" | "@AUTH#NO!"
 * 입력 예시/예상 출력:
 *   [B 모니터 115]
 *   LoRa Ready !!  /  카드를 태그하세요...
 *   카드 UID : A1B2C3D4
 *   [송신] @UID#A1B2C3D4!
 *   [수신] @AUTH#OK! (RSSI -40)
 *   → 승인: LED 3초 켜짐
 *   카드 UID : 0A11FF20 → [송신] @UID#0A11FF20! → [수신] @AUTH#NO! → 거부: LED 5번 깜빡임
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, LED 핀, 대기 시간, UID 0 채우기
 * 원본 대비: 교재 String(byte,HEX)는 0x0A → "A"(앞자리 0 빠짐) → 여기서는 "0A"로 2자리 맞춤(UID_PAD_ZERO).
 * 주의     : D3·D4는 부팅 시 HIGH 필요(LoRa TXD/RXD는 평소 HIGH라 보통 OK), D8은 부팅 시 LOW 필요.
 *            부팅이 안 되면 LoRa TXD(D3) 선을 빼고 RST → 부팅 후 다시 연결. 송신 때 온보드 LED가 깜빡이는 건 정상.
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (B)
#define PEER_ADDRESS 116     // 상대 LoRa 주소 (A)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START  '@'
#define FRAME_SEP    '#'
#define FRAME_END    '!'
#define LED_PIN      D0      // 결과 표시 LED (GPIO16, PWM 불가 — 켜기/끄기만)
#define SS_PIN       15      // D8 RC522 SDA(SS)
#define RST_PIN      255     // RC522 RST 미사용(255 = UNUSED_PIN) → RST는 3V3 직결
const unsigned long AUTH_TIMEOUT = 3000;   // A 응답 대기(ms)
const unsigned long SAME_CARD_GAP = 2000;  // 같은 카드 재전송 금지 시간(ms)
#define UID_PAD_ZERO true    // true: 0x0A → "0A" / false: 교재처럼 "A"
// ===== [수정 구간 끝] =====

#define RxPin 0              // ★ D3(GPIO0) ← LoRa TXD  (NFC 결합 배치)
#define TxPin 2              // ★ D4(GPIO2) → LoRa RXD
// ===== LoRa 공통 코드 블록 (LORA_PROTOCOL.md §3 — 수정 불필요) =====
#include <SoftwareSerial.h>
SoftwareSerial Serial2(RxPin, TxPin);   // LoRa 모듈용 소프트웨어 시리얼 (교수님 객체명 Serial2)
#define DEBUG true
String rcvString = "";       // LoRa 모듈에서 읽은 한 줄
int rxAddress = 0;           // 마지막 수신 메시지를 보낸 주소
int rxRSSI = 0;              // 마지막 수신 세기(dBm)
int rxSNR = 0;               // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";          // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);        // LoRa 모듈에 커맨드 전송
  long int time = millis();      // 현재시간을 저장
  while ((time + timeout) > millis()) {  // 타임아웃 기간 동안 처리
    while (Serial2.available()) {        // 수신버퍼에 데이터가 있는지 확인
      char c = Serial2.read();           // 버퍼에서 1바이트 읽어오기
      response += c;                     // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);      // 응답 문자열을 시리얼 모니터에 출력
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
  delay(300);   // 전송 완료 대기. 연속 송신 시 +ERR 방지
}

// +RCV 한 줄을 받아 데이터(payload)만 반환. +RCV가 아니면 "" 반환
// 길이 필드를 사용하므로 데이터에 콤마가 있어도 안전
String loraReceive() {
  if (!Serial2.available()) return "";
  rcvString = Serial2.readStringUntil('\n');
  rcvString.trim();                                  // 끝의 '\r' 제거
  if (!rcvString.startsWith("+RCV=")) return "";     // +OK, +ERR 등은 무시
  int c1 = rcvString.indexOf(',');
  int c2 = rcvString.indexOf(',', c1 + 1);
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
  rxSNR  = rcvString.substring(c4 + 1).toInt();
  data.trim();
  return data;
}

// [자체] 프레임 만들기: makeFrame("RES","46") → "@RES#46!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// [자체] 프레임 해석: "@CMD#VAL!" → frameCmd="CMD", frameVal="VAL" (형식이 틀리면 false)
String frameCmd = "";
String frameVal = "";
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
// ===== LoRa 공통 코드 블록 끝 =====

#include <SPI.h>
#include <MFRC522.h>
MFRC522 mfrc522(SS_PIN, RST_PIN);   // MFRC522 객체 생성

String lastUid = "";         // 마지막으로 보낸 UID
unsigned long lastSendTime = 0;

// 카드 UID 4바이트 → 16진수 대문자 문자열 (교재 실험 11-2 방식 + 0 채우기)
String readUid() {
  String tagID = "";
  for (int i = 0; i < 4; i++) {
    if (UID_PAD_ZERO && mfrc522.uid.uidByte[i] < 0x10) tagID += "0";
    tagID.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  tagID.toUpperCase();
  return tagID;
}

// A 인증 결과 대기 (최대 AUTH_TIMEOUT). "OK" / "NO" / "" (타임아웃)
String waitAuth() {
  unsigned long start = millis();
  while (millis() - start < AUTH_TIMEOUT) {
    String rx = loraReceive();
    if (rx.length() > 0) {
      Serial.println("[수신] " + rx + " (RSSI " + String(rxRSSI) + ")");
      if (parseFrame(rx) && frameCmd == "AUTH") return frameVal;
    }
    yield();                     // 대기 중 WDT 리셋 방지
  }
  return "";
}

// LED n번 깜빡임 (onMs 켜기, offMs 끄기)
void blinkLed(int n, int onMs, int offMs) {
  for (int i = 0; i < n; i++) {
    digitalWrite(LED_PIN, HIGH); delay(onMs);
    digitalWrite(LED_PIN, LOW);  delay(offMs);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  delay(200);
  Serial.println();
  loraSetup();
  SPI.begin();                   // SPI 초기화
  mfrc522.PCD_Init();            // RC522 초기화
  Serial.println("카드를 태그하세요...");
}

void loop() {
  if (!mfrc522.PICC_IsNewCardPresent()) return;   // 새 카드 없음
  if (!mfrc522.PICC_ReadCardSerial()) return;     // 읽기 실패
  String uid = readUid();
  mfrc522.PICC_HaltA();                           // 카드 읽기 중단

  if (uid == lastUid && millis() - lastSendTime < SAME_CARD_GAP) return;   // 연속 태그 무시
  lastUid = uid;
  lastSendTime = millis();

  Serial.println("카드 UID : " + uid);
  loraSend(PEER_ADDRESS, makeFrame("UID", uid));
  String result = waitAuth();

  // ===== [시험 수정 구간: 결과 표시] =====
  if (result == "OK") {
    Serial.println("→ 승인: LED 3초 켜짐");
    digitalWrite(LED_PIN, HIGH);
    delay(3000);
    digitalWrite(LED_PIN, LOW);
  } else if (result == "NO") {
    Serial.println("→ 거부: LED 5번 깜빡임");
    blinkLed(5, 200, 200);
  } else {
    Serial.println("[타임아웃] A 응답 없음 (주소/NETWORKID/배선 확인)");
    blinkLed(1, 1000, 0);
  }
  // ===== [결과 표시 끝] =====
  lastSendTime = millis();       // 결과 표시 후부터 다시 2초
}
