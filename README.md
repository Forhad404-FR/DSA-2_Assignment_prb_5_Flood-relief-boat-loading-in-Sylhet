# Flood Relief Boat Loading — Problem 5

Student: Forhad Hossen  
Student ID: 04326205101114  
Course: CSE0613221 — Data Structures & Algorithms II

## Assigned problem

The last digit of the student ID is 4, so the assigned problem is Problem 5: Flood relief boat loading, Sylhet.

## Files

- `main.cpp` — C++17 implementation
- `sample_input.txt` — sample input

## Compile

```bash
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o relief_planner
```

## Run

```bash
./relief_planner sample_input.txt
```

On Windows with MinGW:

```bash
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o relief_planner.exe
relief_planner.exe sample_input.txt
```

## Input format

The input is whitespace-separated, in this order:

1. Number of boats, then one line per boat: `id capacity_kg`
2. Number of indivisible item types, then one line per item: `name weight_kg priority stock`
3. Number of divisible goods, then one line per good: `name category stock_kg priority_per_kg`
4. Number of unions, then one line per union: `id population minimum_rice_kg minimum_water_kg`

Use `rice` and `water` as category values for goods that count toward the 60% minimum needs. Use names without spaces (underscores are fine). Item weights must be multiples of 0.1 kg.

## Algorithm overview

The program assigns boats to unions using a greedy selection rule. For each candidate boat-union pair, it first reserves enough divisible rice and water to meet at least 60% of the union's minimum requirements. It then uses bounded knapsack dynamic programming to select indivisible items and fills remaining capacity with divisible goods in descending priority-per-kilogram order.

The bounded-knapsack transition uses a monotonic queue for each residue modulo an item's weight, making the work per item linear in the boat capacity.

## Scope

The multi-boat assignment is a heuristic and is not guaranteed to find the globally optimal allocation across all boats and unions. This limitation must be discussed honestly and evaluated against exact brute force on small cases, as required by the CEP problem statement. The implementation is a starting point for individual testing and improvement.
