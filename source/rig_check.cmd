@echo off
setlocal
cd /d "%~dp0..\work"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /Ioptix\include /I"%CUDA_PATH%\include" ..\source\rig_check.cpp || exit /b 1
rig_check.exe
exit /b %errorlevel%
