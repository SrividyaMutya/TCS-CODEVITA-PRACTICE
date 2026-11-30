#include <bits/stdc++.h>
using namespace std;

enum State { WAITING, ACTIVE, COMPLETED, FAILED, CANCELLED, EXPIRED };

struct Request {
    int id;
    int src, dst;
    int demand, need, priority, deadline;
    long long created_time;
    State status;
    int fails;
    int escort_zone;
    vector<int> route;
    int active_event_ver;
};

struct Event {
    long long time;
    int type;       // 1: weather, 2: completion, 3: reopen, 4: cooldown, 5: req_expire
    int key;        // zone id or request id
    long long seq;  // creation order
    int val;        // riskChange for weather
    int ver;        // version token for cancellable events (reopen, completion)
};

struct EventCmp {
    bool operator()(const Event& a, const Event& b) const {
        if (a.time != b.time) return a.time > b.time;
        if (a.type != b.type) return a.type > b.type;
        if (a.key != b.key) return a.key > b.key;
        return a.seq > b.seq;
    }
};

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int N, Q;
    long long RiskLimit, Cooldown;
    if (!(cin >> N >> Q >> RiskLimit >> Cooldown)) return 0;

    vector<int> parent(N + 1, 0);
    vector<vector<int>> children(N + 1);
    for (int i = 2; i <= N; i++) {
        cin >> parent[i];
        children[parent[i]].push_back(i);
    }

    vector<int> depth(N + 1, 0);
    for (int i = 1; i <= N; i++) {
        int d = 0, curr = i;
        while (parent[curr] != 0) {
            d++;
            curr = parent[curr];
        }
        depth[i] = d;
    }

    vector<long long> cap(N + 1), risk(N + 1), units(N + 1);
    for (int i = 1; i <= N; i++) cin >> cap[i];
    for (int i = 1; i <= N; i++) cin >> risk[i];
    for (int i = 1; i <= N; i++) cin >> units[i];

    vector<long long> res_cap(N + 1, 0);
    vector<long long> res_units(N + 1, 0);
    vector<bool> direct_block(N + 1, false);
    vector<int> block_ver(N + 1, 0);
    vector<bool> in_cooldown(N + 1, false);
    vector<int> cooldown_ver(N + 1, 0);

    priority_queue<Event, vector<Event>, EventCmp> pq;
    long long event_seq = 0;
    long long cur_time = 0;

    auto schedule = [&](long long t, int type, int key, int val = 0, int ver = 0) {
        pq.push({t, type, key, ++event_seq, val, ver});
    };

    auto is_zone_open = [&](int z) -> bool {
        int curr = z;
        while (curr != 0) {
            if (direct_block[curr]) return false;
            curr = parent[curr];
        }
        return true;
    };

    auto apply_weather = [&](auto& self, int z, long long delta) -> void {
        risk[z] += delta;
        for (int ch : children[z]) {
            self(self, ch, delta);
        }
    };

    auto get_route = [&](int u, int v) -> vector<int> {
        vector<int> path_u, path_v;
        int cu = u, cv = v;
        while (cu != 0) {
            path_u.push_back(cu);
            cu = parent[cu];
        }
        while (cv != 0) {
            path_v.push_back(cv);
            cv = parent[cv];
        }
        reverse(path_u.begin(), path_u.end());
        reverse(path_v.begin(), path_v.end());

        int lca_idx = 0;
        while (lca_idx + 1 < (int)path_u.size() &&
               lca_idx + 1 < (int)path_v.size() &&
               path_u[lca_idx + 1] == path_v[lca_idx + 1]) {
            lca_idx++;
        }

        vector<int> route;
        for (int i = (int)path_u.size() - 1; i >= lca_idx; i--) {
            route.push_back(path_u[i]);
        }
        for (int i = lca_idx + 1; i < (int)path_v.size(); i++) {
            route.push_back(path_v[i]);
        }
        return route;
    };

    vector<Request> reqs(1); // 1-indexed
    long long total_score = 0;

    for (int q = 0; q < Q; q++) {
        char cmd;
        cin >> cmd;

        if (cmd == 'A') {
            int src, dst, demand, need, prio, deadline;
            cin >> src >> dst >> demand >> need >> prio >> deadline;
            int id = (int)reqs.size();
            Request r;
            r.id = id;
            r.src = src;
            r.dst = dst;
            r.demand = demand;
            r.need = need;
            r.priority = prio;
            r.deadline = deadline;
            r.created_time = cur_time;
            r.fails = 0;
            r.escort_zone = -1;
            r.active_event_ver = 0;

            if (deadline < cur_time) {
                r.status = EXPIRED; // Discarded immediately, never enters waiting queue
            } else {
                r.status = WAITING;
                r.route = get_route(src, dst);
                schedule(deadline + 1LL, 5, id);
            }
            reqs.push_back(r);
        } else if (cmd == 'D') {
            // Select best WAITING request
            int best_id = -1;
            for (int i = 1; i < (int)reqs.size(); i++) {
                if (reqs[i].status != WAITING) continue;
                if (best_id == -1) {
                    best_id = i;
                } else {
                    const auto& a = reqs[i];
                    const auto& b = reqs[best_id];
                    if (a.priority != b.priority) {
                        if (a.priority > b.priority) best_id = i;
                    } else if (a.deadline != b.deadline) {
                        if (a.deadline < b.deadline) best_id = i;
                    } else if (a.created_time != b.created_time) {
                        if (a.created_time < b.created_time) best_id = i;
                    } else if (a.id < b.id) {
                        best_id = i;
                    }
                }
            }

            if (best_id == -1) continue;

            Request& req = reqs[best_id];
            bool ok = true;
            long long route_risk = 0;

            for (int z : req.route) {
                if (!is_zone_open(z)) {
                    ok = false;
                    break;
                }
                route_risk += risk[z];
                if (req.demand > 0 && (cap[z] - res_cap[z]) < req.demand) {
                    ok = false;
                    break;
                }
            }

            if (ok && route_risk > RiskLimit) {
                ok = false;
            }

            int chosen_escort = -1;
            if (ok) {
                int curr = req.src;
                while (curr != 0) {
                    if (!in_cooldown[curr] && is_zone_open(curr)) {
                        if ((units[curr] - res_units[curr]) >= req.need) {
                            chosen_escort = curr;
                            break;
                        }
                    }
                    curr = parent[curr];
                }
                if (chosen_escort == -1) {
                    ok = false;
                }
            }

            if (ok) {
                req.status = ACTIVE;
                req.escort_zone = chosen_escort;
                if (req.demand > 0) {
                    for (int z : req.route) {
                        res_cap[z] += req.demand;
                    }
                }
                if (req.need > 0) {
                    res_units[chosen_escort] += req.need;
                }
                in_cooldown[chosen_escort] = true;
                int cver = ++cooldown_ver[chosen_escort];
                schedule(cur_time + Cooldown, 4, chosen_escort, 0, cver);

                int dist = (int)req.route.size() - 1;
                long long comp_time = cur_time + dist + 1;
                int mver = ++req.active_event_ver;
                schedule(comp_time, 2, req.id, 0, mver);
            } else {
                req.fails++;
                if (req.fails == 1 || req.fails == 2) {
                    if (req.priority > 0) req.priority--;
                } else if (req.fails >= 3) {
                    req.status = FAILED;
                }
            }
        } else if (cmd == 'T') {
            long long x;
            cin >> x;
            cur_time += x;

            while (!pq.empty() && pq.top().time <= cur_time) {
                Event ev = pq.top();
                pq.pop();

                if (ev.type == 1) {
                    // Weather update
                    apply_weather(apply_weather, ev.key, ev.val);
                } else if (ev.type == 2) {
                    // Mission completion
                    Request& req = reqs[ev.key];
                    if (req.status == ACTIVE && req.active_event_ver == ev.ver) {
                        req.status = COMPLETED;
                        if (req.demand > 0) {
                            for (int z : req.route) {
                                res_cap[z] -= req.demand;
                            }
                        }
                        if (req.need > 0) {
                            res_units[req.escort_zone] -= req.need;
                        }
                        int dist = (int)req.route.size() - 1;
                        long long score = 1LL * req.demand * (dist + 1) +
                                          1LL * req.need * (depth[req.src] - depth[req.escort_zone]);
                        total_score += score;
                    }
                } else if (ev.type == 3) {
                    // Zone reopening
                    int z = ev.key;
                    if (direct_block[z] && block_ver[z] == ev.ver) {
                        direct_block[z] = false;
                    }
                } else if (ev.type == 4) {
                    // Cooldown expiration
                    int z = ev.key;
                    if (in_cooldown[z] && cooldown_ver[z] == ev.ver) {
                        in_cooldown[z] = false;
                    }
                } else if (ev.type == 5) {
                    // Request expiration
                    Request& req = reqs[ev.key];
                    if (req.status == WAITING) {
                        req.status = EXPIRED;
                    }
                }
            }
        } else if (cmd == 'B') {
            int z;
            long long dur;
            cin >> z >> dur;
            if (!direct_block[z]) {
                direct_block[z] = true;
                int bver = ++block_ver[z];
                schedule(cur_time + dur, 3, z, 0, bver);
            }
        } else if (cmd == 'R') {
            int z;
            cin >> z;
            if (direct_block[z]) {
                direct_block[z] = false;
                block_ver[z]++; // Invalidates pending reopen event
            }
        } else if (cmd == 'W') {
            int z, delta;
            long long delay;
            cin >> z >> delta >> delay;
            schedule(cur_time + delay, 1, z, delta);
        } else if (cmd == 'S') {
            int z, cap_inc, unit_inc;
            cin >> z >> cap_inc >> unit_inc;
            cap[z] += cap_inc;
            units[z] += unit_inc;
        } else if (cmd == 'C') {
            int id;
            cin >> id;
            if (id >= 1 && id < (int)reqs.size()) {
                Request& req = reqs[id];
                if (req.status == WAITING) {
                    req.status = CANCELLED;
                } else if (req.status == ACTIVE) {
                    req.status = CANCELLED;
                    req.active_event_ver++; // Invalidates pending completion event
                    if (req.demand > 0) {
                        for (int z : req.route) {
                            res_cap[z] -= req.demand;
                        }
                    }
                    if (req.need > 0) {
                        res_units[req.escort_zone] -= req.need;
                    }
                }
            }
        }
    }

    cout << total_score;

    return 0;
}