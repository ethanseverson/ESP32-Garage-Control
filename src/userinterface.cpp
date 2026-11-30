#include <Arduino.h>
#include <PubSubClient.h>
extern PubSubClient mqttClient;
#include <TFT_eSPI.h>
#include <WiFi.h>
#include "userinterface.h"

extern TFT_eSPI tft;
extern volatile bool lightsOn;
extern volatile bool gdCountdownActive;
extern volatile int gdCountdown;
extern volatile int lightsCountdown;
extern volatile bool westDoorOpen;
extern volatile bool eastDoorOpen;
extern MenuState menuState;
extern int mainMenuIndex;
extern int gdSubMenuIndex;
int diagMenuIndex = 0;
extern String selectedGD;
extern unsigned long lastInteraction;
extern const unsigned long MENU_TIMEOUT;


struct StatusScreenState {
  bool lightsOn;
  int lightsCountdown;
  bool westDoorOpen;
  bool eastDoorOpen;
  bool westDoorClosing;
  bool eastDoorClosing;
};
static StatusScreenState lastStatus = {false, 0, false, false, false, false};

static String formatUptimeForDisplay(unsigned long uptimeSeconds, int maxWidthPx) {
  unsigned long days = uptimeSeconds / 86400;
  unsigned long hours = (uptimeSeconds % 86400) / 3600;
  unsigned long mins = (uptimeSeconds % 3600) / 60;
  unsigned long secs = uptimeSeconds % 60;

  String candidates[8];
  int count = 0;

  if (days > 0) {
    candidates[count++] = String(days) + "d " + String(hours) + "h " + String(mins) + "m " + String(secs) + "s";
    candidates[count++] = String(days) + "d " + String(hours) + "h " + String(mins) + "m";
    candidates[count++] = String(days) + "d " + String(hours) + "h";
    candidates[count++] = String(days) + "d";
  } else if (hours > 0) {
    candidates[count++] = String(hours) + "h " + String(mins) + "m " + String(secs) + "s";
    candidates[count++] = String(hours) + "h " + String(mins) + "m";
    candidates[count++] = String(hours) + "h";
  } else {
    candidates[count++] = String(mins) + "m " + String(secs) + "s";
  }
  candidates[count++] = String(secs) + "s";

  for (int i = 0; i < count; ++i) {
    if (tft.textWidth(candidates[i]) <= maxWidthPx) {
      return candidates[i];
    }
  }
  return candidates[count - 1];
}

void drawStatusScreen(bool force) {
  if (!force && lastStatus.lightsCountdown != lightsCountdown || lastStatus.lightsOn != lightsOn) {
        tft.setTextSize(2);
        tft.setTextColor(TFT_YELLOW, TFT_BLACK);
        tft.setCursor(10, 10);
    if (lightsOn) {
        tft.print("Lights On - ");
        tft.print(lightsCountdown);
        tft.print("s ");
    } else {
        tft.print("Lights Off      ");
    }
  }
  lastStatus.lightsCountdown = lightsCountdown;
  lastStatus.lightsOn = lightsOn;
  if (!force && lastStatus.westDoorOpen == westDoorOpen && lastStatus.eastDoorOpen == eastDoorOpen
      && lastStatus.westDoorClosing == westDoorClosing && lastStatus.eastDoorClosing == eastDoorClosing) {
    return;
  }
  lastStatus.westDoorOpen = westDoorOpen;
  lastStatus.eastDoorOpen = eastDoorOpen;
  lastStatus.westDoorClosing = westDoorClosing;
  lastStatus.eastDoorClosing = eastDoorClosing;
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(10, 10);
  if (lightsOn) {
    tft.print("Lights On - ");
    tft.print(lightsCountdown);
    tft.print("s");
  } else {
    tft.print("Lights Off");
  }
  tft.setTextSize(2);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setCursor(10, 50);
  tft.print("[West]");
  tft.setCursor(10, 75);
  if (westDoorClosing) {
    tft.setTextColor(TFT_ORANGE, TFT_BLACK);
    tft.print("Closing");
  } else {
    tft.setTextColor(westDoorOpen ? TFT_RED : TFT_GREEN, TFT_BLACK);
    tft.print(westDoorOpen ? "Open  " : "Closed");
  }
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setCursor(140, 50);
  tft.print("[East]");
  tft.setCursor(140, 75);
  if (eastDoorClosing) {
    tft.setTextColor(TFT_ORANGE, TFT_BLACK);
    tft.print("Closing");
  } else {
    tft.setTextColor(eastDoorOpen ? TFT_RED : TFT_GREEN, TFT_BLACK);
    tft.print(eastDoorOpen ? "Open  " : "Closed");
  }
  tft.setTextSize(2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(10, 110);
  tft.print("Menu: Press any key");
}


void drawMainMenu() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
    const char* options[MENU_COUNT] = {"Lights Always On", "East GD", "West GD", "Diagnostics"};
  for (int i = 0; i < MENU_COUNT; ++i) {
    tft.setCursor(8, 18 + i * 28);
    if (i == mainMenuIndex) {
      tft.setTextColor(TFT_GREEN, TFT_BLACK);
      tft.print("> ");
    } else {
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.print("  ");
    }
    tft.println(options[i]);
  }
}

void drawDiagSubMenu() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  const char* options[DIAG_MENU_COUNT] = {"Wi-Fi", "MQTT", "ESP32", "Exit Diag"};
  for (int i = 0; i < DIAG_MENU_COUNT; ++i) {
    tft.setCursor(8, 18 + i * 28);
    if (i == diagMenuIndex) {
      tft.setTextColor(TFT_GREEN, TFT_BLACK);
      tft.print("> ");
    } else {
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.print("  ");
    }
    tft.println(options[i]);
  }
}

// Placeholders for new diag pages, to be implemented next
void drawDiagWiFi() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(10, 10);
  tft.println("Wi-Fi Info");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(15, 40);
  tft.println(WIFI_SSID);
  tft.setCursor(10, 65);
  tft.print("Strength: ");
  if (WiFi.status() == WL_CONNECTED) {
    tft.print(WiFi.RSSI());
    tft.println(" dBm");
  } else {
    tft.println("-- dBm");
  }
  tft.setCursor(10, 90);
  tft.print("Uptime: ");
  static unsigned long wifiStart = millis();
  if (WiFi.status() == WL_CONNECTED) {
    unsigned long uptime = (millis() - wifiStart) / 1000;
    int maxValueWidth = tft.width() - tft.getCursorX() - 10;
    tft.println(formatUptimeForDisplay(uptime, maxValueWidth));
  } else {
    tft.println("--");
  }
  tft.setCursor(10, 115);
  tft.print("IP: ");
  if (WiFi.status() == WL_CONNECTED) {
    tft.println(WiFi.localIP());
  } else {
    tft.println("--");
  }

}
extern PubSubClient mqttClient;
#include "configuration.h"
void drawDiagMQTT() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(10, 10);
  tft.println("MQTT Info");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(10, 40);
  tft.print("Status: ");
  if (mqttClient.connected()) {
    tft.println("Connected");
  } else {
    tft.println("Disconnected");
  }
  tft.setCursor(10, 65);
  tft.print("IP: ");
  tft.println(MQTT_BROKER);
  tft.setCursor(10, 90);
  tft.print("Port: ");
  tft.println(MQTT_PORT);
  tft.setCursor(10, 115);
  tft.print("Topic: ");
  tft.println(MQTT_BASE_TOPIC);

}
void drawDiagESP32() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(10, 10);
  tft.println("ESP32 Info");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(10, 40);
  tft.print("Free Heap: ");
  tft.println(ESP.getFreeHeap());
  tft.setCursor(10, 65);
  tft.print("Uptime: ");
  unsigned long uptime = millis() / 1000;
  int maxValueWidth = tft.width() - tft.getCursorX() - 10;
  tft.println(formatUptimeForDisplay(uptime, maxValueWidth));
#ifdef CONFIG_FREERTOS_USE_TRACE_FACILITY
  tft.setCursor(10, 90);
  tft.print("Tasks: ");
  tft.println(uxTaskGetNumberOfTasks());
#endif
}

void drawLightsOverride() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(3);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(5, 40);
  tft.println("Lights On");
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 100);
  tft.println("Done? Press any key");
}

void drawGDSubMenu(const String& gdName) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setCursor(10, 10);
  tft.print("Operate ");
  tft.println(gdName);
  const char* options[GD_MENU_COUNT] = {"Now", "In 20 seconds", "Nevermind"};
  for (int i = 0; i < GD_MENU_COUNT; ++i) {
    tft.setCursor(20, 40 + i * 30);
    if (i == gdSubMenuIndex) {
      tft.setTextColor(TFT_GREEN, TFT_BLACK);
      tft.print("> ");
    } else {
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.print("  ");
    }
    tft.println(options[i]);
  }
}

void drawGDCountdown(const String& gdName, int seconds) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString(gdName, 10, 5);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextSize(7); // Large text for countdown
  tft.drawString(String(seconds), tft.width()/2, tft.height()/2);
  tft.setTextSize(2);
  tft.setTextDatum(BC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Stop: Press any key", tft.width()/2, tft.height()-10);
}

void cancelGDCountdown() {
  gdCountdownActive = false;
  gdCountdown = 0;
  selectedGD = "";
  menuState = STATUS_SCREEN;
  drawStatusScreen(true);
}
