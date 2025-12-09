import serial
import time

PORT = 'COM3'
BAUD = 115200

def send_command(ser, cmd, wait=1.0):
    print(f"\n>>> {cmd}")
    ser.write(f"{cmd}\n".encode())
    time.sleep(wait)
    responses = []
    while ser.in_waiting:
        line = ser.readline().decode('utf-8', errors='ignore').strip()
        if line:
            responses.append(line)
    for r in responses:
        print(f"    {r}")
    return responses

try:
    print("=== ESP32 Serial Test ===\n")
    ser = serial.Serial(PORT, BAUD, timeout=1)
    time.sleep(3)
    
    # Clear buffer
    while ser.in_waiting:
        ser.readline()
    
    send_command(ser, "ping")
    send_command(ser, "model KC868-A4", wait=2)
    
    print("\n[Device restarting - waiting 8 seconds...]")
    ser.close()
    time.sleep(8)
    
    ser = serial.Serial(PORT, BAUD, timeout=1)
    time.sleep(2)
    
    # Clear boot messages
    while ser.in_waiting:
        ser.readline()
    
    print("\n[Testing configured device]\n")
    send_command(ser, "test", wait=1.5)
    send_command(ser, "info")
    send_command(ser, "relay 1 on")
    send_command(ser, "status")
    send_command(ser, "relay 1 off")
    send_command(ser, "relay all on")
    send_command(ser, "status")
    send_command(ser, "relay all off")
    send_command(ser, "status")
    
    print("\n[OK] All tests completed")
    ser.close()
    
except Exception as e:
    print(f"\n[ERROR] {e}")
