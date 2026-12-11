@echo off
setlocal DisableDelayedExpansion
call "%~dp0..\tools\launch-python.bat" "%~dp0..\tools\git_publish.py" apex-world %*
exit /b %errorlevel%
