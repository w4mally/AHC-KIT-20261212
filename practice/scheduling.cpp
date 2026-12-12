// Practice for https://atcoder.jp/contests/intro-heuristics/tasks/intro_heuristics_a
#define AHC_LIBRARY_ONLY
#include "../ahc.cpp"

using ahc::i64;
constexpr int K = 26;

struct Input {
    int days = 0;
    array<int, K> cost{};
    vector<array<int, K>> reward;
};

i64 full_score(const Input& in, const vector<int>& answer) {
    array<int, K> last;
    last.fill(-1);
    i64 score = 0;
    for (int d = 0; d < in.days; ++d) {
        int t = answer[d];
        score += in.reward[d][t];
        last[t] = d;
        for (int j = 0; j < K; ++j)
            score -= 1LL * in.cost[j] * (d - last[j]);
    }
    return score;
}

vector<int> greedy(const Input& in) {
    array<int, K> last;
    last.fill(-1);
    vector<int> answer(in.days);
    for (int d = 0; d < in.days; ++d) {
        auto merit = [&](int t) {
            return in.reward[d][t] + 1LL * in.cost[t] * (d - last[t]);
        };
        int best = 0;
        for (int t = 1; t < K; ++t)
            if (merit(t) > merit(best)) best = t;
        answer[d] = best;
        last[best] = d;
    }
    return answer;
}

class Schedule {
    const Input& in_;
    array<set<int>, K> positions_;

    static i64 split_gain(int left, int d, int right, int cost) {
        return 1LL * cost * (d - left) * (right - d);
    }

public:
    vector<int> answer;
    i64 score;

    Schedule(const Input& in, vector<int> initial)
        : in_(in), answer(move(initial)), score(full_score(in_, answer)) {
        for (auto& days : positions_) {
            days.insert(-1);
            days.insert(in_.days);
        }
        for (int d = 0; d < in_.days; ++d) positions_[answer[d]].insert(d);
    }

    i64 gain(int d, int t) const {
        int old = answer[d];
        if (old == t) return 0;
        const auto& from = positions_[old];
        const auto& to = positions_[t];
        auto old_it = from.find(d);
        auto right = to.lower_bound(d);
        i64 removed = split_gain(*prev(old_it), d, *next(old_it), in_.cost[old]);
        i64 added = split_gain(*prev(right), d, *right, in_.cost[t]);
        return static_cast<i64>(in_.reward[d][t]) - in_.reward[d][old] + added - removed;
    }

    // 'delta' is the result of gain(d, t) on the current state.
    void apply(int d, int t, i64 delta) {
        int old = answer[d];
        if (old == t) return;
        positions_[old].erase(d);
        positions_[t].insert(d);
        answer[d] = t;
        score += delta;
    }
};

#ifndef AHC_PRACTICE_TEST
int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    ahc::Timer timer;
    enum Mode { Greedy, Hill, Sa };
    Mode mode = Sa;
    if (argc > 1) {
        string name = argv[1];
        if (name == "greedy") mode = Greedy;
        else if (name == "hill") mode = Hill;
        else if (name != "sa") {
            cerr << "Usage: scheduling [greedy|hill|sa] [milliseconds] [rng_seed] [iterations]\n";
            return 2;
        }
    }
    const double limit_ms = argc > 2 ? stod(argv[2]) : 1600.0;
    ahc::Rng rng(argc > 3 ? stoull(argv[3]) : 123456789ULL);
    const i64 steps = argc > 4 ? stoll(argv[4]) : 0;
    if (!(limit_ms > 0) || !isfinite(limit_ms) || steps < 0) return 2;

    Input in;
    if (!(cin >> in.days)) return 0;
    for (int& c : in.cost) cin >> c;
    in.reward.resize(in.days);
    for (auto& row : in.reward)
        for (int& s : row) cin >> s;
    Schedule current(in, greedy(in));
    ahc::Best<vector<int>> best(current.answer, current.score);
    ahc::Anneal cooling(mode == Sa ? 4500.0 : 0.0, mode == Sa ? 80.0 : 0.0);

    i64 attempted = 0;
    double temperature = 0;
    for (i64 i = 0; mode != Greedy; ++i) {
        if (steps && i == steps) break;
        if ((i & 255) == 0) {
            double elapsed = timer.ms();
            if (!steps && elapsed >= limit_ms) break;
            double progress = steps ? static_cast<double>(i) / steps : elapsed / limit_ms;
            temperature = cooling.temperature(progress);
        }
        ++attempted;
        int d = rng.index(in.days);
        int t = rng.index(K);
        if (t == current.answer[d]) continue;
        i64 delta = current.gain(d, t);
        if (!ahc::Anneal::accept(delta, temperature, rng)) continue;
        current.apply(d, t, delta);
        best.update(current.answer, current.score);
    }

    assert(full_score(in, best.state()) == best.score());
    for (int t : best.state()) cout << t + 1 << '\n';
    cerr << "score=" << max(0LL, 1000000 + best.score())
         << " raw=" << best.score() << " iterations=" << attempted << '\n';
}
#endif
