#!/usr/bin/env python3
# 0.0.5 (Claude): docs/EXTENSION_GUIDE.md -> docs/EXTENSION_GUIDE.html (offline copy shipped next to the exe; sheet line 15
# "đặt file hướng dẫn trên GitHub và lưu vào cả trong ứng dụng"). Self-contained, no external resources. Run from repo root.
import markdown, re
md = open("docs/EXTENSION_GUIDE.md", encoding="utf-8").read()
body = markdown.markdown(md, extensions=["tables", "fenced_code", "toc"])
css = """body{font-family:'Segoe UI',Tahoma,sans-serif;max-width:980px;margin:24px auto;padding:0 20px;line-height:1.55;color:#1d2330;background:#fafbfd}
@media (prefers-color-scheme:dark){body{background:#14161b;color:#e5e8ef}code,pre{background:#22262f!important}th,td{border-color:#353a46!important}a{color:#8ab4ff}}
h1{font-size:1.7em;border-bottom:2px solid #4f7cf0;padding-bottom:6px}h2{margin-top:1.6em;border-bottom:1px solid #d5dae4;padding-bottom:4px}
table{border-collapse:collapse;width:100%;font-size:.92em}th,td{border:1px solid #d5dae4;padding:6px 8px;vertical-align:top;text-align:left}
code{background:#eef1f7;padding:1px 5px;border-radius:6px}pre{background:#eef1f7;padding:12px;border-radius:10px;overflow:auto}pre code{background:none;padding:0}
blockquote{border-left:4px solid #4f7cf0;margin:0;padding:4px 14px;opacity:.9}"""
html = f"""<!DOCTYPE html><html lang="vi"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Hướng dẫn tạo Extension — Yomi-Game Mod Launcher</title><style>{css}</style></head><body>
{body}
<hr><p><small>Bản trực tuyến: <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode/blob/main/docs/EXTENSION_GUIDE.md">GitHub</a> ·
Kho extension: <a href="https://yomihub-project.github.io/Yomi-Website/game-mod/">Yomi-Website / game-mod</a></small></p></body></html>
"""
open("docs/EXTENSION_GUIDE.html", "w", encoding="utf-8").write(html)
print("ok", len(html))
