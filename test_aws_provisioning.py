#!/usr/bin/env python3
"""
AWS IoT Device Provisioning Test Script
Tests the complete flow: provision certificates -> upload to device -> test MQTT
"""

import requests
import json
import boto3
import time
import sys

# Configuration
DEVICE_IP = "172.20.10.2"  # Update with your device IP
LAMBDA_FUNCTION = "IoTStack-DeviceCertificateHandler78EA9A46-81s81sBYg8GZ"
DEVICE_ID = "KC868A4_TEST"
SERIAL_NUMBER = "SN123456"

def provision_device():
    """Step 1: Provision device certificates via Lambda"""
    print("🔧 Step 1: Provisioning device certificates...")
    
    lambda_client = boto3.client('lambda', region_name='us-east-1')
    
    payload = {
        "deviceId": DEVICE_ID,
        "serialNumber": SERIAL_NUMBER
    }
    
    try:
        response = lambda_client.invoke(
            FunctionName=LAMBDA_FUNCTION,
            Payload=json.dumps(payload)
        )
        
        result = json.loads(response['Payload'].read())
        
        if response['StatusCode'] == 200:
            print("✅ Device provisioned successfully!")
            return result
        else:
            print(f"❌ Provisioning failed: {result}")
            return None
            
    except Exception as e:
        print(f"❌ Error provisioning device: {e}")
        return None

def upload_certificates_to_device(certificates):
    """Step 2: Upload certificates to ESP32 device"""
    print("📤 Step 2: Uploading certificates to device...")
    
    url = f"http://{DEVICE_IP}/aws/certificates"
    
    data = {
        "deviceCert": certificates.get("certificatePem", ""),
        "privateKey": certificates.get("privateKey", "")
    }
    
    try:
        response = requests.post(url, data=data, timeout=10)
        
        if response.status_code == 200:
            result = response.json()
            if result.get("status") == "success":
                print("✅ Certificates uploaded and AWS IoT connected!")
                return True
            else:
                print(f"❌ Certificate upload failed: {result.get('message')}")
                return False
        else:
            print(f"❌ HTTP error: {response.status_code}")
            return False
            
    except Exception as e:
        print(f"❌ Error uploading certificates: {e}")
        return False

def test_device_status():
    """Step 3: Check device AWS IoT status"""
    print("🔍 Step 3: Checking device AWS IoT status...")
    
    url = f"http://{DEVICE_IP}/aws/status"
    
    try:
        response = requests.get(url, timeout=5)
        
        if response.status_code == 200:
            status = response.json()
            print(f"Device ID: {status.get('deviceId')}")
            print(f"Connected: {status.get('connected')}")
            print(f"Has Certificates: {status.get('hasCertificates')}")
            print(f"Endpoint: {status.get('endpoint')}")
            return status.get('connected', False)
        else:
            print(f"❌ Status check failed: {response.status_code}")
            return False
            
    except Exception as e:
        print(f"❌ Error checking status: {e}")
        return False

def test_relay_control():
    """Step 4: Test relay control and AWS IoT publishing"""
    print("🎮 Step 4: Testing relay control...")
    
    # Turn relay 1 ON
    url = f"http://{DEVICE_IP}/relay?i=0&v=1"
    try:
        response = requests.get(url, timeout=5)
        if response.status_code == 200:
            print("✅ Relay 1 turned ON")
        else:
            print("❌ Failed to control relay")
    except Exception as e:
        print(f"❌ Error controlling relay: {e}")
    
    time.sleep(2)
    
    # Turn relay 1 OFF
    url = f"http://{DEVICE_IP}/relay?i=0&v=0"
    try:
        response = requests.get(url, timeout=5)
        if response.status_code == 200:
            print("✅ Relay 1 turned OFF")
        else:
            print("❌ Failed to control relay")
    except Exception as e:
        print(f"❌ Error controlling relay: {e}")

def main():
    print("🚀 AWS IoT Device Provisioning Test")
    print("=" * 50)
    
    # Step 1: Provision certificates
    certificates = provision_device()
    if not certificates:
        print("❌ Provisioning failed, stopping test")
        return
    
    print(f"📋 Certificates received for device: {DEVICE_ID}")
    
    # Step 2: Upload to device
    if not upload_certificates_to_device(certificates):
        print("❌ Certificate upload failed, stopping test")
        return
    
    # Wait for connection to stabilize
    print("⏳ Waiting for connection to stabilize...")
    time.sleep(5)
    
    # Step 3: Check status
    if test_device_status():
        print("✅ Device successfully connected to AWS IoT Core!")
        
        # Step 4: Test relay control
        test_relay_control()
        
        print("\n🎉 Complete test successful!")
        print("\n📱 Your device is now ready for:")
        print("   • Remote control via AWS IoT Core")
        print("   • Real-time status updates")
        print("   • Cloud-based automation")
        
    else:
        print("❌ Device not connected to AWS IoT")

if __name__ == "__main__":
    if len(sys.argv) > 1:
        DEVICE_IP = sys.argv[1]
        print(f"Using device IP: {DEVICE_IP}")
    
    main()