// exam_usb 아래 모든 .ino 헤더를 읽어 00_시험장_빠른참조/CODE_INDEX.md 생성
// 사용: node tools/gen_code_index.js
const fs = require("fs");
const path = require("path");
const ROOT = "C:/Users/USER/Internet/exam_usb";
const OUT = ROOT + "/00_시험장_빠른참조/CODE_INDEX.md";

// 컴파일 결과(tsv) 모으기: 경로 → OK/FAIL
const status = {};
const toolDir = "C:/Users/USER/Internet/tools";
for (const f of fs.readdirSync(toolDir)) {
  if (!/^compile_results_.*\.tsv$/.test(f)) continue;
  for (const line of fs.readFileSync(path.join(toolDir, f), "utf8").split("\n")) {
    const c = line.split("\t");
    if (c.length >= 2) status[c[1].replace(/^exam_usb\//, "")] = c[0];
  }
}

function walk(dir, out) {
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    const p = path.join(dir, e.name);
    if (e.isDirectory()) {
      if (e.name === "original_code" || e.name.startsWith("_text") || e.name === "_build") continue;
      walk(p, out);
    } else if (e.name.endsWith(".ino")) out.push(p);
  }
  return out;
}

function field(text, key) {
  // " * 구현 기능: ..." 형태 (다음 줄이 들여쓰기 연속이면 이어붙임)
  const lines = text.split("\n");
  for (let i = 0; i < lines.length && i < 80; i++) {
    const m = lines[i].match(new RegExp("^\\s*\\*\\s*" + key + "\\s*:\\s*(.*)$"));
    if (m) {
      let v = m[1].trim();
      for (let j = i + 1; j < lines.length; j++) {
        const n = lines[j].match(/^\s*\*\s{3,}(\S.*)$/);
        if (n && !/^\s*\*\s*[^\s:]{1,8}\s*:/.test(lines[j])) v += " " + n[1].trim(); else break;
      }
      return v;
    }
  }
  return "";
}
const clip = (s, n) => (s.length > n ? s.slice(0, n - 1) + "…" : s).replace(/\|/g, "/");

const files = walk(ROOT, []).sort();
const groups = {};
for (const f of files) {
  const rel = path.relative(ROOT, f).split(path.sep).join("/");
  const dirRel = rel.split("/").slice(0, -1).join("/");
  const top = rel.split("/")[0];
  const sub = rel.split("/").slice(0, -2).join("/");
  const t = fs.readFileSync(f, "utf8");
  const row = {
    name: path.basename(f, ".ino"),
    cls: (field(t, "분류").match(/\[(수업|자체|원문)\]/) || ["", "?"])[1],
    func: clip(field(t, "구현 기능"), 90),
    parts: clip(field(t, "준비 부품"), 40),
    net: /필요/.test(field(t, "인터넷")) && !/불필요/.test(field(t, "인터넷")) ? "필요" : "",
    comp: status[dirRel] || "-",
    sub,
  };
  (groups[top] = groups[top] || []).push(row);
}

let md = "# CODE_INDEX.md — 전체 스케치 목록 (자동 생성)\n\n";
md += "> `node tools/gen_code_index.js`로 생성 · 각 .ino 헤더의 분류/구현 기능/준비 부품/인터넷 필드 + 컴파일 결과(tools/compile_results_*.tsv)\n";
md += "> 분류: [수업]=강의·교재 원본 기반 · [자체]=자체 제작 · 인터넷 '필요' = 시험장 실행 불가 · 컴파일 OK = esp8266 3.1.2 nodemcuv2 (실제 하드웨어 검증은 안 됨)\n";
md += "> 검색: Ctrl+F로 기능 키워드(예: 계산기, LCD, RGB, DHT, 터치, 인터럽트, Ticker, NFC, 수면, ACK)\n\n";
let total = 0, ok = 0;
for (const top of Object.keys(groups).sort()) {
  md += `## ${top} (${groups[top].length})\n\n`;
  let cur = null;
  for (const r of groups[top]) {
    if (r.sub !== cur) {
      cur = r.sub;
      md += `\n**${cur}/**\n\n| 스케치 | 분류 | 구현 기능 | 부품 | 인터넷 | 컴파일 |\n|---|---|---|---|---|---|\n`;
    }
    md += `| ${r.name} | ${r.cls} | ${r.func} | ${r.parts} | ${r.net} | ${r.comp} |\n`;
    total++; if (r.comp === "OK") ok++;
  }
  md += "\n";
}
md = md.replace("(자동 생성)\n", `(자동 생성) — 총 ${total}개, 컴파일 OK ${ok}개\n`);
fs.writeFileSync(OUT, md);
console.log("written", OUT, "total", total, "ok", ok);
