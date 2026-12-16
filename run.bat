@echo off
cd /d "%~dp0"
set "MYSQL=C:\Program Files\MySQL\MySQL Server 26.10"
if not exist "%MYSQL%\bin" set "MYSQL=C:\Program Files\MySQL\MySQL Server 8.0"
set "PATH=%PATH%;%MYSQL%\bin"
set DB_USER=root
set /p DB_PASS=Enter your MySQL root password: 
node server.js
