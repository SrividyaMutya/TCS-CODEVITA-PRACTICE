#include <bits/stdc++.h>
using namespace std;

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    vector<char> r1(n);
    for (int i = 0; i < n; i++) {
        cin >> r1[i];
    }

    vector<char> r3(m);
    for (int i = 0; i < m; i++) {
        cin >> r3[i];
    }

    int q;
    cin >> q;

    int pos1 = 0;
    int pos2 = 0;
    int pos3 = 0;

    auto move_r3 = [&](int steps) {
        pos3 = ((pos3 + steps) % m + m) % m;
    };

    auto step_r2 = [&](int dir) {
        pos2 = ((pos2 + dir) % 10 + 10) % 10;
        if (pos2 == 2) {
            move_r3(1);
        } else if (pos2 == 3) {
            move_r3(2);
        } else if (pos2 == 4) {
            move_r3(-1);
        } else if (pos2 == 6) {
            move_r3(1);
        } else if (pos2 == 9) {
            move_r3(-2);
        }
    };

    for (int i = 0; i < q; i++) {
        string ring, dir_str;
        int x;
        cin >> ring >> x >> dir_str;

        int dir = (dir_str == "C") ? 1 : -1;

        if (ring == "R1") {
            for (int step = 0; step < x; step++) {
                pos1 = ((pos1 + dir) % n + n) % n;
                step_r2(dir);
                step_r2(dir);
            }
        } else if (ring == "R2") {
            for (int step = 0; step < x; step++) {
                step_r2(dir);
            }
        }
    }

    cout << r1[pos1] << " " << pos2 << " " << r3[pos3] ;

    return 0;
}