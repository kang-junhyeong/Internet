/*
 * ==================================================================
 * 코드명   : CH14_X03_RCV_ParserDemo
 * 분류     : [자체] 보충 — +RCV 문자열 파싱 연습기 (LoRa 모듈 없이 NodeMCU만으로 실행)
 * 구현 기능: "+RCV=주소,길이,데이터,RSSI,SNR" 문자열을 시리얼로 입력받아
 *            주소 / 길이 / 데이터 / RSSI / SNR 을 분리해 출력.
 *            (A) 수업 방식(세번째 콤마까지) 결과와 (B) 길이 필드 방식 결과를 나란히 보여 줘서
 *            데이터에 콤마가 있을 때 (A)가 잘리는 것을 확인. 부팅 시 예제 문자열 4개 자동 실행.
 * 장/주차  : 14장 LoRa / 13주 (보충)
 * 출처     : 자체 제작. 수업 파싱 로직: 강의 p.38 (CH14_04), 분석: survey/CH14_LoRa.md §9
 * 준비 부품: NodeMCU 1 (LoRa 모듈 불필요)
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄" 또는 "Both NL & CR"
 * 입력 예시: +RCV=115,22,Welcome to Koreatech 6,-38,42
 *            +RCV=116,11,T:24.5,H:40,-40,11
 * 예상 출력: 주소=116 / 길이=11 / 데이터(B 길이방식)=T:24.5,H:40 / RSSI=-40 / SNR=11
 *            데이터(A 수업방식)=T:24.5   ← 콤마에서 잘림
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 예제 문자열
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const int SAMPLE_COUNT = 4;
String samples[SAMPLE_COUNT] = {
  "+RCV=115,22,Welcome to Koreatech 6,-38,42",                 // 강의 p.39 화면
  "+RCV=115,38,<Temperature: 24.70 / Humidity: 31.50>,-37,43", // 교재 그림 14.31
  "+RCV=116,11,T:24.5,H:40,-40,11",                             // 데이터 안에 콤마
  "+RCV=50,5,HELLO,-99,40"                                      // 강의 p.27 설명 예
};
// ===== [수정 구간 끝] =====

// 파싱 결과 저장 (전역 변수)
String TxAddress = "";
String dataLength = "";
String rxData = "";
String rssi = "";
String snr = "";

// (A) 수업 방식: 세번째 콤마까지를 데이터로 (강의 p.38 코드 그대로)
String parseClassStyle(String rcvString) {
  int fstCommaPosi = rcvString.indexOf(",");
  int sndCommaPosi = rcvString.indexOf(",", fstCommaPosi + 1);
  int thirdCommaPosi = rcvString.indexOf(",", sndCommaPosi + 1);
  return rcvString.substring(sndCommaPosi + 1, thirdCommaPosi);
}

// (B) 길이 필드 방식: 데이터 = 두번째 콤마 뒤부터 길이만큼, RSSI/SNR = 마지막 두 필드. 성공하면 true
bool parseRCV(String line) {
  line.trim();                                      // 끝의 '\r' 제거
  if (!line.startsWith("+RCV=")) return false;

  int fstCommaPosi = line.indexOf(",");             // 주소 뒤 콤마
  int sndCommaPosi = line.indexOf(",", fstCommaPosi + 1); // 길이 뒤 콤마
  if (fstCommaPosi < 0 || sndCommaPosi < 0) return false;

  TxAddress  = line.substring(line.indexOf("=") + 1, fstCommaPosi);
  dataLength = line.substring(fstCommaPosi + 1, sndCommaPosi);
  int len = dataLength.toInt();

  int snrComma  = line.lastIndexOf(",");                 // SNR 앞 콤마
  int rssiComma = line.lastIndexOf(",", snrComma - 1);   // RSSI 앞 콤마
  if (rssiComma <= sndCommaPosi) return false;           // 필드 부족

  int dataStart = sndCommaPosi + 1;
  int dataEnd   = dataStart + len;
  if (dataEnd != rssiComma) {                            // 길이와 실제 위치가 다르면 알림
    Serial.println("  ! 길이 필드(" + dataLength + ")와 실제 데이터 길이(" +
                   String(rssiComma - dataStart) + ")가 다름 → 뒤쪽 콤마 기준으로 자름");
    dataEnd = rssiComma;
  }

  rxData = line.substring(dataStart, dataEnd);
  rssi   = line.substring(rssiComma + 1, snrComma);
  snr    = line.substring(snrComma + 1);
  return true;
}

// 한 줄을 두 방식으로 파싱해 출력
void showParse(String line) {
  line.trim();
  Serial.println("----------------------------");
  Serial.println("입력: " + line);
  if (!parseRCV(line)) {
    Serial.println("  +RCV= 형식이 아님 (예: +RCV=115,5,HELLO,-40,11)");
    return;
  }
  Serial.println("  송신 주소 : " + TxAddress);
  Serial.println("  데이터 길이: " + dataLength);
  Serial.println("  데이터(B 길이방식): " + rxData);
  Serial.println("  RSSI      : " + rssi + " dBm  (정수: " + String(rssi.toInt()) + ")");
  Serial.println("  SNR       : " + snr + "  (정수: " + String(snr.toInt()) + ")");
  String classData = parseClassStyle(line);
  Serial.println("  데이터(A 수업방식): " + classData + (classData == rxData ? "  (같음)" : "  ← 콤마에서 잘림!"));
}

// 초기화: 예제 자동 실행
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("=== +RCV 파싱 연습 (LoRa 모듈 없이 실행) ===");
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    showParse(samples[i]);
  }
  Serial.println("----------------------------");
  Serial.println("+RCV=... 문자열을 입력해 보세요.");
}

// 반복: 시리얼 입력 줄 파싱
void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) showParse(line);
  }
}
