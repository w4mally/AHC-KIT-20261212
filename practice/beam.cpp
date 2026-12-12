// Practice: walk from S without revisiting cells, earning the digits on the path.
// Input: H W L and H lines made of S, #, and digits. H*W <= 64, steps <= L.
// Output: a single line of U/R/D/L moves. An empty path is valid.
#define AHC_LIBRARY_ONLY
#include "../ahc.cpp"

struct State {
    int cell;
    int score;
    uint64_t visited;
    string path;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int h, w, steps;
    if (!(cin >> h >> w >> steps)) return 0;
    if (h <= 0 || w <= 0 || 1LL * h * w > 64 || steps < 0) return 2;
    ahc::Grid g{h, w};
    vector<string> board(h);
    int start = -1;
    for (int r = 0; r < h; ++r) {
        cin >> board[r];
        if (static_cast<int>(board[r].size()) != w) return 2;
        for (int c = 0; c < w; ++c)
            if (board[r][c] == 'S') start = g.id(r, c);
    }
    if (start < 0) return 2;

    State initial{start, 0, uint64_t{1} << start, ""};
    ahc::Best best(initial, 0);
    vector<State> beam{initial};
    constexpr size_t width = 24;
    for (int depth = 0; depth < steps && !beam.empty(); ++depth) {
        vector<State> next;
        next.reserve(4 * beam.size());
        for (const State& from : beam) {
            auto [r, c] = g.cell(from.cell);
            for (int k = 0; k < 4; ++k) {
                int nr = r + ahc::Grid::dr[k];
                int nc = c + ahc::Grid::dc[k];
                if (!g.inside(nr, nc) || board[nr][nc] == '#') continue;
                int v = g.id(nr, nc);
                const uint64_t bit = uint64_t{1} << v;
                if (from.visited & bit) continue;
                State child{v, from.score + (board[nr][nc] - '0'),
                            from.visited | bit, from.path + ahc::Grid::direction[k]};
                best.update(child, child.score);
                next.push_back(move(child));
            }
        }
        ahc::keep_best(next, width, [](const State& a, const State& b) {
            if (a.score != b.score) return a.score > b.score;
            return a.path < b.path;
        });
        beam.swap(next);
    }
    cout << best.state().path << '\n';
    cerr << "score=" << best.score() << '\n';
}
