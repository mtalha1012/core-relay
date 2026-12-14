#include "relay_core.hpp"
#include <iostream>
using namespace std;
using namespace relay;

int fails = 0;

void check(bool ok, const string& what) {
    cout << (ok ? "[PASS] " : "[FAIL] ") << what << endl;
    if (!ok) fails++;
}

// run a plan, print every tick
Simulation runPlan(const Level& lv, const Plans& p, bool verbose) {
    Simulation sim;
    sim.begin(lv, p);
    while (sim.result == ReplayResult::Running) {
        size_t before = sim.events.size();
        sim.stepTick();
        if (verbose) {
            for (size_t i = before; i < sim.events.size(); i++) cout << "   " << sim.events[i] << endl;
            cout << " " << sim.snapshot() << endl;
            cout << "   next: E=" << sim.nextText(ENGINEER) << " S=" << sim.nextText(SCOUT)
                 << " R=" << sim.nextText(RUNNER) << endl;
        }
    }
    return sim;
}

int firstBlockedTick(const Level& lv, const Plans& p, string& front) {
    Simulation sim;
    sim.begin(lv, p);
    while (sim.result == ReplayResult::Running) {
        sim.stepTick();
        if (sim.blocked[RUNNER]) {
            front = sim.nextText(RUNNER);
            return sim.tick;
        }
    }
    return -1;
}

void printMap(const Level& lv) {
    for (int r = 0; r < (int)lv.terrain.size(); r++) {
        string line = lv.terrain[r];
        cout << "   " << line << endl;
    }
}

int main() {
    Level lv = trainingLevel();

    cout << "== task 1: bfs ==" << endl;
    Level closed = lv; // gate is only blocked at run time, planning ignores it
    optional<vector<Cell>> path = findPath(closed, Cell{2, 0}, Cell{2, 4});
    string text;
    if (path) for (Cell c : *path) text += cellName(c) + " ";
    cout << "   A3 to E3: " << text << endl;
    check(text == "B3 C3 D3 E3 ", "A3 to E3 gives B3 C3 D3 E3");
    check(!findPath(lv, Cell{2, 0}, Cell{1, 2}).has_value(), "wall target rejected");
    check(!findPath(lv, Cell{2, 0}, Cell{9, 9}).has_value(), "out of bounds rejected");
    check(findPath(lv, Cell{2, 0}, Cell{2, 0})->empty(), "same tile is zero moves");

    cout << endl << "== task 4: successful plan ==" << endl;
    Simulation ok = runPlan(lv, trainingPlan(), true);
    check(ok.result == ReplayResult::Delivered && ok.deliveryTick == 4, "delivers on tick 4");

    cout << endl << "== task 4: broken plan (no engineer waits) ==" << endl;
    Plans broken = trainingPlan();
    broken.engineer = {Cell{1, 1}, Cell{1, 0}};
    string front;
    int bt = firstBlockedTick(lv, broken, front);
    cout << "   first blocked tick: " << bt << ", runner queue front: " << front << endl;
    Simulation bad = runPlan(lv, broken, true);
    check(bt == 2 && front == "C3", "first block is tick 2, front stays C3");
    check(bad.result == ReplayResult::Failed, "broken plan fails");

    cout << endl << "== task 4: repaired plan (fewest waits) ==" << endl;
    Plans fixed = trainingPlan();
    fixed.engineer = {Cell{1, 1}, nullopt, Cell{1, 0}};
    Simulation fx = runPlan(lv, fixed, true);
    check(fx.result == ReplayResult::Delivered, "one wait is enough");
    check(bad.result == ReplayResult::Failed, "zero waits is not enough");

    cout << endl << "== task 4: additional checks ==" << endl;
    Plans p = trainingPlan();
    p.scout.clear();
    Simulation a = runPlan(lv, p, false);
    check(a.result == ReplayResult::Delivered && a.deliveryTick == 5, "clear scout: win on tick 5");

    p = trainingPlan();
    p.scout.insert(p.scout.begin(), nullopt);
    Simulation b = runPlan(lv, p, false);
    check(b.result == ReplayResult::Failed && b.cart == lv.exit, "delay scout: cart frozen on E3, fail");

    Planner pl;
    pl.load(lv);
    pl.plans = trainingPlan();
    string before = planText(pl.plans.runner);
    string msg = pl.addDestination(RUNNER, Cell{1, 2});
    cout << "   " << msg << endl;
    check(msg.rfind("Rejected", 0) == 0 && planText(pl.plans.runner) == before, "wall waypoint rejected, plan intact");

    Simulation r1 = runPlan(lv, trainingPlan(), false);
    Simulation r2 = runPlan(lv, trainingPlan(), false);
    Simulation r3;
    r3.begin(lv, trainingPlan());
    r3.stepTick();
    r3.reset(lv); // reset then repeat
    r3.begin(lv, trainingPlan());
    while (r3.result == ReplayResult::Running) r3.stepTick();
    check(r1.events == r2.events && r1.events == r3.events, "reset and repeat gives same events");

    cout << endl << "== tasks 5 and 6: generation ==" << endl;
    unsigned seed = 2026;
    GenResult g = generateLevel(seed);
    cout << "   " << g.message << endl;
    cout << "   rooms " << g.maze.rooms << ", passages " << g.maze.passages << ", floors "
         << g.maze.floors << endl;
    printMap(g.level);
    check(g.ok, "seed 2026 generates a board");
    check(g.maze.rooms == 9 && g.maze.passages == 8 && g.maze.floors == 17, "maze counts 9 / 8 / 17");

    Simulation gs = runPlan(g.level, g.plan, false);
    check(gs.result == ReplayResult::Delivered && gs.deliveryTick == g.deliveryTick,
          "generated plan wins again from a fresh start");

    GenResult g2 = generateLevel(seed);
    check(g2.level.terrain == g.level.terrain && g2.attempt == g.attempt &&
              g2.level.gate == g.level.gate && g2.level.core == g.level.core &&
              g2.level.engineer == g.level.engineer && g2.level.scout == g.level.scout &&
              g2.level.runner == g.level.runner && g2.level.plate == g.level.plate &&
              g2.level.switchTile == g.level.switchTile && g2.level.exit == g.level.exit &&
              g2.level.cartParking == g.level.cartParking,
          "same seed gives identical layout");

    GenResult forced = generateLevel(seed, true);
    cout << "   " << forced.message << endl;
    check(!forced.ok && forced.attempt == maxAttempts, "forced rejection stops after 100 attempts");

    int good = 0;
    int worst = 0;
    for (unsigned s = 1; s <= 300; s++) {
        GenResult t = generateLevel(s);
        if (t.ok) {
            good++;
            if (t.attempt > worst) worst = t.attempt;
            Simulation ts = runPlan(t.level, t.plan, false);
            if (ts.result != ReplayResult::Delivered) good--;
        }
    }
    cout << "   seeds 1 to 300: " << good << " good boards, worst attempt " << worst << endl;
    check(good == 300, "every seed from 1 to 300 gives a winning board");

    cout << endl << (fails == 0 ? "all checks passed" : "some checks failed") << endl;
    return fails;
}
