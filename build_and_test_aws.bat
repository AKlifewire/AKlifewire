@echo off
echo ========================================
echo  AWS IoT Firmware Build and Test
echo ========================================

echo.
echo 🔧 Step 1: Building firmware with AWS IoT support...
pio run -e universal

if %ERRORLEVEL% neq 0 (
    echo ❌ Build failed!
    pause
    exit /b 1
)

echo ✅ Build successful!
echo.

echo 🔌 Step 2: Uploading firmware to device...
pio run -e universal -t upload

if %ERRORLEVEL% neq 0 (
    echo ❌ Upload failed!
    pause
    exit /b 1
)

echo ✅ Upload successful!
echo.

echo 📡 Step 3: Opening serial monitor...
echo Press Ctrl+C to exit serial monitor when ready to test
timeout /t 3 /nobreak >nul
pio device monitor

echo.
echo 🧪 Step 4: Ready for AWS IoT testing!
echo.
echo Next steps:
echo 1. Make sure device is connected to WiFi
echo 2. Run: python test_aws_provisioning.py [device_ip]
echo 3. Run: python test_mqtt_control.py
echo.
echo Device commands:
echo   aws     - Check AWS IoT status
echo   test    - Device self-test
echo   info    - Device information
echo.
pause