/*
 * ==================================================================
 * 코드명   : CH01_X09_MultiFrameBuffer
 * 분류     : [자체] 보충 — 수신 버퍼에서 연속 프레임 추출 (줄 끝 문자 없이도 동작)
 * 구현 기능: 들어오는 바이트를 rxBuffer 에 계속 쌓고, 완성된 "!명령@값#" 프레임이 생길 때마다 꺼내 처리.
 *            - 한 번에 여러 프레임: "!LED@ON#!CNT@5#" → 2개 처리
 *            - 프레임이 나뉘어 도착: "!LED@" ... "OFF#" → 합쳐서 처리
 *            - 시작 문자 앞의 잡음 문자는 버림, 덜 온 프레임은 다음 수신까지 보관
 *            - 버퍼가 너무 길어지면(종료 문자 안 옴) 비우고 오류 출력
 *            (LoRa/BT/SoftwareSerial 처럼 데이터가 조각나 들어오는 경우 대비)
 * 장/주차  : 1장 시리얼 응용 / 12~14주 시리얼·BT·LoRa 수신 처리
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 온보드 LED D4(부논리)
 * 시리얼   : 115200 bps, 줄 끝 아무거나 ("줄 끝 없음"도 가능)
 * 입력 예시: !LED@ON#!CNT@5#   /  abc!LED@OFF#   /  "!LED@" 보낸 뒤 "ON#"   /  !XYZ@1#
 * 예상 출력: [프레임 1] LED=ON → 온보드 LED ON / [프레임 2] CNT=5 → 카운터 5 / ...
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 프레임 문자, 최대 버퍼 길이
 *            [시험 수정 구간: 명령 처리] 검색 → 명령 추가
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char START_CH  = '!';     // 시작 문자
const char MIDDLE_CH = '@';     // 구분 문자
const char END_CH    = '#';     // 종료 문자
const unsigned int MAX_BUF = 100;   // 최대 버퍼 길이
#define LED_PIN LED_BUILTIN         // 온보드 LED (부논리)
// ===== [수정 구간 끝] =====

String rxBuffer = "";      // 수신 누적 버퍼
int frameCount = 0;        // 처리한 프레임 수

// 프레임 하나("명령@값" 부분)를 처리
void processFrame(String body) {
  int middleChP = body.indexOf(MIDDLE_CH);
  if (middleChP == -1) { Serial.println("오류: 구분 문자 없음 → " + body); return; }
  String cmd = body.substring(0, middleChP);
  String val = body.substring(middleChP + 1);
  cmd.trim(); val.trim();
  frameCount++;
  Serial.println("[프레임 " + String(frameCount) + "] " + cmd + "=" + val);

  // ===== [시험 수정 구간: 명령 처리] =====
  if (cmd == "LED") {
    if (val == "ON")       { digitalWrite(LED_PIN, LOW);  Serial.println(" → 온보드 LED ON"); }
    else if (val == "OFF") { digitalWrite(LED_PIN, HIGH); Serial.println(" → 온보드 LED OFF"); }
    else Serial.println(" 오류: LED 값은 ON/OFF");
  }
  else if (cmd == "CNT") {
    Serial.println(" → 카운터 " + String(val.toInt()));
  }
  else {
    Serial.println(" 오류: 알 수 없는 명령 " + cmd);
  }
  // ===== [명령 처리 끝] =====
}

// 버퍼에서 완성된 프레임을 모두 꺼내 처리하고, 남은 부분은 보관
void extractFrames() {
  while (true) {
    int startChP = rxBuffer.indexOf(START_CH);
    if (startChP == -1) {             // 시작 문자가 없으면 전부 잡음 → 비움
      rxBuffer = "";
      return;
    }
    if (startChP > 0) rxBuffer.remove(0, startChP);   // 시작 문자 앞 잡음 버림
    int endChP = rxBuffer.indexOf(END_CH, 1);
    if (endChP == -1) return;         // 아직 덜 옴 → 다음 수신 때 다시
    String body = rxBuffer.substring(1, endChP);      // '!'와 '#' 사이
    rxBuffer.remove(0, endChP + 1);                   // 처리한 프레임 삭제
    // 프레임 안에 또 시작 문자가 있으면(앞 프레임이 깨짐) 마지막 시작 문자부터 사용
    int again = body.lastIndexOf(START_CH);
    if (again >= 0) { Serial.println("경고: 깨진 프레임 버림"); body = body.substring(again + 1); }
    processFrame(body);
  }
}

// 1회 실행: 핀 설정, 안내
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  Serial.println();
  Serial.println("프레임 입력: !LED@ON#!CNT@5#  (나눠 보내도 됨)");
}

// 무한 반복: 받은 바이트를 버퍼에 쌓고 프레임 추출
void loop() {
  bool got = false;
  while (Serial.available()) {          // 지금 와 있는 바이트 모두 읽기
    char ch = Serial.read();
    if (ch == '\r' || ch == '\n') continue;   // 줄 끝 문자는 무시
    rxBuffer += ch;
    got = true;
  }
  if (got) {
    extractFrames();
    if (rxBuffer.length() > MAX_BUF) {  // 종료 문자가 계속 안 오면 비움
      Serial.println("오류: 버퍼 넘침 → 비움");
      rxBuffer = "";
    }
  }
}
