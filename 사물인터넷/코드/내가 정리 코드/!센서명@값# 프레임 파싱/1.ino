// [함수] "!LED@ON#", "!LEDPWM@512#", "!GET@dhtTEMP#" 파싱
void parseFrame(String frameStr) {
  frameStr.trim();
  int startIdx = frameStr.indexOf('!');
  int atIdx    = frameStr.indexOf('@');
  int endIdx   = frameStr.indexOf('#');

  if (startIdx == -1 || atIdx == -1) return;

  String sensorName = frameStr.substring(startIdx + 1, atIdx);
  // readStringUntil('#')로 읽었으면 '#'이 없으므로 끝까지 추출
  String sensorVal  = (endIdx != -1) ? frameStr.substring(atIdx + 1, endIdx)
                                     : frameStr.substring(atIdx + 1);

  Serial.println("센서: " + sensorName + " / 값: " + sensorVal);

  if (sensorName == "LED") {
    digitalWrite(ledPin, (sensorVal == "ON") ? HIGH : LOW);
  } else if (sensorName == "LEDPWM") {
    analogWrite(ledPin, sensorVal.toInt());
  } else if (sensorName == "GET") {
    if (sensorVal == "dhtTEMP") {
      String res = "!dhtTEMP@" + String((int)dht.readTemperature()) + "#";
      Serial.println(res);  // BT면 Serial3.print(res); / LoRa면 loraSend(res);
    } else if (sensorVal == "dhtHUMI") {
      String res = "!dhtHUMI@" + String((int)dht.readHumidity()) + "#";
      Serial.println(res);
    }
  }
}