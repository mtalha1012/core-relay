// Task 4 - console traces for the fixed training mission.
#include "relay_core.hpp"
#include <cstdlib>
#include <iostream>
using namespace std;
using namespace relay;

static void printPlans(const Plans& p) {
    cout << "  Engineer: " << planText(p.engineer) << endl;
    cout << "  Scout:    " << planText(p.scout) << endl;
    cout << "  Runner:   " << planText(p.runner) << endl;
}

static void runTrace(const string& title, const string& expected, const Plans& p) {
    cout << endl << "===== " << title << " =====" << endl;
    printPlans(p);
    cout << "  Expected: " << expected << endl << endl;

    Simulation sim;
    sim.begin(trainingLevel(), p);
    while (sim.result == ReplayResult::Running) {
        size_t before = sim.events.size();
        sim.stepTick();
        for (size_t i = before; i < sim.events.size(); i++) cout << "  " << sim.events[i] << endl;
        cout << "  >> " << sim.snapshot() << endl;
        cout << "     next: Engineer=" << sim.nextText(ENGINEER) << "  Scout=" << sim.nextText(SCOUT)
             << "  Runner=" << sim.nextText(RUNNER) << endl;
    }
    cout << "  Observed: " << sim.resultText() << endl;
}

int main(int argc, char** argv) {
    int only = (argc > 1) ? atoi(argv[1]) : 0;
    const Plans base = trainingPlan();

    if (only == 0 || only == 1)
        runTrace("1. Successful plan", "Delivered on tick 4", base);

    if (only == 0 || only == 2) {
        Plans p = base;
        p.engineer = {Cell{1, 1}, Cell{1, 0}};  // both waits removed
        runTrace("2. Broken plan (no Engineer waits)",
                 "first block on tick 2, C3 stays at the front of the Runner queue, fails", p);
    }

    if (only == 0 || only == 3) {
        Plans p = base;
        p.engineer = {Cell{1, 1}, nullopt, Cell{1, 0}};  // fewest waits
        runTrace("3. Repaired plan (one Engineer wait)", "Delivered on tick 4", p);
    }

    if (only == 0 || only == 4) {
        Plans p = base;
        p.scout.clear();
        runTrace("4. Clear the Scout plan", "cart blocks E3 on tick 4, Runner wins on tick 5", p);
    }

    if (only == 0 || only == 5) {
        Plans p = base;
        p.scout.insert(p.scout.begin(), nullopt);
        runTrace("5. Delay the Scout by one tick", "cart frozen on E3, mission fails", p);
    }

    if (only == 0 || only == 6) {
        cout << endl << "===== 6. Append waypoint C2 =====" << endl;
        Planner pl;
        pl.load(trainingLevel());
        pl.plans = base;
        cout << "  Runner before: " << planText(pl.plans.runner) << endl;
        cout << "  " << pl.addDestination(RUNNER, Cell{1, 2}) << endl;
        cout << "  Runner after:  " << planText(pl.plans.runner) << endl;

        cout << endl << "===== 7. Reset and repeat =====" << endl;
        Simulation a, b;
        a.begin(trainingLevel(), base);
        while (a.result == ReplayResult::Running) a.stepTick();
        b.begin(trainingLevel(), base);
        b.stepTick();
        b.reset(trainingLevel());           // reset mid-run
        b.begin(trainingLevel(), base);     // rebuild the queues and run again
        while (b.result == ReplayResult::Running) b.stepTick();
        cout << "  Run 1: " << a.events.size() << " events, " << a.resultText() << endl;
        cout << "  Run 2: " << b.events.size() << " events, " << b.resultText() << endl;
        cout << "  Same sequence of events: " << (a.events == b.events ? "yes" : "no") << endl;
    }
    return 0;
}
