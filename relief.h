#ifndef RELIEF_H
#define RELIEF_H

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

typedef long long ll;

struct Item {
    ll w, p, stock;
};

struct Good {
    std::string name;
    ll stock, p;
};

struct Zone {
    ll pop, rice, water;
};

struct Instance {
    std::vector<ll> cap;
    std::vector<Item> items;
    std::vector<Good> goods;
    std::vector<Zone> zones;
    int riceId = -1, waterId = -1;
};

struct BoatPlan {
    int zone = -1;
    std::vector<ll> count;
    std::vector<ll> amount;
    ll weight = 0;
    ll value = 0;
};

struct Plan {
    std::vector<BoatPlan> boats;
    std::vector<int> boatOfZone;
    std::vector<int> status;
    std::vector<ll> riceGot, waterGot;
    ll total = 0;
};

inline ll units(double x) {
    return std::llround(x * 10.0);
}

inline std::string tenths(ll v) {
    return std::to_string(v / 10) + "." + std::to_string(v % 10);
}

inline bool readInstance(std::istream& in, Instance& s) {
    int K, I, D, U;
    if (!(in >> K)) return false;
    s.cap.resize(K);
    for (auto& c : s.cap) {
        double x;
        in >> x;
        c = units(x);
    }
    in >> I;
    s.items.resize(I);
    for (auto& it : s.items) {
        double w;
        in >> w >> it.p >> it.stock;
        it.w = units(w);
    }
    in >> D;
    s.goods.resize(D);
    for (int i = 0; i < D; i++) {
        std::string nm;
        double st;
        in >> nm >> st >> s.goods[i].p;
        s.goods[i].stock = units(st);
        for (auto& ch : nm) ch = std::tolower(ch);
        s.goods[i].name = nm;
        if (nm == "rice") s.riceId = i;
        if (nm == "water") s.waterId = i;
    }
    in >> U;
    s.zones.resize(U);
    for (auto& z : s.zones) {
        double r, w;
        in >> z.pop >> r >> w;
        z.rice = units(r);
        z.water = units(w);
    }
    return true;
}

inline ll ceilPct(ll n, int pct) {
    return (n * pct + 99) / 100;
}

inline std::vector<int> goodOrder(const Instance& s) {
    std::vector<int> o(s.goods.size());
    std::iota(o.begin(), o.end(), 0);
    std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return s.goods[a].p > s.goods[b].p; });
    return o;
}

inline ll greedyFill(const Instance& s, const std::vector<int>& order, const std::vector<ll>& avail,
                     ll room, std::vector<ll>* take) {
    ll val = 0;
    for (int id : order) {
        if (room <= 0) break;
        ll t = std::min(avail[id], room);
        if (t <= 0) continue;
        val += t * s.goods[id].p;
        room -= t;
        if (take) (*take)[id] += t;
    }
    return val;
}

inline void loadBoat(const Instance& s, const std::vector<int>& order, ll capacity, ll mr, ll mw,
                     std::vector<ll>& itemLeft, std::vector<ll>& goodLeft, BoatPlan& out) {
    int I = s.items.size(), D = s.goods.size();
    out.count.assign(I, 0);
    out.amount.assign(D, 0);
    ll room = capacity - mr - mw;
    ll mandVal = 0;
    if (s.riceId >= 0) {
        out.amount[s.riceId] += mr;
        mandVal += mr * s.goods[s.riceId].p;
    }
    if (s.waterId >= 0) {
        out.amount[s.waterId] += mw;
        mandVal += mw * s.goods[s.waterId].p;
    }

    struct Piece {
        int type;
        ll k, w, v;
    };
    std::vector<Piece> pieces;
    ll g = 0;
    for (int i = 0; i < I; i++) {
        const Item& it = s.items[i];
        if (it.w > room || itemLeft[i] <= 0) continue;
        g = std::gcd(g, it.w);
        ll eff = std::min(itemLeft[i], room / it.w);
        for (ll k = 1; eff > 0; k <<= 1) {
            ll t = std::min(k, eff);
            pieces.push_back({i, t, t * it.w, t * it.p * 10});
            eff -= t;
        }
    }

    std::vector<ll> f(room + 1, 0);
    {
        ll pos = 0, acc = 0;
        for (int id : order) {
            ll t = std::min(goodLeft[id], room - pos);
            for (ll j = 0; j < t; j++) {
                acc += s.goods[id].p;
                f[++pos] = acc;
            }
        }
        for (ll r = pos + 1; r <= room; r++) f[r] = acc;
    }

    ll used = 0;
    if (!pieces.empty()) {
        ll Cg = room / g;
        size_t words = (Cg + 64) / 64;
        std::vector<ll> dp(Cg + 1, 0);
        std::vector<uint64_t> bits(pieces.size() * words, 0);
        for (size_t j = 0; j < pieces.size(); j++) {
            ll pw = pieces[j].w / g, pv = pieces[j].v;
            uint64_t* row = &bits[j * words];
            for (ll w = Cg; w >= pw; w--) {
                ll c = dp[w - pw] + pv;
                if (c > dp[w]) {
                    dp[w] = c;
                    row[w >> 6] |= 1ULL << (w & 63);
                }
            }
        }
        ll best = -1, bestW = 0;
        for (ll w = 0; w <= Cg; w++) {
            ll val = dp[w] + f[room - w * g];
            if (val > best) {
                best = val;
                bestW = w;
            }
        }
        ll w = bestW;
        for (int j = (int)pieces.size() - 1; j >= 0; j--) {
            if ((bits[j * words + (w >> 6)] >> (w & 63)) & 1ULL) {
                out.count[pieces[j].type] += pieces[j].k;
                w -= pieces[j].w / g;
            }
        }
    }

    ll itemVal = 0;
    for (int i = 0; i < I; i++) {
        used += out.count[i] * s.items[i].w;
        itemVal += out.count[i] * s.items[i].p * 10;
        itemLeft[i] -= out.count[i];
    }
    std::vector<ll> take(D, 0);
    ll fv = greedyFill(s, order, goodLeft, room - used, &take);
    ll taken = 0;
    for (int d = 0; d < D; d++) {
        out.amount[d] += take[d];
        goodLeft[d] -= take[d];
        taken += take[d];
    }
    out.weight = mr + mw + used + taken;
    out.value = mandVal + itemVal + fv;
}

inline Plan solve(const Instance& s, int floorPct) {
    int K = s.cap.size(), U = s.zones.size(), I = s.items.size(), D = s.goods.size();
    Plan P;
    P.boats.assign(K, BoatPlan());
    P.boatOfZone.assign(U, -1);
    P.status.assign(U, 2);
    P.riceGot.assign(U, 0);
    P.waterGot.assign(U, 0);

    std::vector<int> bo(K), zo(U);
    std::iota(bo.begin(), bo.end(), 0);
    std::iota(zo.begin(), zo.end(), 0);
    std::stable_sort(bo.begin(), bo.end(), [&](int a, int b) { return s.cap[a] > s.cap[b]; });
    std::stable_sort(zo.begin(), zo.end(), [&](int a, int b) { return s.zones[a].pop > s.zones[b].pop; });

    ll stockR = s.riceId >= 0 ? s.goods[s.riceId].stock : 0;
    ll stockW = s.waterId >= 0 ? s.goods[s.waterId].stock : 0;
    ll resR = 0, resW = 0;
    std::vector<ll> mr(U, 0), mw(U, 0);
    std::vector<int> assigned(K, -1);
    size_t zp = 0;
    for (int b : bo) {
        while (zp < zo.size()) {
            int u = zo[zp++];
            ll a = ceilPct(s.zones[u].rice, floorPct);
            ll c = ceilPct(s.zones[u].water, floorPct);
            if (a + c <= s.cap[b] && resR + a <= stockR && resW + c <= stockW) {
                assigned[b] = u;
                mr[u] = a;
                mw[u] = c;
                resR += a;
                resW += c;
                P.status[u] = 0;
                P.boatOfZone[u] = b;
                break;
            }
            P.status[u] = 1;
        }
    }

    std::vector<ll> goodLeft(D), itemLeft(I);
    for (int d = 0; d < D; d++) goodLeft[d] = s.goods[d].stock;
    for (int i = 0; i < I; i++) itemLeft[i] = s.items[i].stock;
    if (s.riceId >= 0) goodLeft[s.riceId] -= resR;
    if (s.waterId >= 0) goodLeft[s.waterId] -= resW;

    std::vector<int> order = goodOrder(s);
    for (int b : bo) {
        BoatPlan& bp = P.boats[b];
        if (assigned[b] < 0) {
            bp.count.assign(I, 0);
            bp.amount.assign(D, 0);
            continue;
        }
        int u = assigned[b];
        loadBoat(s, order, s.cap[b], mr[u], mw[u], itemLeft, goodLeft, bp);
        bp.zone = u;
        if (s.riceId >= 0) P.riceGot[u] = bp.amount[s.riceId];
        if (s.waterId >= 0) P.waterGot[u] = bp.amount[s.waterId];
        P.total += bp.value;
    }
    return P;
}

inline bool validate(const Instance& s, const Plan& P, int floorPct) {
    int I = s.items.size(), D = s.goods.size();
    std::vector<ll> usedI(I, 0), usedG(D, 0);
    for (size_t b = 0; b < P.boats.size(); b++) {
        const BoatPlan& bp = P.boats[b];
        if (bp.zone < 0) continue;
        ll w = 0;
        for (int i = 0; i < I; i++) {
            w += bp.count[i] * s.items[i].w;
            usedI[i] += bp.count[i];
        }
        for (int d = 0; d < D; d++) {
            w += bp.amount[d];
            usedG[d] += bp.amount[d];
        }
        if (w > s.cap[b] || w != bp.weight) return false;
        const Zone& z = s.zones[bp.zone];
        ll r = s.riceId >= 0 ? bp.amount[s.riceId] : 0;
        ll q = s.waterId >= 0 ? bp.amount[s.waterId] : 0;
        if (r < ceilPct(z.rice, floorPct) || q < ceilPct(z.water, floorPct)) return false;
    }
    for (int i = 0; i < I; i++)
        if (usedI[i] > s.items[i].stock) return false;
    for (int d = 0; d < D; d++)
        if (usedG[d] > s.goods[d].stock) return false;
    return true;
}

#endif
