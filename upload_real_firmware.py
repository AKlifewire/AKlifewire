#!/usr/bin/env python3
"""
Upload real built firmware to backend
"""

import json
import subprocess
from datetime import datetime

# Configuration
FIRMWARE_VERSION = "1.5.0"
DEVICE_TYPE = "SmartHomeHub"
CHECKSUM = "a2402eadd861ed2070c65303a086218f2c8e68d1b585f9eca5364423c709fe0b"

def upload_firmware_metadata():
    """Upload real firmware metadata to DynamoDB"""
    
    metadata = {
        "device_type": {"S": DEVICE_TYPE},
        "version": {"S": FIRMWARE_VERSION},
        "checksum": {"S": CHECKSUM},
        "s3_url": {"S": f"s3://esp32-firmware-ota-1754784838.95337/firmware/{DEVICE_TYPE}/v{FIRMWARE_VERSION}/firmware.bin"},
        "created_at": {"S": datetime.now().isoformat() + "Z"},
        "build_info": {
            "M": {
                "commit": {"S": "real-build"},
                "branch": {"S": "main"},
                "real_build": {"BOOL": True},
                "size_bytes": {"N": "899277"}
            }
        },
        "release_notes": {"S": f"Real ESP32 firmware build v{FIRMWARE_VERSION} - Full SmartHomeHub functionality"}
    }
    
    cmd = [
        "aws", "dynamodb", "put-item",
        "--table-name", "firmware-metadata",
        "--item", json.dumps(metadata),
        "--region", "us-east-1"
    ]
    
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
        if result.returncode == 0:
            print("Real firmware metadata uploaded to DynamoDB!")
            return True
        else:
            print(f"Upload failed: {result.stderr}")
            return False
    except Exception as e:
        print(f"Error: {e}")
        return False

def send_ota_notification():
    """Send OTA notification to ESP32 device"""
    
    # Create notification payload
    notification = {
        "device_id": "hub-346570",
        "firmware_version": FIRMWARE_VERSION,
        "device_type": DEVICE_TYPE,
        "update_available": True,
        "checksum": CHECKSUM,
        "timestamp": datetime.now().isoformat() + "Z"
    }
    
    # Convert to JSON string and encode to base64
    import base64
    payload_json = json.dumps(notification)
    payload_b64 = base64.b64encode(payload_json.encode()).decode()
    
    cmd = [
        "aws", "iot-data", "publish",
        "--topic", "devices/hub-346570/ota-notification",
        "--payload", payload_b64,
        "--region", "us-east-1"
    ]
    
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
        if result.returncode == 0:
            print("OTA notification sent to device hub-346570!")
            return True
        else:
            print(f"Notification failed: {result.stderr}")
            return False
    except Exception as e:
        print(f"Notification error: {e}")
        return False

def main():
    print("ESP32 Real Firmware Upload")
    print("=" * 40)
    print(f"Firmware Version: {FIRMWARE_VERSION}")
    print(f"Device Type: {DEVICE_TYPE}")
    print(f"Checksum: {CHECKSUM}")
    print(f"Size: 899,277 bytes")
    print()
    
    # Upload metadata
    if upload_firmware_metadata():
        print("Metadata upload successful!")
        
        # Send notification
        if send_ota_notification():
            print("OTA notification sent!")
            print("\nSUCCESS: ESP32 device hub-346570 can now update to v1.5.0")
        else:
            print("Notification failed, but metadata is uploaded")
    else:
        print("Upload failed!")

if __name__ == "__main__":
    main()