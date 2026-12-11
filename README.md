# ACO TSP solver

This repository contains a C++17 Ant Colony Optimization solver for coordinate-based TSP inputs and a Python result converter/plotter. The solver calculates rounded Euclidean distances when needed and does not store a pairwise distance matrix. Per-city candidate lists retain only the configured nearest-neighbor city indices.

## Build

```sh
clang++ -std=c++17 -O3 -Wall -Wextra -Wpedantic main.cpp -o temp/aco
```

The input must contain city-number, x-coordinate, y-coordinate records. It can use a TSPLIB `NODE_COORD_SECTION` with an optional `DIMENSION` header or plain coordinate rows. Distance is rounded Euclidean (`EUC_2D`) as required by the assignment.

## Run

All ACO parameters are provided on the command line:

```sh
./temp/aco \
  --input data/light/qa194.tsp \
  --aco_ants 20 \
  --aco_alpha 1 \
  --aco_beta 3 \
  --aco_rho 0.5 \
  --aco_q 100 \
  --aco_iterations 100 \
  --aco_neighbors 20 \
  --aco_seed 12345 \
  --elitist_ant_enabled true \
  --elitist_ant_weight 1 \
  --opt2_enabled true \
  --opt2_max_passes 10 \
  --opt2_apply_mode best_iteration \
  --opt2_first_improvement false \
  --optimum 9352 \
  --results-dir results
```

Required options are `--input`, `--aco_ants`, `--aco_alpha`, `--aco_beta`, `--aco_rho`, `--aco_q`, `--aco_iterations`, `--aco_neighbors`, and `--aco_seed`. ACO options use the `aco_` prefix; the old unprefixed spellings are not accepted. `--optimum` is optional; without it, gap fields are unavailable. `--aco_neighbors` is the candidate-list size N and must satisfy `1 <= N < city_count`. If a city has no unvisited candidate left, the ant selects from all remaining unvisited cities. The result is saved as `results/YYYYMMDD_HHMMSS_<input-stem>.bin`.

The optional `--elitist_ant_enabled` and `--opt2_enabled` flags accept `0`, `1`, `false`, or `true` (defaults: `false`). Elitist reinforcement uses `--elitist_ant_weight` (default `1`, non-negative). 2-opt options are `--opt2_max_passes` (default `0`, meaning continue until no improving move exists), `--opt2_apply_mode` (default `best_iteration`; choices: `best_iteration`, `best_sofar`, `all_ants`), and `--opt2_first_improvement` (default `false`). Each pass accepts at most one reversal. `best_iteration` improves the best ant tour in the current iteration; `best_sofar` improves the current global best tour; `all_ants` improves every ant tour. A true first-improvement flag accepts the first improving reversal in scan order; false chooses the greatest improvement in each pass. 2-opt compares rounded Euclidean edge distances and updates metrics and pheromone deposits using the improved tour lengths.

## Binary result and plots

The little-endian `ACOTSP01` version 2 binary stores, in order: magic and version; city, ant, iteration, and candidate counts; seed; alpha, beta, rho, and Q; elitist-ant enabled flag and weight; 2-opt enabled flag, maximum passes, apply-mode code (`0` best iteration, `1` best so far, `2` all ants), and first-improvement flag; optimum-present flag and value; elapsed nanoseconds; input path and distance metric strings; city number and x/y coordinates; per-iteration generation-best, best-so-far, average, and gap values; best-tour city numbers; final tour length. The binary is self-contained; the plotter reads version 2 files and does not reread the source TSP file.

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
