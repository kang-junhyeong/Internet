// 사용: node tools/mark.js CH04 CH05 ...  → WORK_PLAN.md Stage 2 체크박스 [x] 처리
const fs=require("fs");let s=fs.readFileSync("WORK_PLAN.md","utf8");
for(const id of process.argv.slice(2)){ s=s.split("[ ] "+id+" ").join("[x] "+id+" "); }
fs.writeFileSync("WORK_PLAN.md",s);
