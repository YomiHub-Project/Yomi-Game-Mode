@echo off
rem Cai dat chung chi ky ma Yomi-Project.cer vao Root, TrustedPublisher va TrustedPeople (UAC).
net session >nul 2>&1 || (powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs" & exit /b)
cd /d "%~dp0..\Output"
set LOG=%~dp0cert_install_log.txt
echo === %date% %time% > "%LOG%"
echo [Root] >> "%LOG%"
certutil -addstore -f Root "Yomi-Project.cer" >>"%LOG%" 2>&1
echo [TrustedPublisher] >> "%LOG%"
certutil -addstore -f TrustedPublisher "Yomi-Project.cer" >>"%LOG%" 2>&1
echo [TrustedPeople] >> "%LOG%"
certutil -addstore -f TrustedPeople "Yomi-Project.cer" >>"%LOG%" 2>&1
echo === DONE >> "%LOG%"
