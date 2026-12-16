@echo off
cd /d "%~dp0"
set "MYSQL=C:\Program Files\MySQL\MySQL Server 26.10"
if not exist "%MYSQL%\include\mysql.h" set "MYSQL=C:\Program Files\MySQL\MySQL Server 8.0"
if not exist "%MYSQL%\include\mysql.h" goto nomysql

rem MySQL is 64-bit, so switch to the 64-bit compiler
if not "%VSCMD_ARG_TGT_ARCH%"=="x64" call "%VSINSTALLDIR%VC\Auxiliary\Build\vcvars64.bat"
cd /d "%~dp0"

cl /nologo /EHsc /std:c++17 /I"%MYSQL%\include" engine.cpp /Fe:engine.exe /link /LIBPATH:"%MYSQL%\lib" libmysql.lib
if errorlevel 1 goto failed
copy /y "%MYSQL%\lib\libmysql.dll" . >nul
echo BUILD OK
exit /b 0

:nomysql
echo MySQL headers not found. Install MySQL Server using the Complete option.
exit /b 1

:failed
echo BUILD FAILED
exit /b 1
