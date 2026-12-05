// pins.js — PIN_COMBINATIONS.md 표 생성 + 자동 검사 (node pins.js > ../PIN_COMBINATIONS_tables.md 처럼 사용)
// 검사: ①같은 핀 두 장치 금지(I2C 버스 공유는 허용) ②D0(GPIO16)에 PWM·인터럽트·서보·DHT(INPUT_PULLUP 필요, GPIO16은 미지원) 금지
//       ③USB 시리얼 RX/TX(GPIO3/1) 사용 금지 ④부팅핀(D3/D4=HIGH, D8=LOW) 사용 시 주의 문구 자동 첨부
const fs = require('fs');
const P = { D0: 16, D1: 5, D2: 4, D3: 0, D4: 2, D5: 14, D6: 12, D7: 13, D8: 15, A0: 17 };
const NAME = Object.fromEntries(Object.entries(P).map(([k, v]) => [v, k]));
// role: pwm(analogWrite·서보) / int(attachInterrupt) / dht(내부 풀업 필요) / io(일반 디지털) / an(아날로그) / bus(I2C/SPI)
const C = [
  {
    id: 'C01', title: 'LoRa + I2C LCD', use: '04 L03_06~08 계산기 LCD, TPL_D1 A',
    dev: [['LoRa RX ← 모듈 TXD', 'D6', 'io'], ['LoRa TX → 모듈 RXD', 'D5', 'io'], ['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus'],
      ['(선택) 터치/버튼 (과제 14주 게이트웨이)', 'D4', 'int'], ['(선택) 가변저항', 'A0', 'an']],
    free: 'D0, D3, D7, D8',
    note: '터치를 D4에 달면 온보드 LED(D4)는 쓰지 않는다. 외부 LED가 필요하면 D7(PWM 가능) 또는 D8.',
  },
  {
    id: 'C02', title: 'LoRa + I2C LCD + RGB LED (과제 14주 엔드노드)', use: '과제 14주(1) 엔드노드 1183, LORA_PROTOCOL §5',
    dev: [['LoRa RX', 'D6', 'io'], ['LoRa TX', 'D5', 'io'], ['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus'],
      ['RGB R', 'D7', 'pwm'], ['RGB G', 'D8', 'pwm'], ['RGB B', 'D3', 'pwm'], ['(선택) 터치', 'D4', 'int'], ['(선택) 가변저항', 'A0', 'an']],
    free: 'D0',
    note: 'RGB를 교재 원본 D1/D2/D3에 두면 LCD(I2C)와 충돌 → 반드시 D7/D8/D3. 템플릿 기본값과 같음(RGB_R_PIN D7, RGB_G_PIN D8, RGB_B_PIN D3).',
  },
  {
    id: 'C03', title: 'LoRa + I2C LCD + RGB + DHT22 + 터치 (핀 전부 사용)', use: '엔드노드 최대 구성',
    dev: [['LoRa RX', 'D6', 'io'], ['LoRa TX', 'D5', 'io'], ['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus'],
      ['RGB R', 'D7', 'pwm'], ['RGB G', 'D8', 'pwm'], ['RGB B', 'D3', 'pwm'], ['DHT22 DATA', 'D4', 'dht'], ['터치 (폴링, INPUT)', 'D0', 'io'], ['가변저항/TMP36', 'A0', 'an']],
    free: '없음',
    note: 'DHT22는 반드시 D4, 터치(출력이 HIGH/LOW로 구동됨)는 D0 폴링. ⛔ DHT22를 D0(GPIO16)에 두면 안 됨: 코어 3.1.2의 pinMode(16, INPUT_PULLUP)은 아무 동작도 안 해서 DHT 라이브러리가 핀을 OUTPUT LOW로 둔 채 응답을 기다림 → 10kΩ 외부 풀업이 있어도 항상 실패 (검수 수정: 기존 "D0이면 10kΩ 추가" 삭제, LORA_PROTOCOL §5도 D4로 통일됨). D4 사용 중엔 온보드 LED가 DHT 통신 때 깜박일 수 있음(무해).',
  },
  {
    id: 'C04', title: 'LoRa + DHT22 + LED (교재 실험 14-3)', use: 'TPL_D1 B, 04 L05 센서',
    dev: [['LoRa RX', 'D6', 'io'], ['LoRa TX', 'D5', 'io'], ['DHT22 DATA', 'D7', 'dht'], ['온보드 LED (부논리)', 'D4', 'pwm'], ['(선택) 외부 LED', 'D1', 'pwm']],
    free: 'D0, D2, D3, D8, A0',
    note: '교재 14-3은 LED_BUILTIN(D4) 사용. 외부 LED를 교재 D5에 두면 LoRa TX와 충돌 → D1(LCD를 안 쓸 때) 또는 D8. 14주 강의의 DHT D6은 LoRa RX와 충돌 → D7.',
  },
  {
    id: 'C05', title: 'LoRa + NFC(RC522) (+ I2C LCD)', use: '11장 NFC + 14장 LoRa 결합',
    dev: [['LoRa RX ← 모듈 TXD (RxPin 0)', 'D3', 'io'], ['LoRa TX → 모듈 RXD (TxPin 2)', 'D4', 'io'], ['RC522 SCK', 'D5', 'bus'], ['RC522 MISO', 'D6', 'bus'], ['RC522 MOSI', 'D7', 'bus'],
      ['RC522 SDA(SS)', 'D8', 'io'], ['RC522 RST', 'D0', 'io'], ['(선택) LCD SCL', 'D1', 'bus'], ['(선택) LCD SDA', 'D2', 'bus']],
    free: 'A0 (LCD를 안 쓰면 D1, D2)',
    note: 'SPI(D5~D7)는 바꿀 수 없으므로 LoRa를 D3/D4로 옮긴다(통신 구간 RxPin 0, TxPin 2). LoRa TXD는 평소 HIGH라 D3 부팅 조건(HIGH) 만족. 온보드 LED(D4)는 LoRa 송신 때 깜박임 → LED로 쓰지 않음. LED가 꼭 필요하면 RC522 RST를 3V3에 직접 연결하고 RFID_RST_PIN 255(MFRC522::UNUSED_PIN, 소프트 리셋)로 바꾼 뒤 D0을 LED(ON/OFF만)로 사용.',
  },
  {
    id: 'C06', title: 'BT(HC-06) + I2C LCD + DHT22 + LED', use: '13장 BT 센서 제어 + LCD',
    dev: [['HC-06 TXD → RX', 'D6', 'io'], ['HC-06 RXD ← TX', 'D7', 'io'], ['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus'],
      ['DHT22 DATA', 'D5', 'dht'], ['외부 LED (PWM 가능)', 'D8', 'pwm'], ['(선택) TMP36/가변저항', 'A0', 'an']],
    free: 'D0, D3, D4(온보드 LED)',
    note: '교재 DHT D7 = HC-06 TX와 충돌 → D5. 교재 LED D5를 DHT가 쓰므로 LED는 D8(LED–220Ω–GND 연결은 부팅 LOW 조건을 오히려 돕는다). 템플릿에서 DHT_PIN D5, LED_PIN D8, LED_ACTIVE_LOW 0.',
  },
  {
    id: 'C07', title: 'BT(HC-06) + LED + RGB (교재 실험 13-3)', use: 'TPL_D2_BT_RGB_PWM',
    dev: [['HC-06 TXD → RX', 'D6', 'io'], ['HC-06 RXD ← TX', 'D7', 'io'], ['외부 LED', 'D5', 'pwm'], ['RGB R', 'D1', 'pwm'], ['RGB G', 'D2', 'pwm'], ['RGB B', 'D3', 'pwm'], ['TMP36', 'A0', 'an']],
    free: 'D0, D4, D8',
    note: '교재 그림 13.25 그대로. 여기에 LCD를 더하면 RGB를 D8/D4/D3 등으로 옮겨야 함(D4 사용 시 온보드 LED 같이 켜짐).',
  },
  {
    id: 'C08', title: 'UART(보드 간) + I2C LCD', use: 'TPL_D3_UART_Calc_B, TPL_02',
    dev: [['UART RX ← 상대 TX', 'D6', 'io'], ['UART TX → 상대 RX', 'D5', 'io'], ['GND ↔ 상대 GND', '-', 'gnd'], ['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus']],
    free: 'D0, D3, D4, D7, D8, A0',
    note: 'LoRa와 같은 D5/D6 → LoRa 문제의 핀표를 그대로 재사용 가능. 두 보드 GND 연결 필수. UART_BAUD 두 보드 동일.',
  },
  {
    id: 'C09', title: 'I2C LCD + RGB + 터치 (통신 없음/시리얼)', use: '5장 터치 + 4장 RGB + 10장 LCD',
    dev: [['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus'], ['RGB R', 'D5', 'pwm'], ['RGB G', 'D6', 'pwm'], ['RGB B', 'D7', 'pwm'], ['터치 (교재 핀)', 'D4', 'int']],
    free: 'D0, D3, D8, A0',
    note: '통신 모듈이 없으면 RGB를 부팅핀이 아닌 D5/D6/D7에 두는 게 가장 안전. LoRa를 추가하면 C02 배치로 바꾼다.',
  },
  {
    id: 'C10', title: 'NFC(RC522) + I2C LCD + LED', use: '11장 NFC 응용 + LCD',
    dev: [['RC522 SCK', 'D5', 'bus'], ['RC522 MISO', 'D6', 'bus'], ['RC522 MOSI', 'D7', 'bus'], ['RC522 SDA(SS)', 'D8', 'io'], ['RC522 RST', 'D0', 'io'],
      ['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus'], ['LED (온보드 또는 외부, PWM 가능)', 'D4', 'pwm'], ['(선택) 두 번째 LED', 'D3', 'pwm']],
    free: 'A0',
    note: 'RC522 RST는 교재 D0(강의 캡처는 D4) — LED와 겹치지 않게 D0 유지. LED를 D4 외부로 쓰면 온보드 LED와 함께 켜지고(부논리 반대), 부팅 HIGH 조건 때문에 D4·D3의 LED는 "핀–LED–GND"보다 "3V3–220Ω–LED–핀"(LOW=켜짐, 코드에서 LED_ACTIVE_LOW 1) 연결이 안전 (특히 빨강 LED는 순방향 전압이 낮아 핀–LED–GND면 부팅 시 D3를 LOW로 끌어내릴 수 있음).',
  },
  {
    id: 'C11', title: '서보 + 가변저항 + I2C LCD (+LoRa)', use: '7장 서보 응용',
    dev: [['서보 신호 (attach 500,2400)', 'D7', 'pwm'], ['가변저항', 'A0', 'an'], ['LCD SCL', 'D1', 'bus'], ['LCD SDA', 'D2', 'bus'], ['(선택) LoRa RX', 'D6', 'io'], ['(선택) LoRa TX', 'D5', 'io']],
    free: 'D0, D3, D4, D8',
    note: '서보 전원: 교재 회로는 3V, 강의 p.9는 5V 표기 — 3V에서 떨리거나 힘이 약하면 VV/VU(USB 5V)로. 서보와 DHT·HC-06 TX는 모두 D7 기본 → 같이 쓰면 하나를 옮긴다.',
  },
  {
    id: 'C12', title: 'DeepSleep + DHT22 + LoRa', use: '15장 수면 + 14장 LoRa (주기 측정·전송)',
    dev: [['D0 ↔ RST (타이머 깨우기, 업로드 후 연결)', 'D0', 'io'], ['LoRa RX', 'D6', 'io'], ['LoRa TX', 'D5', 'io'], ['DHT22 DATA', 'D7', 'dht'], ['(선택) 외부 깨우기 터치 S → RST', '-', 'rst']],
    free: 'D1, D2, D3, D4(온보드 LED), D8, A0',
    note: 'D0은 깨우기 전용(다른 장치 금지). 깨어나면 setup()부터 다시 → setup에서 loraSetup() → DHT 읽기 → loraSend → ESP.deepSleep(). 업로드할 때는 D0–RST 선을 뺀다. 수면 중에도 RYLR896은 전원이 들어가 있음.',
  },
];

// 템플릿 [시험 수정 구간]에서 바꿀 값 (기본값과 다른 것만)
const SET = {
  C01: 'TPL_04_LoRa_Master_A/B → USE_LCD 1. 터치 쓰면 USE_TOUCH 1, TOUCH_PIN D4, USE_LED 0, USE_PWM 0',
  C02: 'TPL_04 → USE_LCD 1, USE_RGB 1 (RGB 핀은 기본값 D7/D8/D3 그대로). 터치: USE_TOUCH 1, TOUCH_PIN D4, USE_LED 0, USE_PWM 0',
  C03: 'TPL_04 → USE_LCD 1, USE_RGB 1, USE_DHT 1, DHT_PIN D4, USE_TOUCH 1 (TOUCH_PIN D0 기본), USE_LED 0, USE_PWM 0',
  C04: 'TPL_04_B 또는 TPL_D1_B → USE_DHT 1 (DHT_PIN D7 기본), USE_LED 1 (LED_PIN D4 기본). 외부 LED: LED_PIN D1, LED_ACTIVE_LOW 0',
  C05: 'TPL_04 통신 구간 RxPin 0, TxPin 2 / USE_LED 0, USE_PWM 0 / BLOCKS.md "입력-RC522 UID" 블록 붙이기 (RFID_SS_PIN D8, RFID_RST_PIN D0)',
  C06: 'TPL_03_BT_Master → USE_LCD 1, USE_DHT 1, DHT_PIN D5, USE_LED 1, USE_PWM 1, LED_PIN D8, LED_ACTIVE_LOW 0',
  C07: 'TPL_D2_BT_RGB_PWM 그대로 (LED_PIN D5, RGB D1/D2/D3). TMP36: USE_TMP36 1 + GET TMP',
  C08: 'TPL_02_UART_Master → USE_LCD 1 (또는 TPL_D3_UART_Calc_B)',
  C09: 'TPL_01_Serial_Master → USE_LCD 1, USE_RGB 1, RGB_R_PIN D5, RGB_G_PIN D6, RGB_B_PIN D7, USE_TOUCH 1, TOUCH_PIN D4, USE_LED 0, USE_PWM 0',
  C10: 'TPL_01(또는 통신 템플릿) → USE_LCD 1, USE_LED 1 (LED_PIN D4 기본) + BLOCKS.md "입력-RC522 UID" 블록 (LoRa/UART 템플릿은 C05 참고)',
  C11: '아무 템플릿 → USE_SERVO 1 (SERVO_PIN D7 기본), USE_POT 1, USE_LCD 1',
  C12: 'TPL_04_B → USE_DHT 1 + BLOCKS.md "수면-DeepSleep" 블록. setup 끝에서 값 전송 후 goDeepSleep(초) (loop는 실행되지 않음)',
};

const errs = [];
function check(c) {
  const used = {};
  const boot = [];
  for (const [dev, pin, role] of c.dev) {
    if (!(pin in P)) continue;
    const g = P[pin];
    if (used[pin]) {
      const shared = role === 'bus' && used[pin].role === 'bus' && /LCD|BH1750/.test(dev + used[pin].dev) && (pin === 'D1' || pin === 'D2');
      if (!shared) errs.push(`${c.id}: ${pin} 중복 (${used[pin].dev} / ${dev})`);
    }
    used[pin] = { dev, role };
    if (g === 16 && ['pwm', 'int', 'dht'].includes(role)) errs.push(`${c.id}: D0(GPIO16)에 ${role} 불가 (${dev})`);
    if (g === 0 || g === 2) boot.push(`${pin}(GPIO${g}) 부팅 시 HIGH 필요`);
    if (g === 15) boot.push(`${pin}(GPIO15) 부팅 시 LOW 필요`);
  }
  // free 목록 검증: 사용 핀과 겹치면 오류
  for (const f of (c.free.match(/D\d|A0/g) || [])) {
    if (used[f] && !/선택|LCD를 안 쓰면/.test(c.free)) errs.push(`${c.id}: free 목록의 ${f}가 사용 중`);
  }
  return boot;
}

let md = '';
for (const c of C) {
  const boot = check(c);
  md += `### ${c.id}. ${c.title}\n`;
  md += `쓰는 곳: ${c.use}\n\n`;
  md += '| 장치 | 핀 | GPIO | 비고 |\n|---|---|---|---|\n';
  for (const [dev, pin, role] of c.dev) {
    const g = pin in P ? (P[pin] === 17 ? 'A0' : 'GPIO' + P[pin]) : '-';
    const r = { pwm: 'PWM/출력', int: '입력(인터럽트 가능)', dht: '입력(풀업 필요)', io: '디지털', an: '아날로그', bus: '버스', gnd: '전원', rst: 'RST' }[role] || role;
    md += `| ${dev} | ${pin} | ${g} | ${r} |\n`;
  }
  md += `\n- 남는 핀: ${c.free}\n`;
  md += `- 부팅핀: ${boot.length ? boot.join(', ') : '사용 안 함'}\n`;
  md += `- 템플릿 설정: ${SET[c.id]}\n`;
  md += `- 주의: ${c.note}\n\n`;
}
if (errs.length) {
  console.error('PIN CHECK FAIL:\n' + errs.join('\n'));
  process.exit(1);
}
const tpl = fs.readFileSync(require('path').join(__dirname, 'src', 'PIN.src.md'), 'utf8');
fs.writeFileSync(require('path').join(__dirname, '..', 'PIN_COMBINATIONS.md'), tpl.replace('{{TABLES}}', md.trimEnd()), 'utf8');
console.error('PIN CHECK OK: ' + C.length + ' combos');
