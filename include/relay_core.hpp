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

// task 1: bfs. path leaves out the start tile. nullopt = bad or unreachable
optional<vector<Cell>> findPath(const Level& lv, Cell start, Cell goal,
                                const vector<Cell>& blocked = {});
vector<Cell> reachableCells(const Level& lv, Cell start, const vector<Cell>& blocked);

}