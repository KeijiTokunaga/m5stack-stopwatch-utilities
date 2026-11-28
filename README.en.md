[日本語](README.md) | [English](README.en.md)

# M5Stack StopWatch Utilities

The C152 fetches quotes directly over Wi-Fi. At home it uses the saved home network; outside it can use the iPhone's Personal Hotspot. No iOS app, Expo Go, BLE relay or development signing is needed. Current firmware is in `firmware/`.

Hold blue to configure up to two networks. Join the device's `StopWatch-FX-XXXX` network (unique per session) with its displayed password, then open `http://192.168.4.1` (or use the captive portal popup). Save the home SSID/password and iPhone name/hotspot password. At least one network is required. Blank password retains the password for an unchanged SSID; blank SSID removes that slot. Setup expires after two minutes without a connected client.

On the iPhone enable Allow Others to Join and Maximize Compatibility, and keep the Personal Hotspot settings screen open until connected. The device cannot remotely enable the hotspot through Apple's Instant Hotspot mechanism.

Home is attempted first (8 seconds), then iPhone (8 seconds). Failed connection attempts stop Wi-Fi and retry after 60 seconds while awake. Normal updates are every 5 seconds, every 15 seconds at <=20% battery, manual at <=10%. On battery, dim after 15 seconds and sleep the display/stop networking after 30 seconds without input. Active network calls finish within their timeouts before Wi-Fi turns off. Charging keeps the screen on with 5-second updates. Battery lifetime is not measured.

Hold yellow anywhere to open the nine-app scrollable launcher: USD/JPY, Aquarium, Battery, Wi-Fi Settings, Pomodoro, Weather, Paradise, Location, Steps. The list shows five rows; swipe up/down to scroll one row, click yellow to move down (auto-scrolling into view), click blue or tap a row to launch. In USD/JPY, short clicks/taps request updates; blue hold or touch hold opens setup. Other screens stop normal quote traffic; Weather and Location use their own network requests only while displayed.

Build with `rtk proxy pio run -d firmware`; see README.md for tests, upload commands and official sources. The current firmware identifies itself as `FW v1.6.7` on the Battery screen and in the USB `?` response. Hardware compilation and host tests are verified; actual hotspot connectivity and battery lifetime require physical testing after Wi-Fi setup.

On 2026-09-12, v1.1.1 passed the board build, existing host tests, USB upload and flash hash verification. Device serial diagnostics confirmed boot, home Wi-Fi, HTTPS HTTP 200/API status 5, and restoration to 80MHz. Live quotes remain unverified during API maintenance. Visual display, iPhone hotspot and battery lifetime remain unverified. These are historical v1.1.1 results. Open Battery from the launcher to see the installed version.

## v1.1.1 connection fix

TLS key exchange at 80MHz could starve CPU 0’s idle task and trigger watchdog resets after Wi-Fi connected. HTTPS calls now temporarily use 240MHz and restore the previous clock after client cleanup. Certificate verification and the watchdog remain enabled. API status 5 is displayed as `API MAINTENANCE`; failures retry every 30 seconds while awake. USB diagnostics include HTTP/API status and CPU MHz.

Hardware regression check (requires pyserial; opening USB may reset the device): `rtk proxy python firmware/test/serial_connection.py <port> 45`. It requires at least three connected, quote-ready samples and fails on crashes/repeated boots. During API maintenance, append `--allow-maintenance` to verify HTTP 200/API status 5 and restoration to 80MHz instead; this does not validate live quotes.

## Integrated apps

The aquarium includes nine fish, feeding, tap ripples, IMU motion, bubbles and the four-minute light cycle from [Medaka](https://github.com/KeijiTokunaga/m5stack-stopwatch-medaka), commit `887c6ff430a97aa6093403a9541e5973990d3fbd`. Yellow/blue clicks feed left/right; touch hold freezes/resumes lighting. After 60 seconds without activity it dims and renders at up to 5 fps without turning the screen off. The simulation pauses while another app is displayed and resumes on return.

[Pomodoro](https://github.com/KeijiTokunaga/m5stack-pomodoro), commit `eed0a0682518116887c4608da266fc40e915b7ce`, retains 25-minute focus, 5-minute breaks and a 15-minute break after four completed focus sessions. Yellow click or the central box starts/pauses; blue click resets the current phase while preserving the completed count; blue hold resets all Pomodoro state. Tap SOUND to toggle audio and NEXT to skip without earning a completed session. Yellow hold opens the launcher.

The timer continues in other apps and with the display asleep. A phase ends with three seconds of vibration and optional sound; the next phase waits paused. State is saved on actions/transitions and every 60 seconds while running. Reboot restores the saved state paused; powered-off time is not counted and up to about 60 seconds of progress can be lost.

Wi-Fi setup can be exited with yellow hold; its access point is stopped. With no saved network, setup opens at boot but offline apps remain accessible. Aquarium state and app selection are not persisted. IMU and speaker are initialized for the integrated apps; microphone and BLE remain unused.

v1.2.0: board build and host tests passed (launcher, quotes/energy, ten-minute aquarium stress, timer lifecycle). On 2026-09-13, USB upload and hash verification succeeded. Serial diagnostics confirmed v1.2.0 boot, home Wi-Fi, HTTP 200/API status 0 and live quotes; the 45-second check passed with 11 quote-ready samples and no crash. Integrated display/touch/buttons/IMU/sound/vibration remain unverified. See README.md for test commands.

## v1.2.2

The launcher uses English labels and Font4. In Pomodoro, significant lift/rotation wakes a dimmed or sleeping display without starting or pausing the timer. IMU samples every 50 ms require two consecutive acceleration deviations above 0.22g or angular speeds above 45 degrees/s. Normal 15-second dim and 30-second sleep timeouts resume after motion stops. Physical sensitivity remains unverified.

## v1.3.0

Location is the sixth app. After explicit consent, it sends nearby Wi-Fi BSSIDs, signal strengths and channels through an authenticated user-operated proxy to estimate location and display a Google Static Maps JPEG with the reported accuracy. SSIDs and Wi-Fi passwords are never sent. The URL-signing secret remains on the proxy; the API key in each signed map URL must be protected with API restrictions, signing and quotas. Coordinates and map images stay in device RAM only. See `proxy/README.md` for deployment. Host tests and the board build pass; live Google API and on-device visual verification remain pending.

## v1.5.0

Weather and Paradise from the previous integrated firmware are combined with Location in one build. Paradise includes care, growth, generations, mini games and dual-slot persistence; see `docs/paradise.md` (Japanese) for its controls and scope.

## Steps and scrolling app list (v1.6.0)

Hold yellow → Apps → **Steps**. The list shows five entries; swipe up/down to scroll one row. Yellow advances the selection and scrolls it into view; blue or a row tap opens the app.

Steps shows the cumulative count since reset. Counting continues in other apps and with the display off. Hold blue to reset. The count is saved every 60 seconds and on reset, then restored on reboot. Sudden power loss can lose approximately the last 60 seconds; no counting occurs while powered off. Sensor/storage failures appear on screen.

The pocket detector adapts its amplitude threshold and step interval to the incoming signal. A positive and negative half-wave and four rhythm-consistent candidates confirm a walking bout. Tap yellow to cycle sensitivity NORMAL → LOW → HIGH (saved across reboots). Cadence is displayed while walking.

See [research, algorithm and personal validation procedure (Japanese)](docs/steps-algorithm.md) and [validation notes](docs/steps-validation.md). Height, weight, sex and nationality are not converted into unsupported detection coefficients. Real walking accuracy remains unmeasured; rhythmic shaking can count, and 1–3-step bouts can be missed.

Check: `clang++ -std=c++17 -I firmware/src firmware/test/steps.cpp -o /tmp/steps-test && /tmp/steps-test`.

## v1.6.1 — Simple weather and power saving

Weather removes date and three-day forecasts and fetches current/today conditions only. Even while charging, dim after 15 idle seconds and turn the display off after 30 seconds. Weather requests and Wi-Fi stop while asleep; touch or a button wakes the display and requests fresh data, bypassing the 60-second retry limit. Ordinary tap/button refresh remains limited to once per minute, automatic refresh to 30 minutes while visible. Steps and timers continue. In-flight requests may take until timeout to finish.

## v1.6.3 — Morning, noon and evening weather

Three large icons beneath the clock show today’s hourly model forecast for 06:00, 12:00 and 18:00 JST, left to right, without labels. These are forecasts, not observation history. Only one day is fetched; yesterday’s icons are hidden and refreshed. Existing 30-second display sleep, touch-wake refresh and stationary pedometer polling remain. USB command `W` opens Weather.

## v1.6.4 — Larger weather clock

Removed the temperature display and enlarged the clock by 1.5×. Morning/noon/evening icons retain their shape, size and position.

## v1.6.5 — Pause Paradise outside its app

Paradise loads on first launch and saves once when leaving. Growth, periodic saves, alerts and minigames stop outside the app. Reopening returns home without simulating the closed or powered-off period; unfinished minigames are discarded. Display sleep while Paradise remains selected still allows growth.

## v1.6.6 — Wi-Fi setup timer fix & 9-app integration

Fixed a `uint32_t` underflow where `startPortal()` recorded `portalStarted = millis()` after `now = millis()` at the top of `loop()`, causing `now - portalStarted >= 120000` to immediately exit Wi-Fi Settings back to the Apps menu (and a matching `Energy::brightness()` underflow after `stopPortal()`). Integrated v1.6.0–v1.6.5 (Steps, scrollable launcher, Weather face, Paradise background pause) alongside Location and `proxy/` in a nine-app scrollable build (`FW v1.6.6`).

## v1.6.7 — SoftAP compatibility & captive portal

Fixed macOS/client join failures and `http://192.168.4.1` hangs when opening Wi-Fi setup. The setup AP now uses a session-unique SSID (`StopWatch-FX-XXXX`) to avoid stale Keychain credentials, fixes Channel 6 with 20 MHz bandwidth (`WIFI_BW_HT20`) and explicit `192.168.4.1` subnet configuration, disables Wi-Fi sleep and raises CPU to 240 MHz during setup, serves wildcard DNS + HTTP 302 captive-portal redirects (`DNSServer`), and keeps `PortalTimer` alive while a station remains connected (`FW v1.6.7`).
