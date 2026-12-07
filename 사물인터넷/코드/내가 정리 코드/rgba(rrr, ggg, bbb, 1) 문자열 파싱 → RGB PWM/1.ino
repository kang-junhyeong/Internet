// [함수] "rgba(255, 128, 0, 1)" 파싱 후 RGB PWM 출력 (0~255)
void parseRGBA(String str) {
  int p1 = str.indexOf('(');
  int c1 = str.indexOf(',');
  int c2 = str.indexOf(',', c1 + 1);
  int c3 = str.indexOf(',', c2 + 1);
  if (p1 == -1 || c1 == -1 || c2 == -1 || c3 == -1) return;

  // toInt()는 앞의 공백(" 128")을 자동으로 무시하고 정수로 변환함
  int r = str.substring(p1 + 1, c1).toInt();
  int g = str.substring(c1 + 1, c2).toInt();
  int b = str.substring(c2 + 1, c3).toInt();

  analogWrite(rLedPin, r);
  analogWrite(gLedPin, g);
  analogWrite(bLedPin, b);
}