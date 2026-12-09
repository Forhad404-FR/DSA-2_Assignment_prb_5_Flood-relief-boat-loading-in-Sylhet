#include <cstdio>
#include <functional>
#include <random>
#include "relief.h"

static ll bruteAssign(const Instance& s, const std::vector<int>& order, const std::vector<int>& zoneOf, int pct) {
    ll mr[2], mw[2], room[2], base = 0, resR = 0, resW = 0;
    for (int b = 0; b < 2; b++) {
        const Zone& z = s.zones[zoneOf[b]];
        mr[b] = ceilPct(z.rice, pct);
        mw[b] = ceilPct(z.water, pct);
        if (mr[b] + mw[b] > s.cap[b]) return -1;
        resR += mr[b];
        resW += mw[b];
        room[b] = s.cap[b] - mr[b] - mw[b];
    }
    std::vector<ll> left(s.goods.size());
    for (size_t d = 0; d < left.size(); d++) left[d] = s.goods[d].stock;
    if (s.riceId >= 0) {
        if (resR > left[s.riceId]) return -1;
        left[s.riceId] -= resR;
        base += resR * s.goods[s.riceId].p;
    } else if (resR > 0) return -1;
    if (s.waterId >= 0) {
        if (resW > left[s.waterId]) return -1;
        left[s.waterId] -= resW;
        base += resW * s.goods[s.waterId].p;
    } else if (resW > 0) return -1;

    ll best = 0;
    int I = s.items.size();
    std::function<void(int, ll, ll, ll)> rec = [&](int i, ll r0, ll r1, ll val) {
        if (i == I) {
            best = std::max(best, val + greedyFill(s, order, left, r0 + r1, nullptr));
            return;
        }
        const Item& it = s.items[i];
        for (ll a = 0; a <= it.stock; a++) {
            if (a * it.w > r0) break;
            for (ll b = 0; a + b <= it.stock; b++) {
                if (b * it.w > r1) break;
                rec(i + 1, r0 - a * it.w, r1 - b * it.w, val + (a + b) * it.p * 10);
            }
        }
    };
    rec(0, room[0], room[1], 0);
    return base + best;
}

int main(int argc, char** argv) {
    int cases = argc > 1 ? atoi(argv[1]) : 100;
    unsigned seed = argc > 2 ? atoi(argv[2]) : 1;
    std::mt19937 rng(seed);
    auto rnd = [&](int a, int b) { return (int)(rng() % (unsigned)(b - a + 1)) + a; };

    for (int mode = 0; mode < 2; mode++) {
        int used = 0, skipped = 0, exactSame = 0, exactAny = 0;
        double sumSame = 0, sumAny = 0, maxSame = 0, maxAny = 0, sumFair = 0;
        for (int c = 0; c < cases; c++) {
            Instance s;
            s.cap = {rnd(400, 900), rnd(400, 900)};
            int I = mode == 0 ? rnd(4, 7) : rnd(8, 10);
            int smax = mode == 0 ? 2 : 1;
            for (int i = 0; i < I; i++) {
                int w = rnd(5, 250);
                s.items.push_back({w, rnd(5, 120), rnd(1, smax)});
            }
            s.goods = {{"rice", (ll)rnd(300, 800), rnd(1, 6)}, {"water", (ll)rnd(300, 800), rnd(1, 6)},
                       {"lentil", (ll)rnd(100, 600), rnd(1, 6)}};
            s.riceId = 0;
            s.waterId = 1;
            int U = 4;
            for (int u = 0; u < U; u++) s.zones.push_back({rnd(500, 50000), rnd(50, 250), rnd(50, 250)});

            Plan P = solve(s, 60);
            if (P.boats[0].zone < 0 || P.boats[1].zone < 0) {
                skipped++;
                continue;
            }
            std::vector<int> order = goodOrder(s);
            ll same = bruteAssign(s, order, {P.boats[0].zone, P.boats[1].zone}, 60);
            ll any = same;
            for (int a = 0; a < U; a++)
                for (int b = 0; b < U; b++)
                    if (a != b) any = std::max(any, bruteAssign(s, order, {a, b}, 60));
            if (same < P.total) {
                std::printf("ERROR heuristic exceeds optimum\n");
                return 1;
            }
            used++;
            double gs = same ? 100.0 * (same - P.total) / same : 0;
            double ga = any ? 100.0 * (any - P.total) / any : 0;
            sumSame += gs;
            sumAny += ga;
            maxSame = std::max(maxSame, gs);
            maxAny = std::max(maxAny, ga);
            if (same == P.total) exactSame++;
            if (any == P.total) exactAny++;
            Plan Z = solve(s, 0);
            if (Z.total > 0) sumFair += 100.0 * (Z.total - P.total) / Z.total;
        }
        std::printf("mode %d (%s): compared %d, skipped %d\n", mode, mode == 0 ? "I=4..7, stock<=2" : "I=8..10, stock=1", used, skipped);
        std::printf("  vs same-union optimum : mean gap %.3f%%, max gap %.3f%%, exact in %d of %d\n", sumSame / used, maxSame, exactSame, used);
        std::printf("  vs any-union optimum  : mean gap %.3f%%, max gap %.3f%%, exact in %d of %d\n", sumAny / used, maxAny, exactAny, used);
        std::printf("  mean priority lost to the 60%% floor (vs floor 0%%): %.3f%%\n", sumFair / used);
    }
    return 0;
}
