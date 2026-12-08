#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

struct Boat {
    string id;
    double capacity;
};

struct Item {
    string name;
    double weight;
    double priority;
    int stock;
};

struct Good {
    string name;
    string category;
    double stock;
    double priority;
};

struct UnionInfo {
    string id;
    double population;
    double riceNeed;
    double waterNeed;
};

struct Allocation {
    int index;
    double amount;
};

struct Plan {
    string boatId;
    string unionId;
    vector<int> itemCounts;
    vector<Allocation> goods;
    double loaded = 0.0;
    double priority = 0.0;
    double rice = 0.0;
    double water = 0.0;
};

int toUnits(double weight) {
    double scaled = weight * 10.0;
    int units = static_cast<int>(llround(scaled));
    if (abs(scaled - units) > 1e-7) {
        throw runtime_error("Weights must be multiples of 0.1 kg.");
    }
    return units;
}

struct KnapsackResult {
    vector<int> counts;
    double value = 0.0;
    int used = 0;
};

KnapsackResult boundedKnapsack(const vector<Item>& items, int capacity) {
    int n = static_cast<int>(items.size());
    vector<double> previous(capacity + 1, 0.0);
    vector<vector<int>> take(n, vector<int>(capacity + 1, 0));

    for (int i = 0; i < n; ++i) {
        int weight = toUnits(items[i].weight);
        int limit = min(items[i].stock, capacity / weight);
        vector<double> current(capacity + 1, 0.0);

        for (int residue = 0; residue < weight && residue <= capacity; ++residue) {
            deque<pair<int, double>> window;
            int maxT = (capacity - residue) / weight;

            for (int t = 0; t <= maxT; ++t) {
                int position = residue + t * weight;

                while (!window.empty() && window.front().first < t - limit) {
                    window.pop_front();
                }

                double score = previous[position] - t * items[i].priority;
                while (!window.empty() && window.back().second <= score) {
                    window.pop_back();
                }
                window.push_back({t, score});

                int bestT = window.front().first;
                current[position] = window.front().second + t * items[i].priority;
                take[i][position] = t - bestT;
            }
        }
        previous.swap(current);
    }

    int bestCapacity = 0;
    for (int c = 1; c <= capacity; ++c) {
        if (previous[c] > previous[bestCapacity] + 1e-9) bestCapacity = c;
    }

    KnapsackResult result;
    result.counts.assign(n, 0);
    result.value = previous[bestCapacity];
    result.used = bestCapacity;

    int remaining = bestCapacity;
    for (int i = n - 1; i >= 0; --i) {
        int count = take[i][remaining];
        result.counts[i] = count;
        remaining -= count * toUnits(items[i].weight);
    }
    return result;
}

bool reserveCategory(
    const vector<Good>& goods,
    vector<double>& stock,
    const string& category,
    double target,
    double& capacityLeft,
    vector<Allocation>& allocations
) {
    vector<int> order;
    for (int i = 0; i < static_cast<int>(goods.size()); ++i) {
        if (goods[i].category == category) order.push_back(i);
    }

    sort(order.begin(), order.end(), [&](int a, int b) {
        return goods[a].priority > goods[b].priority;
    });

    double needed = target;
    for (int index : order) {
        if (needed <= 1e-8 || capacityLeft <= 1e-8) break;
        double amount = min({needed, stock[index], capacityLeft});
        if (amount > 1e-8) {
            allocations.push_back({index, amount});
            stock[index] -= amount;
            capacityLeft -= amount;
            needed -= amount;
        }
    }
    return needed <= 1e-7;
}

Plan createPlan(
    const Boat& boat,
    const UnionInfo& destination,
    const vector<Item>& items,
    const vector<Good>& goods,
    const vector<int>& itemStock,
    const vector<double>& goodStock
) {
    Plan plan;
    plan.boatId = boat.id;
    plan.unionId = destination.id;
    plan.itemCounts.assign(items.size(), 0);

    double capacityLeft = boat.capacity;
    vector<double> localStock = goodStock;

    if (!reserveCategory(goods, localStock, "rice", 0.6 * destination.riceNeed,
                         capacityLeft, plan.goods)) return plan;
    if (!reserveCategory(goods, localStock, "water", 0.6 * destination.waterNeed,
                         capacityLeft, plan.goods)) return plan;

    vector<Item> available = items;
    for (int i = 0; i < static_cast<int>(available.size()); ++i) {
        available[i].stock = itemStock[i];
    }

    KnapsackResult selected = boundedKnapsack(available, toUnits(capacityLeft));
    plan.itemCounts = selected.counts;
    plan.priority += selected.value;
    capacityLeft -= selected.used / 10.0;

    vector<int> order(goods.size());
    for (int i = 0; i < static_cast<int>(goods.size()); ++i) order[i] = i;
    sort(order.begin(), order.end(), [&](int a, int b) {
        return goods[a].priority > goods[b].priority;
    });

    for (int index : order) {
        if (capacityLeft <= 1e-8) break;
        double amount = min(localStock[index], capacityLeft);
        if (amount <= 1e-8) continue;
        plan.goods.push_back({index, amount});
        localStock[index] -= amount;
        capacityLeft -= amount;
    }

    for (const auto& allocation : plan.goods) {
        const Good& good = goods[allocation.index];
        plan.priority += allocation.amount * good.priority;
        if (good.category == "rice") plan.rice += allocation.amount;
        if (good.category == "water") plan.water += allocation.amount;
    }

    plan.loaded = boat.capacity - capacityLeft;
    return plan;
}

vector<Boat> readBoats(istream& in) {
    int count;
    in >> count;
    vector<Boat> result(count);
    for (auto& boat : result) in >> boat.id >> boat.capacity;
    return result;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: relief_planner input.txt\n";
        return 1;
    }

    try {
        ifstream in(argv[1]);
        if (!in) throw runtime_error("Could not open input file.");

        vector<Boat> boats = readBoats(in);

        int itemCount;
        in >> itemCount;
        vector<Item> items(itemCount);
        for (auto& item : items) {
            in >> item.name >> item.weight >> item.priority >> item.stock;
            if (item.weight <= 0 || item.stock < 0) throw runtime_error("Invalid item data.");
            toUnits(item.weight);
        }

        int goodCount;
        in >> goodCount;
        vector<Good> goods(goodCount);
        for (auto& good : goods) {
            in >> good.name >> good.category >> good.stock >> good.priority;
            if (good.stock < 0) throw runtime_error("Invalid divisible stock.");
        }

        int unionCount;
        in >> unionCount;
        vector<UnionInfo> unions(unionCount);
        for (auto& destination : unions) {
            in >> destination.id >> destination.population
               >> destination.riceNeed >> destination.waterNeed;
        }

        if (boats.size() > 10 || items.size() > 500 ||
            goods.size() > 20 || unions.size() > 30) {
            throw runtime_error("Input exceeds the CEP maximum sizes.");
        }

        sort(boats.begin(), boats.end(), [](const Boat& a, const Boat& b) {
            return a.capacity > b.capacity;
        });

        vector<int> itemStock;
        for (const auto& item : items) itemStock.push_back(item.stock);
        vector<double> goodStock;
        for (const auto& good : goods) goodStock.push_back(good.stock);

        vector<bool> assigned(unions.size(), false);
        vector<Plan> plans;

        for (const auto& boat : boats) {
            int chosenUnion = -1;
            double bestScore = -numeric_limits<double>::infinity();
            Plan bestPlan;

            for (int u = 0; u < static_cast<int>(unions.size()); ++u) {
                if (assigned[u]) continue;

                Plan candidate = createPlan(
                    boat, unions[u], items, goods, itemStock, goodStock
                );

                if (candidate.rice + 1e-7 < 0.6 * unions[u].riceNeed ||
                    candidate.water + 1e-7 < 0.6 * unions[u].waterNeed) continue;

                double need = unions[u].riceNeed + unions[u].waterNeed;
                double score = unions[u].population * max(1.0, need) + candidate.priority;

                if (score > bestScore) {
                    bestScore = score;
                    chosenUnion = u;
                    bestPlan = candidate;
                }
            }

            if (chosenUnion == -1) continue;

            assigned[chosenUnion] = true;
            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                itemStock[i] -= bestPlan.itemCounts[i];
            }
            for (const auto& allocation : bestPlan.goods) {
                goodStock[allocation.index] -= allocation.amount;
            }
            plans.push_back(bestPlan);
        }

        cout << fixed << setprecision(2);
        double totalPriority = 0.0;

        for (const auto& plan : plans) {
            int unionIndex = 0;
            while (unionIndex < static_cast<int>(unions.size()) &&
                   unions[unionIndex].id != plan.unionId) ++unionIndex;
            cout << "Boat " << plan.boatId << " -> Union " << plan.unionId << '\n';
            cout << "  Loaded weight: " << plan.loaded << " kg\n";
            cout << "  Indivisible goods:\n";
            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                if (plan.itemCounts[i] > 0) {
                    cout << "    " << items[i].name << ": " << plan.itemCounts[i] << '\n';
                }
            }
            cout << "  Divisible goods:\n";
            for (const auto& allocation : plan.goods) {
                cout << "    " << goods[allocation.index].name
                     << ": " << allocation.amount << " kg\n";
            }
            cout << "  Rice need met: "
                 << (plan.rice / max(1e-9, unions[unionIndex].riceNeed)) * 100.0 << "%\n";
            cout << "  Water need met: "
                 << (plan.water / max(1e-9, unions[unionIndex].waterNeed)) * 100.0 << "%\n";
            cout << "  Priority: " << plan.priority << "\n\n";
            totalPriority += plan.priority;
        }

        cout << "Total priority delivered: " << totalPriority << '\n';
        cout << "Unserved unions:";
        bool anyUnserved = false;
        for (int i = 0; i < static_cast<int>(unions.size()); ++i) {
            if (!assigned[i]) {
                cout << ' ' << unions[i].id;
                anyUnserved = true;
            }
        }
        if (!anyUnserved) cout << " none";
        cout << '\n';
    } catch (const exception& error) {
        cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
