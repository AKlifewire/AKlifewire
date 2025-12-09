#!/usr/bin/env python3
"""
AWS IoT MQTT Control Test
Tests remote relay control via AWS IoT Core MQTT
"""

import boto3
import json
import time

# Configuration
IOT_ENDPOINT = "775398469046.iot.us-east-1.amazonaws.com"
DEVICE_ID = "KC868A4_TEST"  # Update with your actual device ID

def publish_relay_command(relay_index, state):
    """Send relay control command via AWS IoT"""
    
    iot_client = boto3.client('iot-data', 
                             endpoint_url=f'https://{IOT_ENDPOINT}',
                             region_name='us-east-1')
    
    topic = f"devices/{DEVICE_ID}/control"
    
    payload = {
        "relay": relay_index,
        "state": state,
        "timestamp": int(time.time()),
        "source": "cloud_test"
    }
    
    try:
        response = iot_client.publish(
            topic=topic,
            qos=1,
            payload=json.dumps(payload)
        )
        
        print(f"✅ Command sent: Relay {relay_index + 1} -> {'ON' if state else 'OFF'}")
        return True
        
    except Exception as e:
        print(f"❌ Failed to send command: {e}")
        return False

def publish_all_relays_command(state):
    """Send all relays control command via AWS IoT"""
    
    iot_client = boto3.client('iot-data', 
                             endpoint_url=f'https://{IOT_ENDPOINT}',
                             region_name='us-east-1')
    
    topic = f"devices/{DEVICE_ID}/control"
    
    payload = {
        "allRelays": True,
        "state": state,
        "timestamp": int(time.time()),
        "source": "cloud_test"
    }
    
    try:
        response = iot_client.publish(
            topic=topic,
            qos=1,
            payload=json.dumps(payload)
        )
        
        print(f"✅ Command sent: All relays -> {'ON' if state else 'OFF'}")
        return True
        
    except Exception as e:
        print(f"❌ Failed to send command: {e}")
        return False

def main():
    print("🎮 AWS IoT MQTT Relay Control Test")
    print("=" * 40)
    print(f"Device ID: {DEVICE_ID}")
    print(f"IoT Endpoint: {IOT_ENDPOINT}")
    print(f"Control Topic: devices/{DEVICE_ID}/control")
    print()
    
    # Test individual relay control
    print("🔧 Testing individual relay control...")
    
    # Turn relay 1 ON
    publish_relay_command(0, True)
    time.sleep(2)
    
    # Turn relay 2 ON
    publish_relay_command(1, True)
    time.sleep(2)
    
    # Turn relay 1 OFF
    publish_relay_command(0, False)
    time.sleep(2)
    
    # Turn relay 2 OFF
    publish_relay_command(1, False)
    time.sleep(2)
    
    print("\n🔧 Testing all relays control...")
    
    # Turn all relays ON
    publish_all_relays_command(True)
    time.sleep(3)
    
    # Turn all relays OFF
    publish_all_relays_command(False)
    time.sleep(2)
    
    print("\n✅ MQTT control test completed!")
    print("\n💡 Monitor your device to see relays responding to cloud commands")
    print("📊 Check AWS IoT Core console for device status messages")

if __name__ == "__main__":
    main()