/*
 * ==================================================================
 * 코드명   : L05_15_AllInOne_B_EndNode
 * 분류     : [자체] LoRa 종합 센서 노드 (요청 하나로 여러 센서 응답)
 * 구현 기능: 엔드노드(115). A의 요청(@GET#이름! 또는 평문 이름)에 회신
 *              TEMP → @TEMP#24.5!        HUMI → @HUMI#40.1!        TEMPHUMI → @TEMPHUMI#24.5,40.1!
 *              LIGHT → @LIGHT#123.3!     POT → @POT#512!           TMP36 → @TMP36#23.1!
 *              PIR → @PIR#0!             ALL → @ALL#T=24.5,H=40.1,LUX=123.3,POT=512,PIR=0!
 *              LIST → @LIST#TEMP,HUMI,...! (사용 가능한 이름)
 *            연결 안 한 센서(USE_xxx=false, A0_MODE 불일치, BH1750 무응답) → @ERR#NOSENSOR!
 *            DHT NaN → @ERR#DHT!, DHT 범위 밖 → @ERR#DHTRANGE!, 모르는 이름 → @ERR#UNKNOWN!
 *            (ALL 안에서는 실패한 값을 "-" 로 표시)  PIR_PUSH=true 면 PIR 변화 시 @PIR#1!/@PIR#0! 푸시
 * 장/주차  : 14장 LoRa + 5·6·10장 센서 / 14주
 * 출처     : 자체 제작 (근거: CH06-01/02/04, CH10-02, CH05-04, CH14-05 원본 코드, LORA_PROTOCOL.md §4·§5)
 * 준비 부품: NodeMCU 1, RYLR896 1 + 있는 센서만 (DHT22 / BH1750 / 가변저항 또는 TMP36 / PIR)
 *            (짝: L05_15_AllInOne_A_Gateway — 다른 A(L05_01/03/04/06/07/10)와도 해당 명령은 호환)
 * 라이브러리: SoftwareSerial, Wire(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 DATA-D7 / BH1750 SCL-D1, SDA-D2 / A0: 가변저항 와이퍼 또는 TMP36 Vout(둘 중 하나) / PIR OUT-D4
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" — B 모니터 입력은 로컬 테스트(송신 안 함)
 * 입력 예시: [A 모니터] TEMP / HUMI / TEMPHUMI / LIGHT / POT / TMP36 / PIR / ALL / LIST
 * 예상 출력: [B 모니터] [수신] @GET#ALL! (from 116, RSSI -40)
 *                       [송신] @ALL#T=24.5,H=40.1,LUX=123.3,POT=512,PIR=0!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, USE_DHT/USE_LIGHT/USE_PIR, A0_MODE, PIR_PUSH, 핀
 * 원본 대비: 자체 제작
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소
#define PEER_ADDRESS 116     // A 주소
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'
#define FRAME_SEP   '#'
#define FRAME_END   '!'
const bool USE_DHT   = true;     // DHT22 연결했으면 true
const bool USE_LIGHT = true;     // BH1750 연결했으면 true (false가 아니어도 무응답이면 NOSENSOR)
const bool USE_PIR   = true;     // PIR 연결했으면 true
const int  A0_MODE   = 1;        // A0: 1=가변저항(POT), 2=TMP36, 0=없음
const bool PIR_PUSH  = false;    // true면 PIR 변화 시 자동 푸시 (PIR 미연결 상태에서 true 금지 — 잡음 푸시)
#define DHT_PIN     D7           // DHT22 DATA (LCD+RGB 함께면 D4 — D0은 DHT 불가)
#define DHTType     DHT22
#define PIR_PIN     D4           // PIR OUT
const unsigned long DHT_MIN_INTERVAL = 2000;
const int DECIMALS = 1;
// ===== [수정 구간 끝] =====

// ===== LoRa 공통 블록 (LORA_PROTOCOL.md §3 그대로, 수정 불필요) =====
#include <SoftwareSerial.h>      // 소프트웨어 시리얼 라이브러리 (코어 내장)
#define RxPin 12                 // D6(GPIO12) ← LoRa TXD
#define TxPin 14                 // D5(GPIO14) → LoRa RXD
SoftwareSerial Serial2(RxPin, TxPin); // LoRa 모듈용 SoftwareSerial 객체 (교수님 객체명)
#define DEBUG true               // LoRa 응답 디버깅 용도
String rcvString = "";           // LoRa 모듈로부터 수신된 한 줄
int rxAddress = 0;               // 마지막 수신 메시지의 보낸 쪽 주소
int rxRSSI = 0;                  // 마지막 수신 세기(dBm)
int rxSNR = 0;                   // 마지막 수신 SNR

// 교수님 원본 함수: AT 명령 전송 후 timeout 동안 응답 수집
String sendData(String command, const int timeout, boolean debug) {
  String response = "";               // LoRa 모듈로부터 온 응답 문자열 초기화
  Serial2.print(command);             // LoRa 모듈에 커맨드 전송
  long int time = millis();           // 현재시간 저장
  while ((time + timeout) > millis()) {   // 타임아웃 기간 동안 처리
    while (Serial2.available()) {     // 수신버퍼에 데이터가 있으면
      char c = Serial2.read();        // 1바이트 읽기
      response += c;                  // 응답 문자열 만들기
    }
  }
  if (debug) {
    Serial.print(response);           // 응답 문자열을 시리얼 모니터에 출력
  }
  return response;
}

// LoRa 초기 설정 (교수님 setup 순서)
void loraSetup() {
  Serial2.begin(115200);
  sendData("AT\r\n", 300, DEBUG);                                  // 모듈 테스트
  sendData("AT+RESET\r\n", 300, DEBUG);                            // 모듈 리셋
  sendData("AT+PARAMETER=10,7,1,7\r\n", 300, DEBUG);               // RF 파라미터
  sendData("AT+BAND=920900000\r\n", 300, DEBUG);                   // 920.9MHz
  sendData("AT+ADDRESS=" + String(MY_ADDRESS) + "\r\n", 300, DEBUG);     // 내 주소
  sendData("AT+NETWORKID=" + String(NETWORK_ID) + "\r\n", 300, DEBUG);   // 네트워크 ID
  Serial.println("LoRa Ready !! (내 주소 " + String(MY_ADDRESS) + ", 상대 " + String(PEER_ADDRESS) + ")");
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
  if (c1 < 0 || c2 < 0) return "";                   // 형식이 깨진 줄 무시
  rxAddress = rcvString.substring(5, c1).toInt();     // 보낸 쪽 주소
  int len = rcvString.substring(c1 + 1, c2).toInt();  // 데이터 길이
  String data = rcvString.substring(c2 + 1, c2 + 1 + len);
  int c3 = c2 + 1 + len;                              // 데이터 뒤 콤마 위치
  int c4 = rcvString.indexOf(',', c3 + 1);
  if (c4 > 0) {
    rxRSSI = rcvString.substring(c3 + 1, c4).toInt();
    rxSNR  = rcvString.substring(c4 + 1).toInt();
  }
  data.trim();
  return data;
}
// ===== LoRa 공통 블록 끝 =====
// ===== 프레임 도우미 (@CMD#VAL!, 프레임 문자는 [시험 수정 구간]) =====
String frameCmd = "";            // parseFrame() 결과: 명령 이름
String frameVal = "";            // parseFrame() 결과: 값

// 프레임 만들기: makeFrame("TEMP", "24.5") → "@TEMP#24.5!"
String makeFrame(String cmd, String val) {
  return String(FRAME_START) + cmd + String(FRAME_SEP) + val + String(FRAME_END);
}

// 프레임 분해: "@TEMP#24.5!" → frameCmd="TEMP", frameVal="24.5" (형식이 맞으면 true)
bool parseFrame(String s) {
  s.trim();
  int st = s.indexOf(FRAME_START);
  int sp = s.indexOf(FRAME_SEP, st + 1);
  int en = s.lastIndexOf(FRAME_END);
  if (st < 0 || sp < 0 || en < sp) return false;
  frameCmd = s.substring(st + 1, sp);
  frameVal = s.substring(sp + 1, en);
  frameCmd.trim();
  frameVal.trim();
  return true;
}
// ===== 프레임 도우미 끝 =====
// 요청 해석 (B측): "@GET#TEMP!" / "TEMP" / "GET TEMP" / "temp" → "TEMP"
//   GET 이외 프레임(@SET#28! 등)은 명령 이름("SET")을 반환, 값은 frameVal 에 남음
String requestItem(String rx) {
  rx.trim();
  if (parseFrame(rx)) {
    String c = frameCmd;
    c.toUpperCase();
    if (c == "GET") {
      String v = frameVal;
      v.toUpperCase();
      return v;
    }
    return c;
  }
  frameVal = "";
  rx.toUpperCase();
  if (rx.startsWith("GET ")) {     // "GET TEMP" 평문도 허용
    rx = rx.substring(4);
    rx.trim();
  }
  return rx;
}
// ===== DHT22 도우미 (2초 최소 간격 + NaN/범위 검사) =====
#include "DHT.h"                 // DHT sensor library (Adafruit)
DHT dht(DHT_PIN, DHTType);       // DHT 객체 생성
float dhtTemp = NAN;             // 마지막 온도(°C)
float dhtHumi = NAN;             // 마지막 습도(%)
int dhtStatus = 1;               // 0=정상, 1=읽기 실패(NaN), 2=범위 밖(타입/배선 의심)
unsigned long lastDhtTime = 0;   // 마지막으로 실제 측정한 시각
bool dhtFirst = true;            // 아직 한 번도 안 읽었으면 true

// DHT 측정: DHT_MIN_INTERVAL(2초) 안에 다시 부르면 직전 값을 그대로 사용. 정상이면 true
bool updateDHT() {
  if (dhtFirst || millis() - lastDhtTime >= DHT_MIN_INTERVAL) {
    dhtFirst = false;
    lastDhtTime = millis();
    dhtHumi = dht.readHumidity();      // 습도 읽기
    dhtTemp = dht.readTemperature();   // 온도 읽기
    if (isnan(dhtHumi) || isnan(dhtTemp)) {
      dhtStatus = 1;
      Serial.println("DHT 센서 읽기 실패 ! (배선·3.3V·풀업 확인)");
    } else if (dhtTemp < -40 || dhtTemp > 80 || dhtHumi < 0 || dhtHumi > 100) {
      dhtStatus = 2;                   // DHT22 측정범위 밖 → 비정상값 (예: 140.7°C)
      Serial.println("DHT 비정상값 T=" + String(dhtTemp, 1) + " H=" + String(dhtHumi, 1) + " → DHTType(DHT22/DHT11)·배선 확인");
    } else {
      dhtStatus = 0;
      Serial.println("DHT 측정: T=" + String(dhtTemp, 1) + "C H=" + String(dhtHumi, 1) + "%");
    }
  }
  return dhtStatus == 0;
}

// DHT 오류 응답 프레임: NaN → "@ERR#DHT!", 범위 밖 → "@ERR#DHTRANGE!"
String dhtErrFrame() {
  if (dhtStatus == 2) return makeFrame("ERR", "DHTRANGE");
  return makeFrame("ERR", "DHT");
}
// ===== DHT22 도우미 끝 =====
// ===== BH1750 조도 도우미 (교재 실험 10-2 원시 Wire 방식, 주소 0x23) =====
#include <Wire.h>                // I2C 라이브러리 (SCL=D1, SDA=D2)
byte lightSensorAddress = 0x23;  // 7비트 조도센서 주소 (ADDR 핀 GND/미연결)
byte lightSensorCmd = 0x10;      // continuously H-resolution mode
byte numReadByte = 2;            // 읽을 바이트 수
byte firstByte, secondByte;      // 읽은 2바이트

// 조도 읽기(lux). 센서가 응답하지 않으면 -1 반환
float readLux() {
  Wire.beginTransmission(lightSensorAddress);
  Wire.write(lightSensorCmd);                    // 측정 모드 커맨드
  if (Wire.endTransmission() != 0) return -1;   // ACK 없음 → 미연결/주소 틀림
  delay(180);                                    // H-resolution 측정 시간(최대 180ms)
  Wire.requestFrom(lightSensorAddress, numReadByte);
  unsigned long t0 = millis();
  while (Wire.available() < 2) {                 // 교재는 무한대기 → 100ms 타임아웃 추가
    if (millis() - t0 > 100) return -1;
  }
  firstByte = Wire.read();
  secondByte = Wire.read();
  return (firstByte * 256 + secondByte) / 1.2;  // 교재 계산식
}
// ===== BH1750 도우미 끝 =====

boolean lastPirStatus = LOW;     // PIR 이전 상태 (교재 변수명)
String NOSENSOR = "";            // setup에서 makeFrame("ERR","NOSENSOR")로 채움

// TMP36 온도 (교재 6-1 공식)
float readTMP36() {
  return analogRead(A0) * 3.3 / 1023.0 * 100 - 50;
}

// 단일 값 문자열 (실패 시 "-") — ALL 응답용
String valueOf(String item) {
  if ((item == "TEMP" || item == "HUMI") && USE_DHT && updateDHT()) {
    return item == "TEMP" ? String(dhtTemp, DECIMALS) : String(dhtHumi, DECIMALS);
  }
  if (item == "LUX" && USE_LIGHT) {
    float l = readLux();
    if (l >= 0) return String(l, DECIMALS);
  }
  if (item == "POT" && A0_MODE == 1) return String(analogRead(A0));
  if (item == "TMP36" && A0_MODE == 2) return String(readTMP36(), DECIMALS);
  if (item == "PIR" && USE_PIR) return String(digitalRead(PIR_PIN));
  return "-";
}

// 요청 이름 → 응답 프레임
String makeReply(String item) {
  if (item == "TEMP" || item == "HUMI" || item == "TEMPHUMI") {
    if (!USE_DHT) return NOSENSOR;
    if (!updateDHT()) return dhtErrFrame();
    if (item == "TEMP") return makeFrame("TEMP", String(dhtTemp, DECIMALS));
    if (item == "HUMI") return makeFrame("HUMI", String(dhtHumi, DECIMALS));
    return makeFrame("TEMPHUMI", String(dhtTemp, DECIMALS) + "," + String(dhtHumi, DECIMALS));
  }
  if (item == "LIGHT" || item == "LUX") {
    if (!USE_LIGHT) return NOSENSOR;
    float lux = readLux();
    if (lux < 0) return NOSENSOR;
    return makeFrame("LIGHT", String(lux, DECIMALS));
  }
  if (item == "POT") {
    if (A0_MODE != 1) return NOSENSOR;
    return makeFrame("POT", String(analogRead(A0)));
  }
  if (item == "TMP36") {
    if (A0_MODE != 2) return NOSENSOR;
    return makeFrame("TMP36", String(readTMP36(), DECIMALS));
  }
  if (item == "PIR") {
    if (!USE_PIR) return NOSENSOR;
    return makeFrame("PIR", String(digitalRead(PIR_PIN)));
  }
  if (item == "ALL") {
    String a0 = (A0_MODE == 2) ? ",TMP36=" + valueOf("TMP36") : ",POT=" + valueOf("POT");
    return makeFrame("ALL", "T=" + valueOf("TEMP") + ",H=" + valueOf("HUMI") + ",LUX=" + valueOf("LUX") + a0 + ",PIR=" + valueOf("PIR"));
  }
  if (item == "LIST" || item == "HELP") {
    String s = "";
    if (USE_DHT) s += "TEMP,HUMI,TEMPHUMI,";
    if (USE_LIGHT) s += "LIGHT,";
    if (A0_MODE == 1) s += "POT,";
    if (A0_MODE == 2) s += "TMP36,";
    if (USE_PIR) s += "PIR,";
    return makeFrame("LIST", s + "ALL");
  }
  return makeFrame("ERR", "UNKNOWN");
}

void setup() {
  Serial.begin(115200);
  NOSENSOR = makeFrame("ERR", "NOSENSOR");
  loraSetup();
  if (USE_DHT) dht.begin();
  if (USE_LIGHT) Wire.begin();
  if (USE_PIR) {
    pinMode(PIR_PIN, INPUT);
    lastPirStatus = digitalRead(PIR_PIN);
  }
  Serial.println("L05_15 B: 종합 센서 노드 " + makeReply("LIST"));
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    loraSend(PEER_ADDRESS, makeReply(requestItem(rx)));
  }

  if (USE_PIR && PIR_PUSH) {                       // PIR 변화 푸시 (선택)
    boolean currentPirStatus = digitalRead(PIR_PIN);
    if (currentPirStatus != lastPirStatus) {
      loraSend(PEER_ADDRESS, makeFrame("PIR", String(currentPirStatus ? 1 : 0)));
      lastPirStatus = currentPirStatus;
    }
  }

  if (Serial.available()) {                        // 로컬 테스트
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("[로컬 테스트] 응답 = " + makeReply(requestItem(cmd)));
  }
}
