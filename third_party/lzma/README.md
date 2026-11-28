# LZMA SDK (7-Zip C decoder subset)

Source: https://github.com/ip7z/7zip (`C/` folder), 7-Zip 26.06 (2026-11-06), author Igor Pavlov.
License: **public domain** (every file header says "Igor Pavlov : Public domain"; see LZMA SDK `DOC/lzma.txt`).
Only the 7z archive *decoder* files are included (LZMA, LZMA2, PPMd, BCJ, BCJ2, ARM/ARM64/IA64 filters, Delta, CRC).
Used by `src/archive.cpp` to import `.7z` mods. No modifications.
