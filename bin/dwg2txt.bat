@echo off
rem dwg2txt - Convert a DWG file to text with dwg2text.exe
setlocal DisableDelayedExpansion
if "%~2"=="" goto usage
if not "%~3"=="" goto usage
if not exist "%~1" goto noinput
if not exist "%~dp0dwg2text.exe" goto notool

"%~dp0dwg2text.exe" "%~1" > "%~2" 2>&1 || goto failed
>&2 echo Successfully converted: "%~2"
exit /b 0

:failed
>&2 echo Warning: dwg2text failed, creating empty output file
echo.> "%~2"
exit /b 1

:usage
>&2 echo Usage: %~nx0 ^<input.dwg^> ^<output.txt^>
exit /b 1

:noinput
>&2 echo Error: Input file does not exist: "%~1"
exit /b 1

:notool
>&2 echo Error: dwg2text utility not found
exit /b 1
