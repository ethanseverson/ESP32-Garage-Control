## ESP32 with TFT display (TTGO T-Display) controlling two garage doors and lights. Connects to MQTT broker for home assistant integration.

**Inputs:**
Garage Motion Sensors - GPIO 15
East Garage Door Reed - GPIO 12
West Garage Door Reed - GPIO 13
TTGO Upper/Lower buttons

**Outputs:**
Light Switch/Relay - GPIO 25
East Garage Door "button" - GPIO 26
West Garage Door "button" - GPIO 27



Configuration: Create configuration.h

    #pragma once
      
    // Wi-Fi configuration
    #define WIFI_SSID "NiceTry"
    #define WIFI_PASSWORD "password1234"
    #define WIFI_ENABLE_DHCP 0 // 1 = DHCP, 0 = Static
    #define WIFI_STATIC_IP "172.25.11.12"
    #define WIFI_SUBNET_MASK "255.255.255.0"
    #define WIFI_GATEWAY "172.25.11.1"
      
    // MQTT configuration
    #define MQTT_BROKER "172.16.12.86"
    #define MQTT_PORT 1883
    #define MQTT_USERNAME "mqtt"
    #define MQTT_PASSWORD "goodluck"
    #define MQTT_CLIENT_ID "GarageControl"
    #define MQTT_BASE_TOPIC "garage"