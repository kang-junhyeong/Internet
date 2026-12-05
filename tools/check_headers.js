// 모든 .ino의 규격 준수 검사 (SKETCH_STANDARD.md §1~3)
// 사용: node tools/check_headers.js  → tools/header_check.tsv
const fs = require("fs"), path = require("path");
const ROOT = "C:/Users/USER/Internet/exam_usb";
const KEYS = ["코드명", "분류", "구현 기능", "핀 연결", "시리얼", "인터넷", "검증 상태"];
function walk(d, o) {
  for (const e of fs.readdirSync(d, { withFileTypes: true })) {
    const p = path.join(d, e.name);
    if (e.isDirectory()) { if (e.name !== "_build" && e.name !== "original_code") walk(p, o); }
    else if (e.name.endsWith(".ino")) o.push(p);
  }
  return o;
}
const rows = []; const cnt = {};
const bump = k => (cnt[k] = (cnt[k] || 0) + 1);
for (const f of walk(ROOT, []).sort()) {
  const t = fs.readFileSync(f, "utf8");
  const head = t.split("\n").slice(0, 80).join("\n");
  const rel = path.relative(ROOT, f).split(path.sep).join("/");
  const issues = [];
  const dir = path.basename(path.dirname(f)), base = path.basename(f, ".ino");
  if (dir !== base) issues.push("폴더명≠ino");
  if (!/^[A-Za-z0-9_]+$/.test(base)) issues.push("이름에 영문/숫자/_ 외 문자");
  for (const k of KEYS) if (!new RegExp("\\*\\s*" + k + "\\s*:").test(head)) issues.push("헤더 누락:" + k);
  if (!/\[시험 수정 구간/.test(t)) issues.push("수정구간 표시 없음");
  if (/하드웨어 동작 확인/.test(t) && !/(쓰지 않|아님|금지|않았|미확인|않음)/.test((t.match(/.*하드웨어 동작 확인.*/) || [""])[0])) issues.push("★'하드웨어 동작 확인' 표기");
  if (!/컴파일 성공/.test(head)) issues.push("검증상태에 컴파일 성공 없음");
  if (!/하드웨어 검증 필요/.test(head)) issues.push("'하드웨어 검증 필요' 없음");
  if (/(WiFi\.begin|PubSubClient|configTime)/.test(t) && !/인터넷\s*:\s*[^\n]*필요/.test(head)) issues.push("WiFi 사용인데 인터넷 필요 미표기");
  if (/analogWrite\s*\(/.test(t) && !/analogWriteRange/.test(t)) issues.push("analogWriteRange 없음");
  if (/attachInterrupt/.test(t) && !/(IRAM_ATTR|ICACHE_RAM_ATTR)/.test(t)) issues.push("ISR 속성 없음");
  if (/ssid\s*=\s*"(?!your_ssid)[^"]+"/i.test(t) || /password\s*=\s*"(?!your_password)[^"]+"/i.test(t)) issues.push("실제 SSID/비번 의심");
  issues.forEach(i => bump(i.replace(/:.*/, "")));
  rows.push([issues.length ? "ISSUE" : "OK", rel, issues.join("; ")].join("\t"));
}
fs.writeFileSync("C:/Users/USER/Internet/tools/header_check.tsv", rows.join("\n") + "\n");
const bad = rows.filter(r => r.startsWith("ISSUE"));
console.log("total", rows.length, "issue", bad.length);
console.log(cnt);
bad.slice(0, 40).forEach(r => console.log(r));
