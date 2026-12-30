# Changelog

## 4.6.1

- Program: the ROUTES page no longer waits for the maps still being downloaded or converted.
- Program: areas left halfway when the program is closed continue by themselves at the next start, without downloading again a file that is already complete.
- Program: closing the program also stops the conversion in progress.

## 4.6.0

- Program: new ROUTES page. Search a place or click the map, add up to nine stops, compare fastest, toll-free and cheapest route, then save it. The page runs the navigator's own engine (compiled to WebAssembly), so map, search and routes are the same as on the device.
- Saved routes are copied to the navigator when it is connected, and appear in DESTINATION > Saved routes.
- Navigator: guidance stop by stop, across areas too; tap the top bar twice to skip a stop.
- Navigator: after a recalculation the chosen kind of route (cheapest too) is kept.

## 4.5.0

- Navigator: new touch screen calibration with our own graphics, which replaces the system one that did not open. Five targets, an accuracy check and a free test before saving.
- If the touch is too far off to use the menus, keep a finger still on the home screen for 8 seconds to start it.

## 4.4.0

- Several areas on the navigator at the same time, linked together: the app knows where the roads cross from one area to the next and changes area by itself while driving.
- Routes across areas: total time, distance and toll in the preview, then guidance continues in the next area.
- The search covers all the areas on the card.
- Program: choose which areas to keep on the navigator; it copies the new ones, removes the others and links them.
- Better road matching on long motorway sections (maps are converted again once).

## 4.3.1

- Program: if an older version is still running in the background, it is closed and replaced, so it can no longer put the old app back on the navigator.
- Program: the app on the navigator is updated as soon as the navigator is connected, even without copying a map.
- Navigator: searching a city lists the city first, even when it is far away.

## 4.3.0

- Navigator: much smoother address keyboard. Keys react on touch, only the pressed key is redrawn and the search runs in small steps with fewer reads from the SD card.
- Navigator: the toll of the selected route is shown on its own line in the preview and stays on the map during guidance.
- Navigator: one single page of navigation settings with a "Back to home" button; signs, voice, sounds and simulation moved to the system settings.

## 4.2.0

- First release: a second life for the SkyWay NAVI-3545, with a real program for Windows and macOS.
- Downloads OpenStreetMap maps for any country, converts them and copies them to the navigator.
- Installs the DrittoLi app 4.2, voices, road signs, tolls, date and time on the navigator.
- Can start with the computer and update the map when the navigator is connected.
- GPS screen on the navigator with the signal of each satellite and a full restart of the receiver.
