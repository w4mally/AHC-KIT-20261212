// Practice: nearest-neighbor tour followed by 2-opt on a symmetric distance.
// Read n >= 1 and then n lines of x y. Print a 1-based permutation.
#define AHC_LIBRARY_ONLY
#include "../ahc.cpp"

using ahc::i64;
using Distances = vector<vector<i64>>;

i64 length(const Distances& dist, const vector<int>& order) {
    i64 total = 0;
    for (size_t i = 0; i < order.size(); ++i)
        total += dist[order[i]][order[(i + 1) % order.size()]];
    return total;
}

vector<int> nearest_neighbor(const Distances& dist) {
    int n = static_cast<int>(dist.size());
    vector<int> order{0};
    vector<bool> used(n);
    used[0] = true;
    for (int count = 1; count < n; ++count) {
        int candidate = -1;
        int from = order.back();
        for (int v = 0; v < n; ++v)
            if (!used[v] && (candidate == -1 || dist[from][v] < dist[from][candidate]))
                candidate = v;
        used[candidate] = true;
        order.push_back(candidate);
    }
    return order;
}

// Cut after i and after j. Reversing [i+1, j] preserves internal cost.
i64 two_opt_gain(const Distances& dist, const vector<int>& order, int i, int j) {
    int a = order[i], b = order[i + 1];
    int c = order[j], d = order[(j + 1) % order.size()];
    return (dist[a][b] + dist[c][d]) - (dist[a][c] + dist[b][d]);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if (!(cin >> n) || n <= 0) return 0;
    vector<pair<double, double>> points(n);
    for (auto& [x, y] : points) cin >> x >> y;
    Distances dist(n, vector<i64>(n));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < i; ++j) {
            auto [x1, y1] = points[i];
            auto [x2, y2] = points[j];
            dist[i][j] = dist[j][i] = llround(1000 * hypot(x1 - x2, y1 - y2));
        }

    auto order = nearest_neighbor(dist);
    const i64 initial = length(dist, order);
    i64 cost = initial;
    ahc::Rng rng(42);
    if (n >= 4) {
        for (int trial = 0; trial < 100000; ++trial) {
            int i = rng.index(n), j = rng.index(n);
            if (i > j) swap(i, j);
            if (j <= i + 1 || (i == 0 && j == n - 1)) continue;
            i64 gain = two_opt_gain(dist, order, i, j);
            if (gain <= 0) continue;
            reverse(order.begin() + i + 1, order.begin() + j + 1);
            cost -= gain;
        }
    }
    assert(cost == length(dist, order));
    for (int v : order) cout << v + 1 << '\n';
    cerr << "initial=" << initial << " final=" << cost << '\n';
}
