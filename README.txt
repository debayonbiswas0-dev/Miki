MIKI COMPANION - UPDATED PACKAGE
================================
Contents:
- MIKI_ESP8266_Full_Firmware.ino : ESP8266 firmware
- index.html, style.css, app.js : mobile companion app
- manifest.webmanifest, sw.js : optional PWA install/offline shell

HARDWARE
- Board: NodeMCU ESP8266 / ESP-12E
- OLED: SSD1306 128x64 I2C, address 0x3C
- OLED SDA=D2, SCL=D1
- Buzzer=D5
- One push button=D6 to GND (INPUT_PULLUP)
- Built-in LED=D4 (active LOW)

ARDUINO LIBRARIES
- ESP8266 board package
- Adafruit GFX Library
- Adafruit SSD1306
- ArduinoJson 7.x

FIRST SETUP
1. Open the .ino file in Arduino IDE.
2. Replace YOUR_WIFI_NAME and YOUR_WIFI_PASSWORD.
3. Check your router network. Default example is ESP IP 192.168.1.200 and gateway 192.168.1.1. Change these if your router uses another subnet. Reserve this IP in the router or keep it outside the DHCP pool.
4. Select NodeMCU 1.0 (ESP-12E Module), choose the correct port and upload.
5. Connect your phone to the same Wi-Fi.
6. Open index.html in a browser (or host the folder on a local web server). Enter http://192.168.1.200 in the app and press CONNECT.

BUTTON CONTROLS (Bangla guide is also inside the app's MIKI Menu)
- Single press: next menu item; outside menu changes MIKI's mood. During alarm ringing it stops the alarm.
- Double press: select menu item. Outside the menu it briefly shows alarm state.
- Triple press: open MIKI Menu.
- Long press: back/exit menu; outside menu toggles Good Boy mode.
- Menu > BUTTON GUIDE: displays the button guide on OLED.
- Menu > SET ALARM: single press increments the current hour/minute; double press moves from hour to minute and then saves. Saving turns alarm ON. Long press exits without finishing.
- Menu > GAME MODE: starts the OLED Reaction Game. Press too early and it ends; wait for GO! and press once to record reaction time.
- App Game Center has six touch mini-games: Memory Match, Tic Tac Toe, Reaction Test, Coin Catcher, Snake Mini and Space Shooter.

APP FEATURES
- MIKI Menu and Bangla button guide
- OLED-style digital display; status is polled from ESP8266 about every 2.2 seconds while connected
- App alarm set/enable/disable and stop
- Six touch mini-games
- Mood, sleep/wake, Good Boy, pet name and custom text controls

IMPORTANT LIMITATIONS / SAFETY
- This is a generated firmware/app package, not hardware-tested. Compile in Arduino IDE and test each feature on the actual board before relying on it.
- Alarm time uses NTP. The ESP8266 must connect to Wi-Fi and synchronize time; if Wi-Fi/time is unavailable, scheduled alarm triggering cannot be guaranteed.
- Static IP is an example, not universally permanent. Match it to your router and reserve it to avoid conflicts.
- The app's OLED display is a visual mirror/approximation of the firmware status, not a camera feed or exact pixel capture.
- Bengali text is supported in the mobile app. Adafruit GFX default font in this firmware does not render Bengali glyphs; use English/ASCII text for reliable OLED custom text unless a Bengali bitmap font is added.
- Custom text animation/font choices are preview-only in the browser; the current ESP firmware displays supported plain text.
- App and ESP8266 should be used on a trusted private Wi-Fi network. The API has no authentication; do not expose it to the public internet.
