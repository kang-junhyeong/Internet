// 1. 줄바꿈/공백 제거 (readStringUntil('\n') 뒤에 무조건 붙이기!)
str.trim();

// 2. 문자열 -> 숫자
int   n = str.toInt();
float f = str.toFloat();

// 3. 숫자 -> 문자열 (소수점 자릿수 지정)
String s1 = String(n);
String s2 = String(f, 1);   // 소수 첫째 자리까지 (예: "25.4")

// 4. String -> char 배열 변환 (반드시 +1 포함!)
char buf[50];
str.toCharArray(buf, str.length() + 1);
const char* p = str.c_str();

// 5. 구분자(예: ',')로 N번째 토큰 추출하는 만능 함수
String getToken(String data, char sep, int index) {
  int found = 0, strIdx[2] = {0, -1}, maxIdx = data.length() - 1;
  for (int i = 0; i <= maxIdx && found <= index; i++) {
    if (data.charAt(i) == sep || i == maxIdx) {
      found++;
      strIdx[0] = strIdx[1] + 1;
      strIdx[1] = (i == maxIdx && data.charAt(i) != sep) ? i + 1 : i;
    }
  }
  return (found > index) ? data.substring(strIdx[0], strIdx[1]) : "";
}
// 사용 예: getToken("TEMP,26.5,48.0", ',', 1) -> "26.5"