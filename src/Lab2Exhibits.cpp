// The exhibits of the 3-D and VR Lab: indexed colour (Unit I), input modes and
// VR input devices (Unit II), 3-D clipping and visible-surface detection
// (Unit IV) and haptic texture (Unit V).
#include "Exhibits.h"
#include "Canvas.h"
#include "Visibility.h"

#include <GL/freeglut.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <deque>
#include <functional>
#include <string>
#include <vector>

using namespace canvas;
using algo::Point;
using algo::Rect;

namespace {

const double PI = 3.14159265358979;

Colour scaled(const Colour& c, double k) { return { (float)(c.r * k), (float)(c.g * k), (float)(c.b * k) }; }
Colour mixed(const Colour& a, const Colour& b, double t) {
    return { (float)(a.r + (b.r - a.r) * t), (float)(a.g + (b.g - a.g) * t), (float)(a.b + (b.b - a.b) * t) };
}

void fillPoly(const std::vector<Point>& pts, const Colour& c, float z, float alpha = 1.0f) {
    glColor4f(c.r, c.g, c.b, alpha);
    glBegin(GL_POLYGON);
    for (const Point& p : pts) glVertex3d(p.x, p.y, z);
    glEnd();
}

void fillCircle(Point c, double r, const Colour& col, float z, float alpha = 1.0f) {
    glColor4f(col.r, col.g, col.b, alpha);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3d(c.x, c.y, z);
    for (int i = 0; i <= 20; ++i) glVertex3d(c.x + r * std::cos(i * PI / 10), c.y + r * std::sin(i * PI / 10), z);
    glEnd();
}

void ring(Point c, double r, const Colour& col, float width, float z = Z_LINE) {
    glLineWidth(width);
    use(col);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 24; ++i) glVertex3d(c.x + r * std::cos(i * PI / 12), c.y + r * std::sin(i * PI / 12), z);
    glEnd();
}

void polyline(const std::vector<Point>& pts, const Colour& c, float width, float z = Z_LINE) {
    if (pts.size() < 2) return;
    glLineWidth(width);
    use(c);
    glBegin(GL_LINE_STRIP);
    for (const Point& p : pts) glVertex3d(p.x, p.y, z);
    glEnd();
}

void arrow(Point from, Point to, const Colour& c, float width) {
    line(from.x, from.y, to.x, to.y, c, width);
    const double dx = to.x - from.x, dy = to.y - from.y, len = std::hypot(dx, dy);
    if (len < 0.5) return;
    const double ux = dx / len, uy = dy / len, s = std::min(2.0, len * 0.5);
    line(to.x, to.y, to.x - s * (ux + uy * 0.5), to.y - s * (uy - ux * 0.5), c, width);
    line(to.x, to.y, to.x - s * (ux - uy * 0.5), to.y - s * (uy + ux * 0.5), c, width);
}

// Small pseudo-random generator, so every run looks the same
struct Rng {
    unsigned s;
    explicit Rng(unsigned seed) : s(seed) {}
    double next() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.0; }
    double gauss() { // Box-Muller
        const double u = std::max(1e-9, next()), v = next();
        return std::sqrt(-2.0 * std::log(u)) * std::cos(2.0 * PI * v);
    }
};

// Pointer state shared by the exhibits that read the mouse directly
struct Pointer {
    double x, y, idle; // canvas position, seconds since the visitor last moved it
    bool down;
    Pointer() : x(52), y(45), idle(99), down(false) {}
    bool live() const { return idle < 4.0; }
    void move(float px, float py, bool d) { x = px; y = py; down = d; idle = 0; }
};

// Wall screens rotate through an exhibit's modes on their own; the
// full-screen view leaves the choice to the visitor.
class ModeExhibit : public Exhibit {
public:
    ModeExhibit(int modes) : mode(0), modeCount(modes), focused(false), lastStep(0) {}
    void focus(bool on) override { focused = on; }
    void cycle(int dir) override { mode = (mode + dir + modeCount) % modeCount; modeChanged(); restart(); }

protected:
    int mode, modeCount;
    bool focused;
    virtual void modeChanged() {}
    void tick(float) override {
        const int s = step();
        if (!focused && s < lastStep) { mode = (mode + 1) % modeCount; modeChanged(); } // animation looped
        lastStep = s;
    }

private:
    int lastStep;
};

// ===========================================================================
// 1. Indexed colour (Unit I)
// ===========================================================================
class IndexedColourExhibit : public Exhibit {
public:
    IndexedColourExhibit() : palette(0), cycling(true), offset(0), timer(0), flash(-1), flashTime(0), changed(0),
                             swap(0) {
        for (int j = 0; j < H; ++j)
            for (int i = 0; i < W; ++i) image[j][i] = indexAt(i, j);
        loadPalette();
    }

    void draw() const override {
        header("INDEXED COLOUR", "Each pixel stores a 4-bit index; a colour lookup table holds the RGB");
        for (int j = 0; j < H; ++j)
            for (int i = 0; i < W; ++i) fillRect(PX + i * C, PY + j * C, C, C, colourOf(image[j][i]), Z_PIXEL);
        frame({ PX, PY, PX + W * C, PY + H * C }, GREY, 1.0f, Z_SHAPE);
        text(PX, PY - 4.5, 2.4, "FRAME BUFFER: 40 x 24 INDICES", GREY);

        // The lookup table
        text(79, 80.2, 2.4, "TABLE", GREY);
        for (int k = 0; k < 16; ++k) {
            const double y = 75.5 - k * 4.15;
            fillRect(79, y, 7, 3.4, table[k], Z_PIXEL);
            const bool lit = (k == flash && flashTime > 0) || (cycling && k >= 5 && k <= 9);
            if (lit) frame({ 78.6, y - 0.4, 86.4, y + 3.8 }, k == flash ? WHITE : CYAN, k == flash ? 2.0f : 1.0f);
            text(88, y + 0.6, 2.2, fmt("%d", k), k == flash ? WHITE : GREY);
        }

        const char* names[4] = { "DAY", "SUNSET", "NIGHT", "GREYSCALE" };
        Info info;
        info.add(std::string("TABLE: ") + names[palette], GOLD);
        info.add("16 entries x 24-bit RGB");
        info.gap();
        info.add("memory, 40 x 24 pixels:", CYAN);
        info.add("true colour: 2880 bytes");
        info.add("indexed: 480 + 48 bytes");
        info.gap();
        info.add(cycling ? "palette animation ON:" : "palette animation OFF", CYAN);
        info.add("entries 5-9 rotate, so");
        info.add("the sea moves while no");
        info.add("pixel is rewritten");
        if (flashTime > 0 && flash >= 0) {
            info.gap();
            info.add(fmt("entry %d: %d pixels", flash, changed), WHITE);
            info.add("change together", WHITE);
        }
    }

    const char* help() const override {
        return "LEFT/RIGHT: table   UP/DOWN: animation   CLICK: a table entry or a pixel";
    }
    void cycle(int dir) override { palette = (palette + dir + 4) % 4; loadPalette(); }
    void adjust(int) override { cycling = !cycling; }
    void click(float x, float y) override {
        if (x >= 79 && x <= 86 && y >= 75.5 - 15 * 4.15 && y <= 79) { // a table entry: give it a new colour
            const int k = (int)std::floor((79.0 - y) / 4.15);
            if (k < 0 || k > 15) return;
            static const Colour swaps[6] = { { 0.95f, 0.25f, 0.30f }, { 0.30f, 0.90f, 0.40f }, { 0.95f, 0.85f, 0.15f },
                                             { 0.70f, 0.35f, 0.95f }, { 0.15f, 0.85f, 0.90f }, { 1.0f, 0.55f, 0.10f } };
            table[k] = swaps[swap++ % 6];
            mark(k);
        } else if (x >= PX && x < PX + W * C && y >= PY && y < PY + H * C) { // a pixel: show its index
            mark(image[(int)((y - PY) / C)][(int)((x - PX) / C)]);
        }
    }

protected:
    int stepCount() const override { return 1; }
    float stepsPerSecond() const override { return 1.0f; }
    void tick(float dt) override {
        flashTime -= dt;
        if (!cycling) return;
        timer += dt;
        if (timer > 0.18f) { timer = 0; offset = (offset + 1) % 5; }
    }

private:
    static const int W = 40, H = 24;
    static constexpr double PX = 4.0, PY = 16.0, C = 1.8;
    int image[H][W];
    Colour table[16];
    int palette;
    bool cycling;
    int offset;
    float timer;
    int flash;
    float flashTime;
    int changed, swap;

    void mark(int k) {
        flash = k;
        flashTime = 3.0f;
        changed = 0;
        for (int j = 0; j < H; ++j)
            for (int i = 0; i < W; ++i) changed += image[j][i] == k;
    }

    Colour colourOf(int k) const {
        if (cycling && k >= 5 && k <= 9) return table[5 + (k - 5 + offset) % 5];
        return table[k];
    }

    static int indexAt(int i, int j) {
        // boat: hull 13, sail 14, mast 15
        if (j == 11 && i >= 8 && i <= 15) return 13;
        if (i == 11 && j >= 12 && j <= 18) return 15;
        if (i >= 12 && i <= 16 && j >= 13 && j <= 18 && (i - 12) <= (18 - j) * 0.9) return 14;
        if (j < 5) return 10 + ((i * 7 + j * 3) % 4 == 0);                       // sand
        if (j < 12) return 5 + (int)(i * 0.5 + 1.5 * std::sin(j * 1.3) + 10) % 5; // sea
        const double hill = 13.5 + 2.2 * std::sin(i * 0.33) + 0.8 * std::sin(i * 0.9);
        if (j < hill && i < 26) return 12;                                         // hills
        if (std::hypot(i - 30.5, j - 18.5) < 3.3) return 4;                        // sun
        return 3 - std::min(3, (j - 12) / 3);                                      // sky bands
    }

    void loadPalette() {
        static const Colour day[16] = {
            { 0.22f, 0.40f, 0.82f }, { 0.32f, 0.52f, 0.88f }, { 0.45f, 0.64f, 0.92f }, { 0.62f, 0.78f, 0.96f },
            { 1.00f, 0.92f, 0.50f },
            { 0.08f, 0.30f, 0.60f }, { 0.12f, 0.38f, 0.68f }, { 0.20f, 0.50f, 0.78f }, { 0.38f, 0.65f, 0.88f },
            { 0.14f, 0.42f, 0.72f },
            { 0.92f, 0.82f, 0.55f }, { 0.84f, 0.73f, 0.47f }, { 0.30f, 0.55f, 0.30f },
            { 0.45f, 0.25f, 0.15f }, { 0.96f, 0.96f, 0.92f }, { 0.22f, 0.16f, 0.10f } };
        for (int k = 0; k < 16; ++k) {
            const Colour& c = day[k];
            const double grey = 0.3 * c.r + 0.59 * c.g + 0.11 * c.b;
            switch (palette) {
                case 0: table[k] = c; break;
                case 1: // sunset: warm sky, orange sun, darker land
                    if (k < 4) table[k] = mixed({ 0.35f, 0.20f, 0.45f }, { 1.0f, 0.62f, 0.35f }, k / 3.0);
                    else if (k == 4) table[k] = { 1.0f, 0.55f, 0.25f };
                    else table[k] = mixed(scaled(c, 0.7), { 0.8f, 0.35f, 0.2f }, 0.25);
                    break;
                case 2: // night: dark blue, moon instead of sun
                    if (k == 4) table[k] = { 0.92f, 0.92f, 0.85f };
                    else table[k] = mixed(scaled(c, 0.25), { 0.05f, 0.07f, 0.2f }, 0.4);
                    break;
                default: table[k] = { (float)grey, (float)grey, (float)grey };
            }
        }
    }
};
constexpr double IndexedColourExhibit::PX;
constexpr double IndexedColourExhibit::PY;
constexpr double IndexedColourExhibit::C;

// ===========================================================================
// 2. Input modes: request, sample, event (Unit II)
// ===========================================================================
class InputModesExhibit : public Exhibit {
public:
    InputModesExhibit() : now(0), demoClick(0), demoKey(0), requestBusy(0), requests(0), lost(0), lostFlash(0),
                          sampleTimer(0), samples(0), processTimer(0), done(0), overflow(0), moveTimer(0),
                          ignoredFlash(0), nextKey(0) {}

    void draw() const override {
        header("INPUT MODES", "The same mouse read three ways: request, sample and event");
        const char* titles[3] = { "REQUEST", "SAMPLE", "EVENT" };
        for (int p = 0; p < 3; ++p) {
            const Rect box = panel(p);
            fillRect(box.minX, box.minY, box.maxX - box.minX, box.maxY - box.minY, { 0.03f, 0.04f, 0.07f }, Z_GRID);
            frame(box, GRID, 1.0f, Z_SHAPE);
            text(box.minX, box.maxY + 2.0, 3.0, titles[p], GOLD);
            const Point m = toPanel(p, pointer.x, pointer.y); // the measure, as each panel would see it
            line(m.x - 1.5, m.y, m.x + 1.5, m.y, GREY, 1.0f);
            line(m.x, m.y - 1.5, m.x, m.y + 1.5, GREY, 1.0f);
        }

        // REQUEST: blocked until the trigger; a spinner shows the program running
        const Rect r = panel(0);
        for (size_t i = 0; i < requested.size(); ++i) dot(requested[i], i + 1 == requested.size() ? WHITE : CYAN, 0.8);
        const double spin = requestBusy > 0 ? now * 6.0 : 0.0;
        const Point c = { r.maxX - 4, r.maxY - 4 };
        line(c.x, c.y, c.x + 2.5 * std::cos(spin), c.y + 2.5 * std::sin(spin), requestBusy > 0 ? GREEN : RED, 2.0f);
        ring(c, 2.6, GRID, 1.0f);
        text(r.minX + 1, r.maxY - 5, 2.1, requestBusy > 0 ? "WORKING" : "WAITING", requestBusy > 0 ? GREEN : RED);
        if (lostFlash > 0) text(r.minX + 1, r.minY + 2, 2.2, "CLICK LOST", RED);
        text(r.minX, r.minY - 4.0, 2.2, fmt("taken %d   lost %d", requests, lost), WHITE);

        // SAMPLE: read every 0.1 s whatever the user is doing
        const Rect s = panel(1);
        std::vector<Point> trail(sampled.begin(), sampled.end());
        polyline(trail, scaled(CYAN, 0.6), 1.0f);
        for (size_t i = 0; i < sampled.size(); ++i) dot(sampled[i], i + 1 == sampled.size() ? WHITE : CYAN, 0.5);
        if (ignoredFlash > 0) text(s.minX + 1, s.minY + 2, 2.2, "TRIGGER UNUSED", GREY);
        text(s.minX, s.minY - 4.0, 2.2, fmt("%d samples (10/s)", samples), WHITE);

        // EVENT: a queue, emptied at the program's own pace
        const Rect e = panel(2);
        for (const Point& p : handled) dot(p, GREEN, 0.7);
        double y = e.maxY - 4.5;
        text(e.minX + 1, y, 2.1, "QUEUE (oldest first)", GREY);
        for (size_t i = 0; i < queue.size() && i < 8; ++i) {
            y -= 4.3;
            text(e.minX + 1, y, 2.1, queue[i].label, i == 0 ? GOLD : WHITE, 27);
        }
        text(e.minX, e.minY - 4.0, 2.2, fmt("queued %d   done %d", (int)queue.size(), done), WHITE);

        Info info;
        info.add("REQUEST", GOLD);
        info.add("program waits for the");
        info.add("trigger, then reads");
        info.add("the measure");
        info.add("SAMPLE", GOLD);
        info.add("program reads the");
        info.add("value when it likes;");
        info.add("no waiting");
        info.add("EVENT", GOLD);
        info.add("device queues events,");
        info.add("program takes them");
        info.add("in its own time");
        if (!pointer.live()) info.add("(demo input)", GREY);
    }

    const char* help() const override { return "MOVE, CLICK and PRESS KEYS to give input"; }
    void click(float x, float y) override { pointer.move(x, y, true); trigger("CLICK"); }
    void motion(float x, float y, bool down) override { pointer.move(x, y, down); }
    void key(unsigned char k) override {
        pointer.idle = 0;
        trigger(std::string("KEY ") + (char)std::toupper(k));
    }

protected:
    int stepCount() const override { return 1; }
    float stepsPerSecond() const override { return 1.0f; }
    void tick(float dt) override {
        now += dt;
        pointer.idle += dt;
        if (!pointer.live()) { // demo input
            pointer.x = 52 + 40 * std::sin(now * 0.7);
            pointer.y = 45 + 30 * std::sin(now * 1.1 + 1.0);
            demoClick += dt;
            demoKey += dt;
            if (demoClick > 1.0f) { demoClick = 0; trigger("CLICK"); }
            if (demoKey > 2.7f) { demoKey = 0; trigger(std::string("KEY ") + (char)('A' + nextKey++ % 26)); }
        }
        lostFlash -= dt;
        ignoredFlash -= dt;
        if (requestBusy > 0) requestBusy -= dt;

        sampleTimer += dt;
        while (sampleTimer >= 0.1f) {
            sampleTimer -= 0.1f;
            sampled.push_back(toPanel(1, pointer.x, pointer.y));
            if (sampled.size() > 25) sampled.pop_front();
            ++samples;
        }

        moveTimer += dt;
        if (pointer.live() && moveTimer > 0.4f && (std::fabs(pointer.x - lastMove.x) + std::fabs(pointer.y - lastMove.y)) > 6) {
            moveTimer = 0;
            lastMove = { pointer.x, pointer.y };
            enqueue("MOVE");
        }

        processTimer += dt;
        if (processTimer > 0.7f) {
            processTimer = 0;
            if (!queue.empty()) {
                handled.push_back(queue.front().where);
                if (handled.size() > 14) handled.pop_front();
                queue.pop_front();
                ++done;
            }
        }
    }

private:
    struct Event { std::string label; Point where; };
    Pointer pointer;
    float now, demoClick, demoKey, requestBusy;
    int requests, lost;
    float lostFlash, sampleTimer;
    int samples;
    float processTimer;
    int done, overflow;
    float moveTimer, ignoredFlash;
    int nextKey;
    Point lastMove = { 0, 0 };
    std::deque<Point> requested, sampled, handled;
    std::deque<Event> queue;

    static Rect panel(int p) {
        const double x0 = 4.0 + p * 33.0;
        return { x0, 21.0, x0 + 30.0, 74.0 };
    }
    static Point toPanel(int p, double x, double y) {
        const Rect b = panel(p);
        const double u = std::max(0.0, std::min(1.0, (x - 4.0) / 96.0));
        const double v = std::max(0.0, std::min(1.0, (y - 9.0) / 72.0));
        return { b.minX + 2 + u * (b.maxX - b.minX - 4), b.minY + 2 + v * (b.maxY - b.minY - 10) };
    }

    void enqueue(const std::string& what) {
        if (queue.size() >= 10) { ++overflow; return; }
        queue.push_back({ what, toPanel(2, pointer.x, pointer.y) });
    }

    void trigger(const std::string& what) {
        // request mode: taken only if the program is waiting for it
        if (what == "CLICK") {
            if (requestBusy <= 0) {
                requested.push_back(toPanel(0, pointer.x, pointer.y));
                if (requested.size() > 12) requested.pop_front();
                ++requests;
                requestBusy = 1.6f;
            } else {
                ++lost;
                lostFlash = 0.6f;
            }
            ignoredFlash = 0.6f; // sample mode has no use for a trigger
        }
        enqueue(what); // event mode keeps everything
    }
};

// ===========================================================================
// 3. VR input: a simulated tracker and gesture recognition (Unit II)
// ===========================================================================
class VRInputExhibit : public ModeExhibit {
public:
    VRInputExhibit() : ModeExhibit(4), now(0), sampleTimer(0), noise(1.5), smooth{ 30, 55 }, rng(7), demoIndex(0),
                       demoTime(0), drawing(false), userStroke(false) { startDemo(); }

    void draw() const override {
        if (mode < 3) drawTracker(); else drawGesture();
    }

    const char* help() const override {
        return mode < 3 ? "MOVE: hand   LEFT/RIGHT: filter or gestures   UP/DOWN: jitter"
                        : "DRAG: draw a gesture   LEFT/RIGHT: tracker";
    }
    void adjust(int dir) override { noise = std::max(0.0, std::min(4.0, noise + 0.5 * dir)); }
    void click(float x, float y) override {
        pointer.move(x, y, true);
        if (mode == 3 && inGestureArea(x, y)) {
            stroke.clear();
            stroke.push_back({ x, y });
            drawing = true;
            userStroke = true;
            matches.clear();
        }
    }
    void motion(float x, float y, bool down) override {
        pointer.move(x, y, down);
        if (mode == 3 && drawing && down) {
            const Point& last = stroke.back();
            if (std::hypot(x - last.x, y - last.y) > 0.6) stroke.push_back({ x, y });
        }
    }
    void release(float, float) override {
        if (mode == 3 && drawing) {
            drawing = false;
            matches = algo::recogniseGesture(stroke);
            demoTime = 0;
        }
    }

protected:
    int stepCount() const override { return 10; }
    float stepsPerSecond() const override { return 1.0f; } // the wall screen changes mode every 13 s
    void modeChanged() override { raw.clear(); filtered.clear(); truth.clear(); }

    void tick(float dt) override {
        ModeExhibit::tick(dt);
        now += dt;
        pointer.idle += dt;

        // ----- tracker: the true hand, then 30 Hz samples with latency and jitter
        Point hand = { 32 + 24 * std::sin(now * 0.8), 56 + 19 * std::sin(now * 1.1 + 0.5) };
        if (pointer.live() && mode < 3) hand = { std::max(5.0, std::min(59.0, pointer.x)), std::max(31.0, std::min(80.0, pointer.y)) };
        truth.push_back({ now, hand });
        while (!truth.empty() && truth.front().t < now - 4.0) truth.pop_front();
        sampleTimer += dt;
        while (sampleTimer >= 1.0f / 30.0f) {
            sampleTimer -= 1.0f / 30.0f;
            const Point late = truthAt(now - LATENCY);
            const Point sample = { late.x + rng.gauss() * noise, late.y + rng.gauss() * noise };
            raw.push_back({ now, sample });
            Point f = sample;
            if (mode == 1) { // moving average of the last 6 samples
                double sx = 0, sy = 0;
                int n = 0;
                for (auto it = raw.rbegin(); it != raw.rend() && n < 6; ++it, ++n) { sx += it->p.x; sy += it->p.y; }
                f = { sx / n, sy / n };
            } else if (mode == 2) { // exponential smoothing
                smooth = { smooth.x + 0.3 * (sample.x - smooth.x), smooth.y + 0.3 * (sample.y - smooth.y) };
                f = smooth;
            }
            if (mode != 2) smooth = f;
            filtered.push_back({ now, f });
        }
        while (!raw.empty() && raw.front().t < now - 4.0) raw.pop_front();
        while (!filtered.empty() && filtered.front().t < now - 4.0) filtered.pop_front();

        // ----- gesture demo: draw each template in turn, then recognise it
        if (mode == 3 && !drawing && !(userStroke && pointer.idle < 8.0)) {
            userStroke = false;
            demoTime += dt;
            const size_t shown = std::min(demoStroke.size(), (size_t)(demoTime / 1.4 * demoStroke.size()));
            stroke.assign(demoStroke.begin(), demoStroke.begin() + shown);
            if (shown == demoStroke.size() && matches.empty()) matches = algo::recogniseGesture(stroke);
            if (demoTime > 3.2) { ++demoIndex; startDemo(); }
        }
    }

private:
    struct Timed { double t; Point p; };
    static constexpr double LATENCY = 0.1;
    Pointer pointer;
    double now, sampleTimer, noise;
    Point smooth;
    Rng rng;
    std::deque<Timed> truth, raw, filtered;
    // gestures
    std::vector<Point> stroke, demoStroke;
    std::vector<algo::GestureMatch> matches;
    int demoIndex;
    double demoTime;
    bool drawing, userStroke;

    static bool inGestureArea(double x, double y) { return x >= 4 && x <= 100 && y >= 24 && y <= 81; }

    Point truthAt(double t) const {
        if (truth.empty()) return { 32, 56 };
        for (auto it = truth.rbegin(); it != truth.rend(); ++it)
            if (it->t <= t) return it->p;
        return truth.front().p;
    }

    void startDemo() {
        const auto templates = algo::gestureTemplates();
        const auto& t = templates[demoIndex % templates.size()].second;
        demoStroke.clear();
        Rng wobble(demoIndex * 31 + 5);
        for (size_t i = 0; i < t.size(); ++i) {
            const Point p = { 52 + t[i].x * 34 + wobble.gauss() * 0.5, 52 + t[i].y * 34 + wobble.gauss() * 0.5 };
            if (i > 0) { // fill in points along the way, so the stroke grows smoothly
                const Point& q = demoStroke.back();
                for (int k = 1; k < 4; ++k) demoStroke.push_back({ q.x + (p.x - q.x) * k / 4, q.y + (p.y - q.y) * k / 4 });
            }
            demoStroke.push_back(p);
        }
        stroke.clear();
        matches.clear();
        demoTime = 0;
    }

    double rms(const std::deque<Timed>& d) const {
        double sum = 0;
        int n = 0;
        for (const Timed& s : d) {
            if (s.t < now - 2.0) continue;
            const Point real = truthAt(s.t);
            sum += (s.p.x - real.x) * (s.p.x - real.x) + (s.p.y - real.y) * (s.p.y - real.y);
            ++n;
        }
        return n ? std::sqrt(sum / n) : 0.0;
    }

    void drawTracker() const {
        static const char* filters[3] = { "no filter", "moving average (6)", "exponential (a = 0.3)" };
        header("VR INPUT: TRACKER", std::string("Simulated 6-DOF hand tracker, ") + filters[mode]);
        const Rect area = { 4, 30, 60, 81 };
        frame(area, GRID, 1.0f, Z_GRID);
        text(area.minX + 1, area.maxY - 3.5, 2.2, "TRACKED SPACE (x, y of 6 axes)", GREY);

        const Point hand = truth.empty() ? Point{ 32, 56 } : truth.back().p;
        int shown = 0;
        for (auto it = raw.rbegin(); it != raw.rend() && shown < 18; ++it, ++shown) dot(it->p, RED, 0.55);
        std::vector<Point> trail;
        for (auto it = filtered.rbegin(); it != filtered.rend() && trail.size() < 30; ++it) trail.push_back(it->p);
        polyline(trail, scaled(GREEN, 0.7), 1.5f);
        if (!filtered.empty()) ring(filtered.back().p, 2.0, GREEN, 2.5f);
        ring(hand, 2.6, WHITE, 2.0f);

        // x against time, over the last 3 s
        const Rect graph = { 4, 9, 100, 26 };
        frame(graph, GRID, 1.0f, Z_GRID);
        text(graph.minX + 1, graph.maxY - 3, 2.0, "x OVER THE LAST 3 s", GREY);
        auto gx = [&](double t) { return graph.minX + (t - (now - 3.0)) / 3.0 * (graph.maxX - graph.minX); };
        auto gy = [&](double x) { return graph.minY + 1 + (x - 4.0) / 56.0 * (graph.maxY - graph.minY - 5); };
        std::vector<Point> t1, t3;
        for (const Timed& s : truth) if (s.t > now - 3.0) t1.push_back({ gx(s.t), gy(s.p.x) });
        for (const Timed& s : filtered) if (s.t > now - 3.0) t3.push_back({ gx(s.t), gy(s.p.x) });
        polyline(t1, WHITE, 1.5f);
        for (const Timed& s : raw) if (s.t > now - 3.0) dot({ gx(s.t), gy(s.p.x) }, RED, 0.4);
        polyline(t3, GREEN, 2.0f);

        Info info;
        info.add("SIMULATED TRACKER", GOLD);
        info.add("update rate 30 Hz");
        info.add(fmt("latency %d ms", (int)(LATENCY * 1000)));
        info.add(fmt("jitter sigma %.1f", noise));
        info.gap();
        info.add("white: real hand", WHITE);
        info.add("red: raw samples", RED);
        info.add("green: filtered", GREEN);
        info.gap();
        info.add(fmt("error raw %.1f", rms(raw)), RED);
        info.add(fmt("error filtered %.1f", rms(filtered)), GREEN);
        info.add("smoothing cuts jitter", GREY);
        info.add("but adds lag", GREY);
    }

    void drawGesture() const {
        header("VR INPUT: GESTURES", "Draw a shape; it is matched against stored templates");
        const Rect area = { 4, 24, 100, 81 };
        frame(area, GRID, 1.0f, Z_GRID);
        polyline(stroke, GOLD, 3.0f);
        if (!stroke.empty()) dot(stroke.front(), WHITE, 0.8);

        // The templates, small, along the bottom
        const auto templates = algo::gestureTemplates();
        for (size_t i = 0; i < templates.size(); ++i) {
            const double cx = 11 + i * 16.0, cy = 16.5;
            std::vector<Point> pts;
            for (const Point& p : templates[i].second) pts.push_back({ cx + p.x * 9, cy + p.y * 9 });
            const bool best = !matches.empty() && matches[0].name == templates[i].first && matches[0].score > 0.6;
            polyline(pts, best ? GREEN : GREY, best ? 2.0f : 1.0f);
            text(cx - 6, 9.5, 1.9, templates[i].first, best ? GREEN : GREY, 13);
        }

        Info info;
        if (!matches.empty()) {
            info.add(matches[0].score > 0.6 ? "RECOGNISED:" : "NOT SURE:", GOLD);
            info.add(fmt("%s  %d%%", matches[0].name.c_str(), (int)(matches[0].score * 100)), matches[0].score > 0.6 ? GREEN : RED);
            info.gap();
            for (const auto& m : matches) {
                fillRect(INFO_X, info.y - 0.6, 30 * m.score, 1.6, scaled(CYAN, 0.6), Z_SHAPE);
                info.add(fmt("%-8s %3d%%", m.name.c_str(), (int)(m.score * 100)));
            }
        } else {
            info.add(drawing ? "drawing..." : "draw a shape", GOLD);
            info.gap();
        }
        info.gap();
        info.add("1. resample: 32 points", GREY);
        info.add("2. scale and centre", GREY);
        info.add("3. mean distance", GREY);
        info.add("   to each template", GREY);
    }
};
constexpr double VRInputExhibit::LATENCY;

// ===========================================================================
// 4. 3-D clipping (Unit IV)
// ===========================================================================
class Clip3DExhibit : public Exhibit {
public:
    Clip3DExhibit() : index(0), liang(false), yaw(35), manual(false), now(0) { rebuild(); }

    void draw() const override {
        header("3-D CLIPPING", liang ? "Liang-Barsky in 3-D: six inequalities narrow u1..u2"
                                     : "Cohen-Sutherland in 3-D: 6-bit outcodes, one face at a time");
        // The view volume: a cube from -1 to 1
        const double c[2] = { -1, 1 };
        for (int a = 0; a < 2; ++a)
            for (int b = 0; b < 2; ++b) {
                edge({ -1, c[a], c[b] }, { 1, c[a], c[b] });
                edge({ c[a], -1, c[b] }, { c[a], 1, c[b] });
                edge({ c[a], c[b], -1 }, { c[a], c[b], 1 });
            }
        // The near face (z = -1) shaded, so the cube reads the right way round
        fillPoly({ project({ -1, -1, -1 }), project({ 1, -1, -1 }), project({ 1, 1, -1 }), project({ -1, 1, -1 }) },
                 CYAN, Z_GRID, 0.10f);
        const Point lx = project({ 1.25, -1, -1 }), ly = project({ -1, 1.25, -1 }), lz = project({ -1, -1, 1.3 });
        text(lx.x, lx.y, 2.2, "x", GREY);
        text(ly.x, ly.y, 2.2, "y", GREY);
        text(lz.x, lz.y, 2.2, "z (far)", GREY);

        const int shown = std::min(step(), (int)clip.steps.size() - 1);
        const algo::ClipStep3& s = clip.steps[shown];
        const bool done = shown == (int)clip.steps.size() - 1;
        const Point pa = project(segA), pb = project(segB);
        line(pa.x, pa.y, pb.x, pb.y, RED, 1.5f, Z_PIXEL);
        const Colour& col = done ? (clip.accepted ? GREEN : RED) : GOLD;
        if (!done || clip.accepted) {
            const Point qa = project(s.a), qb = project(s.b);
            line(qa.x, qa.y, qb.x, qb.y, col, 4.0f);
            dot(qa, col);
            dot(qb, col);
        }
        const algo::Box3 box = { -1, -1, -1, 1, 1, 1 };
        dot(pa, algo::outCode3(segA, box) ? RED : GREEN, 0.8);
        dot(pb, algo::outCode3(segB, box) ? RED : GREEN, 0.8);
        text(pa.x + 1.5, pa.y - 3.5, 2.6, "P0", WHITE);
        text(pb.x + 1.5, pb.y + 1.5, 2.6, "P1", WHITE);

        Info info;
        info.add(fmt("line %d, step %d of %d", index + 1, shown + 1, (int)clip.steps.size()), CYAN);
        info.gap();
        for (const std::string& note : s.notes) info.add(note, GOLD);
        if (!liang && shown == 0) {
            info.gap();
            info.add("bits: Far Near Top", GREY);
            info.add("Bottom Right Left", GREY);
        }
    }

    const char* help() const override { return "CLICK: next line   LEFT/RIGHT: algorithm   UP/DOWN: turn the view"; }
    void cycle(int) override { liang = !liang; rebuild(); }
    void adjust(int dir) override { yaw += 15 * dir; manual = true; }
    void click(float, float) override { index = (index + 1) % COUNT; rebuild(); }

protected:
    int stepCount() const override { return (int)clip.steps.size() - 1; }
    float stepsPerSecond() const override { return 0.7f; }
    void tick(float dt) override {
        now += dt;
        if (!manual) yaw = 35 + 18 * std::sin(now * 0.25);
        // the wall screen moves on to the next line each time the animation loops
        if (step() < lastStep) { index = (index + 1) % COUNT; rebuild(); }
        lastStep = step();
    }

private:
    static const int COUNT = 6;
    int index;
    bool liang;
    double yaw;
    bool manual;
    double now;
    int lastStep = 0;
    algo::Point3 segA, segB;
    algo::LineClip3 clip;

    void rebuild() {
        static const algo::Point3 lines[COUNT][2] = {
            { { -1.8, -0.4, 0.3 }, { 1.6, 0.7, -0.5 } },  // through left and right faces
            { { -0.5, 1.6, -1.7 }, { 0.6, -0.3, 1.5 } },  // top, near and far
            { { 1.3, 1.2, 1.4 }, { 1.6, -1.5, 1.2 } },    // all outside the right face: reject
            { { -0.4, -0.3, -0.2 }, { 0.5, 0.4, 0.6 } },  // inside: accept
            { { -1.5, -1.4, -1.6 }, { 1.7, 1.3, 1.5 } },  // corner to corner
            { { -1.7, 0.2, 1.8 }, { 0.3, 1.9, 0.4 } }     // outside, but no shared bit
        };
        segA = lines[index][0];
        segB = lines[index][1];
        const algo::Box3 box = { -1, -1, -1, 1, 1, 1 };
        clip = liang ? algo::liangBarsky3D(segA, segB, box) : algo::cohenSutherland3D(segA, segB, box);
        restart();
        lastStep = 0;
    }

    // Parallel projection: turn about y, tilt about x, drop z
    Point project(algo::Point3 p) const {
        const double a = yaw * PI / 180.0, t = 22.0 * PI / 180.0;
        const double x1 = p.x * std::cos(a) + p.z * std::sin(a), z1 = -p.x * std::sin(a) + p.z * std::cos(a);
        const double y2 = p.y * std::cos(t) - z1 * std::sin(t);
        return { 52 + x1 * 19.0, 45 + y2 * 19.0 };
    }
    void edge(algo::Point3 a, algo::Point3 b) const {
        const Point p = project(a), q = project(b);
        line(p.x, p.y, q.x, q.y, WHITE, 1.2f, Z_SHAPE);
    }
};

// ===========================================================================
// 5. Image-space visibility: scan-line and area subdivision (Unit IV)
// ===========================================================================
class ImageSpaceExhibit : public ModeExhibit {
public:
    ImageSpaceExhibit() : ModeExhibit(2), squareX(24), squareY(7) { rebuild(); }

    void draw() const override {
        if (mode == 0) header("VISIBLE SURFACES: SCAN-LINE", "Walk each row; compare depths only where spans overlap");
        else header("VISIBLE SURFACES: AREA SUBDIVISION", "Warnock: decide a whole square, or split it in four");
        fillRect(GX, GY, N * CELL, N * CELL, { 0.03f, 0.035f, 0.06f }, Z_GRID);
        if (mode == 0) drawScanline(); else drawWarnock();
        for (size_t p = 0; p < polys.size(); ++p) {
            std::vector<Point> pts;
            for (const Point& q : polys[p].pts) pts.push_back(toCanvas(q.x, q.y));
            outline(pts, COLOURS[p], 1.5f, Z_LINE + 0.05f);
            const Point label = toCanvas(polys[p].pts[0].x, polys[p].pts[0].y);
            text(label.x + 0.6, label.y + 0.8, 2.4, fmt("%d", (int)p + 1), COLOURS[p]);
        }
        frame({ GX, GY, GX + N * CELL, GY + N * CELL }, GREY, 1.0f, Z_SHAPE);
    }

    const char* help() const override { return "LEFT/RIGHT: method   CLICK: move the green square"; }
    void click(float x, float y) override {
        const double gx = (x - GX) / CELL, gy = (y - GY) / CELL;
        if (gx < 0 || gy < 0 || gx > N || gy > N) return;
        squareX = std::max(0.0, std::min(N - 11.0, gx - 5.5));
        squareY = std::max(0.0, std::min(N - 9.0, gy - 4.5));
        rebuild();
    }

protected:
    int stepCount() const override { return mode == 0 ? N : (int)areas.size() - 1; }
    float stepsPerSecond() const override { return mode == 0 ? 2.5f : 9.0f; }

private:
    static const int N = 32;
    static constexpr double GX = 4.0, GY = 9.5, CELL = 2.2;
    const Colour COLOURS[3] = { { 0.35f, 0.58f, 0.98f }, RED, GREEN };
    double squareX, squareY;
    std::vector<algo::DepthPolygon> polys;
    std::vector<algo::ScanRow> rows;
    std::vector<algo::AreaStep> areas;

    static Point toCanvas(double x, double y) { return { GX + x * CELL, GY + y * CELL }; }
    void cellAt(int i, int j, int owner) const {
        if (owner >= 0) fillRect(GX + i * CELL + 0.1, GY + j * CELL + 0.1, CELL - 0.2, CELL - 0.2, scaled(COLOURS[owner], 0.75), Z_PIXEL);
    }

    void rebuild() {
        polys.clear();
        // 1: blue rectangle, almost flat; 2: red triangle tilted through it; 3: the green square
        polys.push_back({ { { 3, 4 }, { 24, 4 }, { 24, 22 }, { 3, 22 } }, 0.02, 0.0, 0.5 });
        polys.push_back({ { { 10, 10 }, { 30, 14 }, { 16, 29 } }, -0.045, 0.0, 1.3 });
        polys.push_back({ { { squareX, squareY }, { squareX + 11, squareY }, { squareX + 11, squareY + 9 }, { squareX, squareY + 9 } },
                          0.0, 0.0, 0.7 });
        rows = algo::scanlineVisibility(polys, N);
        areas = algo::warnock(polys, N);
        restart();
    }

    void drawScanline() const {
        const int current = step();
        int total = 0;
        for (int j = 0; j < std::min(current, N); ++j) {
            for (int i = 0; i < N; ++i) cellAt(i, j, rows[j].owner[i]);
            total += rows[j].depthTests;
        }
        Info info;
        if (current >= N) {
            info.add("all rows done", GREEN);
            info.add(fmt("depth tests: %d", total), GOLD);
            info.add(fmt("of %d pixels", N * N), GREY);
        } else {
            const algo::ScanRow& row = rows[current];
            const Point a = toCanvas(0, current), b = toCanvas(N, current + 1);
            fillPoly({ a, { b.x, a.y }, b, { a.x, b.y } }, GOLD, Z_PIXEL + 0.02f, 0.22f);
            for (size_t k = 0; k < row.active.size(); ++k) {
                const int p = row.active[k];
                const double y = GY + (current + 0.3 + 0.2 * k) * CELL;
                line(GX + row.spans[k].first * CELL, y, GX + row.spans[k].second * CELL, y, COLOURS[p], 3.0f);
            }
            info.add(fmt("scan line y = %d", current), GOLD);
            info.add("active polygons:", CYAN);
            if (row.active.empty()) info.add("  none", GREY);
            for (size_t k = 0; k < row.active.size(); ++k)
                info.add(fmt("  %d: x %.1f to %.1f", row.active[k] + 1, row.spans[k].first, row.spans[k].second), COLOURS[row.active[k]]);
            info.gap();
            info.add(fmt("depth tests here: %d", row.depthTests), WHITE);
            info.add(fmt("so far: %d", total), WHITE);
        }
        info.gap();
        info.add("one span: no test", GREY);
        info.add("overlap: nearest wins", GREY);
    }

    void drawWarnock() const {
        const int current = step();
        int splits = 0;
        for (int k = 0; k <= current && k < (int)areas.size(); ++k) {
            const algo::AreaStep& a = areas[k];
            if (a.result == algo::AREA_SPLIT) { ++splits; continue; }
            for (int j = 0; j < a.size; ++j)
                for (int i = 0; i < a.size; ++i) cellAt(a.x + i, a.y + j, a.owner[j * a.size + i]);
        }
        for (int k = 0; k <= current && k < (int)areas.size(); ++k) {
            const algo::AreaStep& a = areas[k];
            if (a.size > 1) frame({ GX + a.x * CELL, GY + a.y * CELL, GX + (a.x + a.size) * CELL, GY + (a.y + a.size) * CELL },
                                  { 0.30f, 0.33f, 0.42f }, 1.0f, Z_PIXEL + 0.04f);
        }
        const algo::AreaStep& a = areas[std::min(current, (int)areas.size() - 1)];
        frame({ GX + a.x * CELL, GY + a.y * CELL, GX + (a.x + a.size) * CELL, GY + (a.y + a.size) * CELL }, GOLD, 3.0f);

        static const char* outcome[5] = { "no polygon: background", "one polygon: draw it",
                                          "surrounder in front: fill", "undecided: split in 4",
                                          "one pixel: nearest wins" };
        Info info;
        info.add(fmt("area %d of %d", current + 1, (int)areas.size()), CYAN);
        info.add(fmt("at (%d, %d), %d x %d", a.x, a.y, a.size, a.size), WHITE);
        info.add(outcome[a.result], a.result == algo::AREA_SPLIT ? GOLD : GREEN);
        if (a.polygon >= 0) info.add(fmt("polygon %d", a.polygon + 1), COLOURS[a.polygon]);
        info.gap();
        info.add(fmt("splits so far: %d", splits), WHITE);
        info.gap();
        info.add("each polygon is:", GREY);
        info.add("surrounding, inside,", GREY);
        info.add("overlapping or outside", GREY);
    }
};
constexpr double ImageSpaceExhibit::GX;
constexpr double ImageSpaceExhibit::GY;
constexpr double ImageSpaceExhibit::CELL;

// ===========================================================================
// 6. Object-space visibility: BSP tree and octree (Unit IV)
// ===========================================================================
class ObjectSpaceExhibit : public ModeExhibit {
public:
    ObjectSpaceExhibit() : ModeExhibit(2), eye{ 8, 74 }, azimuth(35) {
        walls = { { { 8, 32 }, { 52, 32 }, "A" },  { { 30, 42 }, { 30, 76 }, "B" }, { { 12, 62 }, { 55, 50 }, "C" },
                  { { 18, 24 }, { 46, 16 }, "D" }, { { 50, 18 }, { 50, 44 }, "E" } };
        tree = algo::buildBsp(walls);
        layoutTree();
        order = algo::bspBackToFront(tree, eye);
        octree = algo::buildOctree(8, [](int x, int y, int z) {
            if (x < 4 && y < 4 && z < 4) return true; // one whole octant: a single big leaf
            const double dx = x + 0.5 - 5.2, dy = y + 0.5 - 4.6, dz = z + 0.5 - 5.2;
            return dx * dx + dy * dy + dz * dz < 2.9 * 2.9;
        });
        orderOctree();
    }

    void draw() const override { if (mode == 0) drawBsp(); else drawOctree(); }

    const char* help() const override {
        return mode == 0 ? "CLICK: move the eye   LEFT/RIGHT: octree" : "UP/DOWN: turn   LEFT/RIGHT: BSP tree";
    }
    void click(float x, float y) override {
        if (mode != 0 || x < 4 || x > 58 || y < 10 || y > 81) return;
        eye = { x, y };
        order = algo::bspBackToFront(tree, eye);
        restart();
    }
    void adjust(int dir) override {
        if (mode != 1) return;
        azimuth += 30 * dir;
        orderOctree();
        restart();
    }

protected:
    int stepCount() const override {
        return mode == 0 ? (int)(tree.nodes.size() + order.size()) : (int)octOrder.size();
    }
    float stepsPerSecond() const override { return mode == 0 ? 1.2f : 14.0f; }
    void modeChanged() override {
        if (mode == 1 && !focused) { azimuth += 50; orderOctree(); } // a new angle each time round
    }

private:
    std::vector<algo::Segment> walls;
    algo::Bsp tree;
    std::vector<int> order;
    std::vector<Point> nodePos;
    Point eye;
    std::vector<algo::OctNode> octree;
    std::vector<int> octOrder;
    double azimuth;

    void layoutTree() {
        nodePos.assign(tree.nodes.size(), { 0, 0 });
        int next = 0;
        std::function<void(int, int)> place = [&](int n, int depth) {
            if (n < 0) return;
            place(tree.nodes[n].back, depth + 1); // back on the left, front on the right
            nodePos[n] = { 0, 74.0 - depth * 13.0 };
            nodePos[n].x = next++;
            place(tree.nodes[n].front, depth + 1);
        };
        place(0, 0);
        for (Point& p : nodePos) p.x = 66 + p.x * (32.0 / std::max(1, (int)tree.nodes.size() - 1));
    }

    void drawBsp() const {
        header("VISIBLE SURFACES: BSP TREE", "Build the tree once; any eye position then gives a back-to-front order");
        frame({ 4, 10, 58, 81 }, GRID, 1.0f, Z_GRID);
        text(5, 78, 2.2, "PLAN VIEW", GREY);
        const int s = step();
        const int built = std::min(s, (int)tree.nodes.size());
        const int painted = std::max(0, s - (int)tree.nodes.size());

        for (const algo::Segment& w : walls) line(w.a.x, w.a.y, w.b.x, w.b.y, GRID, 1.0f, Z_SHAPE);
        std::vector<int> rank(tree.nodes.size(), -1);
        for (size_t k = 0; k < order.size(); ++k) rank[order[k]] = (int)k;
        for (int n = 0; n < built; ++n) {
            const algo::Segment& w = tree.nodes[n].seg;
            const bool done = rank[n] >= 0 && rank[n] < painted;
            const Colour c = done ? mixed({ 0.35f, 0.25f, 0.55f }, GOLD, rank[n] / std::max(1.0, order.size() - 1.0)) : WHITE;
            line(w.a.x, w.a.y, w.b.x, w.b.y, c, done ? 4.0f : 2.0f);
            // the front side, marked by a short tick at the middle
            const double mx = (w.a.x + w.b.x) / 2, my = (w.a.y + w.b.y) / 2;
            const double len = std::hypot(w.b.x - w.a.x, w.b.y - w.a.y);
            const double nx = -(w.b.y - w.a.y) / len, ny = (w.b.x - w.a.x) / len;
            line(mx, my, mx + nx * 2.2, my + ny * 2.2, GREY, 1.0f);
            text(mx + nx * 3.0 - 1, my + ny * 3.0 - 1, 2.2, w.name, WHITE);
            if (done) text(mx - nx * 3.5 - 1, my - ny * 3.5 - 1, 2.2, fmt("%d", rank[n] + 1), GOLD);
        }
        fillCircle(eye, 1.3, GREEN, Z_LINE);
        text(eye.x + 2, eye.y - 1, 2.4, "EYE", GREEN);

        // The tree
        text(62, 80, 2.2, "BSP TREE", GREY);
        for (int n = 0; n < built; ++n) {
            for (int side = 0; side < 2; ++side) {
                const int child = side == 0 ? tree.nodes[n].front : tree.nodes[n].back;
                if (child < 0 || child >= built) continue;
                line(nodePos[n].x, nodePos[n].y, nodePos[child].x, nodePos[child].y, side == 0 ? GREEN : RED, 1.5f, Z_SHAPE);
            }
        }
        for (int n = 0; n < built; ++n) {
            fillRect(nodePos[n].x - 2.6, nodePos[n].y - 1.8, 5.2, 4.2, { 0.10f, 0.12f, 0.18f }, Z_PIXEL);
            text(nodePos[n].x - 2.0, nodePos[n].y - 0.8, 2.2, tree.nodes[n].seg.name, WHITE, 4.4);
        }
        text(62, 12, 2.0, "green: front   red: back", GREY);

        Info info;
        if (painted == 0) {
            info.add("BUILDING THE TREE", GOLD);
            if (built > 0) info.add("splitter: " + tree.nodes[built - 1].seg.name, WHITE);
            info.add("others go to its front", GREY);
            info.add("or back; a wall across", GREY);
            info.add("its line is cut in two", GREY);
            info.gap();
            info.add(fmt("walls cut: %d", tree.splits), CYAN);
        } else {
            info.add("PAINTING", GOLD);
            info.add("at each node: the side", GREY);
            info.add("away from the eye first,", GREY);
            info.add("then the node, then", GREY);
            info.add("the eye's side", GREY);
            info.gap();
            std::string seq;
            for (int k = 0; k < painted; ++k) seq += (k ? " " : "") + tree.nodes[order[k]].seg.name;
            for (size_t i = 0; i < seq.size(); i += 18) info.add(seq.substr(i, 18), CYAN);
        }
    }

    // ----- octree -----
    void basis(double d[3], double r[3], double u[3]) const {
        const double a = azimuth * PI / 180.0, e = 28.0 * PI / 180.0;
        d[0] = std::cos(e) * std::cos(a); d[1] = std::sin(e); d[2] = std::cos(e) * std::sin(a);
        // right = up x d, up' = d x right
        r[0] = d[2]; r[1] = 0; r[2] = -d[0];
        const double rl = std::hypot(r[0], r[2]);
        r[0] /= rl; r[2] /= rl;
        u[0] = d[1] * r[2] - d[2] * r[1];
        u[1] = d[2] * r[0] - d[0] * r[2];
        u[2] = d[0] * r[1] - d[1] * r[0];
    }
    void orderOctree() {
        double d[3], r[3], u[3];
        basis(d, r, u);
        octOrder = algo::octreeBackToFront(octree, d[0], d[1], d[2]);
    }

    void drawOctree() const {
        header("VISIBLE SURFACES: OCTREE", "Draw the leaves far-to-near: no depth buffer needed");
        double d[3], r[3], u[3];
        basis(d, r, u);
        auto proj = [&](double x, double y, double z) {
            x -= 4; y -= 4; z -= 4;
            return Point{ 46 + 5.6 * (x * r[0] + y * r[1] + z * r[2]), 44 + 5.6 * (x * u[0] + y * u[1] + z * u[2]) };
        };
        const int shown = std::min(step(), (int)octOrder.size());
        for (int k = 0; k < shown; ++k) {
            const algo::OctNode& n = octree[octOrder[k]];
            const Colour base = n.size >= 4 ? PURPLE : n.size == 2 ? CYAN : GOLD;
            const double x0 = n.x, y0 = n.y, z0 = n.z, s = n.size;
            // The three faces that face the viewer
            for (int axis = 0; axis < 3; ++axis) {
                const bool positive = d[axis] > 0;
                const double fixed = positive ? s : 0.0;
                auto corner = [&](double a, double b) {
                    double p[3];
                    p[axis] = fixed;
                    p[(axis + 1) % 3] = a;
                    p[(axis + 2) % 3] = b;
                    return proj(x0 + p[0], y0 + p[1], z0 + p[2]);
                };
                const double shade = axis == 1 ? 1.0 : axis == 0 ? 0.75 : 0.55;
                const std::vector<Point> face = { corner(0, 0), corner(s, 0), corner(s, s), corner(0, s) };
                fillPoly(face, scaled(base, shade), Z_SHAPE);
                outline(face, { 0.05f, 0.05f, 0.08f }, 1.0f, Z_SHAPE);
            }
        }
        int nodes = (int)octree.size(), full = 0, levels[4] = { 0, 0, 0, 0 };
        for (const algo::OctNode& n : octree)
            if (n.leaf && n.full) { ++full; ++levels[n.depth]; }

        Info info;
        info.add(fmt("leaf %d of %d", shown, (int)octOrder.size()), CYAN);
        info.gap();
        info.add(fmt("%d nodes, %d full leaves", nodes, full), WHITE);
        info.add("for 8 x 8 x 8 = 512 voxels", GREY);
        info.add(fmt("size 4: %d", levels[1]), PURPLE);
        info.add(fmt("size 2: %d", levels[2]), CYAN);
        info.add(fmt("size 1: %d", levels[3]), GOLD);
        info.gap();
        info.add("children are visited", GREY);
        info.add("farthest octant first;", GREY);
        info.add("nearer ones paint over", GREY);
    }
};

// ===========================================================================
// 7. Haptic texture (Unit V)
// ===========================================================================
class HapticTextureExhibit : public ModeExhibit {
public:
    HapticTextureExhibit() : ModeExhibit(4), now(0), probe(20), velocity(0), lateral(0), recordTimer(0), loops(0) {
        Rng rng(99);
        for (double& v : grit) v = rng.next() * 2 - 1;
    }

    void draw() const override {
        static const char* names[4] = { "SMOOTH", "GRATING", "BUMPS", "SANDPAPER" };
        header(std::string("HAPTIC TEXTURE: ") + names[mode], "Force on a probe stroked across a surface");

        // Surface in cross-section
        std::vector<Point> top;
        for (double x = 4; x <= 100.01; x += 0.5) top.push_back({ x, BASE + height(x) });
        glColor3f(0.20f, 0.17f, 0.14f);
        glBegin(GL_QUAD_STRIP);
        for (const Point& p : top) { glVertex3d(p.x, p.y, Z_SHAPE); glVertex3d(p.x, 12.0, Z_SHAPE); }
        glEnd();
        polyline(top, { 0.85f, 0.70f, 0.50f }, 2.0f);

        // Probe: a ball on a stylus, and the forces on it
        const Point tip = { probe, BASE + height(probe) + R };
        line(tip.x, tip.y, tip.x + 6, tip.y + 16, GREY, 3.0f);
        fillCircle(tip, R, WHITE, Z_LINE);
        arrow(tip, { tip.x + lateral * 7.0, tip.y }, GOLD, 2.5f);
        arrow({ tip.x, tip.y - R }, { tip.x, tip.y - R + 6 }, CYAN, 1.5f);

        // Lateral force over the last 4 s
        const Rect graph = { 4, 52, 100, 80 };
        frame(graph, GRID, 1.0f, Z_GRID);
        line(graph.minX, 66, graph.maxX, 66, GRID, 1.0f, Z_GRID);
        text(graph.minX + 1, graph.maxY - 3, 2.0, "SIDEWAYS FORCE, LAST 4 s", GREY);
        std::vector<Point> trace;
        for (const auto& s : history) trace.push_back({ graph.minX + (s.first - (now - 4.0)) / 4.0 * 96.0, 66 + s.second * 4.0 });
        polyline(trace, GOLD, 1.5f);

        const double period = 6.0;
        Info info;
        info.add(fmt("press force N = %.1f N", PRESS), WHITE);
        info.add(fmt("friction mu = %.2f", friction()), WHITE);
        info.add(fmt("speed %.0f units/s", std::fabs(velocity)), WHITE);
        info.add(fmt("sideways force %+.2f N", lateral), GOLD);
        info.gap();
        info.add("F = -N dh/dx", CYAN);
        info.add("    - mu N sign(v)", CYAN);
        if (mode == 1) info.add(fmt("felt as %.0f Hz buzz", std::fabs(velocity) / period), GREEN);
        info.gap();
        info.add(fmt("force loop: %d Hz", loops), GREY);
        info.add("screen: about 60 Hz", GREY);
        info.add("(touch needs ~1000)", GREY);
    }

    const char* help() const override { return "MOVE: stroke the probe   LEFT/RIGHT: texture"; }
    void motion(float x, float y, bool down) override { pointer.move(x, y, down); }

protected:
    int stepCount() const override { return 8; }
    float stepsPerSecond() const override { return 1.0f; }
    void tick(float dt) override {
        ModeExhibit::tick(dt);
        now += dt;
        pointer.idle += dt;
        const double target = pointer.live() ? std::max(6.0, std::min(98.0, pointer.x)) : 52 + 40 * std::sin(now * 0.7);
        // Haptic loop at 1 kHz: the probe follows the hand through a stiff spring
        const int steps = std::max(1, (int)std::round(dt * 1000));
        const double h = dt / steps;
        for (int i = 0; i < steps; ++i) {
            const double before = probe;
            probe += (target - probe) * std::min(1.0, 12.0 * h);
            velocity = (probe - before) / h;
            const double slope = (height(probe + 0.05) - height(probe - 0.05)) / 0.1;
            lateral = -PRESS * slope - friction() * PRESS * std::tanh(velocity / 3.0);
        }
        loops = (int)std::round(steps / std::max(1e-6, (double)dt));
        recordTimer += dt;
        if (recordTimer > 1.0 / 60.0) {
            recordTimer = 0;
            history.push_back({ now, std::max(-3.3, std::min(3.3, lateral)) });
        }
        while (!history.empty() && history.front().first < now - 4.0) history.pop_front();
    }

private:
    static constexpr double BASE = 30.0, R = 1.4, PRESS = 2.0;
    Pointer pointer;
    double now, probe, velocity, lateral, recordTimer;
    int loops;
    double grit[128];
    std::deque<std::pair<double, double> > history;

    double friction() const { static const double mu[4] = { 0.08, 0.15, 0.12, 0.55 }; return mu[mode]; }
    double height(double x) const {
        switch (mode) {
            case 1: return 1.6 * std::sin(2 * PI * x / 6.0);
            case 2: { const double m = std::fmod(x, 16.0) - 8.0; return 2.6 * std::exp(-m * m / 4.0); }
            case 3: { // smoothed noise
                const int i = (int)std::floor(x);
                const double f = x - i, a = grit[(i % 128 + 128) % 128], b = grit[((i + 1) % 128 + 128) % 128];
                return 0.9 * (a + (b - a) * f);
            }
            default: return 0.0;
        }
    }
};
constexpr double HapticTextureExhibit::BASE;
constexpr double HapticTextureExhibit::R;
constexpr double HapticTextureExhibit::PRESS;

} // namespace

std::vector<std::unique_ptr<Exhibit> > createLab2Exhibits() {
    std::vector<std::unique_ptr<Exhibit> > v;
    v.emplace_back(new IndexedColourExhibit());
    v.emplace_back(new InputModesExhibit());
    v.emplace_back(new VRInputExhibit());
    v.emplace_back(new Clip3DExhibit());
    v.emplace_back(new ImageSpaceExhibit());
    v.emplace_back(new ObjectSpaceExhibit());
    v.emplace_back(new HapticTextureExhibit());
    return v;
}
