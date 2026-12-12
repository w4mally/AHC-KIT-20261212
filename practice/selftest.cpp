#define AHC_PRACTICE_TEST
#include "scheduling.cpp"

int main() {
    ahc::Rng rng(42);
    ahc::Rng same(42);
    assert(rng.next() == same.next());
    for (int i = 0; i < 1000; ++i) {
        int x = rng.index(7);
        assert(0 <= x && x < 7);
        double u = rng.unit();
        assert(0 <= u && u < 1);
    }
    vector<int> shuffled{0, 1, 2, 3, 4};
    rng.shuffle(shuffled);
    sort(shuffled.begin(), shuffled.end());
    assert((shuffled == vector<int>{0, 1, 2, 3, 4}));
    ahc::Anneal sa(100, 1);
    assert(abs(sa.temperature(0.5) - 10) < 1e-8);
    assert(ahc::Anneal::accept(0, 0, rng));
    assert(!ahc::Anneal::accept(-1, 0, rng));

    ahc::Best<vector<int>> best({0}, -10);
    assert(!best.update({3}, -11));
    assert(best.update({4}, -8));
    assert(best.score() == -8 && best.state().front() == 4);
    vector<int> v{0, 4, 1, 3, 2};
    ahc::keep_best(v, 2, greater<int>());
    assert((v == vector<int>{4, 3}));
    ahc::keep_best(v, 8, less<int>());
    assert((v == vector<int>{3, 4}));
    ahc::keep_best(v, 0, less<int>());
    assert(v.empty());

    auto dist = ahc::bfs({{1, 2}, {2}, {}, {}}, 0);
    assert((dist == vector<int>{0, 1, 1, -1}));
    auto weighted = ahc::dijkstra({{{1, 10}, {2, 1}}, {}, {{1, 2}}, {}}, 0);
    assert((weighted == vector<i64>{0, 3, 1, ahc::INF}));
    auto huge = ahc::dijkstra({{{1, ahc::INF-1}}, {{2, 2}}, {}}, 0);
    assert(huge[2] == ahc::INF);
    ahc::Grid grid{2, 3};
    assert(grid.cell(grid.id(1, 2)) == make_pair(1, 2));
    assert(!grid.inside(2, 2));
    ahc::Dsu dsu(5);
    assert(dsu.unite(1, 2) && dsu.unite(2, 3));
    assert(!dsu.unite(1, 3) && dsu.same(1, 3) && dsu.size(2) == 3);

    int checked = 0;
    for (int c = 0; c < 120; ++c) {
        Input in;
        in.days = c == 0 ? 1 : c == 1 ? 365 : 1 + rng.index(48);
        in.reward.resize(in.days);
        for (int& cost : in.cost) cost = rng.index(101);
        for (auto& row : in.reward)
            for (int& s : row) s = rng.index(20001);
        Schedule state(in, greedy(in));
        for (int j = 0; j < 400; ++j) {
            int d = (j < 2) ? j * (in.days - 1) : rng.index(in.days);
            int t = j == 2 ? state.answer[d] : rng.index(K);
            int old = state.answer[d];
            i64 gain = state.gain(d, t);
            auto trial = state.answer;
            trial[d] = t;
            assert(state.score + gain == full_score(in, trial));
            if (j % 3 != 0) {
                state.apply(d, t, gain);
                assert(state.score == full_score(in, state.answer));
                assert(state.gain(d, old) == -gain);
            }
            ++checked;
        }
    }
    cout << "OK: helpers + " << checked << " random and boundary delta checks\n";
}
