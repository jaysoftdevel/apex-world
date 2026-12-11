@echo off
setlocal DisableDelayedExpansion
call "%~dp0..\tools\launch-python.bat" "%~dp0..\tools\component.py" apex-world clean %*
exit /b %errorlevel%
