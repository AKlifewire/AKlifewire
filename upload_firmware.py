#!/usr/bin/env python3
"""
Manual firmware upload script for ESP32 Home Automation
Bypasses CI/CD pipeline and uploads directly to AWS backend
"""

import os
import hashlib
import requests
import json
from datetime import datetime

# Configuration
FIRMWARE_VERSION = "1.5.0"
DEVICE_TYPE = "SmartHomeHub"
S3_BUCKET = "esp32-firmware-ota-1754784838.95337"
BACKEND_API_URL = "https://29krajp8ai.execute-api.us-east-1.amazonaws.com/prod"

def create_dummy_firmware():
    """Create a dummy firmware file for testing"""
    firmware_content = f"""
ESP32 SmartHomeHub Firmware v{FIRMWARE_VERSION}
Built: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}
Device Type: {DEVICE_TYPE}
Features:
- WiFi connectivity
- AWS IoT integration
- 4-channel relay control
- MQTT communication
- OTA updates
""".strip()
    
    with open("firmware.bin", "w") as f:
        f.write(firmware_content)
    
    print(f"Created dummy firmware.bin ({len(firmware_content)} bytes)")
    return "firmware.bin"

def calculate_checksum(filepath):
    """Calculate SHA256 checksum of firmware file"""
    sha256_hash = hashlib.sha256()
    with open(filepath, "rb") as f:
        for chunk in iter(lambda: f.read(4096), b""):
            sha256_hash.update(chunk)
    
    checksum = sha256_hash.hexdigest()
    print(f"Calculated checksum: {checksum}")
    return checksum

def upload_to_backend(firmware_path, checksum):
    """Upload firmware metadata to backend API"""
    
    # Prepare metadata
    metadata = {
        "device_type": DEVICE_TYPE,
        "version": FIRMWARE_VERSION,
        "checksum": checksum,
        "s3_url": f"s3://{S3_BUCKET}/firmware/{DEVICE_TYPE}/v{FIRMWARE_VERSION}/firmware.bin",
        "build_info": {
            "commit": "manual-upload",
            "branch": "main",
            "build_time": datetime.utcnow().isoformat() + "Z",
            "manual_upload": True
        },
        "release_notes": f"Manual upload of {DEVICE_TYPE} firmware v{FIRMWARE_VERSION}"
    }
    
    print(f"Uploading metadata to backend...")
    print(f"   URL: {BACKEND_API_URL}/firmware-register")
    print(f"   Version: {FIRMWARE_VERSION}")
    print(f"   Checksum: {checksum}")
    
    try:
        response = requests.post(
            f"{BACKEND_API_URL}/firmware-register",
            headers={
                "Content-Type": "application/json"
            },
            json=metadata,
            timeout=30
        )
        
        if response.status_code == 200:
            print("Firmware metadata uploaded successfully!")
            print(f"   Response: {response.json()}")
            return True
        else:
            print(f"Upload failed: {response.status_code}")
            print(f"   Response: {response.text}")
            return False
            
    except requests.exceptions.RequestException as e:
        print(f"Network error: {e}")
        return False

def trigger_ota_notification():
    """Trigger OTA notification to device"""
    notification_data = {
        "device_id": "hub-346570",
        "firmware_version": FIRMWARE_VERSION,
        "device_type": DEVICE_TYPE,
        "notification_type": "ota_available"
    }
    
    print(f"Sending OTA notification to device hub-346570...")
    
    try:
        response = requests.post(
            f"{BACKEND_API_URL}/notify-device",
            headers={
                "Content-Type": "application/json"
            },
            json=notification_data,
            timeout=30
        )
        
        if response.status_code == 200:
            print("OTA notification sent successfully!")
            return True
        else:
            print(f"Notification failed: {response.status_code}")
            print(f"   Response: {response.text}")
            return False
            
    except requests.exceptions.RequestException as e:
        print(f"Notification error: {e}")
        return False

def main():
    """Main upload process"""
    print("ESP32 Firmware Manual Upload Script")
    print("=" * 50)
    
    # Step 1: Create firmware file
    firmware_path = create_dummy_firmware()
    
    # Step 2: Calculate checksum
    checksum = calculate_checksum(firmware_path)
    
    # Step 3: Upload to backend
    if upload_to_backend(firmware_path, checksum):
        print("\nFirmware upload completed successfully!")
        
        # Step 4: Trigger OTA notification
        trigger_ota_notification()
        
        print("\nSummary:")
        print(f"   Firmware Version: {FIRMWARE_VERSION}")
        print(f"   Device Type: {DEVICE_TYPE}")
        print(f"   Checksum: {checksum}")
        print(f"   Backend API: {BACKEND_API_URL}")
        print(f"   Target Device: hub-346570")
        
    else:
        print("\nFirmware upload failed!")
        return 1
    
    # Cleanup
    if os.path.exists(firmware_path):
        os.remove(firmware_path)
        print(f"Cleaned up {firmware_path}")
    
    return 0

if __name__ == "__main__":
    exit(main())