/*
 * ==================================================================
 * 코드명   : CH01_X05_CommaValues
 * 분류     : [자체] 보충 — 쉼표 구분 값(CSV) 파싱
 * 구현 기능: "12,34,56" → 정수 3개로 분리해 각각·합계·평균·최대 출력.
 *            개수가 EXPECT_COUNT 와 다르거나 숫자가 아닌 항목이 있으면 오류 출력.
 *            (RGB "255,0,128" 이나 "온도,습도" 처럼 여러 값을 한 줄로 받을 때 사용)
 * 장/주차  : 1장 String 응용 / 1주
 * 출처     : 자체 제작
 * 준비 부품: NodeMCU 1
 * 라이브러리: 없음
 * 핀 연결  : 없음
 * 시리얼   : 115200 bps, 줄 끝 "새 줄"
 * 입력 예시: 12,34,56   /  12, 34 ,56   /  12,34   /  12,a,56
 * 예상 출력: 값[0]=12 값[1]=34 값[2]=56 / 합계=102 평균=34.00 최대=56   /  오류: 값 3개 필요 (받은 개수 2)
 * 인터넷   : 불필요
 * 수정할 곳: [시험 수정 구간] 검색 → 구분 문자, 기대 개수(0이면 개수 제한 없음)
 * 원본 대비: 해당 없음(자체 제작)
 * 검증 상태: 컴파일 성공 (esp8266 3.1.2) / 실제 하드웨어 검증 필요
 * ==================================================================
 */

// ===== [시험 수정 구간] =====
const char SEP = ',';          // 구분 문자
const int EXPECT_COUNT = 3;    // 기대하는 값 개수 (0 = 개수 검사 안 함)
const int MAX_VALUES = 10;     // 최대 저장 개수
// ===== [수정 구간 끝] =====

long values[MAX_VALUES];
String rcvString = "";

// 정수 형식(부호 허용) 검사
bool isInteger(String s) {
  if (s.length() == 0) return false;
  int start = (s.charAt(0) == '-' || s.charAt(0) == '+') ? 1 : 0;
  if (start == (int)s.length()) return false;
  for (int i = start; i < (int)s.length(); i++) if (!isDigit(s.charAt(i))) return false;
  return true;
}

// str 을 SEP 로 나눠 values[]에 정수로 저장. 개수 반환, 형식 오류면 -1
int parseCSV(String str) {
  int count = 0, from = 0;
  while (count < MAX_VALUES) {
    int pos = str.indexOf(SEP, from);
    String item = (pos == -1) ? str.substring(from) : str.substring(from, pos);
    item.trim();                             // " 34 " → "34"
    if (!isInteger(item)) {
      Serial.println("오류: 숫자가 아닌 항목 → '" + item + "'");
      return -1;
    }
    values[count++] = item.toInt();
    if (pos == -1) break;                    // 마지막 항목
    from = pos + 1;
  }
  return count;
}

// 1회 실행: 안내 출력
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("쉼표로 구분된 정수를 입력하세요 (예: 12,34,56)");
}

// 무한 반복: 한 줄 받아 파싱하고 통계 출력
void loop() {
  if (Serial.available()) {
    rcvString = Serial.readStringUntil('\n');
    rcvString.trim();
    if (rcvString.length() == 0) return;

    int n = parseCSV(rcvString);
    if (n < 0) return;
    if (EXPECT_COUNT > 0 && n != EXPECT_COUNT) {
      Serial.println("오류: 값 " + String(EXPECT_COUNT) + "개 필요 (받은 개수 " + String(n) + ")");
      return;
    }

    long sum = 0, maxV = values[0];
    for (int i = 0; i < n; i++) {
      Serial.print("값[" + String(i) + "]=" + String(values[i]) + " ");
      sum += values[i];
      if (values[i] > maxV) maxV = values[i];
    }
    Serial.println();
    Serial.println("합계=" + String(sum) + " 평균=" + String((float)sum / n, 2) + " 최대=" + String(maxV));

    // 예) 3개 값을 각각 변수로 쓰기:  int r = values[0], g = values[1], b = values[2];
  }
}
