#include <chrono>
#include <cstdio>
#include <sys/resource.h>
#include "relief.h"

int main() {
    Instance s;
    if (!readInstance(std::cin, s)) {
        std::cerr << "bad input\n";
        return 1;
    }
    auto t0 = std::chrono::steady_clock::now();
    Plan P = solve(s, 60);
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    int K = s.cap.size(), U = s.zones.size();
    for (int b = 0; b < K; b++) {
        const BoatPlan& bp = P.boats[b];
        std::cout << "Boat " << b + 1 << " (capacity " << tenths(s.cap[b]) << " kg): ";
        if (bp.zone < 0) {
            std::cout << "no trip\n";
            continue;
        }
        std::cout << "union " << bp.zone + 1 << "\n";
        for (size_t i = 0; i < s.items.size(); i++)
            if (bp.count[i] > 0) std::cout << "  item " << i + 1 << " x" << bp.count[i] << "\n";
        for (size_t d = 0; d < s.goods.size(); d++)
            if (bp.amount[d] > 0) std::cout << "  " << s.goods[d].name << " " << tenths(bp.amount[d]) << " kg\n";
        std::cout << "  load " << tenths(bp.weight) << " kg, priority " << tenths(bp.value) << "\n";
    }
    for (int u = 0; u < U; u++) {
        std::cout << "Union " << u + 1 << ": ";
        if (P.status[u] == 0) {
            ll r = s.zones[u].rice ? P.riceGot[u] * 1000 / s.zones[u].rice : 1000;
            ll w = s.zones[u].water ? P.waterGot[u] * 1000 / s.zones[u].water : 1000;
            std::cout << "boat " << P.boatOfZone[u] + 1 << ", rice " << tenths(r) << "%, water " << tenths(w) << "%\n";
        } else if (P.status[u] == 1) {
            std::cout << "not reached (60% rule cannot be met)\n";
        } else {
            std::cout << "not reached (no boat left)\n";
        }
    }
    std::cout << "Total priority: " << tenths(P.total) << "\n";

    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    bool ok = validate(s, P, 60);
    std::fprintf(stderr, "time_ms=%.2f peak_mb=%.1f valid=%s\n", ms, ru.ru_maxrss / 1024.0, ok ? "yes" : "no");
    return 0;
}
