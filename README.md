# Bathroom Tracker 🐻

A little bear that sits on a bathroom door and tells you if it's free before you walk all the way there.

**Live site:** [dwayenn.github.io/brown_university-bathroom-tracker](https://dwayenn.github.io/brown_university-bathroom-tracker)

**Stack:** ESP32 (Arduino C++) · Google Apps Script · Google Sheets · HTML/CSS/JS on GitHub Pages

## See it

<!-- TODO: drop real photos in a media/ folder and swap these in -->
<!-- ![the bear on a door](media/bear-on-door.jpg) -->
<!-- ![the dashboard on a phone](media/dashboard.png) -->
<!-- ![door opening and the card flipping red](media/demo.gif) -->

_Photos and a demo gif coming soon._

## Why I built this

I've spent way too much time walking to a bathroom, knocking, waiting, and then walking to another floor. Shared bathrooms in dorms are basically a guessing game. So the idea was simple: what if you could just check your phone first?

This started as our final project for ENGN 0030 (Design Engineering module with Prof. Ian Gonsher) at Brown, and it turned into a full working system: hardware on the door, data in the cloud, and a live website anyone can open.

## How it works

```
door  →  ultrasonic sensor  →  ESP32  →  WiFi  →  Google Sheet  →  website
```

1. An ultrasonic sensor inside the bear measures the distance to the door frame. When the door opens, that distance changes.
2. The ESP32 figures out what that means (someone walked in, someone left, or the door's just being held open) and sends the new status over WiFi.
3. A Google Apps Script acts as a tiny API that saves the status to a Google Sheet.
4. The website checks that API every 5 seconds and shows each room as **green (vacant)**, **red (occupied)** or **yellow (held open)**.

The ESP32 and the website never talk to each other directly. They both go through the sheet, which made each piece easy to build and test on its own.

## The logic

My first version just flipped between occupied and vacant every time the door opened, then paused for 3 seconds. It worked, but it broke the second someone held the door open or the cleaning crew propped it.

So I rebuilt it as a **state machine**:

| State | What's happening | Next |
|---|---|---|
| VACANT | Nobody inside | Door opens → ENTERING |
| ENTERING | Someone's walking in | Door closes → OCCUPIED |
| OCCUPIED | Someone's inside | Door opens → EXITING |
| EXITING | Someone's walking out | Door closes → VACANT |
| HELD OPEN | Door open for 15+ sec (cleaning, propped) | Door closes → VACANT |

A few other things that make it reliable:
* **No hard coded pauses.** It checks the sensor every 60ms using `millis()` instead of `delay()`, so it never freezes.
* **Debouncing.** The door only counts as opened or closed after 3 readings in a row agree, so one bad reading doesn't flip the status.
* **Per room calibration.** Every door is different, so the critical distance (`CRIT_DIST`) is set per board in `bathroom_tracker.ino`. The sheet has a `crit_dist` column ready for it, but the firmware doesn't read it from there yet.

## Hardware

* ESP32 DevKit
* HC SR04 ultrasonic sensor (the "eyes" of the bear)
* LED (lights up when occupied, blinks when held open)
* 3D printed bear enclosure
* USB power bank

| Sensor pin | ESP32 pin |
|---|---|
| VCC | 3V3 |
| GND | GND |
| Trig | GPIO 5 |
| Echo | GPIO 18 |

LED goes on GPIO 4 through a 220Ω resistor.

## Software

* **Arduino (C++)** on the ESP32 for the sensor, state machine and WiFi
* **Google Apps Script** as a lightweight API in front of the sheet
* **Google Sheets** as the database
* **HTML, CSS and JavaScript** for the live dashboard, hosted on GitHub Pages

## What's in here

| File | What it does |
|---|---|
| `bathroom_tracker.ino` | ESP32 code: sensor, state machine and WiFi |
| `apps_script.gs` | The API that sits on top of the Google Sheet |
| `index.html` | The live dashboard |

## Running it yourself

1. Make a Google Sheet with a tab called `rooms` and the columns `room`, `crit_dist`, `status`, `last_updated`.
2. Paste `apps_script.gs` into Extensions > Apps Script, then deploy it as a web app with access set to **Anyone**.
3. Put your WiFi info, API URL and room name at the top of `bathroom_tracker.ino` and upload it to the ESP32.
4. Paste the API URL into `index.html` and open it.

## What I learned

* Moving a project from Arduino Uno to ESP32, and why voltage and pin choice actually matter (GPIO 9 and 10 crash the board)
* Designing around real behavior instead of the ideal case, like people holding doors and cleaning crews
* Connecting hardware to the cloud and building a full pipeline from a sensor to a phone screen
* Debugging across hardware, firmware and web all at once

## Status

**Working now**
* One tracker running end to end: sensor → ESP32 → sheet → live site
* State machine with debouncing and held open detection
* Live dashboard that refreshes every 5 seconds

**Known limits**
* It can't tell someone opening the door without going in
* The API is public, so anyone with the URL can change a status
* Calibration lives in the code, not the sheet

## What's next

* **Telling people apart from the door.** Right now if someone opens the door and doesn't go in, it thinks they did. A second sensor inside could fix that.
* **Locking down the API** so only the trackers can update the sheet.
* **Reading `crit_dist` from the sheet** so a room can be recalibrated without reflashing the board.
* **Battery life**, using the ESP32's deep sleep between checks.
* **Rolling it out** to every bathroom on a floor so you can see them all at once.

## Credits

Everything in this repo (the electronics, firmware, API and website) was built by me, Dwayne Edwards. I also designed the bear enclosure in CAD and 3D printed it. This was an ENGN 0030 group project, and my teammates painted the final bear and helped test the breadboard prototype.

Built with help from Claude (Anthropic) for parts of the code and debugging.
