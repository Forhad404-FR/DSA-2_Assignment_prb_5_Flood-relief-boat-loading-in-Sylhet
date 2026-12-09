Flood relief boat loading, Sylhet (CEP Problem 5)
Forhad Hossen, ID 04326205101114, Section 4B-1, UITS
Course: CSE0613221 Data Structures and Algorithms II

Files
  relief.h      solver: union matching, per-boat knapsack DP, plan validation
  main.cpp      reads one instance from stdin and prints the loading plan
  gen.cpp       random instance generator used for the timing runs
  compare.cpp   brute-force comparison on small instances (K = 2)
  tests/        nine test inputs
  run_tests.sh  compiles and runs every file in tests/
  bench.sh      compiles and times five generated instances

Compile
  g++ -O2 -std=c++17 -o relief main.cpp
  g++ -O2 -std=c++17 -o gen gen.cpp
  g++ -O2 -std=c++17 -o compare compare.cpp

Run
  ./relief < tests/t05_one_boat_one_union.txt
  ./gen 10 500 20 30 3 > big.txt && ./relief < big.txt
  ./compare 300 7
  ./run_tests.sh
  ./bench.sh

gen arguments: K I D U seed [light]. The last argument is 1 for the stress case
with many light items and large stock.

Input format (weights and stock in kg, priorities are integers)
  K
  capacity_1 ... capacity_K
  I
  weight priority stock          (I lines, indivisible items)
  D
  name stock priority_per_kg     (D lines, divisible goods; names rice and water are used for the 60% rule)
  U
  population rice_need water_need  (U lines)

Output: one block per boat, one line per union, then the total priority.
The program also prints running time, peak memory and the result of a
self-check on stderr.
