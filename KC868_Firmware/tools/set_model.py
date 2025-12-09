#!/usr/bin/env python3
import requests
import sys

def set_model_http(ip, model):
    """Set device model via HTTP captive portal"""
    url = f"http://{ip}/setup"
    data = {
        'model': model,
        'ssid': 'YourWiFiSSID',
        'pass': 'YourWiFiPassword'
    }
    try:
        response = requests.post(url, data=data)
        if response.status_code == 200:
            print(f"Successfully set model to {model}")
            return True
        else:
            print(f"Failed: {response.status_code}")
            return False
    except Exception as e:
        print(f"Error: {e}")
        return False

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: set_model.py <device_ip> <model>")
        print("Example: set_model.py 192.168.4.1 KC868-A8")
        print("Models: KC868-A4, KC868-A6, KC868-A8, KC868-A16, KC868-A32")
        sys.exit(1)
    
    ip = sys.argv[1]
    model = sys.argv[2]
    
    set_model_http(ip, model)
