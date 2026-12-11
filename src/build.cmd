@echo off
setlocal
if "%~1"=="" (echo Supply the path to onnxruntime-win-x64-1.22.0 & exit /b 1)
cl /nologo /LD /O2 /MT /EHsc /std:c++17 /DNOMINMAX /I"%~1\include" "%~dp0plugin.cpp" "%~dp0kissfft\kiss_fft.c" /link /OUT:"%~dp0..\FastDPDFNet.dll"
