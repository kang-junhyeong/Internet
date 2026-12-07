// [함수] "문자열 행(1~2) 열(1~16)" 파싱 후 LCD 출력
void parseLcdCommand(String cmd) {
  cmd.trim();
  int b1 = cmd.indexOf(' ');
  int b2 = cmd.indexOf(' ', b1 + 1);
  if (b1 == -1 || b2 == -1) {
    Serial.println("포맷 오류 (예: koreatech 1 2)");
    return;
  }

  String msg = cmd.substring(0, b1);
  int row    = cmd.substring(b1 + 1, b2).toInt();
  int col    = cmd.substring(b2 + 1).toInt();

  // 1~2행, 1~16열 입력을 LCD 0-based(0~1, 0~15)로 안전 보정
  int targetRow = (row >= 1) ? row - 1 : 0;
  int targetCol = (col >= 1) ? col - 1 : 0;

  lcd.clear();
  lcd.setCursor(targetCol, targetRow);

  if (msg == "GetLight")     lcd.print(String(readLux(), 1));
  else if (msg == "GetTemp") lcd.print(String(dht.readTemperature(), 1));
  else if (msg == "GetHumi") lcd.print(String(dht.readHumidity(), 1));
  else                       lcd.print(msg);
}