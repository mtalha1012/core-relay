#include "relay_core.hpp"
#include <algorithm>
#include <queue>
#include <random>

namespace relay {

    // up, right, down, left
    static const int dr[4] = {-1, 0, 1, 0};
    static const int dc[4] = {0, 1, 0, -1};

    string cellName(Cell c) {
        string s;
        s += char('A' + c.col);
        s += to_string(c.row + 1);
        return s;
    }

    string actorName(int a) {
        if (a == ENGINEER) return "Engineer";
        if (a == SCOUT) return "Scout";
        return "Runner";
    }

    bool inBounds(const Level& lv, Cell c) {
        return c.row >= 0 && c.row < (int)lv.terrain.size() &&
            c.col >= 0 && c.col < (int)lv.terrain[0].size();
    }

    bool isWall(const Level& lv, Cell c) {
        if (!inBounds(lv, c)) return true;
        return lv.terrain[c.row][c.col] == '#';
    }

    static bool contains(const vector<Cell>& v, Cell c) {
        return find(v.begin(), v.end(), c) != v.end();
    }

    // BFS
    struct BfsData {
        vector<vector<int>> dist;
        vector<vector<Cell>> parent;
        vector<Cell> order;
    };

    static BfsData runBfs(const Level& lv, Cell start, const vector<Cell>& blocked) {
        int rows = lv.terrain.size();
        int cols = lv.terrain[0].size();
        BfsData d;
        d.dist.assign(rows, vector<int>(cols, -1));
        d.parent.assign(rows, vector<Cell>(cols, Cell{-1, -1}));
        if (isWall(lv, start)) return d;

        queue<Cell> q;
        d.dist[start.row][start.col] = 0; // visited when enqueued
        q.push(start);
        while (!q.empty()) {
            Cell cur = q.front();
            q.pop();
            d.order.push_back(cur);
            for (int i = 0; i < 4; i++) {
                Cell nx = {cur.row + dr[i], cur.col + dc[i]};
                if (isWall(lv, nx)) continue;
                if (d.dist[nx.row][nx.col] != -1) continue;
                if (contains(blocked, nx)) continue;
                d.dist[nx.row][nx.col] = d.dist[cur.row][cur.col] + 1;
                d.parent[nx.row][nx.col] = cur;
                q.push(nx);
            }
        }
        return d;
    }

    optional<vector<Cell>> findPath(const Level& lv, Cell start, Cell goal,
                                    const vector<Cell>& blocked) {
        if (isWall(lv, start) || isWall(lv, goal)) return nullopt;
        BfsData d = runBfs(lv, start, blocked);
        if (d.dist[goal.row][goal.col] == -1) return nullopt;

        vector<Cell> path;
        Cell cur = goal;
        while (!(cur == start)) {
            path.push_back(cur);
            cur = d.parent[cur.row][cur.col]; // follow parents back
        }
        reverse(path.begin(), path.end());
        return path;
    }

    vector<Cell> reachableCells(const Level& lv, Cell start, const vector<Cell>& blocked) {
        return runBfs(lv, start, blocked).order;
    }

    // Planner
    void Planner::load(const Level& lv) {
        level = lv;
        plans = Plans();
        selected = -1;
    }

    vector<Command>& Planner::list(int a) {
        if (a == ENGINEER) return plans.engineer;
        if (a == SCOUT) return plans.scout;
        return plans.runner;
    }

    const vector<Command>& Planner::list(int a) const {
        if (a == ENGINEER) return plans.engineer;
        if (a == SCOUT) return plans.scout;
        return plans.runner;
    }

    Cell Planner::startOf(int a) const {
        if (a == ENGINEER) return level.engineer;
        if (a == SCOUT) return level.scout;
        return level.runner;
    }

    Cell Planner::endpoint(int a) const {
        const vector<Command>& l = list(a);
        for (int i = (int)l.size() - 1; i >= 0; i--) {
            if (l[i]) return *l[i]; // last move wins, waits dont change it
        }
        return startOf(a);
    }

    string Planner::addDestination(int a, Cell target) {
        if (!inBounds(level, target)) return "Rejected: outside the board";
        if (isWall(level, target)) return "Rejected: " + cellName(target) + " is a wall";
        Cell from = endpoint(a);
        optional<vector<Cell>> path = findPath(level, from, target);
        if (!path) return "Rejected: " + cellName(target) + " is unreachable";
        if (path->empty()) return actorName(a) + " is already planned to end at " + cellName(target);
        for (Cell c : *path) list(a).push_back(c);
        return actorName(a) + ": added " + to_string(path->size()) + " moves to " + cellName(target);
    }

    void Planner::addWait(int a) { list(a).push_back(nullopt); }

    void Planner::clearPlan(int a) { list(a).clear(); }

    bool Planner::undoLast(int a) {
        if (list(a).empty()) return false;
        list(a).pop_back();
        return true;
    }

    void Planner::clearAll() {
        for (int a = 0; a < 3; a++) list(a).clear();
    }

    string planText(const vector<Command>& cmds) {
        if (cmds.empty()) return "(empty)";
        string s;
        for (size_t i = 0; i < cmds.size(); i++) {
            if (i > 0) s += " > ";
            s += cmds[i] ? cellName(*cmds[i]) : string("Wait");
        }
        return s;
    }
}
