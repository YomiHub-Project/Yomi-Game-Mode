# Nhiệm vụ PHÁT HÀNH 0.0.2 (Claude giao Antigravity `/swarm`, 28/11/2026)
Claude đã đẩy mã nguồn + Output lên `main` (commit `7bff9fe`). Proxy của Claude chặn tạo Release và sửa About → Antigravity làm bằng `gh` (đã đăng nhập trên máy).

1. Tạo Release **v0.0.2** trên `YomiHub-Project/Yomi-Game-Mode` (target `main`, tiêu đề `Yomi-Game Mod Launcher 0.0.2`, nội dung = `Output\RELEASE_NOTES_v0.0.2.md`, không draft, không prerelease), tải lên đúng 6 asset trong `Output\`:
   `YomiGameModLauncher-0.0.2-Setup.exe`, `YomiGameModLauncher-0.0.2.appxbundle`, `YomiHub-Project-Test.cer`,
   `YomiGameModLauncher-0.0.2-Portable-x64.zip`, `-x86.zip`, `-arm64.zip`.
   Lệnh mẫu: `gh release create v0.0.2 --repo YomiHub-Project/Yomi-Game-Mode --target main --title "Yomi-Game Mod Launcher 0.0.2" --notes-file Output\RELEASE_NOTES_v0.0.2.md <6 tệp>`
2. Áp dụng mục About cho 8 repo theo `docs/GITHUB_ABOUT_0.0.2.md` (`gh repo edit ... --description --homepage --add-topic ...`).
3. Kiểm tra: `gh release view v0.0.2 --json assets` đủ 6 asset, dung lượng khớp bảng SHA-256 trong README; `gh repo view <repo> --json description,homepageUrl,repositoryTopics` cho 8 repo.
4. Không sửa mã nguồn, không push. Ghi kết quả + đầu ra kiểm tra vào cuối `docs/HANDOFF_ANTIGRAVITY.md`, kết thúc bằng `ANTIGRAVITY RELEASE 0.0.2 DONE`; append 1 dòng PROGRESS.
