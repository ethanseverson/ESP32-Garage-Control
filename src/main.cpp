#include <Arduino.h>
#include <driver/gpio.h>
#include <TFT_eSPI.h>
#include <Button2.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "configuration.h"
#include "userinterface.h"

// Pin assignments
#define LIGHT_RELAY_PIN 25
#define TIMER_RESET_PIN 15
#define REED_WEST_PIN 13
#define REED_EAST_PIN 12
#define GARAGE_DOOR_W_RELAY_PIN 27
#define GARAGE_DOOR_E_RELAY_PIN 26

//Global variables
volatile bool lightsOn = false;
volatile int lightsCountdown = 30;
volatile bool westDoorOpen = false;
volatile bool eastDoorOpen = false;
volatile bool westDoorClosing = false;
volatile bool eastDoorClosing = false;
unsigned long westDoorClosingStart = 0;
unsigned long eastDoorClosingStart = 0;
unsigned long lastInteraction = 0;
unsigned long lastDiagSubMenuUpdate = 0;
volatile bool gdCountdownActive = false;
volatile int gdCountdown = 0;
unsigned long gdCountdownStart = 0;
unsigned long wifiConnectedAt = 0;
const unsigned long MENU_TIMEOUT = 30000;
TFT_eSPI tft = TFT_eSPI();
Button2 btnTop(BUTTON_TOP);
Button2 btnBottom(BUTTON_BOTTOM);
MenuState menuState = STATUS_SCREEN;
int mainMenuIndex = 0;
int gdSubMenuIndex = 0;
String selectedGD = "";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Helper: publish door status
void publishDoorStatus(const char* door, bool open) {
  char topic[64];
  snprintf(topic, sizeof(topic), "%s/%s/status", MQTT_BASE_TOPIC, door);
  // Publish open/closed/closing
  if (strcmp(door, "west") == 0 && westDoorClosing) {
    mqttClient.publish(topic, "closing", true);
  } else if (strcmp(door, "east") == 0 && eastDoorClosing) {
    mqttClient.publish(topic, "closing", true);
  } else {
    mqttClient.publish(topic, open ? "open" : "closed", true);
  }
}

// MQTT callback for commands
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  String t(topic);
  if (t.endsWith("/command")) {
    if (t.indexOf("west") >= 0) {
      if (msg == "toggle") {
        operateGarageDoor("West GD");
      } else if (msg == "open") {
        if (!westDoorOpen) operateGarageDoor("West GD");
      } else if (msg == "close") {
        if (westDoorOpen) {
          operateGarageDoor("West GD");
          westDoorClosing = true;
          westDoorClosingStart = millis();
        }
      }
    } else if (t.indexOf("east") >= 0) {
      if (msg == "toggle") {
        operateGarageDoor("East GD");
      } else if (msg == "open") {
        if (!eastDoorOpen) operateGarageDoor("East GD");
      } else if (msg == "close") {
        if (eastDoorOpen) {
          operateGarageDoor("East GD");
          eastDoorClosing = true;
          eastDoorClosingStart = millis();
        }
      }
    }
  }
}

void mqttReconnect() {
  while (!mqttClient.connected()) {
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(mqttCallback);
    if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD)) {
      mqttClient.subscribe((String(MQTT_BASE_TOPIC) + "/west/command").c_str());
      mqttClient.subscribe((String(MQTT_BASE_TOPIC) + "/east/command").c_str());
    } else {
      delay(2000);
    }
  }
}

// MQTT FreeRTOS task
void mqttTask(void *pvParameters) {
  // Track previous door states for instant change detection
  static bool prevWestDoorOpen = false;
  static bool prevEastDoorOpen = false;
  (void)pvParameters;
  for (;;) {
    // Handle west door closing timeout
    if (westDoorClosing) {
      if (!westDoorOpen) {
        westDoorClosing = false; // Closed detected
      } else if (millis() - westDoorClosingStart > 30000) {
        westDoorClosing = false; // Timeout, revert to real state
      }
    }
    // Handle east door closing timeout
    if (eastDoorClosing) {
      if (!eastDoorOpen) {
        eastDoorClosing = false;
      } else if (millis() - eastDoorClosingStart > 30000) {
        eastDoorClosing = false;
      }
    }
    if (WiFi.status() == WL_CONNECTED) {
      if (!mqttClient.connected()) {
        mqttReconnect();
      }
      mqttClient.loop();
      // Publish status every 10s (heartbeat)
      static unsigned long lastPub = 0;
      if (millis() - lastPub > 10000) {
        publishDoorStatus("west", westDoorOpen);
        publishDoorStatus("east", eastDoorOpen);
        lastPub = millis();
      }
      // Publish instantly on state change or closing
      if (westDoorOpen != prevWestDoorOpen || westDoorClosing) {
        publishDoorStatus("west", westDoorOpen);
        prevWestDoorOpen = westDoorOpen;
      }
      if (eastDoorOpen != prevEastDoorOpen || eastDoorClosing) {
        publishDoorStatus("east", eastDoorOpen);
        prevEastDoorOpen = eastDoorOpen;
      }
    }
    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}


// Wi-Fi connection task
void wifiTask(void *pvParameters) {

  (void)pvParameters;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.disconnect(true);
      delay(100);
      if (WIFI_ENABLE_DHCP) {
        WiFi.config(0U, 0U, 0U); // DHCP
      } else {
        IPAddress ip, gateway, subnet;
        ip.fromString(WIFI_STATIC_IP);
        gateway.fromString(WIFI_GATEWAY);
        subnet.fromString(WIFI_SUBNET_MASK);
        WiFi.config(ip, gateway, subnet);
      }
      WiFi.mode(WIFI_STA);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      unsigned long startAttempt = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000) {
        vTaskDelay(500 / portTICK_PERIOD_MS);
      }
      if (WiFi.status() == WL_CONNECTED) {
        wifiConnectedAt = millis();
      }
    }
    vTaskDelay(2000 / portTICK_PERIOD_MS); // Check every 2s
  }
}

// Helper to update relay state
void setLightRelay(bool on) {
  digitalWrite(LIGHT_RELAY_PIN, on ? LOW : HIGH);
  lightsOn = on;
}

// Operate garage door relay for 500ms (HIGH), then LOW
void operateGarageDoor(const String &door) {
  int relayPin = -1;
  if (door == "West GD") {
    relayPin = GARAGE_DOOR_W_RELAY_PIN;
  } else if (door == "East GD") {
    relayPin = GARAGE_DOOR_E_RELAY_PIN;
  } else {
    return;
  }
  digitalWrite(relayPin, LOW);
  delay(500); // Hold LOW for 500ms (active LOW relay)
  digitalWrite(relayPin, HIGH);
}

// Helper to read reed sensors
void updateReedSensors() {
  static bool prevWestDoorOpen = false;
  static bool prevEastDoorOpen = false;
  bool newWest = digitalRead(REED_WEST_PIN) == HIGH; // assuming NO reed, HIGH=open
  bool newEast = digitalRead(REED_EAST_PIN) == HIGH;
  // Detect state change on either reed sensor
  if (newWest != prevWestDoorOpen || newEast != prevEastDoorOpen) {
    lightsCountdown = 30;
    setLightRelay(true);
  }
  westDoorOpen = newWest;
  eastDoorOpen = newEast;
  prevWestDoorOpen = newWest;
  prevEastDoorOpen = newEast;
}

// Helper to check timer reset input
void checkTimerResetInput() {
  if (digitalRead(TIMER_RESET_PIN) == LOW) {
    lightsCountdown = 30;
    setLightRelay(true);
  }
}

void wakeToMenu() {
  // Only reset mainMenuIndex when leaving status screen
  if (menuState == STATUS_SCREEN) {
    mainMenuIndex = 0;
  }
  menuState = MAIN_MENU;
  drawMainMenu();
  lastInteraction = millis();
}


void onTopButton(Button2 &b);
void onBottomButton(Button2 &b);


void uiTask(void *pvParameters) {
  (void)pvParameters;
  unsigned long lastStatusUpdate = 0;
  // lastDiagSubMenuUpdate is now global
  for (;;) {
  btnTop.loop();
  btnBottom.loop();




    // Lights countdown: pause in LIGHTS_OVERRIDE
    static unsigned long lastCountdown = 0;
    if (menuState != LIGHTS_OVERRIDE) {
      if (lightsOn && lightsCountdown > 0 && millis() - lastCountdown > 1000) {
        lightsCountdown--;
        lastCountdown = millis();
        lastStatusUpdate = millis();
        if (menuState == STATUS_SCREEN) drawStatusScreen(false);
        if (lightsCountdown == 0) {
          setLightRelay(false);
        }
      }
    } else {
      // In override, force lights ON and keep countdown paused
      if (!lightsOn) setLightRelay(true);
    }

    // Garage Door countdown
    static unsigned long lastGDCountdownTick = 0;
    if (gdCountdownActive && menuState == GD_COUNTDOWN && millis() - lastGDCountdownTick > 1000) {
      gdCountdown--;
      lastGDCountdownTick = millis();
      drawGDCountdown(selectedGD, gdCountdown);
      if (gdCountdown <= 0) {
        gdCountdownActive = false;
        operateGarageDoor(selectedGD);
        menuState = STATUS_SCREEN;
        drawStatusScreen(true);
      }
    }



    // Timeout to status screen (disable in LIGHTS_OVERRIDE and diag screens)
    bool inDiagScreen = (menuState == DIAG_WIFI || menuState == DIAG_MQTT || menuState == DIAG_ESP32);
    bool shouldTimeout = (
      menuState != STATUS_SCREEN &&
      menuState != LIGHTS_OVERRIDE &&
      !inDiagScreen &&
      (millis() - lastInteraction > MENU_TIMEOUT)
    );
    if (shouldTimeout) {
      menuState = STATUS_SCREEN;
      drawStatusScreen(true); // force redraw
    }



    // Periodic status screen refresh
    if (menuState == STATUS_SCREEN && millis() - lastStatusUpdate > 1000) {
      drawStatusScreen(false);
      lastStatusUpdate = millis();
    }

    // Periodic diagnostics screen refresh (not submenu selection)
    if (menuState == DIAG_WIFI && millis() - lastDiagSubMenuUpdate > 1000) {
      drawDiagWiFi();
      lastDiagSubMenuUpdate = millis();
    } else if (menuState == DIAG_MQTT && millis() - lastDiagSubMenuUpdate > 1000) {
      drawDiagMQTT();
      lastDiagSubMenuUpdate = millis();
    } else if (menuState == DIAG_ESP32 && millis() - lastDiagSubMenuUpdate > 1000) {
      drawDiagESP32();
      lastDiagSubMenuUpdate = millis();
    }

    vTaskDelay(10 / portTICK_PERIOD_MS); // 10ms UI polling
  }
}

void setup() {
  // Device pin setup
  pinMode(LIGHT_RELAY_PIN, OUTPUT);
  pinMode(GARAGE_DOOR_W_RELAY_PIN, OUTPUT);
  pinMode(GARAGE_DOOR_E_RELAY_PIN, OUTPUT);
  gpio_set_pull_mode((gpio_num_t)GARAGE_DOOR_W_RELAY_PIN, GPIO_PULLUP_ONLY);
  gpio_set_pull_mode((gpio_num_t)GARAGE_DOOR_E_RELAY_PIN, GPIO_PULLUP_ONLY);
  pinMode(TIMER_RESET_PIN, INPUT_PULLUP);
  pinMode(REED_WEST_PIN, INPUT_PULLUP);
  pinMode(REED_EAST_PIN, INPUT_PULLUP);
  pinMode(BUTTON_TOP, INPUT_PULLUP);
  pinMode(BUTTON_BOTTOM, INPUT_PULLUP);

  digitalWrite(LIGHT_RELAY_PIN, HIGH); // Relay off (active LOW)
  digitalWrite(GARAGE_DOOR_W_RELAY_PIN, HIGH);  // Relay idle (active LOW)
  digitalWrite(GARAGE_DOOR_E_RELAY_PIN, HIGH);  // Relay idle (active LOW)

  // Initial relay state: ON, start 30s countdown
  setLightRelay(true);
  lightsCountdown = 30;
  // Start MQTT task (core 1 is fine)
  xTaskCreatePinnedToCore(
    mqttTask,
    "MQTT Task",
    4096,
    NULL,
    2,
    NULL,
    1
  );
  // Start Wi-Fi task (core 0 is recommended for Wi-Fi)
  xTaskCreatePinnedToCore(
    wifiTask,
    "WiFi Task",
    4096,
    NULL,
    1,
    NULL,
    0 // Core 0 for Wi-Fi
  );
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  menuState = STATUS_SCREEN;
  mainMenuIndex = 0;
  drawStatusScreen(true);

  btnTop.setPressedHandler(onTopButton);
  btnBottom.setPressedHandler(onBottomButton);

  lastInteraction = millis();

  // Create UI FreeRTOS task
  xTaskCreatePinnedToCore(
    uiTask,           // Task function
    "UI Task",        // Name
    4096,             // Stack size
    NULL,             // Parameters
    0,                // Priority
    NULL,             // Task handle
    1                 // Core (1 = App core)
  );
}


// Swap: Top = enter, Bottom = select
void onTopButton(Button2 &b) {
  lastInteraction = millis();
  switch (menuState) {
    case STATUS_SCREEN:
      wakeToMenu();
      break;
    case MAIN_MENU:
      switch (mainMenuIndex) {
        case MENU_LIGHTS_ALWAYS_ON:
          menuState = LIGHTS_OVERRIDE;
          drawLightsOverride();
          break;
        case MENU_EAST_GD:
          menuState = GD_SUBMENU;
          selectedGD = "East GD";
          gdSubMenuIndex = 0;
          drawGDSubMenu(selectedGD);
          break;
        case MENU_WEST_GD:
          menuState = GD_SUBMENU;
          selectedGD = "West GD";
          gdSubMenuIndex = 0;
          drawGDSubMenu(selectedGD);
          break;
        case MENU_DIAGNOSTICS:
          menuState = DIAG_SUBMENU;
          diagMenuIndex = 0;
          lastDiagSubMenuUpdate = millis();
          drawDiagSubMenu();
          break;
      }
      break;
    case GD_SUBMENU:
      if (gdCountdownActive) {
        cancelGDCountdown();
        return;
      }
      if (gdSubMenuIndex == GD_MENU_COUNT - 1) {
        menuState = STATUS_SCREEN;
        drawStatusScreen(true);
      } else if (gdSubMenuIndex == GD_NOW) {
        // Immediate operation
        operateGarageDoor(selectedGD);
        menuState = STATUS_SCREEN;
        drawStatusScreen(true);
      } else if (gdSubMenuIndex == GD_IN_10S) {
        gdCountdown = 20;
        gdCountdownActive = true;
        menuState = GD_COUNTDOWN;
        drawGDCountdown(selectedGD, gdCountdown);
      }
      break;
    case GD_COUNTDOWN:
      // Cancel countdown on any key press
      cancelGDCountdown();
      menuState = STATUS_SCREEN;
      drawStatusScreen(true);
      break;
      break;
    case LIGHTS_OVERRIDE:
      // Exiting override: resume 30s timer, keep lights ON
      lightsCountdown = 30;
      setLightRelay(true);
      menuState = STATUS_SCREEN;
      drawStatusScreen(true);
      break;
    case DIAG_WIFI:
    case DIAG_MQTT:
    case DIAG_ESP32:
      menuState = DIAG_SUBMENU;
      // Only set lastDiagSubMenuUpdate if not already in DIAG_SUBMENU
      if (menuState != DIAG_SUBMENU) lastDiagSubMenuUpdate = millis();
      drawDiagSubMenu();
      break;
    case DIAG_SUBMENU:
      switch (diagMenuIndex) {
        case DIAG_WIFI_OPTION:
          menuState = DIAG_WIFI;
          drawDiagWiFi();
          break;
        case DIAG_MQTT_OPTION:
          menuState = DIAG_MQTT;
          drawDiagMQTT();
          break;
        case DIAG_ESP32_OPTION:
          menuState = DIAG_ESP32;
          drawDiagESP32();
          break;
        case DIAG_EXIT_OPTION:
          menuState = STATUS_SCREEN;
          drawStatusScreen(true);
          break;
      }
      break;
  }
}

void onBottomButton(Button2 &b) {
  lastInteraction = millis();
  switch (menuState) {
    case STATUS_SCREEN:
      wakeToMenu();
      break;
    case MAIN_MENU:
      mainMenuIndex = (mainMenuIndex + 1) % MENU_COUNT;
      drawMainMenu();
      break;
    case GD_SUBMENU:
      gdSubMenuIndex = (gdSubMenuIndex + 1) % GD_MENU_COUNT;
      drawGDSubMenu(selectedGD);
      break;
    case GD_COUNTDOWN:
      // Cancel countdown on any key press
      cancelGDCountdown();
      menuState = STATUS_SCREEN;
      drawStatusScreen(true);
      break;
    case LIGHTS_OVERRIDE:
      // Exiting override: resume 30s timer, keep lights ON
      lightsCountdown = 30;
      setLightRelay(true);
      menuState = STATUS_SCREEN;
      drawStatusScreen(true);
      break;
    case DIAG_WIFI:
    case DIAG_MQTT:
    case DIAG_ESP32:
      menuState = DIAG_SUBMENU;
      // Only set lastDiagSubMenuUpdate if not already in DIAG_SUBMENU
      if (menuState != DIAG_SUBMENU) lastDiagSubMenuUpdate = millis();
      drawDiagSubMenu();
      break;
    case DIAG_SUBMENU:
      diagMenuIndex = (diagMenuIndex + 1) % DIAG_MENU_COUNT;
      drawDiagSubMenu();
      break;
  }
}


void loop() {
  // Poll reed sensors frequently (every 10ms)
  static unsigned long lastInputPoll = 0;
  if (millis() - lastInputPoll > 10) {
    updateReedSensors();
    checkTimerResetInput();
    lastInputPoll = millis();
  }
  vTaskDelay(1 / portTICK_PERIOD_MS); // Yield to other tasks
}