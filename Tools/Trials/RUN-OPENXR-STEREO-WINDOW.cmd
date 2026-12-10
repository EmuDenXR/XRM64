@echo off
setlocal
"C:\msys64\ucrt64\bin\python.exe" "%~dp0Diagnostics\openxr_stereo_window.py" %*
endlocal & exit /b %ERRORLEVEL%
