#include <bits/stdc++.h>
using namespace std;

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int n;
    if (!(cin >> n)) return 0;

    struct Denom {
        int val;
        int total;
        int min_res;
    };

    vector<Denom> denoms(n);
    unordered_map<int, int> val_to_idx;

    for (int i = 0; i < n; i++) {
        cin >> denoms[i].val >> denoms[i].total >> denoms[i].min_res;
    }

    sort(denoms.begin(), denoms.end(), [](const Denom& a, const Denom& b) {
        return a.val > b.val;
    });

    for (int i = 0; i < n; i++) {
        val_to_idx[denoms[i].val] = i;
    }

    vector<int> total_reserved(n, 0);
    unordered_map<string, unordered_map<int, int>> tx_reserves;

    int k;
    cin >> k;

    for (int step = 0; step < k; step++) {
        string type, tx_id;
        cin >> type >> tx_id;

        if (type == "RESERVE") {
            string line;
            getline(cin, line);
            stringstream ss(line);

            vector<pair<int, int>> reqs;
            int d, q;
            bool valid = true;

            while (ss >> d >> q) {
                if (val_to_idx.find(d) == val_to_idx.end()) {
                    valid = false;
                } else {
                    reqs.push_back({val_to_idx[d], q});
                }
            }

            if (valid) {
                unordered_map<int, int> needed;
                for (auto& p : reqs) {
                    needed[p.first] += p.second;
                }
                for (auto& p : needed) {
                    int idx = p.first;
                    int qty = p.second;
                    int unreserved = denoms[idx].total - denoms[idx].min_res - total_reserved[idx];
                    if (unreserved < qty) {
                        valid = false;
                        break;
                    }
                }
                if (valid) {
                    for (auto& p : needed) {
                        total_reserved[p.first] += p.second;
                        tx_reserves[tx_id][p.first] += p.second;
                    }
                }
            }
        } else if (type == "RELEASE") {
            if (tx_reserves.find(tx_id) != tx_reserves.end()) {
                for (auto& p : tx_reserves[tx_id]) {
                    total_reserved[p.first] -= p.second;
                }
                tx_reserves.erase(tx_id);
            }
        } else if (type == "WITHDRAW") {
            int amount, max_notes, num_allowed;
            cin >> amount >> max_notes >> num_allowed;

            vector<bool> is_allowed(n, false);
            for (int i = 0; i < num_allowed; i++) {
                int d;
                cin >> d;
                if (val_to_idx.find(d) != val_to_idx.end()) {
                    is_allowed[val_to_idx[d]] = true;
                }
            }

            vector<int> avail(n, 0);
            for (int i = 0; i < n; i++) {
                if (!is_allowed[i]) continue;
                int own_res = 0;
                if (tx_reserves.find(tx_id) != tx_reserves.end() &&
                    tx_reserves[tx_id].find(i) != tx_reserves[tx_id].end()) {
                    own_res = tx_reserves[tx_id][i];
                }
                avail[i] = denoms[i].total - denoms[i].min_res - (total_reserved[i] - own_res);
            }

            int best_notes = max_notes + 1;
            vector<int> best_choice(n, 0);
            vector<int> current_choice(n, 0);

            auto dfs = [&](auto& self, int idx, int rem_amount, int used_notes) -> void {
                if (rem_amount == 0) {
                    if (used_notes < best_notes) {
                        best_notes = used_notes;
                        best_choice = current_choice;
                    } else if (used_notes == best_notes) {
                        for (int i = 0; i < n; i++) {
                            if (current_choice[i] != best_choice[i]) {
                                if (current_choice[i] > best_choice[i]) {
                                    best_choice = current_choice;
                                }
                                break;
                            }
                        }
                    }
                    return;
                }
                if (idx == n || used_notes >= best_notes || rem_amount < 0) {
                    return;
                }

                if (1LL * (best_notes - used_notes) * denoms[idx].val < rem_amount) {
                    return;
                }

                if (!is_allowed[idx] || avail[idx] == 0) {
                    self(self, idx + 1, rem_amount, used_notes);
                    return;
                }

                int max_take = min({avail[idx], max_notes - used_notes, rem_amount / denoms[idx].val});
                for (int take = max_take; take >= 0; take--) {
                    current_choice[idx] = take;
                    self(self, idx + 1, rem_amount - take * denoms[idx].val, used_notes + take);
                }
                current_choice[idx] = 0;
            };

            dfs(dfs, 0, amount, 0);

            if (best_notes <= max_notes) {
                for (int i = 0; i < n; i++) {
                    denoms[i].total -= best_choice[i];
                }
                if (tx_reserves.find(tx_id) != tx_reserves.end()) {
                    for (auto& p : tx_reserves[tx_id]) {
                        total_reserved[p.first] -= p.second;
                    }
                    tx_reserves.erase(tx_id);
                }
            }
        }
    }

    long long total_remaining_value = 0;
    for (int i = 0; i < n; i++) {
        total_remaining_value += 1LL * denoms[i].val * denoms[i].total;
    }

    cout << total_remaining_value;

    return 0;
}