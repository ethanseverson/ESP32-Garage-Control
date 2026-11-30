# TTGO T-Display PlatformIO Build Instructions

## Important Note for TFT_eSPI Library Setup

To build and upload for the LilyGO TTGO T-Display using PlatformIO, you must:

1. Open the file:
   `.pio/libdeps/ttgo-lora32-v1/TFT_eSPI/User_Setup_Select.h`

2. Comment out the default setup line:

   //#include <User_Setup.h>           // Default setup is root library folder

3. Uncomment the TTGO T-Display line (remove the `//` at the start):

   #include <User_Setups/Setup25_TTGO_T_Display.h>    // Setup file for ESP32 and TTGO T-Display ST7789V SPI bus TFT

   **Only one `#include` line should be active at a time — having both uncommented causes wrong orientation and display glitches.**

4. Save the file.

5. Clean and rebuild your project:
   ```
   pio run --target clean
   pio run
   ```

6. Upload as usual.

---

**Why?**

PlatformIO manages libraries in `.pio/libdeps` and does not always use your custom `lib/TFT_eSPI/User_Setup.h`. The only reliable way to ensure the correct setup is to directly edit `User_Setup_Select.h` in the library folder after PlatformIO installs dependencies.

**You must repeat this step if you update or clean your PlatformIO libraries!**

---

## Quick Reference
- Edit `.pio/libdeps/ttgo-lora32-v1/TFT_eSPI/User_Setup_Select.h`
- Comment out `#include <User_Setup.h>` (the default line)
- Uncomment `#include <User_Setups/Setup25_TTGO_T_Display.h>`
- Only ONE include should be active at a time
- Save, clean, build, and upload
