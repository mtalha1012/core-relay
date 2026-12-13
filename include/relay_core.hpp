#pragma once

#include "relay_support.hpp"
#include <deque>
#include <optional>
#include <string>
#include <vector>
using namespace std;

namespace relay {

    enum Actor { ENGINEER = 0, SCOUT = 1, RUNNER = 2 };
    typedef Plans::Command Command;

    const int maxAttempts = 100;

    string cellName(Cell c);
    string actorName(int a);
    bool inBounds(const Level& lv, Cell c);
    bool isWall(const Level& lv, Cell c);

    // Task 1: BFS. path leaves out the start tile. nullopt = bad or unreachable
    optional<vector<Cell>> findPath(const Level& lv, Cell start, Cell goal,
                                    const vector<Cell>& blocked = {});
    vector<Cell> reachableCells(const Level& lv, Cell start, const vector<Cell>& blocked);

    // Task 2: editable plans
    struct Planner {
        Level level;
        Plans plans;
        int selected = -1;

        void load(const Level& lv);
        vector<Command>& list(int a);
        const vector<Command>& list(int a) const;
        Cell startOf(int a) const;
        Cell endpoint(int a) const;
        string addDestination(int a, Cell target);
        void addWait(int a);
        void clearPlan(int a);
        bool undoLast(int a);
        void clearAll();
    };

    string planText(const vector<Command>& cmds);

    // Task 3: one tick at a time
    struct Simulation {
        Level level;
        Cell pos[3];
        Cell cart;
        bool cartFrozen;
        bool hasCore;
        int tick;
        int deliveryTick;
        ReplayResult result;
        deque<Command> queue[3];
        bool blocked[3];
        Cell blockedCell[3];
        vector<string> events;

        Simulation();
        void reset(const Level& lv);
        void begin(const Level& lv, const Plans& p);
        ReplayResult stepTick();
        bool gateOpen() const;
        string nextText(int a) const;
        string resultText() const;
        string snapshot() const;

    private:
        void act(int a);
        void moveCart();
        string blockReason(int a, Cell to) const;
        void log(const string& s);
    };

    // Tasks 5 and 6: seeded maze and objectives
    struct MazeInfo {
        int rooms;
        int passages;
        int floors;
        bool ok;
    };

    struct GenResult {
        bool ok;
        unsigned seed;
        int attempt;
        int deliveryTick;
        MazeInfo maze;
        Level level;
        Plans plan;
        string message;
    };

    GenResult generateLevel(unsigned seed, bool forceReject = false);

}