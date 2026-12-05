/*
 * ==================================================================
 * 코드명   : L05_02_DHTBook_B_EndNode
 * 분류     : [자체] 교재 실험 14-3 엔드노드 형식 재현 (평문 "DHT" → 교재 응답 문자열) + 안정화
 * 구현 기능: 엔드노드(115). A에서 평문 "DHT" 수신 → "<Temperature: 24.70 / Humidity: 31.50>" 회신(교재와 같은 문자열)
 *            "LED ON"/"LED OFF" → 온보드 LED 켜기/끄기(교재 그대로). DHT 실패 시 "@ERR#DHT!" 회신(교재는 무응답)
 * 장/주차  : 14장 LoRa / 13~14주
 * 출처     : 교재 p.431~438 실험 14-3, original_code/CH14/CH14-05_TxBiDirection_book.txt 응용
 *            ([수업] 원본 그대로판은 02_교재_강의_기본실습/CH14_LoRa/CH14_05_LoRa_BiDir_EndNode)
 * 준비 부품: NodeMCU 1, RYLR896 1, DHT22 1 (짝: L05_02_DHTBook_A_Gateway — 교재 CH14_06 게이트웨이와도 호환)
 * 라이브러리: SoftwareSerial(코어 내장), DHT sensor library(Adafruit) + Adafruit Unified Sensor
 * 핀 연결  : RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)
 *            DHT22 VCC-3V3, DATA-D7(GPIO13), GND-GND / 온보드 LED D4(GPIO2, LOW=켜짐)
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" — B 모니터에서 DHT 입력 시 로컬 테스트(송신 안 함)
 * 입력 예시: [A 모니터] DHT  /  LED ON  /  LED OFF
 * 예상 출력: [B 모니터] [수신] DHT (from 116, RSSI -40)
 *                       DHT 측정: T=24.7C H=31.5%
 *                       [송신] <Temperature: 24.70 / Humidity: 31.50>
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 주소, DHT 핀/타입, 명령 문자열
 * 원본 대비: 교재 3콤마 파싱 → 길이 기반 loraReceive()(trim 포함), 주소를 상수로, 송신을 loraSend()로,
 *            DHT 2초 간격·NaN 시 "@ERR#DHT!" 회신 추가. 응답 문자열 형식은 교재와 동일(소수 2자리)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
#define MY_ADDRESS   115     // 내 LoRa 주소 (교재 엔드노드 115)
#define PEER_ADDRESS 116     // 응답 보낼 게이트웨이 주소 (교재 116)
#define NETWORK_ID   6       // 두 보드 동일
#define FRAME_START '@'      // 오류 응답용 프레임 문자 (@ERR#DHT!)
#define FRAME_SEP   '#'
#define FRAME_END   '!'
#define DHT_PIN     D7       // DHT22 DATA (교재 GPIO13 = D7)
#define DHTType     DHT22    // DHT11이면 DHT11
const unsigned long DHT_MIN_INTERVAL = 2000;  // DHT22 최소 측정 간격(ms)
String CMD_DHT     = "DHT";      // 온습도 요청 (교재)
String CMD_LED_ON  = "LED ON";   // 온보드 LED 켜기 (교재)
String CMD_LED_OFF = "LED OFF";  // 온보드 LED 끄기 (교재)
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

// 수신 명령 처리. 회신할 문자열을 반환 (회신 없으면 "")
String makeReply(String rxData) {
  rxData.trim();
  rxData.toUpperCase();                      // dht, led on 도 허용
  if (rxData == CMD_DHT) {
    if (!updateDHT()) return dhtErrFrame();  // 교재는 return(무응답) → A가 기다리지 않도록 오류 회신
    // 교재와 같은 형식: (String)float → 소수 2자리
    String tempHumidString = "<Temperature: " + (String)dhtTemp + " / " + "Humidity: " + (String)dhtHumi + ">";
    return tempHumidString;
  } else if (rxData == CMD_LED_ON) {
    digitalWrite(LED_BUILTIN, LOW);          // 온보드 LED 켜기 (부논리)
    Serial.println("온보드 LED ON");
  } else if (rxData == CMD_LED_OFF) {
    digitalWrite(LED_BUILTIN, HIGH);         // 온보드 LED 끄기
    Serial.println("온보드 LED OFF");
  } else {
    Serial.println("알 수 없는 명령: " + rxData);
  }
  return "";                                 // LED 명령은 교재처럼 회신 없음
}

void setup() {
  Serial.begin(115200);
  loraSetup();
  Serial.println("DHT22 test!");
  dht.begin();                     // DHT 센서 초기화
  pinMode(LED_BUILTIN, OUTPUT);    // 온보드 LED 출력 설정
  digitalWrite(LED_BUILTIN, HIGH); // 온보드 LED 끄기(부논리)
}

void loop() {
  String rx = loraReceive();
  if (rx.length() > 0) {
    Serial.println("----------------------------");
    Serial.println("[수신] " + rx + " (from " + String(rxAddress) + ", RSSI " + String(rxRSSI) + ")");
    String reply = makeReply(rx);
    if (reply.length() > 0) loraSend(PEER_ADDRESS, reply);
  }

  if (Serial.available()) {        // 로컬 테스트 (송신 안 함)
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) Serial.println("[로컬 테스트] 응답 = " + makeReply(cmd));
  }
}
