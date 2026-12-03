#!/usr/bin/env python3
"""0.1.0 (Claude): rewrite the README "Tải về / Downloads" table from Output/SHA256SUMS_v<ver>.txt (links to the GitHub Release).
README keeps only the newest release (A.I Brain rule 11). Usage: gen_readme_downloads.py <ver> <date dd/mm/yyyy>
"""
import re, sys
ver, date = sys.argv[1], sys.argv[2]
rows = []
for line in open(f'Output/SHA256SUMS_v{ver}.txt', encoding='utf-8'):
    line = line.strip()
    if not line:
        continue
    h, name = line.split(None, 1)
    name = name.lstrip('*')
    rows.append(f'| [{name}](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v{ver}/{name}) | `{h}` |')
r = open('README.md', encoding='utf-8').read()
r = re.sub(r'> \*\*Bản mới nhất: \[v[0-9.]+\]\([^)]*\)\*\* \([^)]*\)', f'> **Bản mới nhất: [v{ver}](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v{ver})** ({date})', r)
r = re.sub(r'Latest release: v[0-9.]+\.', f'Latest release: v{ver}.', r)
r = re.sub(r'Releases → v[0-9.]+\]\(https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v[0-9.]+\)', f'Releases → v{ver}](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v{ver})', r)
r = re.sub(r'SHA256SUMS_v[0-9.]+\.txt', f'SHA256SUMS_v{ver}.txt', r)
r = re.sub(r'All files are on the v[0-9.]+ release page', f'All files are on the v{ver} release page', r)
r = re.sub(r'(\| Tệp / Asset \| SHA-256 \|\n\|[-| ]+\|\n)(?:\|.*\|\n)+', lambda m: m.group(1) + '\n'.join(rows) + '\n', r, count=1)
r = re.sub(r'Output/RELEASE_NOTES_v[0-9.]+\.md', f'Output/RELEASE_NOTES_v{ver}.md', r)
open('README.md', 'w', encoding='utf-8', newline='\n').write(r)
print(len(rows), 'rows')
