// AHC Patterns: precontest template. Retain the URL of the version published before the start.
// Published source URL: [replace with the immutable public URL before submission]
#include <bits/stdc++.h>
using namespace std;

namespace ahc {
using i64 = long long;

class Timer {
    using Clock = chrono::steady_clock;
    Clock::time_point start_ = Clock::now();

public:
    double ms() const {
        return chrono::duration<double, milli>(Clock::now() - start_).count();
    }
};

class Rng {
    // SplitMix64, with reproducible sampling in this class across standard libraries.
    uint64_t state_;

public:
    explicit Rng(uint64_t seed = 123456789) : state_(seed) {}

    uint64_t next() {
        uint64_t z = (state_ += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    int index(int n) {  // [0, n)
        assert(n > 0);
        const uint64_t bound = static_cast<uint64_t>(n);
        const uint64_t threshold = (uint64_t{0} - bound) % bound;
        uint64_t x;
        do {
            x = next();
        } while (x < threshold);
        return static_cast<int>(x % bound);
    }

    double unit() {  // [0, 1)
        return static_cast<double>(next() >> 11) * 0x1.0p-53;
    }

    template<class T>
    void shuffle(vector<T>& a) {
        for (int n = static_cast<int>(a.size()); n > 1; --n)
            swap(a[n - 1], a[index(n)]);
    }
};

class Anneal {
    double initial_, final_;

public:
    // Both temperatures zero gives hill climbing with ties accepted.
    Anneal(double initial, double final) : initial_(initial), final_(final) {
        assert(isfinite(initial) && isfinite(final));
        assert(initial >= final && ((initial == 0 && final == 0) || final > 0));
    }

    double temperature(double progress) const {
        if (initial_ == 0) return 0;
        return initial_ * pow(final_ / initial_, clamp(progress, 0.0, 1.0));
    }

    // gain = candidate score - current score, for maximization.
    static bool accept(double gain, double temperature, Rng& rng) {
        if (gain >= 0) return true;
        if (temperature <= 0) return false;
        return rng.unit() < exp(gain / temperature);
    }
};

template<class State>
class Best {
    State state_;
    i64 score_;

public:
    Best(const State& state, i64 score) : state_(state), score_(score) {}

    bool update(const State& state, i64 score) {
        if (score <= score_) return false;
        state_ = state;
        score_ = score;
        return true;
    }

    const State& state() const { return state_; }
    i64 score() const { return score_; }
};

// std::sort order, keeping only the first k elements. An empty result is valid.
template<class T, class Better>
void keep_best(vector<T>& candidates, size_t k, Better better) {
    if (k < candidates.size()) {
        if (k == 0) {
            candidates.clear();
            return;
        }
        nth_element(candidates.begin(), candidates.begin() + k, candidates.end(), better);
        candidates.erase(candidates.begin() + k, candidates.end());
    }
    sort(candidates.begin(), candidates.end(), better);
}

inline vector<int> bfs(const vector<vector<int>>& graph, int start) {
    assert(0 <= start && start < static_cast<int>(graph.size()));
    vector<int> dist(graph.size(), -1);
    queue<int> q;
    dist[start] = 0;
    q.push(start);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        for (int v : graph[u]) {
            if (dist[v] != -1) continue;
            dist[v] = dist[u] + 1;
            q.push(v);
        }
    }
    return dist;
}

// Weights are nonnegative, and every distance of interest must fit below INF.
inline constexpr i64 INF = numeric_limits<i64>::max();
inline vector<i64> dijkstra(const vector<vector<pair<int, i64>>>& graph, int start) {
    assert(0 <= start && start < static_cast<int>(graph.size()));
    vector<i64> dist(graph.size(), INF);
    using Entry = pair<i64, int>;
    priority_queue<Entry, vector<Entry>, greater<Entry>> q;
    dist[start] = 0;
    q.emplace(0, start);
    while (!q.empty()) {
        auto [du, u] = q.top();
        q.pop();
        if (du != dist[u]) continue;
        for (auto [v, w] : graph[u]) {
            assert(w >= 0);
            if (w >= INF - du) continue;
            if (du + w >= dist[v]) continue;
            dist[v] = du + w;
            q.emplace(dist[v], v);
        }
    }
    return dist;
}

struct Grid {
    int h, w;
    bool inside(int r, int c) const { return 0 <= r && r < h && 0 <= c && c < w; }
    int id(int r, int c) const { return r * w + c; }
    pair<int, int> cell(int v) const { return {v / w, v % w}; }
    inline static constexpr array<int, 4> dr{-1, 0, 1, 0};
    inline static constexpr array<int, 4> dc{0, 1, 0, -1};
    inline static constexpr char direction[] = "URDL";
};

class Dsu {
    vector<int> parent_or_size_;

public:
    explicit Dsu(int n) : parent_or_size_(n, -1) {}

    int root(int x) {
        if (parent_or_size_[x] < 0) return x;
        return parent_or_size_[x] = root(parent_or_size_[x]);
    }

    int size(int x) { return -parent_or_size_[root(x)]; }
    bool same(int a, int b) { return root(a) == root(b); }

    bool unite(int a, int b) {
        a = root(a);
        b = root(b);
        if (a == b) return false;
        if (parent_or_size_[a] > parent_or_size_[b]) swap(a, b);
        parent_or_size_[a] += parent_or_size_[b];
        parent_or_size_[b] = a;
        return true;
    }
};

// ---- 1. 盤面・経路。頂点は 0..n-1、辺に出力用の操作番号を持たせる。 ----
struct Arc {
    int to, action;
    int cost = 1;  // 0 or 1
};
using Graph = vector<vector<Arc>>;

struct Paths {
    vector<int> dist, parent, action;

    // 到達不能は nullopt。始点自身は空の操作列。
    optional<vector<int>> actions_to(int v) const {
        if (dist.at(v) < 0) return nullopt;
        vector<int> result;
        while (parent[v] != -1) {
            result.push_back(action[v]);
            v = parent[v];
        }
        reverse(result.begin(), result.end());
        return result;
    }
};

// 複数始点の 0-1 BFS。全辺がコスト1なら通常のBFS。
inline Paths paths01(const Graph& graph, const vector<int>& sources) {
    const int n = static_cast<int>(graph.size());
    Paths paths{vector<int>(n, -1), vector<int>(n, -1), vector<int>(n, -1)};
    deque<int> queue;
    for (int s : sources) {
        if (paths.dist.at(s) == 0) continue;
        paths.dist[s] = 0;
        queue.push_back(s);
    }
    vector<char> fixed(n);
    while (!queue.empty()) {
        int u = queue.front();
        queue.pop_front();
        if (fixed[u]) continue;
        fixed[u] = true;
        for (auto [v, action, cost] : graph[u]) {
            assert(0 <= v && v < n && (cost == 0 || cost == 1));
            int candidate = paths.dist[u] + cost;
            if (paths.dist[v] >= 0 && paths.dist[v] <= candidate) continue;
            paths.dist[v] = candidate;
            paths.parent[v] = u;
            paths.action[v] = action;
            if (cost == 0) queue.push_front(v);
            else queue.push_back(v);
        }
    }
    return paths;
}

// can_move(r,c,k) はマス (r,c) から URDL の k 方向に進めるか。
// 枠外は自動除外。障害物セルなら始点・終点の両方を判定する。
template<class CanMove>
Graph grid_graph(Grid g, CanMove can_move) {
    Graph graph(g.h * g.w);
    for (int r = 0; r < g.h; ++r) {
        for (int c = 0; c < g.w; ++c) {
            for (int k = 0; k < 4; ++k) {
                int nr = r + Grid::dr[k], nc = c + Grid::dc[k];
                if (g.inside(nr, nc) && can_move(r, c, k))
                    graph[g.id(r, c)].push_back({g.id(nr, nc), k});
            }
        }
    }
    return graph;
}

// 無向グラフで、start の連結成分を全訪問し start へ戻る頂点列。
// 先頭と末尾を含む。通過回数は木の辺ごとに往復1回。
inline vector<int> cover_walk(const Graph& graph, int start) {
    vector<char> seen(graph.size());
    vector<size_t> next_edge(graph.size());
    vector<int> stack{start}, walk{start};
    seen.at(start) = true;
    while (!stack.empty()) {
        int u = stack.back();
        if (next_edge[u] == graph[u].size()) {
            stack.pop_back();
            if (!stack.empty()) walk.push_back(stack.back());
            continue;
        }
        int v = graph[u][next_edge[u]++].to;
        if (seen[v]) continue;
        seen[v] = true;
        walk.push_back(v);
        stack.push_back(v);
    }
    return walk;
}

// ---- 2. 順列・周期。gain はコスト減少量。各和と差は i64 に収まる前提。 ----
// 循環順列の位置 i,j を入れ替える。非対称コストでも可。状態は変更しない。
template<class Cost>
i64 swap_gain(const vector<int>& order, int i, int j, Cost cost) {
    int n = static_cast<int>(order.size());
    assert(0 <= i && i < n && 0 <= j && j < n);
    if (i == j) return 0;
    array<int, 4> indices{(i + n - 1) % n, i, (j + n - 1) % n, j};
    sort(indices.begin(), indices.end());
    auto end = unique(indices.begin(), indices.end());
    auto after = [&](int k) {
        if (k == i) return order[j];
        if (k == j) return order[i];
        return order[k];
    };
    i64 gain = 0;
    for (auto it = indices.begin(); it != end; ++it) {
        int a = *it, b = (a + 1) % n;
        gain += static_cast<i64>(cost(order[a], order[b])) - cost(after(a), after(b));
    }
    return gain;
}

// 対称コスト限定。循環順列の半開区間 [l,r) を反転。先頭も動き得る。
template<class Cost>
i64 reverse_gain(const vector<int>& order, int l, int r, Cost cost) {
    int n = static_cast<int>(order.size());
    assert(0 <= l && l <= r && r <= n);
    if (r - l <= 1 || r - l == n) return 0;
    int a = order[(l + n - 1) % n], b = order[l];
    int c = order[r - 1], d = order[r % n];
    return static_cast<i64>(cost(a, b)) + cost(c, d) - cost(a, c) - cost(b, d);
}

// 周期列の各時刻に1頂点を掃除。末尾に閉路の先頭を重複して入れない。
// 各頂点を最低1回訪問。返り値は1周期の総汚れで、平均には長さで割る。
inline i64 cycle_penalty(const vector<int>& visits, const vector<i64>& rate) {
    int length = static_cast<int>(visits.size());
    vector<int> last(rate.size(), -1);
    for (int t = 0; t < length; ++t) last.at(visits[t]) = t;
    for (int& t : last) {
        if (t == -1) throw invalid_argument("unvisited vertex");
        t -= length;
    }
    i64 total = 0;
    for (int t = 0; t < length; ++t) {
        int v = visits[t];
        i64 gap = t - last[v];
        total += rate[v] * (gap * (gap - 1) / 2);
        last[v] = t;
    }
    return total;
}

// ---- 3. 一度に動かせる非交差な組。元の候補番号を復元。 ----
struct Link {
    int from, to;
    i64 value;
};
// 両端が厳密増加する部分集合の重み最大化。空集合可、O(m^2)。
inline vector<int> noncrossing(const vector<Link>& links) {
    int m = static_cast<int>(links.size());
    vector<int> ids(m), parent(m, -1);
    iota(ids.begin(), ids.end(), 0);
    stable_sort(ids.begin(), ids.end(), [&](int a, int b) {
        return links[a].from < links[b].from;
    });
    vector<i64> dp(m);
    int last = -1;
    for (int i : ids) {
        dp[i] = links[i].value;
        for (int j : ids) {
            if (links[j].from >= links[i].from) break;
            if (links[j].to >= links[i].to) continue;
            i64 next = dp[j] + links[i].value;
            if (next > dp[i]) {
                dp[i] = next;
                parent[i] = j;
            }
        }
        if (dp[i] > (last < 0 ? 0 : dp[last])) last = i;
    }
    vector<int> result;
    for (int i = last; i != -1; i = parent[i]) result.push_back(i);
    reverse(result.begin(), result.end());
    return result;
}

// ---- 4. 固定した構造の内側を厳密に解く。 ----
// ハンガリー法。行ごとに異なる列を割り当て総コストを最小化。行数 <= 列数。
// 全組が許可された有限コスト行列。最大化なら各値を負にする。O(rows^2 * cols)。
inline vector<int> min_assignment(const vector<vector<double>>& cost) {
    int rows = static_cast<int>(cost.size());
    if (rows == 0) return {};
    int cols = static_cast<int>(cost[0].size());
    if (rows > cols) throw invalid_argument("need rows <= cols");
    for (const auto& row : cost) {
        if (static_cast<int>(row.size()) != cols) throw invalid_argument("ragged matrix");
        for (double x : row)
            if (!isfinite(x)) throw invalid_argument("nonfinite cost");
    }
    vector<double> u(rows + 1), v(cols + 1);
    vector<int> owner(cols + 1), previous(cols + 1);
    for (int i = 1; i <= rows; ++i) {
        owner[0] = i;
        int j = 0;
        vector<double> slack(cols + 1, numeric_limits<double>::infinity());
        vector<char> used(cols + 1);
        do {
            used[j] = true;
            int row = owner[j], best = -1;
            for (int k = 1; k <= cols; ++k) {
                if (used[k]) continue;
                double reduced = cost[row - 1][k - 1] - u[row] - v[k];
                if (reduced < slack[k]) {
                    slack[k] = reduced;
                    previous[k] = j;
                }
                if (best < 0 || slack[k] < slack[best]) best = k;
            }
            double delta = slack[best];
            if (!isfinite(delta)) throw overflow_error("assignment cost range");
            for (int k = 0; k <= cols; ++k) {
                if (used[k]) {
                    u[owner[k]] += delta;
                    v[k] -= delta;
                } else slack[k] -= delta;
            }
            j = best;
        } while (owner[j] != 0);
        do {
            int k = previous[j];
            owner[j] = owner[k];
            j = k;
        } while (j != 0);
    }
    vector<int> result(rows, -1);
    for (int j = 1; j <= cols; ++j)
        if (owner[j]) result[owner[j] - 1] = j - 1;
    return result;
}

// 指示を確率 forget で忘れて停止、成功時は dest[状態][操作] へ移る。
// first[t] は時刻 t で初めてゴールする確率。壁は dest[v][a]=v とする。
inline vector<double> first_hit(const vector<vector<int>>& dest, int start, int goal,
                                const vector<int>& actions, double forget) {
    assert(0 <= forget && forget <= 1);
    vector<double> mass(dest.size()), next(dest.size()), first(actions.size() + 1);
    mass.at(start) = 1;
    first[0] = mass.at(goal);
    mass[goal] = 0;
    for (size_t t = 0; t < actions.size(); ++t) {
        fill(next.begin(), next.end(), 0.0);
        for (size_t v = 0; v < mass.size(); ++v) {
            if (mass[v] == 0) continue;
            next[v] += mass[v] * forget;
            int to = dest[v].at(actions[t]);
            next.at(to) += mass[v] * (1 - forget);
        }
        first[t + 1] = next[goal];
        next[goal] = 0;
        mass.swap(next);
    }
    return first;
}

// ---- 5. 探索ループ。問題側の状態と操作を渡して使う。 ----
// コピー版の山登り / 焼きなまし。score は最大化する i64、initial は合法解。
// propose(trial,rng) はコピーに1手加え、合法なら true。false の変更は捨てる。
// progress(i) は [0,1) の進捗。1以上で終了。固定回数と時間制限を切替可能。
template<class State, class Score, class Propose, class Progress>
Best<State> improve(State initial, Rng& rng, Anneal schedule, Score score,
                    Propose propose, Progress progress) {
    i64 current = score(initial);
    Best<State> best(initial, current);
    for (i64 i = 0; ; ++i) {
        double p = progress(i);
        if (p >= 1) break;
        State trial = initial;
        if (!propose(trial, rng)) continue;
        i64 value = score(trial);
        double gain = static_cast<double>(static_cast<long double>(value) - current);
        if (!Anneal::accept(gain, schedule.temperature(p), rng)) continue;
        initial = move(trial);
        current = value;
        best.update(initial, current);
    }
    return best;
}

// 同じ深さで同一キーの候補を1つ残す。Key は < で比較可能な型。
// key には未来に必要な情報を全て入れる。better は厳密な順序。
// next を空にしてから呼ぶ必要はない。戻り値は幅以内、良い順。
template<class State, class KeyOf, class Better>
vector<State> unique_beam(vector<State> candidates, size_t width, KeyOf key, Better better) {
    using Key = decay_t<decltype(key(declval<const State&>()))>;
    map<Key, size_t> index;
    vector<State> result;
    for (auto& state : candidates) {
        auto [it, inserted] = index.emplace(key(state), result.size());
        if (inserted) result.push_back(move(state));
        else if (better(state, result[it->second])) result[it->second] = move(state);
    }
    keep_best(result, width, better);
    return result;
}
}  // namespace ahc

#ifndef AHC_LIBRARY_ONLY
// Edit this main on the day. Fill in input, a valid initial answer, then output.
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    ahc::Timer timer;
    ahc::Rng rng;

    // 1. Read the input, including dimensions. Keep internal indices 0-based.
    // 2. Build a valid answer and check all hard constraints locally.
    // 3. Improve it within the measured time budget.
    // 4. Print the answer once. Put diagnostics on cerr.
    return 0;
}
#endif
