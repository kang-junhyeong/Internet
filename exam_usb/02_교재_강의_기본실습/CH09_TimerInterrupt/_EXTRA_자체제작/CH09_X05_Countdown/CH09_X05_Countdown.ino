/*
 * ==================================================================
 * 코드명   : CH09_X05_Countdown
 * 분류     : [자체] 응용 — Ticker 1초 타이머로 카운트다운 타이머 (실험 9-6 스톱워치의 반대)
 * 구현 기능: 시리얼로 초(또는 "분:초")를 입력하면 1초마다 남은 시간을 mm:ss로 출력,
 *            0이 되면 "TIME UP!!!" + LED 0.2초 깜박임 ALARM_SEC초. "P" 일시정지/재개, "S" 정지
 *            Ticker 콜백은 남은 시간 감소 + 플래그만, 출력은 loop
 * 장/주차  : 9장 타이머 인터럽트 / 10주
 * 출처     : 자체 작성 (참고: 교재 실험 9-6 시리얼 입력·mm:ss 출력, 실험 9-2 attach/detach)
 * 준비 부품: NodeMCU 1, LED 1, 220Ω 1
 * 라이브러리: Ticker (ESP8266 코어 내장)
 * 핀 연결  : LED: D5(GPIO14)-220Ω-LED-GND
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"(Newline)
 * 입력 예시: 10  /  1:30  /  P  /  S
 * 예상 출력: 카운트다운 시작: 00:10 → 00:09 … 00:01 → 00:00 TIME UP!!!
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → LED 핀, 알람 시간
 * 원본 대비: 해당 없음(자체 작성)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

#include <Ticker.h>

// ===== [시험 수정 구간] =====
const int ledPin = 14;                    // D5(GPIO14)
const unsigned long ALARM_SEC = 3;        // 종료 후 LED 깜박임 시간(초)
const unsigned long ALARM_BLINK_MS = 200; // 알람 깜박임 주기(ms)
// ===== [수정 구간 끝] =====

Ticker countTicker;                       // 1초 Ticker
Ticker alarmTicker;                       // 알람 깜박임 Ticker

volatile long remainSec = 0;              // 남은 시간(초)
volatile boolean secFlag = false;         // 1초 경과 플래그
volatile boolean endFlag = false;         // 0 도달 플래그
boolean paused = false;
boolean counting = false;
unsigned long alarmStart = 0;
boolean alarmOn = false;

// 1초 Ticker 콜백: 남은 시간 감소
void countDown() {
  if (remainSec > 0) remainSec--;
  secFlag = true;
  if (remainSec == 0) {
    countTicker.detach();                 // 타이머 종료
    endFlag = true;
  }
}

// 알람 Ticker 콜백: LED 반전
void alarmBlink() {
  digitalWrite(ledPin, !digitalRead(ledPin));
}

// 초 → "mm:ss" 출력
void printTime(long sec) {
  long m = sec / 60;
  long s = sec % 60;
  if (m < 10) Serial.print("0");
  Serial.print(m);
  Serial.print(":");
  if (s < 10) Serial.print("0");
  Serial.print(s);
}

// 알람 정지
void stopAlarm() {
  alarmTicker.detach();
  digitalWrite(ledPin, LOW);
  alarmOn = false;
}

// 입력 문자열("90" 또는 "1:30") → 초
long parseSeconds(String str) {
  int colon = str.indexOf(':');
  if (colon >= 0) {
    long m = str.substring(0, colon).toInt();
    long s = str.substring(colon + 1).toInt();
    return m * 60 + s;
  }
  return str.toInt();
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("입력: 초(예 10) 또는 분:초(예 1:30) / P=일시정지·재개 / S=정지");
}

void loop() {
  // 1) 시리얼 명령
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    if (cmd == "S") {
      countTicker.detach();
      stopAlarm();
      counting = false;
      paused = false;
      Serial.println("정지");
    }
    else if (cmd == "P") {
      if (!counting) Serial.println("동작 중이 아님");
      else if (!paused) { countTicker.detach(); paused = true; Serial.println("일시정지"); }
      else { countTicker.attach(1, countDown); paused = false; Serial.println("재개"); }
    }
    else if (cmd.length() > 0) {
      long sec = parseSeconds(cmd);
      if (sec <= 0) {
        Serial.println("1초 이상 입력하세요: " + cmd);
      } else {
        stopAlarm();
        countTicker.detach();
        noInterrupts();
        remainSec = sec;
        endFlag = false;
        secFlag = false;
        interrupts();
        counting = true;
        paused = false;
        countTicker.attach(1, countDown);   // 1초마다 콜백
        Serial.print("카운트다운 시작: ");
        printTime(sec);
        Serial.println();
      }
    }
  }

  // 2) 1초마다 남은 시간 출력
  if (secFlag) {
    secFlag = false;
    printTime(remainSec);
    Serial.println();
  }

  // 3) 종료 처리
  if (endFlag) {
    endFlag = false;
    counting = false;
    Serial.println("TIME UP!!!");
    alarmTicker.attach_ms(ALARM_BLINK_MS, alarmBlink);
    alarmStart = millis();
    alarmOn = true;
  }

  // 4) 알람 시간이 지나면 LED 끔
  if (alarmOn && millis() - alarmStart >= ALARM_SEC * 1000UL) {
    stopAlarm();
  }
}
