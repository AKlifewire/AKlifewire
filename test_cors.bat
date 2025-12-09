@echo off
echo ========================================
echo Testing KC868 Device CORS Configuration
echo Device IP: 172.20.10.2
echo ========================================
echo.

echo 1. Testing OPTIONS Preflight Request...
echo ----------------------------------------
curl -i -X OPTIONS http://172.20.10.2/info -H "Origin: https://main.d1zo9u5k1c8r2q.amplifyapp.com"
echo.
echo.

echo 2. Testing GET /info...
echo ----------------------------------------
curl -i http://172.20.10.2/info
echo.
echo.

echo 3. Testing GET /status...
echo ----------------------------------------
curl -i http://172.20.10.2/status
echo.
echo.

echo 4. Testing Relay Control (Turn ON)...
echo ----------------------------------------
curl -i http://172.20.10.2/relay?i=0^&v=1
echo.
echo.

echo 5. Testing Relay Control (Turn OFF)...
echo ----------------------------------------
curl -i http://172.20.10.2/relay?i=0^&v=0
echo.
echo.

echo ========================================
echo Test Complete!
echo ========================================
echo.
echo Check for these headers in responses:
echo   - Access-Control-Allow-Origin: *
echo   - Access-Control-Allow-Methods: GET, POST, OPTIONS
echo   - Access-Control-Allow-Headers: Content-Type
echo.
pause
