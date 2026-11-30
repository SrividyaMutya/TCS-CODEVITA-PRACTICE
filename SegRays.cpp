#include <bits/stdc++.h>
using namespace std;

struct Point {
    long long x, y;
};

struct Segment {
    Point a, b;
};

// Orientation of ordered triplet (p, q, r): 0 = collinear, 1 = clockwise, 2 = counterclockwise
int orient(Point p, Point q, Point r) {
    long long val = (q.y - p.y) * (r.x - q.x) - (q.x - p.x) * (r.y - q.y);
    if (val == 0) return 0;
    return (val > 0) ? 1 : 2;
}

// Check if point q lies on closed segment pr
bool on_segment(Point p, Point q, Point r) {
    if (orient(p, q, r) != 0) return false;
    return q.x >= min(p.x, r.x) && q.x <= max(p.x, r.x) &&
           q.y >= min(p.y, r.y) && q.y <= max(p.y, r.y);
}

// Exact integer intersection check for two closed segments s1 and s2
bool segments_intersect(Segment s1, Segment s2) {
    Point p1 = s1.a, q1 = s1.b;
    Point p2 = s2.a, q2 = s2.b;

    int o1 = orient(p1, q1, p2);
    int o2 = orient(p1, q1, q2);
    int o3 = orient(p2, q2, p1);
    int o4 = orient(p2, q2, q1);

    // General proper crossing
    if (o1 != o2 && o3 != o4) return true;

    // Collinear / endpoint touching cases
    if (o1 == 0 && on_segment(p1, p2, q1)) return true;
    if (o2 == 0 && on_segment(p1, q2, q1)) return true;
    if (o3 == 0 && on_segment(p2, p1, q2)) return true;
    if (o4 == 0 && on_segment(p2, q1, q2)) return true;

    return false;
}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int N;
    if (!(cin >> N)) return 0;

    // Orientations: 0 = Front, 1 = Left, 2 = Right
    vector<array<Segment, 3>> rays(N);

    for (int i = 0; i < N; i++) {
        long long x1, y1, x2, y2;
        cin >> x1 >> y1 >> x2 >> y2;
        long long vx = x1 - x2;
        long long vy = y1 - y2;

        Point P = {x1, y1};
        rays[i][0] = {P, {x1 + vx, y1 + vy}}; // Front
        rays[i][1] = {P, {x1 - vy, y1 + vx}}; // Left
        rays[i][2] = {P, {x1 + vy, y1 - vx}}; // Right
    }

    Point S, D;
    cin >> S.x >> S.y;
    cin >> D.x >> D.y;

    long long E;
    cin >> E;

    // Cost to turn from orientation o1 to o2 (0: Front, 1: Left, 2: Right)
    auto rot_cost = [](int o1, int o2) -> int {
        if (o1 == o2) return 0;
        if (o1 == 0 || o2 == 0) return 1;
        return 2; // Left <-> Right goes via Front
    };

    // Precompute which (beacon, orientation) rays can reach the destination D
    vector<array<bool, 3>> has_dest(N, {false, false, false});
    bool any_dest = false;
    for (int i = 0; i < N; i++) {
        for (int o = 0; o < 3; o++) {
            if (on_segment(rays[i][o].a, D, rays[i][o].b)) {
                has_dest[i][o] = true;
                any_dest = true;
            }
        }
    }

    if (!any_dest) {
        cout << -1;
        return 0;
    }

    // Precompute segment intersections between distinct beacons:
    // can_switch[i][o1][j][o2] = true if beacon i (ori o1) touches/crosses beacon j (ori o2)
    static bool can_switch[100][3][100][3];
    memset(can_switch, 0, sizeof(can_switch));

    for (int i = 0; i < N; i++) {
        for (int j = i + 1; j < N; j++) {
            for (int o1 = 0; o1 < 3; o1++) {
                for (int o2 = 0; o2 < 3; o2++) {
                    if (segments_intersect(rays[i][o1], rays[j][o2])) {
                        can_switch[i][o1][j][o2] = true;
                        can_switch[j][o2][i][o1] = true;
                    }
                }
            }
        }
    }

    // State: (beacon i, current orientation o)
    // Distance: pair<boardings, rotations>
    const int INF = 1e9;
    vector<array<pair<int, int>, 3>> dist(N, {{{INF, INF}, {INF, INF}, {INF, INF}}});

    using State = tuple<int, int, int, int>; // (boardings, rotations, beacon, orientation)
    priority_queue<State, vector<State>, greater<State>> pq;

    // Initialize starting states where ray (i, o) contains source S
    for (int i = 0; i < N; i++) {
        for (int o = 0; o < 3; o++) {
            if (on_segment(rays[i][o].a, S, rays[i][o].b)) {
                int r = (o == 0) ? 0 : 1; // Starts in Front (0), 1 rotation for Left/Right
                pair<int, int> cost = {1, r};
                if (cost < dist[i][o]) {
                    dist[i][o] = cost;
                    pq.emplace(1, r, i, o);
                }
            }
        }
    }

    pair<int, int> best_end = {INF, INF};

    while (!pq.empty()) {
        auto [b, r, u, ou] = pq.top();
        pq.pop();

        if (make_pair(b, r) > dist[u][ou]) continue;

        // Option 1: Finish on current beacon u by rotating to any ray containing D
        for (int od = 0; od < 3; od++) {
            if (has_dest[u][od]) {
                pair<int, int> cand = {b, r + rot_cost(ou, od)};
                if (cand < best_end) {
                    best_end = cand;
                }
            }
        }

        // Option 2: Rotate beacon u to orientation o1, then switch to beacon v on orientation o2
        for (int o1 = 0; o1 < 3; o1++) {
            int r_after_turn = r + rot_cost(ou, o1);
            for (int v = 0; v < N; v++) {
                if (v == u) continue;
                for (int o2 = 0; o2 < 3; o2++) {
                    if (can_switch[u][o1][v][o2]) {
                        int nb = b + 1;
                        int nr = r_after_turn + ((o2 == 0) ? 0 : 1);
                        pair<int, int> next_cost = {nb, nr};
                        if (next_cost < dist[v][o2]) {
                            dist[v][o2] = next_cost;
                            pq.emplace(nb, nr, v, o2);
                        }
                    }
                }
            }
        }
    }

    if (best_end.first == INF) {
        cout << -1;
        return 0;
    }

    long long energy_used = 1LL * best_end.first + best_end.second;
    if (energy_used > E) {
        cout << -1;
    } else {
        cout << (E - energy_used);
    }

    return 0;
}