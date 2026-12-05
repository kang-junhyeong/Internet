// demos.js — 블록 교체 데모 정의 (gen.js가 사용)
// 만드는 방법(시험장에서 손으로 하는 것과 같음):
//  ① 통신 템플릿 선택  ② USE_ 스위치 설정  ③ (선택) 꺼진 블록 지우기 = strip  ④ 핀 수정  ⑤ 명령/표시 표 몇 줄 수정
module.exports = function ({ master, hdr, setDefine, removeDefineLine, strip, replaceOnce }) {
  const SW_START = '// ===== [시험 수정 구간: 기능 스위치] =====';
  const END = '// ===== [수정 구간 끝] =====';

  function build(d) {
    let s = master(d.name, d.comm, hdr(d.h), d.ready);
    for (const [k, v] of Object.entries(d.set)) s = setDefine(s, k, v);
    s = strip(s);                                         // 꺼진 블록 삭제
    const i = s.indexOf(SW_START);
    const j = s.indexOf(END, i);
    s = s.slice(0, i) +
      '// (블록 교체 데모: 필요한 블록만 남기고 USE_ 스위치와 꺼진 블록은 지운 상태)\n' +
      '// 남긴 블록: ' + d.blocks + '\n' +
      s.slice(j + END.length + 1);
    for (const n of d.remove || []) s = removeDefineLine(s, n);
    for (const [a, b] of d.edits || []) s = replaceOnce(s, a, b);
    return { name: d.name, text: s };
  }

  const OFF = { USE_LED: '0', USE_PWM: '0', USE_RGB: '0', USE_SERVO: '0', USE_DHT: '0', USE_TMP36: '0', USE_POT: '0', USE_LIGHT: '0', USE_LCD: '0', USE_CALC: '0', USE_TOUCH: '0', USE_AUTO: '0' };
  const CLS = '[자체] 블록 교체 데모 (수업 자료에 없는 보충 코드)\n' +
    'receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님';

  const demos = [
    {
      name: 'TPL_D1_LoRa_DHT_to_LCD_B', comm: 'loraB', ready: 'D1 B DHT',
      set: Object.assign({}, OFF, { USE_LED: '1', USE_DHT: '1', USE_AUTO: '1', AUTO_ITEM: '"DHT"', AUTO_MS: '5000' }),
      blocks: '통신-LoRa(B 115) + 입력-DHT22 + 출력-LED(온보드) + 타이밍-millis 주기 + 명령-GET/LED',
      remove: ['RGB_R_PIN', 'RGB_G_PIN', 'RGB_B_PIN', 'RGB_ANODE', 'SERVO_PIN', 'TOUCH_PIN', 'TOUCH_MODE', 'TOUCH_ON_RELEASE', 'ANALOG_PIN', 'LCD_ADDR', 'BH1750_ADDR'],
      h: {
        cls: CLS,
        func: '[B 엔드노드 115] DHT22 온습도를 5초마다 A(116)로 @DHT#24.5,40.1! 전송 + A의 요청(GET TEMP / GET HUMI / DHT / LED ON) 응답',
        chap: '14장 LoRa + 6장 DHT22 (교재 실험 14-3 엔드노드의 블록 교체판)',
        src: 'TPL_04_LoRa_Master_B에서 블록 교체로 제작 (자체)',
        parts: 'NodeMCU 1, RYLR896 1, DHT22 1 (상대: TPL_D1_LoRa_DHT_to_LCD_A)',
        libs: 'DHT sensor library + Adafruit Unified Sensor, SoftwareSerial(코어 내장)',
        pins: 'RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / DHT22 1(VCC)-3V3, 2(DATA)-D7(GPIO13), 4(GND)-GND / 온보드 LED D4',
        serial: '115200 bps, 줄 끝 "새 줄"',
        addr: '이 보드 115 / 상대 116 / NETWORKID 6',
        msg: 'B→A 자동 @DHT#24.5,40.1! (5초) / 요청 GET TEMP → @TEMP#24.5! / LED ON → @ACK#LED!',
        swap: 'TPL_04_LoRa_Master_B 복사 → USE_DHT 1, USE_AUTO 1(AUTO_ITEM "DHT"), USE_LED 1, 나머지 0 → 꺼진 블록 삭제\n' +
          '명령 표·통신 블록은 손대지 않음 (코드 수정 0줄)',
        input: '(A에서) GET TEMP  /  DHT  /  LED ON',
        output: '[B 모니터] [송신] @DHT#24.5,40.1!  (5초마다)\n[A 모니터] [수신] @DHT#24.5,40.1! / [LCD] Temp: 24.5°C | Humi: 40.1 %',
        verifyNote: 'A와 프로토콜 대조',
      },
    },
    {
      name: 'TPL_D1_LoRa_DHT_to_LCD_A', comm: 'loraA', ready: 'D1 A LCD',
      set: Object.assign({}, OFF, { USE_LCD: '1' }),
      blocks: '통신-LoRa(A 116) + I2C 시작 + 출력-LCD showLCD + 응답 표시(DHT 줄 수정)',
      remove: ['LED_PIN', 'LED_ACTIVE_LOW', 'RGB_R_PIN', 'RGB_G_PIN', 'RGB_B_PIN', 'RGB_ANODE', 'SERVO_PIN', 'DHT_PIN', 'TOUCH_PIN', 'TOUCH_MODE', 'TOUCH_ON_RELEASE', 'ANALOG_PIN', 'BH1750_ADDR', 'AUTO_ITEM', 'AUTO_MS'],
      edits: [[
        '  if (cmd == "DHT")   { showLCD("T:" + csvField(val, 0) + "°C", "H:" + csvField(val, 1) + "%"); return; }',
        '  if (cmd == "DHT")   { showLCD("Temp: " + csvField(val, 0) + "°C", "Humi: " + csvField(val, 1) + " %"); return; }  // [D1 수정] LCD 표시 문구',
      ]],
      h: {
        cls: CLS,
        func: '[A 게이트웨이 116] B가 보낸 @DHT#24.5,40.1!를 I2C LCD에 "Temp: 24.5°C" / "Humi: 40.1 %"로 표시\n시리얼 모니터 입력(GET TEMP, LED ON 등)은 B로 전달',
        chap: '14장 LoRa + 10장 I2C LCD',
        src: 'TPL_04_LoRa_Master_A에서 블록 교체로 제작 (자체)',
        parts: 'NodeMCU 1, RYLR896 1, I2C LCD 16x2(0x27) 1 (상대: TPL_D1_LoRa_DHT_to_LCD_B)',
        libs: 'LiquidCrystal I2C, Wire·SoftwareSerial(코어 내장)',
        pins: 'RYLR896 VDD-3V3, GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14) / LCD VCC-3V3(교재, 흐리면 백팩 가변저항 조정), GND-GND, SDA-D2(GPIO4), SCL-D1(GPIO5)',
        serial: '115200 bps, 줄 끝 "새 줄"',
        addr: '이 보드 116 / 상대 115 / NETWORKID 6',
        msg: 'B→A @DHT#t,h! / @TEMP#t! / @HUMI#h! / @ACK#LED!',
        swap: 'TPL_04_LoRa_Master_A 복사 → USE_LCD 1, 나머지 0 → 꺼진 블록 삭제\n응답 표시 표의 DHT 줄 1줄만 수정 ([D1 수정] 검색)',
        input: 'GET TEMP  /  GET HUMI  /  LED ON  (B로 전달)',
        output: '[A 모니터] [수신] @DHT#24.5,40.1! / [LCD] Temp: 24.5°C | Humi: 40.1 %\nLCD 1행 "Temp: 24.5°C", 2행 "Humi: 40.1 %"',
        verifyNote: 'B와 프로토콜 대조',
      },
    },
    {
      name: 'TPL_D2_BT_RGB_PWM', comm: 'bt', ready: 'D2 BT RGB',
      set: Object.assign({}, OFF, { USE_LED: '1', USE_PWM: '1', USE_RGB: '1', LED_PIN: 'D5', LED_ACTIVE_LOW: '0', RGB_R_PIN: 'D1', RGB_G_PIN: 'D2', RGB_B_PIN: 'D3' }),
      blocks: '통신-BT + 출력-LED·PWM(외부 D5) + 출력-RGB(D1/D2/D3) + 명령-LED/PWM/RGB + [D2 추가] BRIGHT 명령',
      remove: ['SERVO_PIN', 'DHT_PIN', 'TOUCH_PIN', 'TOUCH_MODE', 'TOUCH_ON_RELEASE', 'ANALOG_PIN', 'LCD_ADDR', 'BH1750_ADDR', 'AUTO_ITEM', 'AUTO_MS'],
      edits: [[
        '  // ----- [블록 시작: 명령-GET] -----',
        '  // ----- [블록 시작: 명령-BRIGHT(D2 추가)] -----\n' +
        '  // [D2 추가] 밝기를 %로: @BRIGHT#50! → PWM 512 (새 명령 = if 블록 하나 복사 후 이름·동작만 바꿈)\n' +
        '  if (cmd == "BRIGHT") {                                 // ① 명령 이름\n' +
        '    if (!isNumberText(val)) { sendFrame("ERR", "BRIGHT_VAL"); return; }  // ② 값 검사\n' +
        '    setPWM(map(constrain(val.toInt(), 0, 100), 0, 100, 0, 1023));       // ③ 동작 (0~100% → 0~1023)\n' +
        '    showLCD("BRIGHT", val + "%");                        // ④ 표시\n' +
        '    if (REPLY_ACK) sendFrame("ACK", "BRIGHT");           // ⑤ 회신\n' +
        '    return;                                              // ⑥ 꼭 return\n' +
        '  }\n' +
        '  // ----- [블록 끝: 명령-BRIGHT(D2 추가)] -----\n' +
        '  // ----- [블록 시작: 명령-GET] -----',
      ]],
      h: {
        cls: CLS,
        func: '폰(HC-06)에서 단색 LED ON/OFF·밝기(PWM)와 RGB 색(이름/번호/255,0,128/255000128)을 제어 — 교재 실험 13-3 회로 그대로',
        chap: '13장 블루투스 + 4장 RGB + 7장 PWM',
        src: 'TPL_03_BT_Master에서 블록 교체로 제작 (자체). 회로는 교재 그림 13.25',
        parts: 'NodeMCU 1, HC-06 1, LED 1 + 220Ω, 캐소드 공통 RGB LED 1 + 220Ω×3, 스마트폰',
        libs: 'SoftwareSerial(코어 내장)',
        pins: 'HC-06 VCC-3V3, GND-GND, TXD-D6(GPIO12), RXD-D7(GPIO13) / LED D5(GPIO14)-220Ω-GND\nRGB R-D1(GPIO5) G-D2(GPIO4) B-D3(GPIO0) 각 220Ω, COM-GND (I2C LCD를 같이 쓰면 D1/D2 충돌 → PIN_COMBINATIONS.md)',
        serial: '시리얼 모니터 115200 bps / HC-06 9600 bps (교재 38400, 과제 13주 57600 → BT_BAUD)',
        swap: 'TPL_03_BT_Master 복사 → USE_LED·USE_PWM·USE_RGB 1, 나머지 0 → 꺼진 블록 삭제\n' +
          '핀 4줄 수정(LED_PIN D5, LED_ACTIVE_LOW 0, RGB D1/D2/D3) + 명령 1개 추가([D2 추가] BRIGHT)',
        input: '(폰) @LED#1!  @PWM#300!  @BRIGHT#50!  @RGB#RED!  @RGB#255000128!  @RGB#0,128,255!  @RGB#0!',
        output: '(폰) @ACK#LED!  @ACK#PWM!  @ACK#BRIGHT!  @ACK#RGB!   잘못된 값 → @ERR#RGB_VAL!',
      },
    },
    {
      name: 'TPL_D3_UART_Calc_B', comm: 'uart', ready: 'D3 B Calc',
      set: Object.assign({}, OFF, { USE_CALC: '1', USE_LCD: '1', REPLY_FRAME: '0', REPLY_ACK: '0' }),
      blocks: '통신-UART + 계산기 calculate + 명령-CALC + 출력-LCD showLCD',
      remove: ['LED_PIN', 'LED_ACTIVE_LOW', 'RGB_R_PIN', 'RGB_G_PIN', 'RGB_B_PIN', 'RGB_ANODE', 'SERVO_PIN', 'DHT_PIN', 'TOUCH_PIN', 'TOUCH_MODE', 'TOUCH_ON_RELEASE', 'ANALOG_PIN', 'BH1750_ADDR', 'AUTO_ITEM', 'AUTO_MS'],
      h: {
        cls: CLS,
        func: '[B 계산 보드] UART로 받은 식(12+34, -3.5*2, 7/0, ADD 12,34)을 계산해 LCD에 식·결과 표시, A로 RES=46 / ERR=DIV0 회신',
        chap: '12장 UART + 10장 I2C LCD (작년 기말 [선배] "MQTT 양방향 계산기 + LCD"의 UART 판)',
        src: 'TPL_02_UART_Master에서 블록 교체로 제작 (자체)',
        parts: 'NodeMCU 1, I2C LCD 16x2 1, 점퍼선 (상대: TPL_D3_UART_Calc_A)',
        libs: 'LiquidCrystal I2C, Wire·SoftwareSerial(코어 내장)',
        pins: 'UART: 이 보드 D5(TX)→A의 D6(RX), 이 보드 D6(RX)←A의 D5(TX), GND-GND / LCD SDA-D2, SCL-D1, VCC-3V3(교재), GND-GND',
        serial: '시리얼 모니터 115200 bps / UART 9600 bps',
        msg: 'A→B "12+34" (평문) / B→A "RES=46", "ERR=DIV0", "ERR=FORMAT" (REPLY_FRAME 0)',
        swap: 'TPL_02_UART_Master 복사 → USE_CALC·USE_LCD 1, 나머지 0 → 꺼진 블록 삭제\n프레임 구간 2줄 수정(REPLY_FRAME 0 → 평문 응답, REPLY_ACK 0). 명령 표 수정 0줄',
        input: '(A에서) 12+34  /  -3.5*2  /  7/0  /  ADD 12,34  /  abc',
        output: '[B 모니터] [수신] 12+34 / 계산: 12 + 34 = 46 / [LCD] 12+34 | = 46 / [송신] RES=46\n7/0 → [LCD] 7/0 | Error DIV0 / [송신] ERR=DIV0',
        verifyNote: 'A와 프로토콜 대조',
      },
    },
    {
      name: 'TPL_D3_UART_Calc_A', comm: 'uart', ready: 'D3 A Calc',
      set: Object.assign({}, OFF),
      blocks: '통신-UART + 응답 표시(RES/ERR 줄 수정)',
      remove: ['LED_PIN', 'LED_ACTIVE_LOW', 'RGB_R_PIN', 'RGB_G_PIN', 'RGB_B_PIN', 'RGB_ANODE', 'SERVO_PIN', 'DHT_PIN', 'TOUCH_PIN', 'TOUCH_MODE', 'TOUCH_ON_RELEASE', 'ANALOG_PIN', 'LCD_ADDR', 'BH1750_ADDR', 'AUTO_ITEM', 'AUTO_MS'],
      edits: [
        ['  if (cmd == "RES")   { showLCD("Result:", val); return; }',
          '  if (cmd == "RES")   { Serial.println("결과: " + val); return; }   // [D3 수정] 결과를 시리얼에 출력'],
        ['  if (cmd == "ERR")   { showLCD("Error:", val); return; }',
          '  if (cmd == "ERR")   { Serial.println("오류: " + val + "  (DIV0=0으로 나누기, FORMAT=식 형식)"); return; }   // [D3 수정]'],
      ],
      h: {
        cls: CLS,
        func: '[A 입력 보드] 시리얼 모니터에 식 입력 → UART로 B에 전송 → B의 RES=46 / ERR=DIV0 응답을 "결과: 46"으로 출력',
        chap: '12장 UART (계산기 요청측)',
        src: 'TPL_02_UART_Master에서 블록 교체로 제작 (자체)',
        parts: 'NodeMCU 1, 점퍼선 (상대: TPL_D3_UART_Calc_B)',
        libs: 'SoftwareSerial(코어 내장)',
        pins: 'UART: 이 보드 D5(TX)→B의 D6(RX), 이 보드 D6(RX)←B의 D5(TX), GND-GND',
        serial: '시리얼 모니터 115200 bps, 줄 끝 "새 줄" / UART 9600 bps',
        msg: 'A→B "12+34" / B→A "RES=46" → 평문 해석(= 기준)으로 cmd RES, val 46',
        swap: 'TPL_02_UART_Master 복사 → USE_ 전부 0 → 꺼진 블록 삭제\n응답 표시 표 2줄 수정 ([D3 수정] 검색)',
        input: '12+34  /  -3.5*2  /  7/0  /  10%3',
        output: '[A 모니터] > 12+34 / [송신] 12+34 / [수신] RES=46 / [명령] RES [값] 46 / 결과: 46\n> 7/0 → [수신] ERR=DIV0 / 오류: DIV0',
        verifyNote: 'B와 프로토콜 대조',
      },
    },
  ];

  return demos.map((d) => {
    d.h = Object.assign({ name: d.name, edit: '[시험 수정 구간] 검색 → 핀·상수, 프레임, 통신, 명령 처리 표, 응답/표시 처리 / 데모에서 바꾼 곳은 [D1 수정]·[D2 추가]·[D3 수정] 검색' }, d.h);
    return build(d);
  });
};
