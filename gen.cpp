#include <cstdio>
#include <cstdlib>
#include <random>

int main(int argc, char** argv) {
    if (argc < 6) return 1;
    int K = atoi(argv[1]), I = atoi(argv[2]), D = atoi(argv[3]), U = atoi(argv[4]);
    unsigned seed = atoi(argv[5]);
    int light = argc > 6 ? atoi(argv[6]) : 0;
    std::mt19937 rng(seed);
    auto rnd = [&](int a, int b) { return (int)(rng() % (unsigned)(b - a + 1)) + a; };
    printf("%d\n", K);
    for (int i = 0; i < K; i++) printf("%d%s", rnd(1000, 2000), i + 1 < K ? " " : "\n");
    printf("%d\n", I);
    for (int i = 0; i < I; i++) {
        if (light) {
            printf("%.1f %d %d\n", rnd(1, 10) / 10.0, rnd(1, 20), 1000);
        } else {
            int w = rnd(5, 600);
            printf("%.1f %d %d\n", w / 10.0, rnd(w / 10 + 1, w / 10 * 6 + 5), rnd(1, 20));
        }
    }
    printf("%d\n", D);
    for (int d = 0; d < D; d++) {
        const char* nm = d == 0 ? "rice" : d == 1 ? "water" : "good";
        if (d < 2)
            printf("%s %d %d\n", nm, 9000, rnd(2, 5));
        else
            printf("%s%d %d %d\n", nm, d, rnd(500, 4000), rnd(1, 9));
    }
    printf("%d\n", U);
    for (int u = 0; u < U; u++) printf("%d %d %d\n", rnd(500, 80000), rnd(100, 1200), rnd(100, 1200));
    return 0;
}
