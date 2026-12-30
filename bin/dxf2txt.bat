@echo off
rem dxf2txt - Convert a DXF file to text with dxf2txt.py (needs Python 3 and ezdxf)
setlocal DisableDelayedExpansion
rem Found through PATH by a quoted name, only a subroutine sees the directory
call :setdir
if "%~2"=="" goto usage
if not "%~3"=="" goto usage
if not exist "%~1" goto noinput

set "PYTHON="
call :find python
if not defined PYTHON call :find py -3
if not defined PYTHON call :find python3
if not defined PYTHON goto nopython
call %PYTHON% -c "import ezdxf" >nul 2>&1
if %ERRORLEVEL% neq 0 goto noezdxf

rem "call" expands its line a second time and doubles carets, so pass the names
rem in variables that only the second expansion reads
set "DXF_SCRIPT=%SCRIPT_DIR%dxf2txt.py"
set "DXF_INPUT=%~1"
set "DXF_OUTPUT=%~2"
call %PYTHON% "%%DXF_SCRIPT%%" "%%DXF_INPUT%%" "%%DXF_OUTPUT%%"
if %ERRORLEVEL% neq 0 exit /b 1
>&2 echo Successfully converted: "%~2"
exit /b 0

:find
call %* -c "" >nul 2>&1
if %ERRORLEVEL% equ 0 set "PYTHON=%*"
exit /b 0

:setdir
set "SCRIPT_DIR=%~dp0"
exit /b 0

:usage
>&2 echo Usage: %~nx0 ^<input.dxf^> ^<output.txt^>
exit /b 1

:noinput
>&2 echo Error: Input file does not exist: "%~1"
exit /b 1

:nopython
>&2 echo Error: Python not found. Please install Python 3.
exit /b 1

:noezdxf
>&2 echo Error: ezdxf package not found. Please install it: pip install ezdxf
exit /b 1
