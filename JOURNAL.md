---
title: "Desk Buddy"
author: "Saikrish"
description: "A tiny desk screen built on an ESP32-S3 with a 3.5-inch touch screen, styled like a glowing pixel LED matrix. Swipe or turn the knob to switch between a clock, live weather, a Pomodoro focus timer, a calendar, and a quote + to-do list. A squishy jelly pet called Blob lives at the bottom of the screen. It wanders around and sleeps, and you can grab it and fling it around when you're bored."
created_at: "2026-11-23"
---

# November 23: Brainstormed the idea

I spent around 2 hours just trying to come up with ideas, and then I got the idea for Desk Buddy. I added more features as I went. I ran into some pen issues, but nevertheless came out with the final idea.

![brainstorm ideas: flight radar, desk help, song player](docs/images/journal/brainstorm-ideas.jpg)

**Total time spent: 1 hour**

# November 24: Coding and picking parts

Started coding and started planning which supplies to use. I was thinking about multiple screens, which one to actually use, and which were the cheapest.

![Desk Buddy sketch: clock, stand, throwable blob, timer, rotate wheel](docs/images/journal/desk-buddy-sketch.jpg)

**Total time spent: 2 hours**

# November 25: Blob physics

I started planning out how to actually make the blob physics, its emotions and its features (kind of like a game). I used a bit of AI here to learn how to actually make the physics.

![blob](docs/images/blob-grabbed.png)

**Total time spent: 1 hour**

# November 26: Finished coding the project

This was the big day. Since this is my first time making a project like this, AI helped me throughout the way, mostly with writing the code and explaining how things work.

I changed the whole look to a pixel LED style, like those LED matrix desk clocks, and made the blob a jelly slime with a paper texture. While testing in a browser simulator, the blob kept floating up to the ceiling. It turned out that making its bottom flat shifted the shape off-centre, so every physics step pushed it up a bit. After fixing that, it walks, gets dizzy when you throw it into a wall, eats snacks and sleeps at night.

Getting it to compile took forever. The ESP32 tools took about 45 minutes to download, and then Windows gave a "path too long" error until the build folder was moved. After that it compiled with no errors.

![clock screen](docs/images/screen-clock.png)

**Total time spent: 1 hour**
