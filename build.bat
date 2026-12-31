@echo off
rem Builds NoRubberbanding.asi and runs the tests. Needs Visual Studio 2022 (or its Build Tools) with the C++ tools.
rem   build.bat        plugin and tests
rem   build.bat mod    plugin only
setlocal
cd /d "%~dp0"
if not defined VCToolsInstallDir (
  for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
if not exist obj mkdir obj
if not exist obj\test\plugins mkdir obj\test\plugins
set F=/nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /Isdk /Isrc
rc /nologo /fo obj\plugin.res src\plugin.rc || exit /b 1
cl %F% /LD src\plugin.cpp obj\plugin.res /Foobj\ /Fe:NoRubberbanding.asi /link /NOLOGO /IMPLIB:obj\plugin.lib user32.lib gdi32.lib || exit /b 1
if "%1"=="mod" exit /b 0
cl %F% /LD test\fake_input.cpp /Foobj\ /Fe:obj\test\xinput1_4.dll /link /NOLOGO /IMPLIB:obj\input.lib user32.lib || exit /b 1
cl %F% /LD test\fake_vicehook.cpp /Foobj\ /Fe:obj\test\ViceHook.dll /link /NOLOGO /IMPLIB:obj\vicehook.lib || exit /b 1
cl %F% test\test.cpp /Foobj\ /Fe:obj\test\test.exe /link /NOLOGO user32.lib gdi32.lib || exit /b 1
rc /nologo /fo obj\fonts.res src\shared_menu.rc || exit /b 1
cl %F% /LD test\menu_mod.cpp obj\fonts.res /Foobj\ /Fe:obj\test\plugins\Sample.asi /link /NOLOGO /IMPLIB:obj\s1.lib user32.lib gdi32.lib || exit /b 1
cl %F% /DID=\"z-newer\" /DTITLES="{L\"Newer mod\",L\"Mod mais novo\"}" /DNEWER /DSHARED_MENU_RENDERER=4 /LD test\menu_mod.cpp obj\fonts.res /Foobj\ /Fe:obj\test\plugins\Newer.asi /link /NOLOGO /IMPLIB:obj\s2.lib user32.lib gdi32.lib || exit /b 1
cl %F% /DID=\"b-broken\" /DTITLES="{L\"Broken mod\",L\"Mod quebrado\"}" /DBROKEN /LD test\menu_mod.cpp /Foobj\ /Fe:obj\test\plugins\Broken.asi /link /NOLOGO /IMPLIB:obj\s3.lib user32.lib gdi32.lib || exit /b 1
cl %F% test\shared.cpp /Foobj\ /Fe:obj\test\shared.exe /link /NOLOGO user32.lib gdi32.lib || exit /b 1
copy /y NoRubberbanding.asi obj\test\plugins\ >nul
obj\test\shared.exe || exit /b 1
obj\test\test.exe
