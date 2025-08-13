#pragma once

#include <Arduino.h>


// Shared enums and constants
enum MenuState {
		STATUS_SCREEN,
		MAIN_MENU,
		LIGHTS_OVERRIDE,
		GD_SUBMENU,
		WIFI_DIAG,
		GD_COUNTDOWN,
		DIAG_SUBMENU,
		DIAG_WIFI,
		DIAG_MQTT,
		DIAG_ESP32,
};

void drawStatusScreen(bool force = false);
void drawMainMenu();
void drawGDSubMenu(const String &gdName);
void drawGDCountdown(const String &gdName, int seconds);
void drawLightsOverride();
void drawWiFiDiag();
void drawDiagSubMenu();
void drawDiagWiFi();
void drawDiagMQTT();
void drawDiagESP32();
void operateGarageDoor(const String &gdName);
void cancelGDCountdown();

enum MainMenuOption {
	MENU_LIGHTS_ALWAYS_ON,
	MENU_EAST_GD,
	MENU_WEST_GD,
	MENU_DIAGNOSTICS,
	MENU_COUNT
};

enum DiagMenuOption {
	DIAG_WIFI_OPTION,
	DIAG_MQTT_OPTION,
	DIAG_ESP32_OPTION,
	DIAG_EXIT_OPTION,
	DIAG_MENU_COUNT
};

enum GDSubMenuOption {
	GD_NOW,
	GD_IN_10S,
	GD_NEVERMIND,
	GD_MENU_COUNT
};

#define BUTTON_TOP 35
#define BUTTON_BOTTOM 0

#include "configuration.h"

extern MenuState menuState;
extern int mainMenuIndex;
extern int gdSubMenuIndex;
extern int diagMenuIndex;
extern String selectedGD;
extern volatile bool lightsOn;
extern volatile int lightsCountdown;
extern volatile bool westDoorOpen;
extern volatile bool eastDoorOpen;
extern unsigned long lastInteraction;
extern const unsigned long MENU_TIMEOUT;
extern volatile bool gdCountdownActive;
extern volatile int gdCountdown;
extern unsigned long gdCountdownStart;
extern String gdCountdownName;
extern volatile bool westDoorClosing;
extern volatile bool eastDoorClosing;
extern unsigned long westDoorClosingStart;
extern unsigned long eastDoorClosingStart;

void drawMainMenu();
void drawLightsOverride();
void drawGDSubMenu(const String& gdName);
void drawWiFiDiag();
void drawGDCountdown(const String& gdName, int seconds);
void cancelGDCountdown();
void wakeToMenu();
