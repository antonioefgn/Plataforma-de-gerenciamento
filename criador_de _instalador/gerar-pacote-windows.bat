@echo off
setlocal
set "ROOT=%~dp0.."
set "BUILD=%ROOT%\build\windows-release"

cmake -S "%ROOT%" -B "%BUILD%" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
cmake --build "%BUILD%" --config Release --parallel
if errorlevel 1 exit /b 1
cpack --config "%BUILD%\CPackConfig.cmake" -B "%ROOT%\dist\windows"
if errorlevel 1 exit /b 1

echo Pacote criado em: %ROOT%\dist\windows
