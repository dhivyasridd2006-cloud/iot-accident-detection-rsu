# IoT-Enabled RSU for Accident Detection

ESP32 based roadside unit that detects accidents and sends an SMS with GPS location.

## Hardware
ESP32, MPU6050, GPS NEO-6M, SIM800L GSM, Buzzer

## How it works
1. MPU6050 measures acceleration.
2. A sudden impact starts the buzzer for 10 seconds.
3. If the cancel button is not pressed, an SMS with the Google Maps location is sent.# iot-accident-detection-rsu
ESP32 IoT roadside unit that detects accidents and sends SMS with GPS location .
