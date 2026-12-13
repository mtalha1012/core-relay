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

    // Simulation

    Simulation::Simulation() { reset(trainingLevel()); }

    void Simulation::reset(const Level& lv) {
        level = lv;
        pos[ENGINEER] = lv.engineer;
        pos[SCOUT] = lv.scout;
        pos[RUNNER] = lv.runner;
        cart = lv.cartParking;
        cartFrozen = false;
        hasCore = false;
        tick = 0;
        deliveryTick = 0;
        result = ReplayResult::Running;
        for (int a = 0; a < 3; a++) {
            queue[a].clear();
            blocked[a] = false;
            blockedCell[a] = Cell{-1, -1};
        }
        events.clear();
    }

    void Simulation::begin(const Level& lv, const Plans& p) {
        reset(lv);
        // copy the lists into fifo queues
        for (Command c : p.engineer) queue[ENGINEER].push_back(c);
        for (Command c : p.scout) queue[SCOUT].push_back(c);
        for (Command c : p.runner) queue[RUNNER].push_back(c);
    }

    bool Simulation::gateOpen() const { return pos[ENGINEER] == level.plate; }

    string Simulation::nextText(int a) const {
        if (queue[a].empty()) return "none";
        if (!queue[a].front()) return "Wait";
        return cellName(*queue[a].front());
    }

    string Simulation::resultText() const {
        if (result == ReplayResult::Delivered) return "Delivered on tick " + to_string(deliveryTick);
        if (result == ReplayResult::Failed) return "Failed (tick 12 deadline)";
        return "Running";
    }

    string Simulation::snapshot() const {
        string s = "Tick " + to_string(tick);
        s += " | Engineer " + cellName(pos[ENGINEER]);
        s += " | Scout " + cellName(pos[SCOUT]);
        s += " | Runner " + cellName(pos[RUNNER]);
        s += " | Cart " + cellName(cart) + (cartFrozen ? " frozen" : " moving");
        s += string(" | Gate ") + (gateOpen() ? "open" : "closed");
        string core = "on floor";
        if (result == ReplayResult::Delivered) core = "delivered";
        else if (hasCore) core = "carried";
        s += " | Core " + core;
        s += " | " + resultText();
        return s;
    }

    void Simulation::log(const string& s) {
        events.push_back("Tick " + to_string(tick) + " | " + s);
    }

    string Simulation::blockReason(int a, Cell to) const {
        if (!inBounds(level, to)) return "outside the board";
        if (isWall(level, to)) return "wall";
        int steps = abs(to.row - pos[a].row) + abs(to.col - pos[a].col);
        if (steps != 1) return "not next to the robot";
        if (to == level.gate && !gateOpen()) return "closed gate";
        for (int b = 0; b < 3; b++) {
            if (b != a && pos[b] == to) return "occupied by " + actorName(b);
        }
        if (cart == to) return "occupied by cart";
        return "";
    }

    void Simulation::act(int a) {
        if (queue[a].empty()) return; // empty queue, stay
        Command cmd = queue[a].front();
        string who = actorName(a);

        if (!cmd) {
            queue[a].pop_front();
            log(who + " waits at " + cellName(pos[a]));
            return;
        }

        Cell to = *cmd;
        string why = blockReason(a, to);
        if (!why.empty()) {
            blocked[a] = true;
            blockedCell[a] = to;
            log(who + " at " + cellName(pos[a]) + " | " + cellName(to) + " blocked by " + why +
                " | Move retained");
            return;
        }

        Cell from = pos[a];
        pos[a] = to;
        queue[a].pop_front();
        string line = who + " moved " + cellName(from) + " to " + cellName(to);

        if (a == ENGINEER && to == level.plate) line += " | gate opens";
        if (a == ENGINEER && from == level.plate) line += " | gate closes";
        if (a == SCOUT && to == level.switchTile) {
            cartFrozen = true; // frozen for the rest of the run
            line += " | cart frozen at " + cellName(cart);
        }
        if (a == RUNNER && to == level.core && !hasCore) {
            hasCore = true;
            line += " | core collected";
        }
        if (a == RUNNER && to == level.exit && hasCore) {
            result = ReplayResult::Delivered;
            deliveryTick = tick;
            line += " | core delivered";
        }
        log(line);
    }

    void Simulation::moveCart() {
        if (cartFrozen) return;
        Cell target = (cart == level.cartParking) ? level.exit : level.cartParking;
        for (int a = 0; a < 3; a++) {
            if (pos[a] == target) {
                log("Cart stays at " + cellName(cart) + " | " + cellName(target) + " occupied by " +
                    actorName(a));
                return;
            }
        }
        cart = target;
    }

    ReplayResult Simulation::stepTick() {
        if (result != ReplayResult::Running) return result;
        tick++;
        for (int a = 0; a < 3; a++) blocked[a] = false;

        // engineer, scout, runner, then cart
        for (int a = 0; a < 3; a++) {
            act(a);
            if (result == ReplayResult::Delivered) return result; // stop right away
        }
        moveCart();

        if (tick >= tickLimit) {
            result = ReplayResult::Failed;
            log("Deadline reached, mission failed");
        }
        return result;
    }

    // Level Generation
    static MazeInfo carveMaze(mt19937& rng, Level& lv) {
        lv.terrain = vector<string>(7, string(7, '#'));
        bool seen[7][7] = {};
        vector<Cell> stack;
        MazeInfo info = {1, 0, 0, false};

        lv.terrain[1][1] = '.';
        seen[1][1] = true;
        stack.push_back(Cell{1, 1});

        while (!stack.empty()) {
            Cell top = stack.back();
            vector<int> opts;
            for (int i = 0; i < 4; i++) {
                int r = top.row + 2 * dr[i];
                int c = top.col + 2 * dc[i];
                // border stays intact
                if (r >= 1 && r <= 5 && c >= 1 && c <= 5 && !seen[r][c]) opts.push_back(i);
            }
            if (opts.empty()) {
                stack.pop_back();
                continue;
            }
            int d = opts[rng() % opts.size()];
            Cell next = {top.row + 2 * dr[d], top.col + 2 * dc[d]};
            lv.terrain[top.row + dr[d]][top.col + dc[d]] = '.';
            lv.terrain[next.row][next.col] = '.';
            seen[next.row][next.col] = true;
            info.rooms++;
            info.passages++;
            stack.push_back(next);
        }

        info.floors = reachableCells(lv, Cell{1, 1}, {}).size();
        info.ok = (info.rooms == 9 && info.passages == 8 && info.floors == 17);
        return info;
    }

    // Hooks for validateReplay, they use their own simulation
    static Simulation replaySim;

    static void replayStart(const Level& lv, const Plans& p) { replaySim.begin(lv, p); }

    static ReplayResult replayStep() { return replaySim.stepTick(); }

    static vector<Command> toCommands(const vector<Cell>& path) {
        vector<Command> cmds;
        for (Cell c : path) cmds.push_back(c);
        return cmds;
    }

    static bool placeObjects(mt19937& rng, Level& lv, GenResult& res) {
        // Random room for the runner
        vector<Cell> rooms;
        for (int r = 1; r <= 5; r += 2)
            for (int c = 1; c <= 5; c += 2) rooms.push_back(Cell{r, c});
        Cell start = rooms[rng() % rooms.size()];

        // Farthest tile, row then col breaks ties
        BfsData d = runBfs(lv, start, {});
        Cell far = start;
        int best = 0;
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 7; c++)
                if (d.dist[r][c] > best) {
                    best = d.dist[r][c];
                    far = Cell{r, c};
                }

        vector<Cell> route;
        route.push_back(start);
        optional<vector<Cell>> first = findPath(lv, start, far);
        for (Cell c : *first) route.push_back(c);

        Cell parking = route.back();
        route.pop_back();
        int len = (int)route.size() - 1;
        if (len < 4) return false;

        Cell gate = route[len / 2];
        Cell core = route[len / 2 + 1];
        Cell exit = route[len];

        // Gate blocked, core must be out of reach
        vector<Cell> reach = reachableCells(lv, start, vector<Cell>{gate});
        if (contains(reach, core)) return false;

        lv.runner = start;
        lv.gate = gate;
        lv.core = core;
        lv.exit = exit;
        lv.cartParking = parking;

        vector<Cell> runnerMoves(route.begin() + 1, route.end());
        vector<SupportPlacement> options = supportPlacements(reach, route);
        for (SupportPlacement p : options) {
            lv.engineer = p.engineer;
            lv.plate = p.plate;
            lv.scout = p.scout;
            lv.switchTile = p.switchTile;

            optional<vector<Cell>> toPlate = findPath(lv, p.engineer, p.plate, vector<Cell>{gate});
            optional<vector<Cell>> toSwitch = findPath(lv, p.scout, p.switchTile, vector<Cell>{gate});
            if (!toPlate || !toSwitch) continue;

            Plans direct;
            direct.engineer = toCommands(*toPlate);
            direct.scout = toCommands(*toSwitch);
            direct.runner = toCommands(runnerMoves);

            ReplayHooks hooks;
            hooks.start = replayStart;
            hooks.step = replayStep;
            optional<WinningReplay> win = validateReplay(lv, direct, hooks);
            if (win) {
                res.level = lv;
                res.plan = win->plans;
                res.deliveryTick = win->deliveryTick;
                return true;
            }
        }
        return false;
    }

    GenResult generateLevel(unsigned seed, bool forceReject) {
        GenResult res;
        res.ok = false;
        res.seed = seed;
        res.attempt = 0;
        res.deliveryTick = 0;
        res.maze = MazeInfo{0, 0, 0, false};
        res.level = trainingLevel();

        mt19937 rng(seed);
        for (int attempt = 1; attempt <= maxAttempts; attempt++) {
            Level lv = trainingLevel();
            MazeInfo info = carveMaze(rng, lv);
            res.attempt = attempt;
            res.maze = info;
            if (!info.ok) continue;
            if (forceReject) continue;
            if (placeObjects(rng, lv, res)) {
                res.ok = true;
                res.message = "Seed " + to_string(seed) + " accepted at attempt " + to_string(attempt);
                return res;
            }
        }
        res.message = "No winning board after " + to_string(maxAttempts) +
                    " attempts, the fixed map still works";
        return res;
    }


}
