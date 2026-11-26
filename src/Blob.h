// The Blob: a soft-body pet made of springy points.
//
// Physics: a ring of points moved with Verlet integration. Each step the ring
// is pulled back toward its rest shape (shape matching), neighbours keep their
// spacing, and an air-pressure term keeps the area constant. That combination
// makes it squish when it lands, wobble when dragged and spring back.
#pragma once
#include "Led.h"

class Blob {
 public:
  enum class Mood : uint8_t { Idle, Walk, Sleep, Held, Dizzy, Happy, Eat, Celebrate, Look };

  void begin(float x, float floorY, int screenW);
  void update(float dt);
  void draw(Canvas& g);  // draws in LED pixels (physics stays in screen px)

  // Touch
  bool hitTest(float x, float y) const;
  void grab(float x, float y);
  void dragTo(float x, float y);
  void release();
  bool isHeld() const { return held; }

  // Things that happen to it
  void pet();
  void celebrate();
  void dropFood(float x);
  void poke();                    // any interaction: wakes it
  void setNight(bool night) { isNight = night; }
  void setColor(uint32_t rgb888);
  void setHungry(float hunger01) { hunger = hunger01; }
  void setLookTarget(float x, float y, float seconds);

  float centerX() const { return cx; }
  float centerY() const { return cy; }
  Mood mood() const { return state; }
  bool hasFood() const { return food.active; }

  // Events for the stats screen; main.cpp reads and clears these.
  uint32_t evFlings = 0, evSteps = 0, evSnacks = 0, evPets = 0;

 private:
  static constexpr int N = 18;        // points in the ring
  static constexpr float R = 42.0f;   // rest radius (px)
  static constexpr int SUB = 3;       // physics substeps per frame

  struct P { float x, y, px, py; };
  P p[N];
  float restX[N], restY[N], restEdge[N];
  float grabW[N];
  float restArea = 0;

  float floorY = 312, W = 480;
  float cx = 0, cy = 0, vx = 0, vy = 0;  // centroid + its velocity (px/s)
  float minX, maxX, minY, maxY;

  bool held = false;
  float fingerX = 0, fingerY = 0, grabOffX = 0, grabOffY = 0;
  float releaseT = 99;  // seconds since released
  float lastImpact = 0;

  Mood state = Mood::Idle;
  float stateT = 0, timer = 2, stepT = 0, t = 0;
  float targetX = 240;
  float blinkT = 3, blink = 0;  // blink: 0 open .. 1 closed
  float lookX = 0, lookY = 0, lookTX = 0, lookTY = 0, lookHold = 0;
  float idleFor = 0;
  float hunger = 0;
  bool isNight = false;
  int jumpsLeft = 0;

  struct Food { bool active; float x, y, vy; } food = {false, 0, 0, 0};

  struct Particle { float x, y, vx, vy, life; uint8_t kind; };  // 0 heart, 1 Z, 2 star
  Particle parts[10];
  void spawn(uint8_t kind, float x, float y, float vx, float vy);

  uint32_t color = 0x5EE6B0;

  void setState(Mood m, float timerSec = 0);
  void think(float dt);
  void physicsStep(float h);
  void addVel(float vxps, float vyps, float h);
  void computeCentroid();
  float area() const;
  bool onGround() const { return maxY >= floorY - 1.0f; }
  void drawFace(Canvas& g, float s);
  void drawParticles(Canvas& g, float s);
};
