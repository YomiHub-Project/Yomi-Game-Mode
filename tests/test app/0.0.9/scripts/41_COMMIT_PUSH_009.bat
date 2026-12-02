@echo off
rem 0.0.9: commit + push repo GitHub\Yomi-Game-Mode bang git tren may (credential da luu). Log: QA\commit_log_009.txt
set LOG=%~dp0commit_log_009.txt
set GIT=C:\Program Files\Git\cmd\git.exe
cd /d "D:\A.I Project\GitHub\Yomi-Game-Mode"
echo === %date% %time% > "%LOG%"
"%GIT%" -c core.safecrlf=false add -A >> "%LOG%" 2>&1
"%GIT%" status --short >> "%LOG%" 2>&1
"%GIT%" -c user.name="Claude" -c user.email="noreply@anthropic.com" commit -F "%~dp041_commit_msg_009.txt" >> "%LOG%" 2>&1
echo commit_exit=%errorlevel% >> "%LOG%"
"%GIT%" push origin HEAD:main >> "%LOG%" 2>&1
echo push_exit=%errorlevel% >> "%LOG%"
"%GIT%" log --oneline -2 >> "%LOG%" 2>&1
"%GIT%" status -sb >> "%LOG%" 2>&1
echo === DONE >> "%LOG%"
