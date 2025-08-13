# TTGO T-Display PlatformIO Build Instructions

## Important Note for TFT_eSPI Library Setup

To build and upload for the LilyGO TTGO T-Display using PlatformIO, you must:

1. Open the file:
   `.pio/libdeps/esp32dev/TFT_eSPI/User_Setup_Select.h` (or the corresponding path for your board)

2. Uncomment the following line (remove the `//` at the start):

   #include <User_Setups/Setup25_TTGO_T_Display.h>    // Setup file for ESP32 and TTGO T-Display ST7789V SPI bus TFT

3. Save the file.

4. Clean and rebuild your project:
   ```
   pio run --target clean
   pio run
   ```

5. Upload as usual.

---

**Why?**

PlatformIO manages libraries in `.pio/libdeps` and does not always use your custom `lib/TFT_eSPI/User_Setup.h`. The only reliable way to ensure the correct setup is to directly edit `User_Setup_Select.h` in the library folder after PlatformIO installs dependencies.

**You must repeat this step if you update or clean your PlatformIO libraries!**

---

## Quick Reference
- Edit `.pio/libdeps/esp32dev/TFT_eSPI/User_Setup_Select.h`
- Uncomment `#include <User_Setups/Setup25_TTGO_T_Display.h>`
- Save, clean, build, and upload
