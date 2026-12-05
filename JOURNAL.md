---
title: "Desk Buddy"
author: "Saikrish"
description: "A tiny pixel-style desk screen with a clock, weather and focus timer, plus a squishy pet blob you can fling around"
created_at: "2026-11-23"
---

# November 23: Brainstormed the idea

I spent around 2 hours just trying to come up with ideas. My first page had three ideas:
- Flight radar: shows flight numbers nearby and how far away they are (like EK125, 270 km).
- Desk help: a little screen with the time and some info on it.
- Song player: shows the album cover and song name.

I picked the desk helper because I'd actually use it every day. Then I started adding features to it as I went: the date over the clock, a stand so it leans back on the desk, a rotating wheel on the side to switch screens, and a timer screen. My favourite idea was a little blob that lives on the screen that you can throw around when you're mad. I ran into some pen issues, but nevertheless came out with the final idea.

![brainstorm ideas: flight radar, desk help, song player](docs/images/journal/brainstorm-ideas.jpg)

**Total time spent: 1 hour**

# November 24: Planning the parts

Started planning which supplies to use. I wanted the screen to be really small, around 8 by 5 cm, so it fits on my desk without taking space. I was thinking about multiple screens, which one to actually use, and which were the cheapest. I also needed a board with WiFi, so it could get the time and weather from the internet by itself.

![Desk Buddy sketch: clock, stand, throwable blob, timer, rotate wheel](docs/images/journal/desk-buddy-sketch.jpg)

**Total time spent: 2 hours**

# November 25: Blob physics

I started planning out how to actually make the blob physics, its emotions and its features (kind of like a game). I wanted it to walk around slowly on its own, sleep at night, and squish and bounce when you grab it and throw it. I used a bit of AI here to learn how to actually make the physics.

What I learned: the blob is a ring of points connected by springs, like a jelly. Every frame, gravity pulls the points down, springs keep them next to each other, and a "pressure" force pushes them outward so the blob keeps its size when it gets squished. When you drag it, the points near your finger get pulled harder than the ones far away, which makes it stretch.

![blob](docs/images/blob-grabbed.png)

**Total time spent: 1 hour**

# November 26: Coding the whole project

This was the big day. Since this is my first time making a project like this, AI helped me throughout the way, mostly with writing the code and explaining how things work.

Hardware decisions
- Board: ESP32-S3 N16R8. It has 16 MB of flash and 8 MB of PSRAM (extra RAM). I need the PSRAM because the whole 480x320 frame is drawn in memory first (480 × 320 × 2 bytes = about 300 KB) and then sent to the screen in one go, so nothing flickers. That doesn't fit in the chip's normal RAM. It also has WiFi built in for the time and weather.
- Screen: 3.5" ST7796S, 320x480, with FT6336U capacitive touch. The ST7796S takes 16-bit colour over SPI at 80 MHz, so a full frame takes about 31 ms, which is around 30 fps. The similar ILI9488 screen has to be sent 24-bit colour over SPI, so it's about half as fast. The touch chip is separate and talks over I2C (address 0x38).
- Knob: EC11 rotary encoder with a push button, for switching screens without touching the glass.
- Passive buzzer for the timer beeps. It has to be passive so it can play different notes.
- Pins: screen SPI on GPIO 12 (SCK), 11 (MOSI), 13 (MISO), 10 (CS), 9 (DC), 14 (RST) and 21 (backlight). Touch I2C on GPIO 8 (SDA), 18 (SCL), 17 (INT) and 16 (RST). Encoder on GPIO 4, 5 and 6, and the buzzer on GPIO 7. I learned to stay away from GPIO 35–37 because the PSRAM uses them on N16R8 boards.

Software setup
- Written in C++ with PlatformIO (Arduino framework). LovyanGFX drives the screen and touch, ArduinoJson reads the weather data, and WiFiManager handles WiFi setup.
- WiFi setup: on first boot it makes its own hotspot called "DisplayBuddy-Setup". You join it on your phone and pick your home WiFi.
- Time: comes from the internet (NTP). The time zone comes from whichever city you choose.
- Weather: from Open-Meteo, which is free and needs no API key, every 15 minutes. If you leave the city empty, it guesses your location from your internet connection.
- The internet stuff runs on the ESP32's second CPU core, so a slow weather download never freezes the blob animation.
- Settings page: the device runs a tiny website at blob.local where you set the city, 12h/24h, °C/°F, the blob's colour and name, the timer lengths and your to-dos. Everything saves to the ESP32's flash, so it survives unplugging.
- The knob is read with interrupts, so no turns get missed, and holding the button goes back to the clock.
- Touch: if you touch the blob, you grab it. If you swipe more than 30 px sideways, it changes screen. A quick tap on the blob pets it, and holding for 0.7 s is a long press.

The six screens: clock with date and a seconds bar, weather (now plus 3 days), a Pomodoro focus timer (25/5 minutes), a calendar, Blob's stats (happy, full, energy, with Feed and Play buttons) and a quote + to-do list.

Blob's physics, in detail
- Blob is a ring of 18 points moved with "Verlet integration", where each point remembers where it was last frame and that difference is its speed. The physics runs 3 times per frame so it stays stable.
- Every step: gravity (1400 px/s²), springs between neighbouring points, "shape matching" that pulls each point back toward the resting jelly shape, and pressure that keeps the area the same when it's squished.
- Shape matching ignores rotation, so Blob's face always stays upright even when you spin it around.
- The walls and floor bounce it back at 35% speed with some friction. If it hits a wall faster than 1300 px/s within 2 seconds of being thrown, it gets dizzy (X eyes and stars).
- It walks by doing little hops toward a random spot. It looks around, blinks every 2.5–5.5 seconds, falls asleep at night (22:00–07:00) or after 5 minutes alone, and hops over to eat food when you press Feed.
- Hunger goes up slowly (it gets hungry after about 8 hours), energy drops while it's awake and refills while it sleeps, and petting it makes it happier.

I didn't like the first look. The first version had a normal smooth font and the blob looked like a dumpling. I showed an example of an LED matrix desk clock and asked for everything to be pixelated, and for the blob to be a jelly slime with a paper texture.
- Everything now draws onto a tiny 120 × 80 canvas, where each pixel is one "LED". Then each LED gets blown up into a 4 × 4 dot on the real screen, with dimmer corners to make it round, a faint glow in the gap, and dark grey dots where the LED is off.
- I made two pixel fonts (5×7 and a tiny 3×5) by drawing each letter with # symbols in a Python script that generates the font file.
- The blob's paper texture comes from filling it one LED at a time, with a darker rim, random lighter and darker specks, and a rough torn edge. The specks use a fixed noise pattern tied to the blob's centre, so the texture moves with the blob instead of flickering.

Bugs: while testing in a browser simulator (a web version of the screen I can play with before the parts arrive), the blob kept floating up to the ceiling. It turned out that making its bottom flat shifted the shape off-centre, so every physics step pushed it up a bit. Re-centring the shape fixed it.

Getting it to compile took forever. The ESP32 tools took about 45 minutes to download, and then Windows gave a "path too long" error until the build folder was moved to a shorter path. After that it compiled with no errors or warnings, using 18% of RAM (58 KB) and 18% of flash (1.18 MB).

![clock screen](docs/images/screen-clock.png)

**Total time spent: 1 hour**

# November 27: Getting it ready for Forge

Forge has a checklist, and my repo was failing a lot of it. With AI's help I:
- Took screenshots of every screen from the simulator and put them in the README.
- Made a parts list (BOM) with prices.
- Made a wiring diagram that shows which wire goes from the screen, knob and buzzer to which ESP32 pin.
- Designed a 3D-printable case in code (Python with the manifold3d library, which outputs STL files). It's 128.6 × 67.6 × 30 mm, with 2.4 mm walls and a 0.4 mm gap around the screen so it fits after printing. It has three parts:
  - Front shell: a 75 × 50 mm window for the screen, a 7.4 mm hole for the knob's thread, a USB-C slot in the bottom and two screw posts for M3 screws.
  - Back lid: press-fits in with a lip, and has vent slots plus small holes so you can hear the buzzer.
  - Stand: a wedge that tilts it back about 15° on the desk, like in my sketch.
- Added my notebook sketches to this journal.

A weird bug: the README's ° and × symbols were saved in the wrong text format, so they would have shown up as garbage on GitHub. That got fixed too.

![case parts](docs/images/case-preview.png)

**Total time spent: 1 hour**

# November 28: Choosing the real parts

The Forge check wanted a link and price for every part, and an editable CAD file, so I added an OpenSCAD version of the case and started shopping. I wanted to buy only from Amazon, so I went through listings and checked each one:
- The ESP32 board had to say N16R8 (16 MB storage + 8 MB extra memory), or the screen won't work.
- For the screen, I compared a 3.5 inch IPS one and a 4 inch TN one. I picked the 3.5 inch because it's smaller and IPS looks good from the side, while TN looks washed out.
- The buzzer had to be "passive" so it can play different beeps.

My Amazon cart came to $67.21 with free shipping. I also checked AliExpress: the board was way cheaper there, but shipping the screen to Dubai cost more than the screen, so Amazon was cheaper for it. I also made renders of what the finished device will look like.

![front render](docs/images/render-front.png)

**Total time spent: 1 hour**
