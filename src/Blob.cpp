#include "Blob.h"
#include <math.h>

// ---- Tuning (the simulator in /simulator uses the same numbers) ----
static constexpr float GRAVITY = 1400.0f;    // px/s^2
static constexpr float DAMPING = 0.998f;     // air drag per substep
static constexpr float K_SHAPE = 0.032f;     // pull back to rest shape (lower = jellier)
static constexpr float K_SHAPE_HELD = 0.02f;
static constexpr float K_EDGE = 0.5f;        // neighbour spacing
static constexpr float K_PRESSURE = 0.6f;    // keep area
static constexpr float K_GRAB = 0.22f;       // how hard the finger pulls
static constexpr float BOUNCE = 0.35f;
static constexpr float FRICTION = 0.15f;     // ground friction per substep
static constexpr float MAX_SPEED = 2600.0f;  // px/s per point

static float frand(float a, float b) { return a + (b - a) * (float)random(0, 10001) / 10000.0f; }
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void Blob::begin(float x, float floorY_, int screenW) {
  floorY = floorY_;
  W = (float)screenW;
  for (int i = 0; i < N; i++) {
    float a = (float)i / N * 2.0f * (float)M_PI - (float)M_PI / 2;
    float rx = cosf(a) * R * 1.35f;  // wide, low slime shape
    float ry = sinf(a) * R * 0.8f;
    if (ry > R * 0.45f) ry = R * 0.45f;  // flat bottom where it sits
    restX[i] = rx;
    restY[i] = ry;
  }
  // Re-centre the rest shape on its centroid, otherwise shape matching would
  // keep nudging the whole blob (the flat bottom shifts the average upward).
  float mx = 0, my = 0;
  for (int i = 0; i < N; i++) { mx += restX[i]; my += restY[i]; }
  for (int i = 0; i < N; i++) { restX[i] -= mx / N; restY[i] -= my / N; }
  for (int i = 0; i < N; i++) {
    int j = (i + 1) % N;
    restEdge[i] = hypotf(restX[j] - restX[i], restY[j] - restY[i]);
  }
  float a = 0;
  for (int i = 0; i < N; i++) {
    int j = (i + 1) % N;
    a += restX[i] * restY[j] - restX[j] * restY[i];
  }
  restArea = fabsf(a) * 0.5f;
  float startY = floorY - R * 0.7f;
  for (int i = 0; i < N; i++) {
    p[i].x = p[i].px = x + restX[i];
    p[i].y = p[i].py = startY + restY[i];
  }
  for (auto& q : parts) q.life = 0;
  computeCentroid();
  setColor(0x5EE6B0);
  setState(Mood::Idle, 2.0f);
}

void Blob::setColor(uint32_t rgb) { color = rgb; }

float Blob::area() const {
  float a = 0;
  for (int i = 0; i < N; i++) {
    int j = (i + 1) % N;
    a += p[i].x * p[j].y - p[j].x * p[i].y;
  }
  return fabsf(a) * 0.5f;
}

void Blob::computeCentroid() {
  float sx = 0, sy = 0;
  minX = minY = 1e9f;
  maxX = maxY = -1e9f;
  for (int i = 0; i < N; i++) {
    sx += p[i].x;
    sy += p[i].y;
    minX = fminf(minX, p[i].x);
    maxX = fmaxf(maxX, p[i].x);
    minY = fminf(minY, p[i].y);
    maxY = fmaxf(maxY, p[i].y);
  }
  cx = sx / N;
  cy = sy / N;
}

// Add a velocity (px/s) to every point. h = substep length.
void Blob::addVel(float vxps, float vyps, float h) {
  for (int i = 0; i < N; i++) {
    p[i].px -= vxps * h;
    p[i].py -= vyps * h;
  }
}

void Blob::physicsStep(float h) {
  const float maxD = MAX_SPEED * h;
  // 1. Verlet integrate
  for (int i = 0; i < N; i++) {
    float dx = (p[i].x - p[i].px) * DAMPING;
    float dy = (p[i].y - p[i].py) * DAMPING;
    float d = hypotf(dx, dy);
    if (d > maxD) { dx *= maxD / d; dy *= maxD / d; }
    p[i].px = p[i].x;
    p[i].py = p[i].y;
    p[i].x += dx;
    p[i].y += dy + GRAVITY * h * h;
  }

  // 2. Finger pull (moves points without touching px/py, so it becomes
  //    velocity: that is what makes a fling keep flying after release)
  if (held) {
    computeCentroid();
    float tx = fingerX - grabOffX, ty = fingerY - grabOffY;
    float dx = tx - cx, dy = ty - cy;
    for (int i = 0; i < N; i++) {
      p[i].x += dx * K_GRAB * grabW[i];
      p[i].y += dy * K_GRAB * grabW[i];
    }
  }

  // 3. Constraints
  float breathe = (state == Mood::Sleep) ? 0.045f * sinf(t * 1.6f) : 0.02f * sinf(t * 2.2f);
  float sx = 1.0f - breathe * 0.5f, sy = 1.0f + breathe;
  float kShape = held ? K_SHAPE_HELD : K_SHAPE;
  for (int it = 0; it < 3; it++) {
    computeCentroid();
    // shape matching (no rotation, so the face always stays upright)
    for (int i = 0; i < N; i++) {
      float tx = cx + restX[i] * sx, ty = cy + restY[i] * sy;
      p[i].x += (tx - p[i].x) * kShape;
      p[i].y += (ty - p[i].y) * kShape;
    }
    // neighbour springs
    for (int i = 0; i < N; i++) {
      int j = (i + 1) % N;
      float dx = p[j].x - p[i].x, dy = p[j].y - p[i].y;
      float d = hypotf(dx, dy);
      if (d < 0.001f) continue;
      float diff = (d - restEdge[i]) / d * 0.5f * K_EDGE;
      p[i].x += dx * diff;
      p[i].y += dy * diff;
      p[j].x -= dx * diff;
      p[j].y -= dy * diff;
    }
    // pressure: push points outward if squashed, inward if stretched
    float A = area();
    float perim = 0;
    for (int i = 0; i < N; i++) perim += restEdge[i];
    float push = (restArea * sx * sy - A) / perim * K_PRESSURE;
    for (int i = 0; i < N; i++) {
      float nx = p[i].x - cx, ny = p[i].y - cy;
      float d = hypotf(nx, ny);
      if (d < 0.001f) continue;
      p[i].x += nx / d * push;
      p[i].y += ny / d * push;
    }
  }

  // 4. Walls, floor, ceiling
  for (int i = 0; i < N; i++) {
    P& q = p[i];
    if (q.y > floorY) {
      float v = q.y - q.py;
      lastImpact = fmaxf(lastImpact, v / h);
      q.y = floorY;
      q.py = q.y + v * BOUNCE;
      float vxx = q.x - q.px;
      q.px = q.x - vxx * (1.0f - FRICTION);
    }
    if (q.y < 2) {
      float v = q.y - q.py;
      q.y = 2;
      q.py = q.y + v * BOUNCE;
    }
    if (q.x < 2) {
      float v = q.x - q.px;
      lastImpact = fmaxf(lastImpact, -v / h);
      q.x = 2;
      q.px = q.x + v * BOUNCE;
    }
    if (q.x > W - 2) {
      float v = q.x - q.px;
      lastImpact = fmaxf(lastImpact, v / h);
      q.x = W - 2;
      q.px = q.x + v * BOUNCE;
    }
  }
}

void Blob::update(float dt) {
  dt = clampf(dt, 0.001f, 1.0f / 20.0f);
  float h = dt / SUB;
  float ocx = cx, ocy = cy;
  lastImpact = 0;
  for (int s = 0; s < SUB; s++) physicsStep(h);
  computeCentroid();
  vx = (cx - ocx) / dt;
  vy = (cy - ocy) / dt;

  // A hard smack into a wall/floor right after a fling makes it dizzy.
  if (!held && releaseT < 2.0f && lastImpact > 1300.0f && state != Mood::Dizzy) {
    setState(Mood::Dizzy, 2.2f);
  }
  think(dt);

  // Food pellet
  if (food.active) {
    food.vy += GRAVITY * dt;
    food.y += food.vy * dt;
    if (food.y > floorY - 6) {
      food.y = floorY - 6;
      food.vy = (fabsf(food.vy) < 80) ? 0 : -food.vy * 0.35f;
    }
  }
  // Particles
  for (auto& q : parts) {
    if (q.life <= 0) continue;
    q.life -= dt;
    q.x += q.vx * dt;
    q.y += q.vy * dt;
  }
}

void Blob::setState(Mood m, float timerSec) {
  state = m;
  stateT = 0;
  timer = timerSec;
}

void Blob::spawn(uint8_t kind, float x, float y, float pvx, float pvy) {
  for (auto& q : parts) {
    if (q.life > 0) continue;
    q = {x, y, pvx, pvy, kind == 1 ? 2.2f : 1.2f, kind};
    return;
  }
}

void Blob::think(float dt) {
  t += dt;
  stateT += dt;
  releaseT += dt;
  idleFor += dt;
  if (lookHold > 0) lookHold -= dt;
  float h = dt / SUB;

  // Blinking
  if (blink > 0) blink = fmaxf(0, blink - dt / 0.16f);
  blinkT -= dt;
  if (blinkT <= 0) {
    blink = 1;
    blinkT = frand(2.5f, 5.5f);
  }

  float defLX = 0, defLY = 0;
  switch (state) {
    case Mood::Idle: {
      timer -= dt;
      if (food.active) { setState(Mood::Eat); break; }
      if ((isNight && idleFor > 20) || idleFor > 300) { setState(Mood::Sleep); break; }
      if (timer <= 0) {
        float r = frand(0, 1);
        if (r < 0.6f) {
          do { targetX = frand(R + 20, W - R - 20); } while (fabsf(targetX - cx) < 60);
          setState(Mood::Walk);
          stepT = 0.2f;
        } else if (r < 0.8f) {
          setState(Mood::Look, 2.0f);
        } else {
          if (onGround()) addVel(0, -260, h);
          timer = frand(2, 5);
        }
      }
      defLX = sinf(t * 0.7f) * 0.3f;
      break;
    }
    case Mood::Walk:
    case Mood::Eat: {
      bool eating = state == Mood::Eat;
      if (!eating && food.active) { setState(Mood::Eat); break; }
      if (eating && !food.active) { setState(Mood::Idle, 1); break; }
      float tx = eating ? food.x : targetX;
      float dx = tx - cx;
      float dir = dx > 0 ? 1.0f : -1.0f;
      defLX = dir;
      defLY = eating ? 0.5f : 0.1f;
      if (eating && fabsf(dx) < R * 0.8f && food.y >= floorY - 10) {
        food.active = false;
        evSnacks++;
        for (int k = 0; k < 3; k++) spawn(0, cx + frand(-15, 15), minY, frand(-20, 20), -60);
        setState(Mood::Happy, 1.0f);
        jumpsLeft = 2;
        break;
      }
      if (!eating && fabsf(dx) < 10) { setState(Mood::Idle, frand(2, 6)); break; }
      stepT -= dt;
      if (stepT <= 0 && onGround()) {
        float speed = eating ? 130.0f : 90.0f;
        addVel(dir * fminf(speed, fabsf(dx) * 3 + 30), eating ? -200.0f : -170.0f, h);
        stepT = eating ? 0.38f : 0.5f;
        evSteps++;
      }
      break;
    }
    case Mood::Look:
      timer -= dt;
      defLX = sinf(stateT * 2.2f);
      defLY = -0.2f;
      if (timer <= 0) setState(Mood::Idle, frand(1, 4));
      break;
    case Mood::Sleep:
      defLY = 0.4f;
      if (fmodf(stateT, 1.4f) < dt) spawn(1, cx + R * 0.5f, minY, 12, -22);
      if (idleFor < 1) setState(Mood::Idle, 1);
      break;
    case Mood::Held:
      defLX = clampf(vx / 600.0f, -1, 1);
      defLY = clampf(vy / 600.0f, -1, 1);
      break;
    case Mood::Dizzy:
      timer -= dt;
      if (fmodf(stateT, 0.35f) < dt) spawn(2, cx + cosf(t * 5) * R, minY - 6, cosf(t * 5) * 30, -15);
      if (timer <= 0) setState(Mood::Idle, 1.5f);
      break;
    case Mood::Happy:
    case Mood::Celebrate: {
      bool big = state == Mood::Celebrate;
      timer -= dt;
      if (jumpsLeft > 0 && onGround() && stateT > 0.15f) {
        addVel(0, big ? -520.0f : -330.0f, h);
        jumpsLeft--;
        stateT = 0;
        spawn(big ? 2 : 0, cx + frand(-20, 20), minY, frand(-30, 30), -70);
      }
      if (jumpsLeft == 0 && onGround() && timer <= 0) setState(Mood::Idle, frand(2, 4));
      break;
    }
  }

  // Eyes follow the look target
  float tx = lookHold > 0 ? lookTX : defLX;
  float ty = lookHold > 0 ? lookTY : defLY;
  float k = clampf(dt * 8, 0, 1);
  lookX += (tx - lookX) * k;
  lookY += (ty - lookY) * k;
}

// ---------------- Interaction ----------------
bool Blob::hitTest(float x, float y) const {
  float rx = fmaxf((maxX - minX) * 0.5f, R) + 14;
  float ry = fmaxf((maxY - minY) * 0.5f, R) + 14;
  float dx = (x - cx) / rx, dy = (y - cy) / ry;
  return dx * dx + dy * dy <= 1.0f;
}

void Blob::grab(float x, float y) {
  poke();
  held = true;
  fingerX = x;
  fingerY = y;
  grabOffX = x - cx;
  grabOffY = y - cy;
  for (int i = 0; i < N; i++) {
    float d = hypotf(p[i].x - x, p[i].y - y) / (2 * R);
    grabW[i] = 1.0f - 0.6f * clampf(d, 0, 1);
  }
  setState(Mood::Held);
}

void Blob::dragTo(float x, float y) {
  fingerX = x;
  fingerY = y;
  idleFor = 0;
}

void Blob::release() {
  if (!held) return;
  held = false;
  releaseT = 0;
  if (hypotf(vx, vy) > 700) evFlings++;
  setState(Mood::Idle, 1.5f);
}

void Blob::poke() {
  idleFor = 0;
  if (state == Mood::Sleep) setState(Mood::Idle, 1);
}

void Blob::pet() {
  poke();
  evPets++;
  setState(Mood::Happy, 0.6f);
  jumpsLeft = 2;
  for (int k = 0; k < 3; k++) spawn(0, cx + frand(-20, 20), minY - 4, frand(-25, 25), frand(-80, -50));
}

void Blob::celebrate() {
  poke();
  setState(Mood::Celebrate, 0.5f);
  jumpsLeft = 4;
}

void Blob::dropFood(float x) {
  poke();
  food = {true, clampf(x, 20, W - 20), 10, 0};
}

void Blob::setLookTarget(float x, float y, float seconds) {
  float dx = x - cx, dy = y - cy;
  float d = hypotf(dx, dy);
  if (d < 1) d = 1;
  lookTX = dx / d;
  lookTY = dy / d;
  lookHold = seconds;
}

// ---------------- Drawing (LED pixels) ----------------
// The blob is filled cell by cell so it can get a paper-like texture:
// flat colour, random grain specks, a darker rim and a slightly torn edge.
// The grain is tied to the blob's centre, so it moves with the blob.

static void put(Canvas& g, int x, int y, uint32_t rgb) {
  if (x >= 0 && y >= 0 && x < LW && y < LH) g.drawPixel(x, y, C565(rgb));
}

static bool insidePoly(const float* xs, const float* ys, int n, float x, float y) {
  bool in = false;
  for (int i = 0, j = n - 1; i < n; j = i++) {
    if ((ys[i] > y) != (ys[j] > y) && x < (xs[j] - xs[i]) * (y - ys[i]) / (ys[j] - ys[i]) + xs[i]) in = !in;
  }
  return in;
}

void Blob::draw(Canvas& g) {
  const float s = 1.0f / CELL;  // screen px -> LED
  const int MAXB = 64;
  static uint8_t mask[MAXB * MAXB];

  // Smooth outline (Catmull-Rom), in LED units
  constexpr int SUBD = 3, M = N * SUBD;
  static float sx[M], sy[M];
  for (int i = 0; i < N; i++) {
    const P& p0 = p[(i + N - 1) % N];
    const P& p1 = p[i];
    const P& p2 = p[(i + 1) % N];
    const P& p3 = p[(i + 2) % N];
    for (int k = 0; k < SUBD; k++) {
      float u = (float)k / SUBD, u2 = u * u, u3 = u2 * u;
      sx[i * SUBD + k] = s * 0.5f * (2 * p1.x + (-p0.x + p2.x) * u + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * u2 +
                                     (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * u3);
      sy[i * SUBD + k] = s * 0.5f * (2 * p1.y + (-p0.y + p2.y) * u + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * u2 +
                                     (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * u3);
    }
  }

  // Shadow on the floor (shrinks as it flies up)
  float lift = fminf(fmaxf((floorY - maxY) / 160.0f, 0), 0.8f);
  int sw = (int)((maxX - minX) * s * 0.5f * (1 - lift));
  for (int x = (int)(cx * s) - sw; x <= (int)(cx * s) + sw; x++) put(g, x, FLOOR_LED + 1, 0x24242C);

  int x0 = (int)floorf(minX * s) - 1, y0 = (int)floorf(minY * s) - 1;
  int bw = (int)ceilf(maxX * s) - x0 + 2, bh = (int)ceilf(maxY * s) - y0 + 2;
  if (bw > MAXB) bw = MAXB;
  if (bh > MAXB) bh = MAXB;
  for (int y = 0; y < bh; y++)
    for (int x = 0; x < bw; x++) mask[y * MAXB + x] = insidePoly(sx, sy, M, x0 + x + 0.5f, y0 + y + 0.5f);
  auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < bw && y < bh && mask[y * MAXB + x]; };

  const uint32_t base = color, rim = mix888(color, 0x000000, 0.42f), grainD = mix888(color, 0x000000, 0.2f),
                 grainL = mix888(color, 0xFFFFFF, 0.45f), shine = mix888(color, 0xFFFFFF, 0.6f),
                 under = mix888(color, 0x000000, 0.1f);
  int ccx = (int)lroundf(cx * s), ccy = (int)lroundf(cy * s);
  float wL = (maxX - minX) * s, hL = (maxY - minY) * s;
  for (int y = 0; y < bh; y++) {
    for (int x = 0; x < bw; x++) {
      int gx = x0 + x, gy = y0 + y, rx = gx - ccx, ry = gy - ccy;
      float n = hash01(rx, ry);
      if (in(x, y)) {
        bool edge = !in(x - 1, y) || !in(x + 1, y) || !in(x, y - 1) || !in(x, y + 1);
        uint32_t c = base;
        if (edge) c = rim;
        else if (rx < -wL * 0.12f && rx > -wL * 0.36f && ry < -hL * 0.12f && ry > -hL * 0.42f) c = n > 0.25f ? shine : grainL;
        else if (n < 0.07f) c = grainD;          // paper fibres
        else if (n > 0.93f) c = grainL;          // light specks
        else if (ry > hL * 0.2f) c = under;      // slightly darker belly
        put(g, gx, gy, c);
      } else if ((in(x - 1, y) || in(x + 1, y) || in(x, y - 1) || in(x, y + 1)) && ry < hL * 0.3f && hash01(rx * 3 + 17, ry * 5 + 3) < 0.28f) {
        put(g, gx, gy, rim);  // torn-paper edge
      }
    }
  }

  drawFace(g, s);

  if (food.active) {
    int fx = (int)(food.x * s), fy = (int)(food.y * s);
    put(g, fx, fy, Pal::ORANGE); put(g, fx + 1, fy, 0xC8642A);
    put(g, fx, fy + 1, 0xC8642A); put(g, fx + 1, fy + 1, Pal::ORANGE);
  }
  drawParticles(g, s);
}

void Blob::drawFace(Canvas& g, float s) {
  const uint32_t ink = 0x000000;  // unlit LEDs read as black
  float wL = (maxX - minX) * s, hL = (maxY - minY) * s;
  int fx = (int)lroundf(cx * s + lookX * wL * 0.08f + fminf(fmaxf(vx * 0.001f, -1), 1));
  int fy = (int)lroundf(cy * s - hL * 0.08f + lookY * 1.2f);
  int ex = (int)fmaxf(3, lroundf(wL * 0.2f));
  bool happy = state == Mood::Happy || state == Mood::Celebrate;
  auto dot = [&](int x, int y, uint32_t c) {
    if (x >= 0 && y >= 0 && x < LW && y < LH) g.drawPixel(x, y, c == 0 ? (uint16_t)0 : C565(c));
  };

  if (happy || state == Mood::Held) {  // blush
    dot(fx - ex - 3, fy + 2, Pal::PINK); dot(fx - ex - 2, fy + 2, Pal::PINK);
    dot(fx + ex + 3, fy + 2, Pal::PINK); dot(fx + ex + 4, fy + 2, Pal::PINK);
  }
  for (int side = -1; side <= 1; side += 2) {
    int x = fx + side * ex - (side < 0 ? 1 : 0);  // left edge of a 2-wide eye
    int y = fy - 2;
    if (state == Mood::Sleep) {          // u u
      dot(x - 1, y + 1, ink); dot(x, y + 2, ink); dot(x + 1, y + 2, ink); dot(x + 2, y + 1, ink);
    } else if (state == Mood::Dizzy) {   // x x
      for (int k = -1; k <= 1; k++) { dot(x + 1 + k, y + 1 + k, ink); dot(x + 1 + k, y + 1 - k, ink); }
    } else if (happy) {                  // ^ ^
      dot(x - 1, y + 2, ink); dot(x, y + 1, ink); dot(x + 1, y + 1, ink); dot(x + 2, y + 2, ink);
    } else if (blink > 0.3f) {           // - -
      dot(x, y + 2, ink); dot(x + 1, y + 2, ink);
    } else {
      int hgt = state == Mood::Held ? 4 : 3;
      for (int yy = 0; yy < hgt; yy++) { dot(x, y + yy, ink); dot(x + 1, y + yy, ink); }
      dot(x + (lookX > 0.3f ? 1 : 0), y, 0xFFFFFF);  // glint
    }
  }

  // Mouth: one line that bends with mood
  int my = fy + 3;
  int half = state == Mood::Sleep ? 1 : 2;
  for (int k = -half; k <= half; k++) {
    int y = my;
    bool end = k == -half || k == half;
    if (state == Mood::Held || state == Mood::Dizzy) y += ((k + (int)(t * 8)) & 1) ? -1 : 0;  // wobbly
    else if (happy) y += end ? -1 : 0;
    else if (hunger > 0.7f) y += end ? 1 : 0;   // frown
    else if (state != Mood::Sleep && end) y -= 1;  // small smile
    dot(fx + k, y, ink);
  }
  if (happy) { dot(fx - half - 1, my - 2, ink); dot(fx + half + 1, my - 2, ink); }
}

void Blob::drawParticles(Canvas& g, float s) {
  static const char* heart[] = {".#.#.", "#####", ".###.", "..#.."};
  for (auto& q : parts) {
    if (q.life <= 0) continue;
    int x = (int)(q.x * s), y = (int)(q.y * s);
    if (q.kind == 0) {
      for (int r = 0; r < 4; r++)
        for (int c = 0; c < 5; c++)
          if (heart[r][c] == '#') put(g, x - 2 + c, y + r, Pal::PINK);
    } else if (q.kind == 1) {
      drawText(g, "z", x, y, Pal::DIM, FONT_TINY);
    } else {
      put(g, x, y, Pal::YELLOW); put(g, x - 1, y, Pal::YELLOW); put(g, x + 1, y, Pal::YELLOW);
      put(g, x, y - 1, Pal::YELLOW); put(g, x, y + 1, Pal::YELLOW);
    }
  }
}
