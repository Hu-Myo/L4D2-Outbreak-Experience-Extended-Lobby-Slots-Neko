@echo off
setlocal
set "GAME=%~1"
cd /d "%~dp0.."
if not exist build mkdir build
set "CXX=/nologo /utf-8 /std:c++17 /EHsc /W4 /WX /permissive- /MT /O2"
cl %CXX% /Fo:build\ /Fe:build\verify_extended_lobby.exe tests\verify_extended_lobby.cpp
if errorlevel 1 exit /b %errorlevel%
build\verify_extended_lobby.exe
if errorlevel 1 exit /b %errorlevel%
cl %CXX% /Fo:build\ /Fe:build\verify_lobby_avatars.exe tests\verify_lobby_avatars.cpp
if errorlevel 1 exit /b %errorlevel%
build\verify_lobby_avatars.exe
if errorlevel 1 exit /b %errorlevel%
cl %CXX% /Fo:build\ /Fe:build\verify_lobby_integration.exe tests\verify_lobby_integration.cpp extended_lobby.cpp
if errorlevel 1 exit /b %errorlevel%
if "%GAME%"=="" (
  build\verify_lobby_integration.exe
  exit /b
)
build\verify_lobby_integration.exe "%GAME%\bin\vstdlib.dll"
if errorlevel 1 exit /b %errorlevel%
cl %CXX% /Fo:build\ /Fe:build\verify_lobby_matchmaking_independence.exe tests\verify_lobby_matchmaking_independence.cpp native_lobby.cpp /link /MACHINE:X86
if errorlevel 1 exit /b %errorlevel%
build\verify_lobby_matchmaking_independence.exe "%GAME%" stock
if errorlevel 1 exit /b %errorlevel%
build\verify_lobby_matchmaking_independence.exe "%GAME%" occupied
exit /b %errorlevel%
