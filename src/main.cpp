#include "raylib.h"
#include "relay_core.hpp"
#include "font_data.h"
#include "sprite_data.h"
#include <map>
#include <string>
#include <vector>
using namespace std;
using namespace relay;

const int winW = 1200;
const int winH = 740;
const int boardX = 70;
const int boardY = 120;
const int panelX = 700;
const float tickTime = 0.5f;

Planner planner;
Simulation sim;
GenResult gen;
bool haveGen = false;
bool isGenerated = false;
bool started = false;
bool running = false;
float timer = 0;
string seedText = "2026";
bool seedActive = false;
string msg = "Select a robot, then click a tile to plan.";
int tile = 100;

// ---------- fonts ----------

map<int, Font> regularFonts;
map<int, Font> boldFonts;
float uiScale = 1.0f; // window size / design size

// one font per pixel size so text stays sharp, also when scaled
Font getFont(int size, bool bold) {
    int px = (int)(size * uiScale + 0.5f);
    if (px < 6) px = 6;
    map<int, Font>& cache = bold ? boldFonts : regularFonts;
    if (cache.find(px) == cache.end()) {
        Font f = bold ? LoadFontFromMemory(".ttf", fontBold, fontBoldSize, px, NULL, 0)
                      : LoadFontFromMemory(".ttf", fontRegular, fontRegularSize, px, NULL, 0);
        SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
        cache[px] = f;
    }
    return cache[px];
}

void text(const string& s, float x, float y, int size, Color c, bool bold = false) {
    DrawTextEx(getFont(size, bold), s.c_str(), Vector2{x, y}, (float)size, 0.5f, c);
}

int textW(const string& s, int size, bool bold = false) {
    return (int)MeasureTextEx(getFont(size, bold), s.c_str(), (float)size, 0.5f).x;
}

void unloadFonts() {
    for (pair<const int, Font>& f : regularFonts) UnloadFont(f.second);
    for (pair<const int, Font>& f : boldFonts) UnloadFont(f.second);
}

const Color bgColor = {243, 245, 249, 255};
const Color inkColor = {30, 36, 48, 255};
const Color softInk = {105, 114, 130, 255};
const Color accent = {52, 104, 220, 255};

// ---------- sprites ----------

map<string, Texture2D> spriteTex;

void loadSprites() {
    for (int i = 0; i < spriteFileCount; i++) {
        Image img = LoadImageFromMemory(".png", spriteFiles[i].data, spriteFiles[i].size);
        if (img.data == NULL) continue;
        ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Texture2D t = LoadTextureFromImage(img);
        UnloadImage(img);
        GenTextureMipmaps(&t); // smooth when drawn small
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
        spriteTex[spriteFiles[i].name] = t;
    }
}

void unloadSprites() {
    for (auto& it : spriteTex) UnloadTexture(it.second);
    spriteTex.clear();
}

bool hasSprite(const string& name) { return spriteTex.count(name) > 0; }

// draws a sprite into a box, keeping its shape, feet on the bottom edge
bool drawSprite(const string& name, Rectangle dst) {
    auto it = spriteTex.find(name);
    if (it == spriteTex.end()) return false;
    Texture2D t = it->second;
    float s = min(dst.width / t.width, dst.height / t.height);
    float w = t.width * s, h = t.height * s;
    DrawTexturePro(t, Rectangle{0, 0, (float)t.width, (float)t.height},
                   Rectangle{dst.x + (dst.width - w) / 2, dst.y + dst.height - h, w, h},
                   Vector2{0, 0}, 0.0f, WHITE);
    return true;
}

// sprite with its feet at (cx, bottom), h pixels tall
void drawSpriteAt(const string& name, float cx, float bottom, float h) {
    drawSprite(name, Rectangle{cx - h, bottom - h, h * 2, h});
}

const char* actorSprite[3] = {"engineer", "scout", "runner"};

Color robotColor(int a) {
    if (a == ENGINEER) return Color{30, 120, 220, 255};
    if (a == SCOUT) return Color{150, 60, 200, 255};
    return Color{220, 60, 60, 255};
}

// ---------- state changes ----------

void resetRun() {
    sim.reset(planner.level);
    started = false;
    running = false;
    timer = 0;
}

void loadLevel(const Level& lv, bool generated) {
    planner.load(lv); // old plans are cleared
    isGenerated = generated;
    resetRun();
    int rows = lv.terrain.size();
    int cols = lv.terrain[0].size();
    tile = min(100, min(600 / cols, 540 / rows));
}

void loadFixed() {
    loadLevel(trainingLevel(), false);
    msg = "Fixed training map loaded.";
}

void generateMap() {
    unsigned seed = (unsigned)stoul(seedText.empty() ? "0" : seedText);
    gen = generateLevel(seed);
    if (gen.ok) {
        haveGen = true;
        loadLevel(gen.level, true);
        msg = gen.message + " (win in " + to_string(gen.deliveryTick) + " ticks)";
    } else {
        haveGen = false;
        loadFixed();
        msg = gen.message;
    }
}

void startRun() {
    sim.begin(planner.level, planner.plans); // copy plans into queues
    started = true;
}

bool finished() { return sim.result != ReplayResult::Running; }

void doStep() {
    if (finished()) {
        msg = "Mission is over, press Reset.";
        return;
    }
    if (!started) startRun();
    running = false;
    timer = 0;
    sim.stepTick();
}

void doRun() {
    if (finished()) {
        msg = "Mission is over, press Reset.";
        return;
    }
    if (!started) startRun();
    running = true;
}

// ---------- helpers ----------

bool mouseCell(Cell& out) {
    Vector2 m = GetMousePosition();
    int rows = planner.level.terrain.size();
    int cols = planner.level.terrain[0].size();
    if (m.x < boardX || m.y < boardY) return false;
    int col = (int)((m.x - boardX) / tile);
    int row = (int)((m.y - boardY) / tile);
    if (col >= cols || row >= rows) return false;
    out = Cell{row, col};
    return true;
}

// editing after a pause or a finished run goes back to planning first
bool prepareEdit() {
    if (running) {
        msg = "Pause or Reset before editing the plans.";
        return false;
    }
    if (started) resetRun();
    return true;
}

void boardClick(Cell c, bool right) {
    if (!right) {
        for (int a = 0; a < 3; a++) {
            if (sim.pos[a] == c) { // clicking a robot selects it
                planner.selected = a;
                msg = actorName(a) + " selected.";
                return;
            }
        }
    }
    if (!prepareEdit()) return;
    if (planner.selected < 0) {
        msg = "Select a robot first.";
        return;
    }
    msg = planner.addDestination(planner.selected, c);
}

string fit(string s, int size, int maxW, bool bold = false) {
    if (textW(s, size, bold) <= maxW) return s;
    while (!s.empty() && textW(s + "...", size, bold) > maxW) s.pop_back();
    return s + "...";
}

Color shade(Color c, int d) {
    int r = c.r + d, g = c.g + d, b = c.b + d;
    r = r < 0 ? 0 : (r > 255 ? 255 : r);
    g = g < 0 ? 0 : (g > 255 ? 255 : g);
    b = b < 0 ? 0 : (b > 255 ? 255 : b);
    return Color{(unsigned char)r, (unsigned char)g, (unsigned char)b, c.a};
}

void centerText(Rectangle r, const string& t, int size, Color c, bool bold = false) {
    int tw = textW(t, size, bold);
    text(t, r.x + (r.width - tw) / 2, r.y + (r.height - size) / 2 - 1, size, c, bold);
}

// primary buttons are blue, others are light
bool button(float x, float y, float w, float h, const string& label, bool on = true,
            bool hi = false, bool primary = false) {
    Rectangle r = {x, y, w, h};
    bool hot = on && CheckCollisionPointRec(GetMousePosition(), r);
    Color bg = Color{255, 255, 255, 255};
    Color fg = inkColor;
    Color line = Color{200, 206, 218, 255};
    if (primary) { bg = accent; fg = WHITE; line = accent; }
    if (hi) { bg = Color{255, 236, 170, 255}; line = Color{230, 190, 60, 255}; }
    if (hot) bg = shade(bg, -14);
    if (!on) { bg = Color{232, 235, 241, 255}; fg = Color{160, 166, 178, 255}; line = bg; }
    DrawRectangleRounded(r, 0.25f, 8, bg);
    DrawRectangleRoundedLines(r, 0.25f, 8, line);
    centerText(r, label, 16, fg, true);
    return hot && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void tag(Rectangle r, const string& t, Color c) {
    text(fit(t, 12, (int)r.width - 8, true), r.x + 5, r.y + r.height - 17, 12, c, true);
}

Rectangle tileRect(Cell c) {
    return Rectangle{(float)(boardX + c.col * tile), (float)(boardY + c.row * tile), (float)tile,
                     (float)tile};
}

// ---------- drawing the board ----------

void drawTerrain() {
    const Level& lv = planner.level;
    int rows = lv.terrain.size();
    int cols = lv.terrain[0].size();
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            Cell here = {r, c};
            Rectangle rect = tileRect(here);
            Rectangle box = {rect.x + 1.5f, rect.y + 1.5f, rect.width - 3, rect.height - 3};
            bool wall = lv.terrain[r][c] == '#';
            if (!drawSprite(wall ? "wall" : "floor", box)) {
                DrawRectangleRounded(box, 0.12f, 6, wall ? Color{58, 64, 82, 255} : Color{255, 255, 255, 255});
                if (!wall) DrawRectangleRoundedLines(box, 0.12f, 6, Color{205, 211, 224, 255});
            }
            if (wall) continue;
            // object picture sits above the label strip
            Rectangle pic = {rect.x + 8, rect.y + 4, rect.width - 16, rect.height - 22};
            Rectangle in = {rect.x + 9, rect.y + 9, rect.width - 18, rect.height - 34};
            if (here == lv.cartParking) {
                drawSprite("park", pic);
                tag(rect, "PARK", softInk);
            }
            if (here == lv.plate) {
                if (!drawSprite("plate", pic)) DrawRectangleRounded(in, 0.2f, 6, Color{255, 214, 102, 255});
                tag(rect, "PLATE", Color{140, 100, 0, 255});
            }
            if (here == lv.switchTile) {
                if (!drawSprite("switch", pic)) DrawRectangleRounded(in, 0.2f, 6, Color{214, 196, 244, 255});
                tag(rect, "SWITCH", Color{95, 60, 150, 255});
            }
            if (here == lv.exit) {
                if (!drawSprite("exit", pic)) DrawRectangleRounded(in, 0.2f, 6, Color{176, 230, 186, 255});
                tag(rect, "EXIT", Color{30, 110, 50, 255});
            }
            if (here == lv.gate) {
                Color brown = Color{140, 98, 62, 255};
                bool open = sim.gateOpen();
                if (!drawSprite(open ? "gate_open" : "gate_closed", pic)) {
                    if (open) {
                        DrawRectangleRoundedLines(in, 0.2f, 6, brown);
                        DrawRectangleRoundedLines(Rectangle{in.x + 1, in.y + 1, in.width - 2, in.height - 2}, 0.2f, 6, brown);
                    } else {
                        DrawRectangleRounded(in, 0.2f, 6, brown);
                    }
                }
                tag(rect, open ? "GATE open" : "GATE closed", brown);
            }
            if (here == lv.core && !sim.hasCore) {
                if (!drawSprite("core", pic)) {
                    Vector2 mid = {in.x + in.width / 2, in.y + in.height / 2};
                    DrawCircleV(mid, tile / 6.0f + 2, Color{210, 150, 0, 255});
                    DrawCircleV(mid, tile / 6.0f, Color{255, 200, 40, 255});
                }
                tag(rect, "CORE", Color{140, 100, 0, 255});
            }
        }
    }
    // column letters and row numbers
    for (int c = 0; c < cols; c++) {
        centerText(Rectangle{(float)(boardX + c * tile), (float)(boardY - 26), (float)tile, 20},
                   string(1, char('A' + c)), 16, softInk, true);
    }
    for (int r = 0; r < rows; r++) {
        centerText(Rectangle{(float)(boardX - 30), (float)(boardY + r * tile), 26, (float)tile},
                   to_string(r + 1), 16, softInk, true);
    }
}

void drawRoutes() {
    for (int a = 0; a < 3; a++) {
        Cell cur = planner.startOf(a);
        int n = 0;
        for (const Command& cmd : planner.list(a)) {
            if (!cmd) continue; // wait has no tile
            cur = *cmd;
            n++;
            Rectangle r = tileRect(cur);
            Vector2 mid = {r.x + 14 + 18.0f * a, r.y + 14};
            DrawCircleV(mid, 9, Fade(robotColor(a), 0.85f));
            if (planner.selected == a) centerText(Rectangle{mid.x - 9, mid.y - 9, 18, 18}, to_string(n), 11, WHITE, true);
        }
    }
}

void drawActors() {
    // cart
    Rectangle cr = tileRect(sim.cart);
    Rectangle cpic = {cr.x + 10, cr.y + 8, cr.width - 20, cr.height - 26};
    if (!drawSprite(sim.cartFrozen ? "cart_frozen" : "cart", cpic)) {
        float cs = tile * 0.46f;
        Rectangle body = {cr.x + (cr.width - cs) / 2, cr.y + (cr.height - cs) / 2 - 4, cs, cs};
        DrawRectangleRounded(body, 0.25f, 6, sim.cartFrozen ? Color{130, 138, 150, 255} : Color{70, 150, 165, 255});
        centerText(body, "C", 20, WHITE, true);
        text(sim.cartFrozen ? "cart frozen" : "cart moving", cr.x + 6, cr.y + 5, 11, softInk, true);
    }

    const char* letters[3] = {"E", "S", "R"};
    for (int a = 0; a < 3; a++) {
        Rectangle r = tileRect(sim.pos[a]);
        Vector2 mid = {r.x + r.width / 2, r.y + r.height / 2 - 4};
        float rad = tile * 0.27f;
        if (hasSprite(actorSprite[a])) {
            float bottom = r.y + r.height - tile * 0.07f;
            float h = a == RUNNER ? tile * 0.62f : tile * 0.84f;
            DrawEllipse((int)mid.x, (int)bottom, tile * 0.2f, tile * 0.05f, Fade(BLACK, 0.18f)); // shadow
            drawSpriteAt(actorSprite[a], mid.x, bottom, h);
            if (a == RUNNER && sim.hasCore) { // runner carries the core
                Vector2 c = {mid.x + tile * 0.22f, r.y + tile * 0.22f};
                DrawCircleV(c, tile * 0.15f, Fade(Color{255, 200, 40, 255}, 0.35f));
                drawSpriteAt("core", c.x, c.y + tile * 0.12f, tile * 0.26f);
            }
        } else {
            DrawCircleV(Vector2{mid.x, mid.y + 2}, rad, Fade(BLACK, 0.12f)); // shadow
            DrawCircleV(mid, rad, robotColor(a));
            if (a == RUNNER && sim.hasCore) DrawRing(mid, rad + 2, rad + 5, 0, 360, 40, Color{255, 200, 40, 255});
            centerText(Rectangle{mid.x - rad, mid.y - rad, rad * 2, rad * 2}, letters[a], 22, WHITE, true);
        }
        if (planner.selected == a) DrawRectangleRoundedLines(Rectangle{r.x + 2, r.y + 2, r.width - 4, r.height - 4}, 0.12f, 6, Color{255, 190, 0, 255});
        if (started && sim.blocked[a]) {
            Rectangle b = tileRect(sim.blockedCell[a]);
            Rectangle bb = {b.x + 2, b.y + 2, b.width - 4, b.height - 4};
            DrawRectangleRoundedLines(bb, 0.12f, 6, Color{220, 40, 40, 255});
            DrawRectangleRoundedLines(Rectangle{bb.x + 1, bb.y + 1, bb.width - 2, bb.height - 2}, 0.12f, 6, Color{220, 40, 40, 255});
        }
    }
}

// ---------- panel ----------

string outcomeText() {
    if (!started) return "Planning";
    if (sim.result == ReplayResult::Delivered) return "WIN, delivered on tick " + to_string(sim.deliveryTick);
    if (sim.result == ReplayResult::Failed) return "FAILED, deadline reached";
    return running ? "Running" : "Paused";
}

void statusLine(int x, int y, const string& label, const string& value, Color vc) {
    text(label, x, y, 16, softInk);
    text(value, x + 78, y, 16, vc, true);
}

void drawPanel() {
    int x = panelX;
    DrawRectangleRounded(Rectangle{(float)x - 16, 8, (float)winW - x - 4, (float)winH - 16}, 0.02f, 8, WHITE);

    // map controls
    if (button(x, 18, 110, 32, "Fixed Map")) loadFixed();
    text("Seed", x + 124, 26, 16, softInk);
    Rectangle box = {(float)x + 168, 18, 110, 32};
    DrawRectangleRounded(box, 0.25f, 8, Color{248, 249, 252, 255});
    DrawRectangleRoundedLines(box, 0.25f, 8, seedActive ? accent : Color{200, 206, 218, 255});
    text(seedText + (seedActive && ((int)(GetTime() * 2) % 2 == 0) ? "|" : ""), x + 178, 26, 16, inkColor, true);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) seedActive = CheckCollisionPointRec(GetMousePosition(), box);
    if (seedActive) {
        int k = GetCharPressed();
        while (k > 0) {
            if (k >= '0' && k <= '9' && seedText.size() < 9) seedText += (char)k;
            k = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !seedText.empty()) seedText.pop_back();
        if (IsKeyPressed(KEY_ENTER)) generateMap();
    }
    if (button(x + 290, 18, 110, 32, "Generate", true, false, true)) generateMap();

    // status
    int y = 68;
    Color outCol = inkColor;
    if (sim.result == ReplayResult::Delivered) outCol = Color{30, 130, 60, 255};
    if (sim.result == ReplayResult::Failed) outCol = Color{200, 40, 40, 255};
    statusLine(x, y, "Tick", to_string(sim.tick) + " / " + to_string(tickLimit), inkColor);
    statusLine(x, y + 24, "Outcome", outcomeText(), outCol);
    statusLine(x, y + 48, "Gate", sim.gateOpen() ? "open" : "closed", inkColor);
    string core = sim.hasCore ? "carried by the Runner" : "on the floor";
    if (sim.result == ReplayResult::Delivered) core = "delivered";
    statusLine(x, y + 72, "Core", core, inkColor);
    statusLine(x, y + 96, "Cart", sim.cartFrozen ? "frozen" : "moving", inkColor);

    // robot select, wait, clear
    text("PLAN", x, 182, 12, softInk, true);
    const char* names[3] = {"Engineer", "Scout", "Runner"};
    for (int a = 0; a < 3; a++) {
        if (button(x + a * 156, 200, 148, 32, names[a], true, planner.selected == a)) {
            planner.selected = a;
            msg = actorName(a) + " selected.";
        }
    }
    bool canEdit = !running && planner.selected >= 0;
    if (button(x, 240, 110, 32, "Wait", canEdit) && prepareEdit()) {
        planner.addWait(planner.selected);
        msg = actorName(planner.selected) + ": added one wait.";
    }
    if (button(x + 118, 240, 110, 32, "Undo Last", canEdit) && prepareEdit()) {
        bool done = planner.undoLast(planner.selected);
        msg = done ? actorName(planner.selected) + ": last command removed."
                   : actorName(planner.selected) + " has nothing to undo.";
    }
    if (button(x + 236, 240, 110, 32, "Clear Plan", canEdit) && prepareEdit()) {
        planner.clearPlan(planner.selected);
        msg = actorName(planner.selected) + ": plan cleared.";
    }
    if (button(x + 354, 240, 110, 32, "Clear All", !running) && prepareEdit()) {
        planner.clearAll();
        msg = "All three plans cleared.";
    }

    // playback
    text("PLAYBACK", x, 286, 12, softInk, true);
    if (button(x, 304, 110, 34, "Run", !finished(), false, true)) doRun();
    if (button(x + 118, 304, 110, 34, "Pause", started && running)) running = false;
    if (button(x + 236, 304, 110, 34, "Step", !finished())) doStep();
    if (button(x + 354, 304, 110, 34, "Reset")) {
        resetRun();
        msg = "Reset. Plans kept, edit them if you want.";
    }

    // plan loaders
    text("DEMO PLANS", x, 350, 12, softInk, true);
    if (button(x, 368, 148, 32, "Training plan", !running && !isGenerated) && prepareEdit()) {
        planner.plans = trainingPlan();
        msg = "Training plan loaded.";
    }
    if (button(x + 156, 368, 148, 32, "Broken plan", !running && !isGenerated) && prepareEdit()) {
        planner.plans = trainingPlan();
        planner.plans.engineer = {Cell{1, 1}, Cell{1, 0}}; // no waits
        msg = "Broken plan loaded (no engineer waits).";
    }
    if (button(x + 312, 368, 152, 32, "Generated win plan", !running && isGenerated && haveGen) && prepareEdit()) {
        planner.plans = gen.plan;
        msg = "Winning plan for seed " + to_string(gen.seed) + " loaded.";
    }

    // command rows
    text("COMMANDS", x, 416, 12, softInk, true);
    for (int a = 0; a < 3; a++) {
        int ry = 436 + a * 50;
        if (hasSprite(actorSprite[a])) drawSpriteAt(actorSprite[a], x + 8, ry + 20, 24);
        else DrawCircle(x + 8, ry + 10, 7, robotColor(a));
        string line = planText(planner.list(a));
        text(actorName(a), x + 22, ry, 15, inkColor, true);
        text(fit(line, 14, 380), x + 100, ry + 1, 14, inkColor);
        string next = started ? sim.nextText(a) : (planner.list(a).empty() ? "none" :
                      (planner.list(a)[0] ? cellName(*planner.list(a)[0]) : string("Wait")));
        text("next: " + next, x + 22, ry + 22, 13, softInk);
    }

    // events
    text("RECENT EVENTS", x, 590, 12, softInk, true);
    int n = sim.events.size();
    int from = max(0, n - 7);
    for (int i = from; i < n; i++) {
        bool bad = sim.events[i].find("blocked") != string::npos;
        text(fit(sim.events[i], 13, 460), x, 610 + (i - from) * 17, 13, bad ? Color{200, 40, 40, 255} : inkColor);
    }
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(winW, winH, "Core Relay");
    ToggleBorderlessWindowed(); // start in full screen, F11 or Esc goes back to a window
    SetWindowMinSize(900, 555);
    SetExitKey(KEY_NULL); // esc only leaves full screen
    SetTargetFPS(60);
    loadSprites();
    loadFixed();

    while (!WindowShouldClose()) {
        // fit the fixed layout into the window, keep the ratio
        float sw = (float)GetScreenWidth();
        float sh = (float)GetScreenHeight();
        uiScale = min(sw / winW, sh / winH);
        float offX = (sw - winW * uiScale) / 2;
        float offY = (sh - winH * uiScale) / 2;
        SetMouseOffset((int)-offX, (int)-offY); // mouse in layout coordinates
        SetMouseScale(1.0f / uiScale, 1.0f / uiScale);

        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
        if (IsKeyPressed(KEY_ESCAPE) && IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
            ToggleBorderlessWindowed();
        }

        // playback: add frame time, tick every 0.5 s
        if (running) {
            timer += GetFrameTime();
            while (running && timer >= tickTime) {
                timer -= tickTime;
                sim.stepTick();
                if (finished()) running = false;
            }
        }

        // board clicks
        bool left = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool right = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
        Cell c;
        if ((left || right) && mouseCell(c)) boardClick(c, right);

        BeginDrawing();
        ClearBackground(bgColor);
        Camera2D cam = {Vector2{offX, offY}, Vector2{0, 0}, 0.0f, uiScale};
        BeginMode2D(cam);
        text("Core Relay", 30, 12, 30, inkColor, true);
        string sub = isGenerated ? "Generated map, seed " + to_string(gen.seed) +
                                   ", attempt " + to_string(gen.attempt)
                                 : "Fixed training map";
        text(sub, 30, 50, 16, softInk, true);
        text("Click a robot to select it. Left click a tile = route. Right click = route to a "
             "tile with a robot.", 30, 72, 13, softInk);
        drawTerrain();
        drawRoutes();
        drawActors();
        drawPanel();
        text(fit(msg, 15, 620), boardX, boardY + 566, 15, inkColor, true);
        if (button(560, 16, 110, 30, IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) ? "Exit full" : "Full screen")) {
            ToggleBorderlessWindowed();
        }
        EndMode2D();
        EndDrawing();
    }

    unloadSprites();
    unloadFonts();
    CloseWindow();
    return 0;
}
