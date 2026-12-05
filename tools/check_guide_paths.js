// SEARCH_GUIDE.txt 등 문서에 적힌 "04\03_계산기\L03_02" 형태 경로가 실제로 있는지 검사
// 사용: node tools/check_guide_paths.js [문서경로]
const fs = require("fs");
const R = "C:/Users/USER/Internet/exam_usb/";
const map = { "02": "02_교재_강의_기본실습", "03": "03_실제수업_과제", "04": "04_LoRa_집중대비", "05": "05_기타_복합응용", "06": "06_기능별_교체템플릿", "07": "07_모의실기시험" };
const file = process.argv[2] || R + "00_시험장_빠른참조/SEARCH_GUIDE.txt";
const t = fs.readFileSync(file, "utf8");
const re = /\b(0[2-7])\\(\S+)/g;
let m; const bad = new Set(); let n = 0;
while ((m = re.exec(t))) {
  n++;
  const parts = m[2].split("\\");
  let dir = R + map[m[1]]; let ok = true;
  for (const p of parts) {
    if (p.includes("?") || p.includes("...")) break;
    if (!fs.existsSync(dir) || !fs.statSync(dir).isDirectory()) { ok = false; break; }
    const ents = fs.readdirSync(dir);
    const hit = ents.find(e => e === p) || ents.find(e => e.startsWith(p));
    if (!hit) { ok = false; break; }
    dir = dir + "/" + hit;
  }
  if (!ok) bad.add(m[0]);
}
console.log("checked", n, "bad", bad.size);
for (const b of bad) console.log("  ", b);
