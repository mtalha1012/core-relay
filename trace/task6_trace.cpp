// Task 6 - console evidence for maze generation and the winning replay.
#include "relay_core.hpp"
#include <cstdlib>
#include <iostream>
using namespace std;
using namespace relay;

static void printBoard(const Level& lv) {
    for (int r = 0; r < (int)lv.terrain.size(); r++) {
        cout << "   ";
        for (int c = 0; c < (int)lv.terrain[r].size(); c++) {
            Cell x{r, c};
            char ch = lv.terrain[r][c];
            if (x == lv.runner) ch = 'R';
            else if (x == lv.engineer) ch = 'E';
            else if (x == lv.scout) ch = 'S';
            else if (x == lv.plate) ch = 'P';
            else if (x == lv.switchTile) ch = 'W';
            else if (x == lv.gate) ch = 'G';
            else if (x == lv.core) ch = 'C';
            else if (x == lv.exit) ch = 'X';
            else if (x == lv.cartParking) ch = 'K';
            cout << ch << ' ';
        }
        cout << endl;
    }
    cout << "   R runner, E engineer, S scout, P plate, W switch, G gate, C core, X exit, K cart parking"
         << endl;
}

static bool sameLayout(const Level& a, const Level& b) {
    return a.terrain == b.terrain && a.runner == b.runner && a.engineer == b.engineer &&
           a.scout == b.scout && a.plate == b.plate && a.switchTile == b.switchTile &&
           a.gate == b.gate && a.core == b.core && a.exit == b.exit && a.cartParking == b.cartParking;
}

int main(int argc, char** argv) {
    unsigned seed = (argc > 1) ? (unsigned)strtoul(argv[1], nullptr, 10) : 2026u;

    cout << "===== Generate with seed " << seed << " =====" << endl;
    GenResult g = generateLevel(seed);
    cout << "   " << g.message << endl;
    cout << "   Maze counts: rooms " << g.maze.rooms << ", passages " << g.maze.passages
         << ", floor tiles " << g.maze.floors << " (expected 9 / 8 / 17)" << endl;
    if (!g.ok) return 1;
    printBoard(g.level);

    cout << endl << "===== Winning replay =====" << endl;
    cout << "   Engineer: " << planText(g.plan.engineer) << endl;
    cout << "   Scout:    " << planText(g.plan.scout) << endl;
    cout << "   Runner:   " << planText(g.plan.runner) << endl;
    Simulation sim;
    sim.begin(g.level, g.plan);
    while (sim.result == ReplayResult::Running) sim.stepTick();
    for (const string& e : sim.events) cout << "   " << e << endl;
    cout << "   Result: " << sim.resultText() << " (helper reported tick " << g.deliveryTick << ")"
         << endl;

    cout << endl << "===== Same seed twice =====" << endl;
    GenResult g2 = generateLevel(seed);
    cout << "   First:  attempt " << g.attempt << endl;
    cout << "   Second: attempt " << g2.attempt << endl;
    cout << "   Identical layout: " << (sameLayout(g.level, g2.level) ? "yes" : "no") << endl;

    cout << endl << "===== Forced rejection =====" << endl;
    GenResult f = generateLevel(seed, true);
    cout << "   " << f.message << " (attempts used: " << f.attempt << ")" << endl;
    return 0;
}
