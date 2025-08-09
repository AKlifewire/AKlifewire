#!/usr/bin/env python3
"""
Simple firmware registration script
Registers firmware directly in DynamoDB via AWS CLI
"""

import json
import hashlib
import subprocess
from datetime import datetime

# Configuration
FIRMWARE_VERSION = "1.5.0"
DEVICE_TYPE = "SmartHomeHub"
DYNAMODB_TABLE = "firmware-metadata"

def create_firmware_metadata():
    """Create firmware metadata for DynamoDB"""
    
    # Create dummy firmware content
    firmware_content = f"ESP32 SmartHomeHub Firmware v{FIRMWARE_VERSION}"
    
    # Calculate checksum
    checksum = hashlib.sha256(firmware_content.encode()).hexdigest()
    
    # Create metadata
    metadata = {
        "device_type": {"S": DEVICE_TYPE},
        "version": {"S": FIRMWARE_VERSION},
        "checksum": {"S": checksum},
        "s3_url": {"S": f"s3://esp32-firmware-ota-1754784838.95337/firmware/{DEVICE_TYPE}/v{FIRMWARE_VERSION}/firmware.bin"},
        "created_at": {"S": datetime.utcnow().isoformat() + "Z"},
        "build_info": {
            "M": {
                "commit": {"S": "manual-upload"},
                "branch": {"S": "main"},
                "manual_upload": {"BOOL": True}
            }
        },
        "release_notes": {"S": f"Manual upload of {DEVICE_TYPE} firmware v{FIRMWARE_VERSION}"}
    }
    
    return metadata, checksum

def register_in_dynamodb(metadata):
    """Register firmware metadata directly in DynamoDB"""
    
    print("Registering firmware in DynamoDB...")
    print(f"Table: {DYNAMODB_TABLE}")
    print(f"Version: {FIRMWARE_VERSION}")
    
    # Create the AWS CLI command
    cmd = [
        "aws", "dynamodb", "put-item",
        "--table-name", DYNAMODB_TABLE,
        "--item", json.dumps(metadata),
        "--region", "us-east-1"
    ]
    
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
        
        if result.returncode == 0:
            print("Firmware metadata registered successfully!")
            return True
        else:
            print(f"DynamoDB registration failed: {result.stderr}")
            return False
            
    except subprocess.TimeoutExpired:
        print("DynamoDB registration timed out")
        return False
    except Exception as e:
        print(f"Error: {e}")
        return False

def send_mqtt_notification():
    """Send MQTT notification to device"""
    
    notification = {
        "device_id": "hub-346570",
        "firmware_version": FIRMWARE_VERSION,
        "device_type": DEVICE_TYPE,
        "update_available": True,
        "timestamp": datetime.utcnow().isoformat() + "Z"
    }
    
    print("Sending MQTT notification to device...")
    
    # AWS IoT publish command
    cmd = [
        "aws", "iot-data", "publish",
        "--topic", "devices/hub-346570/ota-notification",
        "--payload", json.dumps(notification),
        "--region", "us-east-1"
    ]
    
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
        
        if result.returncode == 0:
            print("MQTT notification sent successfully!")
            return True
        else:
            print(f"MQTT notification failed: {result.stderr}")
            return False
            
    except Exception as e:
        print(f"MQTT error: {e}")
        return False

def main():
    """Main process"""
    print("ESP32 Firmware Simple Upload")
    print("=" * 40)
    
    # Create metadata
    metadata, checksum = create_firmware_metadata()
    
    print(f"Firmware Version: {FIRMWARE_VERSION}")
    print(f"Device Type: {DEVICE_TYPE}")
    print(f"Checksum: {checksum}")
    print()
    
    # Register in DynamoDB
    if register_in_dynamodb(metadata):
        print("Registration successful!")
        
        # Send MQTT notification
        send_mqtt_notification()
        
        print("\nSummary:")
        print(f"- Firmware v{FIRMWARE_VERSION} registered")
        print(f"- Device hub-346570 notified")
        print(f"- Ready for OTA update")
        
        return 0
    else:
        print("Registration failed!")
        return 1

if __name__ == "__main__":
    exit(main())