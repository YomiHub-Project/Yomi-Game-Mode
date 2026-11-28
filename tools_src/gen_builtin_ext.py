#!/usr/bin/env python3
# Regenerates src/builtin_ext.inc from extensions/*.json (run from repo root).
import json
order = ["gi", "hi3", "hsr", "wuwa", "zzz", "ef", "tof", "ba", "pgr", "ag", "sds"]
out = [json.dumps(json.load(open(f"extensions/{i}.json", encoding="utf-8")), ensure_ascii=False, separators=(",", ":")) for i in order]
cpp = "// AUTO-GENERATED from extensions/*.json (tools_src/gen_builtin_ext.py). Official built-in extensions, installed on first run.\nstatic const char* const kBuiltinExtensions[] = {\n"
for s in out:
    cpp += '    u8"' + s.replace("\\", "\\\\").replace('"', '\\"') + '",\n'
cpp += "};\n"
open("src/builtin_ext.inc", "w", encoding="utf-8").write(cpp)
print("ok", len(out))
