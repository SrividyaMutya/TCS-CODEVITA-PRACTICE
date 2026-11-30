#include <bits/stdc++.h>
using namespace std;

struct Rect {
    int x, y, w, h;
};

struct Piece {
    int l, b, r;
};

int W, H, N, K, C;
vector<Piece> pieces;
vector<Rect> obstacles;
vector<Rect> placed;

// Check if two rectangles are at least C units apart (and do not overlap when C == 0)
bool is_valid_pair(const Rect& a, const Rect& b) {
    int dx = max(0, max(a.x - (b.x + b.w), b.x - (a.x + a.w)));
    int dy = max(0, max(a.y - (b.y + b.h), b.y - (a.y + a.h)));

    if (C == 0) {
        // Interiors must not intersect
        bool overlap_x = max(a.x, b.x) < min(a.x + a.w, b.x + b.w);
        bool overlap_y = max(a.y, b.y) < min(a.y + a.h, b.y + b.h);
        return !(overlap_x && overlap_y);
    }

    return (1LL * dx * dx + 1LL * dy * dy) >= (1LL * C * C);
}

bool can_place(const Rect& cand) {
    // Check room boundaries with clearance C
    if (cand.x < C || cand.y < C || cand.x + cand.w > W - C || cand.y + cand.h > H - C) {
        return false;
    }
    // Check against obstacles
    for (const auto& obs : obstacles) {
        if (!is_valid_pair(cand, obs)) return false;
    }
    // Check against already placed furniture
    for (const auto& p : placed) {
        if (!is_valid_pair(cand, p)) return false;
    }
    return true;
}

bool solve(int idx) {
    if (idx == N) return true;

    vector<pair<int, int>> orientations;
    orientations.push_back({pieces[idx].l, pieces[idx].b});
    if (pieces[idx].r == 1 && pieces[idx].l != pieces[idx].b) {
        orientations.push_back({pieces[idx].b, pieces[idx].l});
    }

    for (auto [w, h] : orientations) {
        if (w > W - 2 * C || h > H - 2 * C) continue;
        for (int x = C; x <= W - C - w; x++) {
            for (int y = C; y <= H - C - h; y++) {
                Rect cand = {x, y, w, h};
                if (can_place(cand)) {
                    placed.push_back(cand);
                    if (solve(idx + 1)) return true;
                    placed.pop_back();
                }
            }
        }
    }
    return false;
}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    if (!(cin >> W >> H >> N >> K >> C)) return 0;

    pieces.resize(N);
    long long total_area = 0;
    for (int i = 0; i < N; i++) {
        cin >> pieces[i].l >> pieces[i].b >> pieces[i].r;
        total_area += 1LL * pieces[i].l * pieces[i].b;
    }

    obstacles.resize(K);
    long long obs_area = 0;
    for (int i = 0; i < K; i++) {
        int x, y, a, b;
        cin >> x >> y >> a >> b;
        obstacles[i] = {x, y, a, b};
        obs_area += 1LL * a * b;
    }

    // Quick area feasibility check
    if (W - 2 * C <= 0 || H - 2 * C <= 0 ||
        total_area + obs_area > 1LL * W * H) {
        cout << "Impossible";
        return 0;
    }

    // Sort furniture pieces in descending order of area to fail fast on tight constraints
    sort(pieces.begin(), pieces.end(), [](const Piece& a, const Piece& b) {
        return (a.l * a.b) > (b.l * b.b);
    });

    if (solve(0)) {
        cout << "Possible";
    } else {
        cout << "Impossible";
    }

    return 0;
}