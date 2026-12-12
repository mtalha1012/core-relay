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

// ---------- bfs ----------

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
