// gen.js — 06_기능별_교체템플릿 스케치 생성기 (시험장에서는 필요 없음)
// 사용: node gen.js [--verified]
//   src/master_base.ino.txt(공통 뼈대) + src/comm/*.txt(통신 블록) → TPL_01~05
//   src/io_check.ino.txt + 뼈대의 블록 → TPL_06
//   뼈대 + 블록 스위치 + 미사용 블록 제거(strip) + 소수 수정 → TPL_D* 데모
//   컴파일 검증용 변형 → _build/variants/
// --verified: 헤더 검증 상태를 "컴파일 성공"으로 기록 (모든 컴파일 성공을 확인한 뒤에만 사용)
const fs = require('fs');
const path = require('path');

const ROOT = path.resolve(__dirname, '..');
const SRC = path.join(__dirname, 'src');
const VAR = path.join(__dirname, 'variants');
const VERIFIED = process.argv.includes('--verified');

const rd = (p) => fs.readFileSync(path.join(SRC, p), 'utf8').replace(/\r\n/g, '\n');
const base = rd('master_base.ino.txt');
const C = {};
for (const f of fs.readdirSync(path.join(SRC, 'comm'))) C[f.replace('.txt', '')] = rd('comm/' + f);

// ---------- 헤더 ----------
const COMMON_CLS = '[자체] 기능별 교체 템플릿 (수업 자료에 없는 보충 코드)\n' +
  'receiveFrame/processFrame/sendFrame/showLCD 등 함수 구조는 자체 제작 템플릿이며 교재 원본이 아님';
function hdr(o) {
  const ind = '\n *            ';
  const f = (k, v) => ` * ${k}: ${String(v).split('\n').join(ind)}\n`;
  const verify = VERIFIED
    ? `컴파일 성공 (esp8266 3.1.2${o.verifyNote ? ', ' + o.verifyNote : ''}) / 실제 하드웨어 검증 필요`
    : '컴파일 확인 중 / 실제 하드웨어 검증 필요';
  let s = '/*\n * ==================================================================\n';
  s += f('코드명   ', o.name);
  s += f('분류     ', o.cls || COMMON_CLS);
  s += f('구현 기능', o.func);
  s += f('장/주차  ', o.chap);
  s += f('출처     ', o.src);
  s += f('준비 부품', o.parts);
  s += f('라이브러리', o.libs);
  s += f('핀 연결  ', o.pins);
  s += f('시리얼   ', o.serial);
  if (o.addr) s += f('주소     ', o.addr);
  if (o.msg) s += f('메시지   ', o.msg);
  if (o.swap) s += f('교체 블록', o.swap);
  s += f('입력 예시', o.input);
  s += f('예상 출력', o.output);
  s += f('인터넷   ', '불필요 (WiFi/MQTT/NTP 사용 안 함)');
  s += f('수정할 곳', o.edit || '[시험 수정 구간] 검색 → ①기능 스위치(USE_) ②핀 ③프레임 문자 ④통신 ⑤명령 처리 표 ⑥응답/표시 처리');
  s += f('원본 대비', o.orig || '원본 코드 없음(자체 템플릿). 교재 변수명(sensorName, sensorValue, frameStr, rLedPin, myServo, dht, lcd, Serial2/Serial3, sendData) 재사용');
  s += f('검증 상태', verify);
  s += ' * ==================================================================\n */';
  return s;
}

const SRC_MASTER = '자체 설계 — 프레임 처리는 교재 실험 12-5·13-3(@CMD#VAL!, catchFrame/FrameAnalysis) 구조 확장,\n' +
  '장치 코드는 교재 4장(RGBLED_Display)·6장(DHT22/TMP36/가변저항)·7장(PWM/서보)·10장(LCD/BH1750) 원본 기반';
const LIBS_MASTER = '켠 블록만 필요: USE_DHT → DHT sensor library + Adafruit Unified Sensor / USE_LCD → LiquidCrystal I2C\n' +
  'Servo·Wire·SoftwareSerial은 코어 내장';
const PINS_DEV = '장치 기본값([시험 수정 구간: 핀·상수]): LED D4(온보드, 부논리) / RGB R=D7 G=D8 B=D3 / 서보 D7 / DHT22 D7\n' +
  '터치 D0 / TMP36·가변저항 A0 / I2C LCD·BH1750 SCL=D1 SDA=D2\n' +
  '(기본값끼리 겹치는 핀이 있음 → 켠 부품만 확인. 부팅 시 [핀]/[핀 경고] 출력. PIN_COMBINATIONS.md 참조)';
const IO_LOCAL = 'LED ON  /  @PWM#512!  /  @RGB#RED!  /  @SERVO#90!  /  GET POT  /  12+34  /  7/0  /  @LCD#Hello,World!  /  reset  /  HELP';

// ---------- 통신 블록 조립 ----------
function commBlock(label, core, smi) {
  return `// ----- [블록 시작: 통신-${label}] -----\n${core.trimEnd()}\n${smi.trimEnd()}\n// ----- [블록 끝: 통신-${label}] -----`;
}
const COMM = {
  serial: { edit: C.serial_edit, block: commBlock('Serial', C.serial_core, C.serial_smi) },
  uart: { edit: C.uart_edit, block: commBlock('UART', C.uart_core, C.fwd_smi) },
  bt: { edit: C.bt_edit, block: commBlock('BT', C.bt_core, C.fwd_smi) },
  loraA: { edit: C.lora_edit.replace('{{MY_ADDR}}', '116').replace('{{PEER_ADDR}}', '115'), block: commBlock('LoRa', C.lora_core, C.fwd_smi) },
  loraB: { edit: C.lora_edit.replace('{{MY_ADDR}}', '115').replace('{{PEER_ADDR}}', '116'), block: commBlock('LoRa', C.lora_core, C.fwd_smi) },
  multi: {
    edit: C.multi_edit,
    block: '// ----- [블록 시작: 통신-MultiChannel] -----\n' +
      '#if CH2_TYPE == 1\n// ---- 두 번째 채널 = UART (TPL_02와 같은 코드) ----\n' + C.uart_core.trimEnd() +
      '\n#elif CH2_TYPE == 2\n// ---- 두 번째 채널 = 블루투스 HC-06 (TPL_03과 같은 코드) ----\n' + C.bt_core.trimEnd() +
      '\n#elif CH2_TYPE == 3\n// ---- 두 번째 채널 = LoRa (TPL_04와 같은 코드) ----\n' + C.lora_core.trimEnd() +
      '\n#else\n#error "CH2_TYPE은 1, 2, 3 중 하나"\n#endif\n' + C.multi_smi.trimEnd() +
      '\n// ----- [블록 끝: 통신-MultiChannel] -----',
  },
};

// ---------- 도구 ----------
function setDefine(src, name, value) {
  const re = new RegExp('^(#define\\s+' + name + '\\s+)(\\S+)', 'm');
  if (!re.test(src)) throw new Error('define not found: ' + name);
  return src.replace(re, (m, a, b) => {
    // 정렬 유지: 값 길이 차이만큼 뒤 공백 조정은 생략 (주석 위치만 약간 달라짐)
    return a + value;
  });
}
function removeDefineLine(src, name) {
  const re = new RegExp('^#define\\s+' + name + '\\s.*\\n', 'm');
  if (!re.test(src)) throw new Error('define line not found: ' + name);
  return src.replace(re, '');
}
function useMap(src) {
  const m = {};
  const re = /^#define\s+(USE_\w+)\s+(\d+)/gm;
  let x;
  while ((x = re.exec(src))) m[x[1]] = parseInt(x[2], 10);
  return m;
}
// USE_ 스위치만으로 된 #if 조건을 미리 계산해서 꺼진 블록 삭제, 켜진 블록은 #if 줄만 삭제
function strip(src) {
  const uses = useMap(src);
  const lines = src.split('\n');
  const out = [];
  const st = [];
  const active = () => (st.length ? st[st.length - 1].active : true);
  const evaluable = (expr) => {
    const ids = expr.match(/[A-Za-z_]\w*/g) || [];
    return ids.length > 0 && ids.every((i) => i in uses);
  };
  const ev = (expr) => {
    const js = expr.replace(/[A-Za-z_]\w*/g, (i) => String(uses[i]));
    return Boolean(Function('return (' + js + ');')());
  };
  for (const line of lines) {
    const t = line.trim();
    let m;
    if ((m = t.match(/^#if\s+(.*)$/))) {
      const expr = m[1].replace(/\/\/.*$/, '').trim();
      const parent = active();
      if (evaluable(expr)) {
        const v = ev(expr);
        st.push({ ev: true, parent, taken: v, active: parent && v });
      } else {
        st.push({ ev: false, parent, active: parent });
        if (parent) out.push(line);
      }
      continue;
    }
    if ((m = t.match(/^#elif\s+(.*)$/))) {
      const top = st[st.length - 1];
      if (top.ev) {
        const v = ev(m[1].trim());
        top.active = top.parent && !top.taken && v;
        top.taken = top.taken || v;
      } else if (top.parent) out.push(line);
      continue;
    }
    if (/^#else\b/.test(t)) {
      const top = st[st.length - 1];
      if (top.ev) {
        top.active = top.parent && !top.taken;
        top.taken = true;
      } else if (top.parent) out.push(line);
      continue;
    }
    if (/^#endif\b/.test(t)) {
      const top = st.pop();
      if (!top.ev && top.parent) out.push(line);
      continue;
    }
    if (active()) out.push(line);
  }
  if (st.length) throw new Error('unbalanced #if');
  return out.join('\n');
}
function replaceOnce(src, find, rep) {
  const i = src.indexOf(find);
  if (i < 0) throw new Error('replace target not found: ' + find.slice(0, 80));
  if (src.indexOf(find, i + 1) >= 0) throw new Error('replace target not unique: ' + find.slice(0, 80));
  return src.slice(0, i) + rep + src.slice(i + find.length);
}
function writeSketch(dir, name, text) {
  const d = path.join(dir, name);
  fs.mkdirSync(d, { recursive: true });
  // 검수 수정 메모(2026-12-05): TOUCH_ON_RELEASE 주석 정정이 들어간 스케치에만 헤더 한 줄 추가
  if (text.includes('(이름과 달리 1이 "누를 때")')) text = text.replace(' * 검증 상태:', ' * 검수 수정: TOUCH_ON_RELEASE 주석 정정 — 1 = HIGH→LOW(하강) = 터치 순간(교재 5-2, IM120710023 터치=LOW). 동작 코드는 변경 없음\n * 검증 상태:');
  fs.writeFileSync(path.join(d, name + '.ino'), text.replace(/\n{3,}/g, '\n\n').replace(/\s+$/, '') + '\n', 'utf8');
}
function master(name, comm, header, ready) {
  let s = base;
  s = s.replace('{{HEADER}}', header);
  s = s.replace('{{COMM_EDIT}}', COMM[comm].edit.trimEnd());
  s = s.replace('{{COMM_BLOCK}}', COMM[comm].block);
  s = s.replace('{{SKETCH_NAME}}', name);
  s = s.replace('{{READY_LINE}}', ready);
  return s;
}

// ---------- 마스터 템플릿 정의 ----------
const MASTERS = [
  {
    name: 'TPL_01_Serial_Master', comm: 'serial', ready: 'Serial Ready',
    h: {
      func: '시리얼 모니터 한 줄(@CMD#VAL! 또는 평문) → processFrame 명령 표(LED/PWM/RGB/SERVO/GET/CALC/LCD/RESET) → sendFrame 회신 → showLCD 표시',
      chap: '12장 시리얼 통신(통신 블록) + 4·6·7·10장 장치 / 12주',
      parts: 'NodeMCU 1 (+ USE_ 스위치로 켠 부품만)',
      pins: '통신: USB 시리얼(추가 배선 없음)\n' + PINS_DEV,
      serial: '115200 bps, 줄 끝 "새 줄" 또는 "Both NL & CR" (trim으로 둘 다 동작)',
      input: IO_LOCAL,
      output: '> GET POT → [수신] GET POT / [명령] GET [값] POT / [LCD] POT: | 512 / @POT#512!\n' +
        '> 12+34 → 계산: 12 + 34 = 46 / @RES#46!     > 7/0 → @ERR#DIV0!     > LED ON → [LCD] LED | ON / @ACK#LED!',
      verifyNote: '기본값·전부켜기·최소·!CMD@VAL#·평문끔 변형',
    },
  },
  {
    name: 'TPL_02_UART_Master', comm: 'uart', ready: 'UART Ready',
    h: {
      func: '보드 간 UART(SoftwareSerial)로 받은 한 줄 → processFrame 명령 표 → 같은 UART로 회신 / 시리얼 모니터 입력은 상대 보드로 전달\n' +
        '같은 스케치를 두 보드에 올리면 서로 명령·응답 가능 (A에서 GET POT → B가 @POT#512! 회신 → A가 표시)',
      chap: '12장 시리얼 통신(UART) + 4·6·7·10장 장치 / 12주',
      parts: 'NodeMCU 2, 점퍼선 3 (TX↔RX 교차 2 + GND 1)',
      pins: '통신: 이 보드 D5(TX) → 상대 D6(RX), 이 보드 D6(RX) ← 상대 D5(TX), GND-GND (UART_BAUD 9600)\n' + PINS_DEV,
      serial: '시리얼 모니터 115200 bps, 줄 끝 "새 줄" / 보드 간 UART 9600 bps',
      input: '(보드 1 시리얼 모니터) GET POT  /  @LED#1!  /  12+34      LOCAL_TEST 1이면 ' + IO_LOCAL,
      output: '[보드1] > GET POT / [송신] GET POT / [수신] @POT#512! / [LCD] POT: | 512\n' +
        '[보드2] [수신] GET POT / [명령] GET [값] POT / [송신] @POT#512!',
      verifyNote: '기본값·전부켜기·최소 변형',
    },
  },
  {
    name: 'TPL_03_BT_Master', comm: 'bt', ready: 'BT Ready',
    h: {
      func: '블루투스 HC-06(교재 13장 Serial3)으로 받은 명령 → processFrame 명령 표 → 폰으로 회신 / 시리얼 모니터 입력은 폰으로 전달\n' +
        '폰 앱이 줄바꿈 없이 보내도 프레임 끝 문자 또는 300ms 무입력으로 한 줄 처리',
      chap: '13장 블루투스 + 4·6·7·10장 장치 / 12주 (과제 13주 형식 !CMD@VAL#는 프레임 3줄 변경)',
      parts: 'NodeMCU 1, HC-06 1, 스마트폰(블루투스 시리얼 터미널 앱) 또는 PC',
      pins: '통신: HC-06 VCC-3V3, GND-GND, TXD-D6(GPIO12), RXD-D7(GPIO13) (교재 그림 13.25, BT_BAUD 9600)\n' + PINS_DEV,
      serial: '시리얼 모니터 115200 bps, 줄 끝 "새 줄" / HC-06 9600 bps (교재 38400, 과제 13주 57600 → BT_BAUD)',
      input: '(폰) @LED#1!  @RGB#255000128!  @GET#TMP!  12+34  (과제 13주 형식 !LED@ON# 도 ACCEPT_ALT_FRAME으로 수신)',
      output: '(폰 화면) @ACK#LED!  /  @TMP#24.5!  /  @RES#46!     (시리얼 모니터) [수신] @LED#1! / [송신] @ACK#LED!',
      verifyNote: '기본값·전부켜기·최소 변형',
    },
  },
  {
    name: 'TPL_04_LoRa_Master_A', comm: 'loraA', ready: 'LoRa A 116',
    h: {
      func: '[A 게이트웨이 116] 시리얼 모니터 입력 → LoRa로 B(115)에 전송 / B가 보낸 응답(@TEMP#.., @RES#.., @TOUCH#..)은 processFrame 응답 표에서 LCD·시리얼 표시\n' +
        'B와 같은 뼈대 — 주소만 다름. A에도 장치를 켜면 B가 보낸 명령을 A가 실행 (양방향)',
      chap: '14장 LoRa / 13주 (LORA_PROTOCOL.md §1~§4 공통 블록)',
      parts: 'NodeMCU 1, RYLR896 1 (상대: TPL_04_LoRa_Master_B)',
      pins: '통신: RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)\n' + PINS_DEV,
      serial: '115200 bps, 줄 끝 "새 줄" (AT 직접 입력은 L01_01_ATTerminal 사용)',
      addr: '이 보드 116 / 상대 115 / NETWORKID 6 / 920.9MHz / PARAMETER=10,7,1,7',
      msg: 'A→B 평문 또는 @CMD#VAL!  /  B→A @CMD#VAL! (REPLY_FRAME 0이면 CMD=VAL)',
      input: 'GET POT  /  @LED#1!  /  12+34  /  @RGB#RED!  /  reset',
      output: '[A 모니터] > 12+34          [B 모니터] [수신] 12+34\n' +
        '           [송신] 12+34                 계산: 12 + 34 = 46\n' +
        '           [수신] @RES#46!              [송신] @RES#46!\n' +
        '           [LCD] Result: | 46',
      verifyNote: '기본값·전부켜기·최소·LOCAL_TEST 변형, B와 프로토콜 대조',
    },
  },
  {
    name: 'TPL_04_LoRa_Master_B', comm: 'loraB', ready: 'LoRa B 115',
    h: {
      func: '[B 엔드노드 115] LoRa로 받은 명령 → processFrame 명령 표(LED/PWM/RGB/SERVO/GET/CALC/LCD/RESET) → A(116)로 회신\n' +
        'USE_TOUCH/USE_AUTO를 켜면 B가 먼저 A로 값 전송(과제 14주 터치 카운트, 주기 보고)',
      chap: '14장 LoRa / 13주 (LORA_PROTOCOL.md §1~§4 공통 블록)',
      parts: 'NodeMCU 1, RYLR896 1 (+ 켠 부품) (상대: TPL_04_LoRa_Master_A)',
      pins: '통신: RYLR896 VDD-3V3(5V 금지), GND-GND, TXD-D6(GPIO12), RXD-D5(GPIO14)\n' + PINS_DEV,
      serial: '115200 bps, 줄 끝 "새 줄"',
      addr: '이 보드 115 / 상대 116 / NETWORKID 6 / 920.9MHz / PARAMETER=10,7,1,7',
      msg: 'A→B 평문 또는 @CMD#VAL!  /  B→A @CMD#VAL! (REPLY_FRAME 0이면 CMD=VAL)',
      input: '(A에서) GET POT  /  @LED#1!  /  12+34  /  7/0',
      output: '[B 모니터] [수신] GET POT / [LoRa] 보낸 주소 116, RSSI -40 dBm / [명령] GET [값] POT / [송신] @POT#512!\n' +
        '[A 모니터] [수신] @POT#512! / [LCD] POT: | 512',
      verifyNote: '기본값·전부켜기·최소 변형, A와 프로토콜 대조',
    },
  },
  {
    name: 'TPL_05_MultiChannel', comm: 'multi', ready: 'Multi Ready',
    h: {
      func: '시리얼 모니터 + 두 번째 채널(CH2_TYPE: 1 UART / 2 BT / 3 LoRa) 두 곳의 명령을 같은 processFrame으로 처리, 답은 명령이 온 쪽으로\n' +
        '시리얼에서 ">"로 시작하면 두 번째 채널(상대)로 전달 (예: >GET TEMP)',
      chap: '12·13·14장 통신 종합 + 4·6·7·10장 장치',
      parts: 'NodeMCU 1 + (CH2_TYPE에 따라) 상대 NodeMCU / HC-06 / RYLR896',
      pins: '통신: CH2_TYPE 1 → D5(TX)·D6(RX) 교차+GND / 2 → HC-06 TXD-D6, RXD-D7 / 3 → LoRa TXD-D6, RXD-D5\n' + PINS_DEV,
      serial: '115200 bps, 줄 끝 "새 줄" / UART 9600 / BT 9600 / LoRa 115200',
      addr: '(CH2_TYPE 3) 이 보드 116 / 상대 115 / NETWORKID 6',
      input: '(시리얼) LED ON → 이 보드에서 처리, 답은 시리얼   /   >GET POT → 상대에게 전달\n(상대에서 온) @GET#POT! → 이 보드에서 처리, 답은 상대에게',
      output: '> LED ON → [LCD] LED | ON / [응답] @ACK#LED!\n> >GET POT → [송신] GET POT → (상대 응답) [수신] @POT#300! / [LCD] POT: | 300',
      verifyNote: 'CH2_TYPE 1·2·3, 전부켜기·최소 변형',
    },
  },
];

const out = {};
for (const m of MASTERS) {
  const h = Object.assign({ name: m.name, src: SRC_MASTER, libs: LIBS_MASTER }, m.h);
  if (m.comm.startsWith('lora')) h.libs = LIBS_MASTER + '\nLoRa는 라이브러리 없음(SoftwareSerial + AT 명령)';
  out[m.name] = master(m.name, m.comm, hdr(h), m.ready);
  writeSketch(ROOT, m.name, out[m.name]);
}

// ---------- TPL_06 부품 점검 + 입력·타이밍 블록 ----------
function blockText(src, label) {
  const a = `// ----- [블록 시작: ${label}] -----`;
  const b = `// ----- [블록 끝: ${label}] -----`;
  const i = src.indexOf(a);
  const j = src.indexOf(b);
  if (i < 0 || j < 0) throw new Error('block not found: ' + label);
  return src.slice(i, j + b.length);
}
{
  let s = rd('io_check.ino.txt');
  s = s.replace(/\{\{BLOCK:([^}]+)\}\}/g, (m, label) => blockText(base, label));
  s = s.replace('{{HEADER}}', hdr({
    name: 'TPL_06_IO_Blocks_Check',
    func: '부품 점검 + 입력·타이밍 블록 모음: 켠 부품(USE_)의 값을 주기적으로 출력하고 이벤트(터치/PIR/HW 인터럽트/Ticker/Timer1)를 표시\n' +
      'BLOCKS.md의 입력·타이밍 블록(PIR 에지, HW 인터럽트 플래그, Ticker 플래그, Timer1 플래그, RC522 UID, DeepSleep)이 이 스케치에서 컴파일 검증됨',
    chap: '5장 디지털 입력 / 6장 아날로그 / 8장 HW 인터럽트 / 9장 Ticker·Timer1 / 10장 BH1750 / 11장 RC522 / 15장 수면',
    src: '자체 설계 — 교재 5-2(터치 에지), 8-4(attachInterrupt RISING), 9-1(Ticker attach), 9-3(timer1_enable/TIM_DIV16/5000000=1초),\n11-2(UID 문자열), 15장(ESP.deepSleep) 원본 기반',
    parts: 'NodeMCU 1 (+ 켠 부품만)',
    libs: 'USE_DHT → DHT sensor library / USE_RFID → MFRC522(GithubCommunity) / Ticker·SPI·Wire 코어 내장',
    pins: '기본값: 터치 D4 / PIR D4 / HW 인터럽트 D4 / DHT22 D7 / TMP36·가변저항 A0 / BH1750 SCL=D1 SDA=D2\n' +
      'RC522 SS=D8 SCK=D5 MOSI=D7 MISO=D6 RST=D0 (RST를 3V3에 직접 연결하면 RFID_RST_PIN 255 → D0 비움)\nDeepSleep 타이머 깨우기: D0↔RST (업로드 후 연결)',
    serial: '115200 bps, 줄 끝 "새 줄"',
    input: '(부품 동작) 터치·PIR·버튼 / 태그 대기 / 시리얼에 SLEEP 입력 시 DeepSleep (USE_SLEEP 1)',
    output: '[점검] POT=512  /  [터치] 횟수 3  /  [PIR] 움직임 시작  /  [인터럽트] 횟수 2  /  [Ticker] 1초  /  [RFID] UID=0A1B2C3D',
    edit: '[시험 수정 구간] 검색 → 기능 스위치(USE_), 핀, 주기',
    verifyNote: '기본값·전부켜기 변형',
  }));
  out.TPL_06_IO_Blocks_Check = s;
  writeSketch(ROOT, 'TPL_06_IO_Blocks_Check', s);
}

// ---------- 데모 (블록 교체로 만든 예) ----------
const DEMOS = require('./demos.js')({ master, hdr, setDefine, removeDefineLine, strip, replaceOnce, base, COMM });
for (const d of DEMOS) {
  out[d.name] = d.text;
  writeSketch(ROOT, d.name, d.text);
}

// ---------- 컴파일 검증 변형 ----------
fs.rmSync(VAR, { recursive: true, force: true });
const USE_ALL = ['USE_LED', 'USE_PWM', 'USE_RGB', 'USE_SERVO', 'USE_DHT', 'USE_TMP36', 'USE_POT', 'USE_LIGHT', 'USE_LCD', 'USE_CALC', 'USE_TOUCH', 'USE_AUTO'];
const allOn = (s) => USE_ALL.reduce((a, u) => setDefine(a, u, '1'), s);
const allOff = (s) => USE_ALL.reduce((a, u) => setDefine(a, u, '0'), s);
const variants = {};
for (const m of MASTERS) {
  variants[`V_${m.name}_allon`] = allOn(out[m.name]);
  variants[`V_${m.name}_min`] = allOff(out[m.name]);
}
variants.V_TPL_01_altframe = setDefine(setDefine(setDefine(out.TPL_01_Serial_Master, 'FRAME_START', "'!'"), 'FRAME_SEP', "'@'"), 'FRAME_END', "'#'");
variants.V_TPL_01_noplain = setDefine(setDefine(setDefine(out.TPL_01_Serial_Master, 'ACCEPT_PLAIN', '0'), 'REPLY_FRAME', '0'), 'ACCEPT_ALT_FRAME', '0');
variants.V_TPL_04A_localtest = setDefine(allOn(out.TPL_04_LoRa_Master_A), 'LOCAL_TEST', '1');
variants.V_TPL_05_ch2uart = setDefine(out.TPL_05_MultiChannel, 'CH2_TYPE', '1');
variants.V_TPL_05_ch2bt = setDefine(out.TPL_05_MultiChannel, 'CH2_TYPE', '2');
variants.V_TPL_05_ch2bt_allon = setDefine(allOn(out.TPL_05_MultiChannel), 'CH2_TYPE', '2');
variants.V_TPL_06_allon = ['USE_TOUCH', 'USE_PIR', 'USE_INT', 'USE_TICKER', 'USE_TIMER1', 'USE_DHT', 'USE_TMP36', 'USE_POT', 'USE_LIGHT', 'USE_RFID', 'USE_SLEEP']
  .reduce((a, u) => setDefine(a, u, '1'), out.TPL_06_IO_Blocks_Check);
variants.V_TPL_06_rfid_norst = setDefine(setDefine(out.TPL_06_IO_Blocks_Check, 'USE_RFID', '1'), 'RFID_RST_PIN', '255');
// README 4장 "문제 → 수정" 예시(과제 14주형)가 실제로 컴파일되는지 확인하는 판
{
  const sets = (s, o) => Object.entries(o).reduce((a, [k, v]) => setDefine(a, k, v), s);
  const off = { USE_LED: '0', USE_PWM: '0', USE_POT: '0', USE_CALC: '0' };
  variants.V_EX_task14_gateway = sets(out.TPL_04_LoRa_Master_A, Object.assign({}, off, {
    MY_ADDRESS: '1184', PEER_ADDRESS: '1183', USE_TOUCH: '1', TOUCH_PIN: 'D4' }));
  let e = sets(out.TPL_04_LoRa_Master_B, Object.assign({}, off, {
    MY_ADDRESS: '1183', PEER_ADDRESS: '1184', LOCAL_TEST: '1', USE_LCD: '1', USE_RGB: '1' }));
  e = replaceOnce(e, '  if (cmd == "TOUCH" || cmd == "NUM") { showLCD("Count:", val); return; }',
    '  if (cmd == "TOUCH" || cmd == "NUM") { showLCD("Count:", val); RGBLED_Display(val.toInt() % 4); return; }  // [예시 수정] 0꺼짐 1R 2G 3B');
  e = replaceOnce(e, '    if (REPLY_ACK) sendFrame("ACK", "RESET");\n    return;',
    '    if (REPLY_ACK) sendFrame("ACK", "RESET");\n    replyTo = TO_COMM;                      // [예시 추가] 게이트웨이에도 알림\n    sendFrame("RESET", "");                 // [예시 추가] → 게이트웨이 touchCount = 0\n    return;');
  variants.V_EX_task14_endnode = e;
}
// BLOCKS.md 추출용: 전부 켠 뒤 #if USE_ 줄을 걷어낸 판 (블록 안에 #if가 남지 않음)
variants.V_TPL_01_allon_stripped = strip(allOn(out.TPL_01_Serial_Master));
variants.V_TPL_06_allon_stripped = strip(variants.V_TPL_06_allon);
for (const [n, t] of Object.entries(variants)) writeSketch(VAR, n, t);

console.log('sketches:', Object.keys(out).join(' '));
console.log('variants:', Object.keys(variants).length);
