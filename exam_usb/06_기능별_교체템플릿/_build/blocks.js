// blocks.js — BLOCKS.md 생성: src/BLOCKS.src.md의 자리표시자를 "컴파일된 스케치"에서 잘라 온 코드로 채움
//   {{B:스케치이름:블록이름}}  → 해당 스케치의 // ----- [블록 시작: 블록이름] ----- ~ [블록 끝] 구간
//   {{E:스케치이름:구간이름}}  → // ===== [시험 수정 구간: 구간이름] ===== ~ // ===== [수정 구간 끝] =====
//   스케치이름은 06 폴더의 TPL_* 또는 _build/variants/V_*
// 사용: node blocks.js   (gen.js 실행 + 컴파일 성공 후)
const fs = require('fs');
const path = require('path');
const ROOT = path.resolve(__dirname, '..');

function sketch(name) {
  const p1 = path.join(ROOT, name, name + '.ino');
  const p2 = path.join(__dirname, 'variants', name, name + '.ino');
  const p = fs.existsSync(p1) ? p1 : p2;
  return fs.readFileSync(p, 'utf8').replace(/\r\n/g, '\n');
}
function cut(src, a, b, what) {
  const i = src.indexOf(a);
  if (i < 0) throw new Error('not found: ' + what);
  const j = src.indexOf(b, i + a.length);
  if (j < 0) throw new Error('end not found: ' + what);
  return src.slice(i, j + b.length);
}
const used = [];
let md = fs.readFileSync(path.join(__dirname, 'src', 'BLOCKS.src.md'), 'utf8').replace(/\r\n/g, '\n');
md = md.replace(/\{\{([BE]):([^:}]+):([^}]+)\}\}/g, (m, kind, sk, label) => {
  const src = sketch(sk);
  let code;
  if (kind === 'B') code = cut(src, `// ----- [블록 시작: ${label}] -----`, `// ----- [블록 끝: ${label}] -----`, sk + ':' + label);
  else code = cut(src, `// ===== [시험 수정 구간: ${label}] =====`, '// ===== [수정 구간 끝] =====', sk + ':' + label);
  if (/^\s*#if\s+USE_/m.test(code)) throw new Error('USE_ #if left in block: ' + sk + ':' + label);
  // 블록이 들여쓰기된 채(processFrame 안) 잘리면 첫 줄 앞 공백을 보충
  const lineStart = src.lastIndexOf('\n', src.indexOf(code)) + 1;
  const indent = src.slice(lineStart, src.indexOf(code));
  used.push(`${sk} : ${label}`);
  return '```cpp\n' + indent + code + '\n```\n<sub>출처(컴파일된 파일): `' + sk + '`</sub>';
});
fs.writeFileSync(path.join(ROOT, 'BLOCKS.md'), md, 'utf8');
console.log('BLOCKS.md: ' + used.length + ' blocks');
