# ACO TSP solver

This repository contains a C++17 Ant Colony Optimization solver for coordinate-based TSP inputs and a Python result converter/plotter. The solver calculates rounded Euclidean distances when needed and does not store a pairwise distance matrix. Per-city candidate lists retain only the configured nearest-neighbor city indices.

## Build

```sh
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o temp/aco
```

The input must contain city-number, x-coordinate, y-coordinate records. It can use a TSPLIB `NODE_COORD_SECTION` with an optional `DIMENSION` header or plain coordinate rows. Distance is rounded Euclidean (`EUC_2D`) as required by the assignment.

## Run

All ACO parameters are provided on the command line:

```sh
./temp/aco \
  --input data/light/qa194.tsp \
  --ants 20 \
  --alpha 1 \
  --beta 3 \
  --rho 0.5 \
  --q 100 \
  --iterations 100 \
  --neighbors 20 \
  --seed 12345 \
  --optimum 9352 \
  --results-dir results
```

`--input`, `--ants`, `--alpha`, `--beta`, `--rho`, `--q`, `--iterations`, `--neighbors`, and `--seed` are required. `--optimum` is optional; without it, gap fields are unavailable. `--neighbors` is the candidate-list size N and must satisfy `1 <= N < city_count`. If a city has no unvisited candidate left, the ant selects from all remaining unvisited cities. The result is saved as `results/YYYYMMDD_HHMMSS_<input-stem>.bin`.

## Binary result and plots

The little-endian `ACOTSP01` version 1 binary stores, in order: magic and version; city, ant, iteration, and candidate counts; seed; alpha, beta, rho, and Q; optimum-present flag and value; elapsed nanoseconds; input path and distance metric strings; city number and x/y coordinates; per-iteration generation-best, best-so-far, average, and gap values; best-tour city numbers; final tour length. The binary is self-contained; the plotter does not reread the source TSP file.

Convert a result file into assignment data and plots:

```sh
python3 plot_results.py --input results/<result-file>.bin --output-dir plots
```

The output directory is `plots/<result-file>.bin/`. It contains:

- `iteration_metrics.csv`: iteration, best-so-far length, average length, and gap percentage (blank if no optimum was supplied).
- `iteration_metrics.txt`: the same iteration values as whitespace-separated data; `NA` indicates an unavailable gap.
- `best_tour.txt`: ordered city numbers, with the first city repeated at the end to close the tour.
- `convergence.png`: best-so-far and average length by iteration.
- `best_tour.png`: the final best tour drawn from the embedded coordinates.

The converter emits only assignment data and plots; it does not generate narrative summaries or conclusions.
