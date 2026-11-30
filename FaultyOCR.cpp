#include <bits/stdc++.h>
using namespace std;

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int N, M, R, K;
    if (!(cin >> N >> M >> R >> K)) return 0;

    vector<string> doc(N);
    for (int i = 0; i < N; i++) {
        cin >> doc[i];
    }

    vector<string> dict(M);
    for (int i = 0; i < M; i++) {
        cin >> dict[i];
    }

    // Store minimum substitution cost for (ocr_char -> original_char)
    map<pair<char, char>, int> sub_cost;
    for (int i = 0; i < R; i++) {
        char ocr_ch, orig_ch;
        int cost;
        cin >> ocr_ch >> orig_ch >> cost;
        if (sub_cost.find({ocr_ch, orig_ch}) == sub_cost.end()) {
            sub_cost[{ocr_ch, orig_ch}] = cost;
        } else {
            sub_cost[{ocr_ch, orig_ch}] = min(sub_cost[{ocr_ch, orig_ch}], cost);
        }
    }

    int C1, C2; // C1: insertion cost, C2: deletion cost
    cin >> C1 >> C2;

    const int INF = 1e9;
    long long total_cost = 0;

    // Evaluate minimum transformation cost from corrupted word S to dictionary word T
    auto min_word_cost = [&](const string& S, const string& T) -> int {
        int n = S.size();
        int m = T.size();

        // dp[i][j][ops]: min cost to transform S[0..i-1] to T[0..j-1] using 'ops' operations
        vector<vector<vector<int>>> dp(
            n + 1, vector<vector<int>>(m + 1, vector<int>(K + 1, INF))
        );

        dp[0][0][0] = 0;

        for (int i = 0; i <= n; i++) {
            for (int j = 0; j <= m; j++) {
                for (int ops = 0; ops <= K; ops++) {
                    if (dp[i][j][ops] == INF) continue;
                    int cur = dp[i][j][ops];

                    // 1. Match without edit (0 operations, 0 cost)
                    if (i < n && j < m && S[i] == T[j]) {
                        dp[i + 1][j + 1][ops] = min(dp[i + 1][j + 1][ops], cur);
                    }

                    if (ops + 1 <= K) {
                        // 2. Delete S[i] (1 operation, cost C2)
                        if (i < n) {
                            dp[i + 1][j][ops + 1] = min(dp[i + 1][j][ops + 1], cur + C2);
                        }

                        // 3. Insert T[j] (1 operation, cost C1)
                        if (j < m) {
                            dp[i][j + 1][ops + 1] = min(dp[i][j + 1][ops + 1], cur + C1);
                        }

                        // 4. Substitute S[i] -> T[j] using rule (1 operation, rule cost)
                        if (i < n && j < m) {
                            auto it = sub_cost.find({S[i], T[j]});
                            if (it != sub_cost.end()) {
                                dp[i + 1][j + 1][ops + 1] = min(
                                    dp[i + 1][j + 1][ops + 1], cur + it->second
                                );
                            }
                        }
                    }
                }
            }
        }

        int best = INF;
        for (int ops = 0; ops <= K; ops++) {
            best = min(best, dp[n][m][ops]);
        }
        return (best == INF) ? 0 : best;
    };

    for (const string& word : doc) {
        int best_for_word = INF;
        bool reachable = false;

        for (const string& target : dict) {
            // Check reachability separately so exact matches (cost 0) are distinguished from unreachable
            int n = word.size(), m = target.size();
            vector<vector<vector<int>>> dp(
                n + 1, vector<vector<int>>(m + 1, vector<int>(K + 1, INF))
            );
            dp[0][0][0] = 0;

            for (int i = 0; i <= n; i++) {
                for (int j = 0; j <= m; j++) {
                    for (int ops = 0; ops <= K; ops++) {
                        int cur = dp[i][j][ops];
                        if (cur == INF) continue;
                        if (i < n && j < m && word[i] == target[j]) {
                            dp[i + 1][j + 1][ops] = min(dp[i + 1][j + 1][ops], cur);
                        }
                        if (ops < K) {
                            if (i < n) {
                                dp[i + 1][j][ops + 1] = min(dp[i + 1][j][ops + 1], cur + C2);
                            }
                            if (j < m) {
                                dp[i][j + 1][ops + 1] = min(dp[i][j + 1][ops + 1], cur + C1);
                            }
                            if (i < n && j < m) {
                                auto it = sub_cost.find({word[i], target[j]});
                                if (it != sub_cost.end()) {
                                    dp[i + 1][j + 1][ops + 1] = min(
                                        dp[i + 1][j + 1][ops + 1], cur + it->second
                                    );
                                }
                            }
                        }
                    }
                }
            }

            for (int ops = 0; ops <= K; ops++) {
                if (dp[n][m][ops] < best_for_word) {
                    best_for_word = dp[n][m][ops];
                    reachable = true;
                }
            }
        }

        if (reachable) {
            total_cost += best_for_word;
        }
    }

    cout << total_cost;

    return 0;
}