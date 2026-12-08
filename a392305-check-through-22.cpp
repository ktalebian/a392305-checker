// Exact minimax threshold search for OEIS A392305, "Fill Your Basket".
// Build: c++ -O3 -std=c++20 a392305-check-through-22.cpp -o basket
// Run: ./basket 21 9; ./basket 21 10; ./basket 22 9; ./basket 22 10
// The memo table uses about 620 MiB at 21 coins and 1,476 MiB at 22.
// Game definition: https://oeis.org/A392305
//
// The presenter picks a basket; the placer then picks an unused coin.
// We ask whether the placer can always finish with a gap of at least t
// between the largest and second-largest basket totals.
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <chrono>

using namespace std;

struct Solver {
    int n, t, total;

    // Each bit in m represents an unused coin. Bit 0 is coin 1.
    vector<uint16_t> sums;
    vector<uint64_t> offset;

    // row[s][a] counts the sorted basket triples with total s whose
    // smallest sum is less than a. offset[m] starts the block for mask m.
    uint16_t row[400][140] = {};
    vector<uint8_t> memo;
    uint64_t states = 0;

    Solver(int n, int t)
        : n(n), t(t), total(n * (n + 1) / 2), sums(1u << n),
          offset((1u << n) + 1) {
        // For a fixed smallest sum a, the middle sum b runs from a to
        // floor((s - a) / 2). The largest sum is then s - a - b.
        for (int s = 0; s <= total; s++)
            for (int a = 0; 3 * a <= s; a++)
                row[s][a + 1] = row[s][a] + (s - a) / 2 - a + 1;

        // Precompute unused-coin sums and reserve a block per mask.
        for (unsigned m = 0; m < sums.size(); m++) {
            if (m)
                sums[m] = sums[m & (m - 1)] + countr_zero(m) + 1;

            int s = total - sums[m];
            offset[m + 1] = offset[m] + row[s][s / 3 + 1];
        }

        // Pack four positions per byte: 0 = unknown, 1 = false, 2 = true.
        memo.resize((offset.back() + 3) / 4);
    }

    // True if the placer can force the target against every presenter move.
    bool can(unsigned m, int a, int b, int c) {
        // Basket labels do not affect the result. Use a <= b <= c.
        if (a > b) swap(a, b);
        if (b > c) swap(b, c);
        if (a > b) swap(a, b);

        // Each of the top two totals can increase by at most R.
        // That bounds the final gap between g - R and g + R.
        int R = sums[m], g = c - b;
        if (g + R < t) return false;
        if (g - R >= t) return true;

        // The presenter could send every remaining coin to the current
        // middle basket (first test) or smallest basket (second test).
        // Either strategy beats the target if its final gap is below t.
        if (abs(c - b - R) < t || abs(c - max(a + R, b)) < t)
            return false;

        // With one coin left, the checks above already cover all three
        // placements. The largest basket would end with gap g + R.
        if (!(m & (m - 1))) return true;

        // Rank the sorted triple within its block, then read its two bits.
        uint64_t pos = offset[m] + row[total - R][a] + b - a;
        uint8_t &cell = memo[pos >> 2];
        unsigned shift = (pos & 3) * 2, cached = (cell >> shift) & 3;
        if (cached) return cached == 2;

        ++states;

        // Given the presenter's basket, try each unused coin until one
        // keeps the target achievable. Clearing bit k removes that coin.
        auto test = [&](int which) {
            for (unsigned q = m; q; q &= q - 1) {
                unsigned k = q & -q;
                int d = countr_zero(k) + 1;

                if (can(m ^ k,
                        a + (which == 0 ? d : 0),
                        b + (which == 1 ? d : 0),
                        c + (which == 2 ? d : 0)))
                    return true;
            }
            return false;
        };

        // EVERY distinct basket choice must have SOME winning coin.
        // Baskets with equal totals lead to equivalent choices.
        bool ok = test(2) && (b == c || test(1)) && (a == b || test(0));
        cell |= (ok ? 2 : 1) << shift;
        return ok;
    }
};

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s coins threshold\n", argv[0]);
        return 2;
    }

    int n = atoi(argv[1]), t = atoi(argv[2]);
    if (n < 1 || n > 23 || t < 1 || t > n * (n + 1) / 2) {
        fprintf(stderr, "Use 1 to 23 coins and a positive threshold at most the total.\n");
        return 2;
    }

    Solver s(n, t);
    fprintf(stderr, "start n=%d threshold=%d table=%.0f MiB\n",
            n, t, s.memo.size() / 1048576.0);

    auto begin = chrono::steady_clock::now();

    // Start with all coins unused and all three baskets empty.
    bool possible = s.can((1u << n) - 1, 0, 0, 0);

    printf("n=%d threshold=%d can_force=%s states=%llu elapsed=%.3f s\n",
           n, t, possible ? "true" : "false",
           (unsigned long long)s.states,
           chrono::duration<double>(chrono::steady_clock::now() - begin).count());
}
