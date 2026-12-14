@echo off
setlocal
cd /d "%~dp0"
if not exist ..\work mkdir ..\work
if not exist ..\work\optix\include\optix.h git clone --depth 1 --branch v8.1.0 https://github.com/NVIDIA/optix-dev.git ..\work\optix || exit /b 1
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cd ..\work
if "%1"=="fast" goto compile
for %%A in (kun env whale eye iris whEye side peng) do ffmpeg -v error -y -i ..\source\%%A.png -pix_fmt rgba -f rawvideo %%A.bin || exit /b 1
:compile
nvcc -ptx -arch=compute_89 -Ioptix\include --use_fast_math -std=c++17 ..\source\light.cu -o light.ptx || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /Ioptix\include /I"%CUDA_PATH%\include" ..\source\film.cpp /link /LIBPATH:"%CUDA_PATH%\lib\x64" cudart.lib cuda.lib advapi32.lib
