@echo off
echo Uploading firmware...
C:\Users\USER\.platformio\penv\Scripts\pio.exe run -t upload
if %errorlevel% neq 0 (
    echo Upload failed! Make sure serial monitor is closed.
    pause
    exit /b 1
)

echo.
echo Waiting for device to boot...
timeout /t 5 /nobreak >nul

echo.
echo Running tests...
python test_serial.py

pause
