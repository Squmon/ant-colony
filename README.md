# ACO TSP solver

This repository contains a C++17 Ant Colony Optimization solver for coordinate-based TSPLIB inputs and a Python result converter/plotter. The solver uses rounded Euclidean distance (`llround(sqrt(dx*dx + dy*dy))`), nearest-neighbor candidate lists with cached distances, and sparse, lazily evaporated pheromone values. The `ACOTSP01` version 3 result format and existing ACO options are preserved.

## Build

Build with optional OpenMP support:

```sh
mkdir -p temp
g++ -std=c++17 -O3 -Wall -Wextra -Wpedantic -fopenmp main.cpp -o temp/aco
```

For a compiler without OpenMP, omit `-fopenmp`; the solver runs single-threaded. `--threads N` can cap OpenMP threads (`0` selects the runtime default; `1` runs a single thread). The ant routes are seeded independently from the run seed, iteration, and ant number, so results do not depend on OpenMP scheduling or thread count.

## Fast validation

The bounded test mode checks base ACO, elitist-ant reinforcement, scheduled Or-opt, scheduled 3-opt, PTS, and all three 2-opt apply modes on `qa194.tsp`, verifies the exported permutation and plots, then runs one 2-iteration smoke test on the configured large input. It has a 27-second internal deadline and does not run the full benchmark:

```sh
python3 run_experiments.py --mode test
```

The default large smoke input is `data/heavy/ei8246.tsp`. Select another local instance and its known optimum with `--large-input` and `--large-optimum`. Do not use `test` as a performance benchmark.

## Solver CLI

Only `--input` is required. The remaining ACO parameters have defaults matching `run_experiments.py`: `--aco_ants 20`, `--aco_alpha 1`, `--aco_beta 3`, `--aco_rho 0.5`, `--aco_q 100`, `--aco_iterations 100`, `--aco_neighbors 20`, and `--aco_seed 12345`. Candidate-list size must satisfy `1 <= --aco_neighbors < city_count`. If every candidate of a city has already been visited, the ant uses a stable log-sum-exp roulette over all remaining cities.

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
  --tau_min 0.000001 \
  --tau_max 0.1 \
  --elitist_ant_enabled false \
  --opt2_enabled true \
  --opt2_max_passes 10 \
  --opt2_apply_mode best_iteration \
  --or_opt_enabled true \
  --or_opt_max_passes 10 \
  --pts_enabled true \
  --pts_stagnation_iters 100 \
  --pts_delta 0.2 \
  --optimum 9352 \
  --threads 0 \
  --results-dir results
```

Iteration reporting is enabled by default and can be disabled with `--verbose false`. Each line contains `Iter i/N | Best | Avg | Gap`; without `--optimum`, the gap is `N/A`. A final line reports best length, gap (when available), and elapsed time. The elapsed time includes candidate-list construction and solving.

Optional `--elitist_ant_enabled` and `--opt2_enabled` flags accept `0`, `1`, `false`, or `true` (defaults: `false`). Elitist reinforcement uses `--elitist_ant_weight` (default `1`, non-negative). 2-opt options are `--opt2_max_passes` (default `0`, meaning continue until no improving move exists), `--opt2_apply_mode` (`best_iteration`, `best_sofar`, or `all_ants`), and `--opt2_first_improvement` (default `false`). DLB accelerates the candidate-restricted 2-opt scan. The default 2-opt mode improves the best ant tour in each iteration.

Or-opt is independently enabled with `--or_opt_enabled` (default `false`) and relocates candidate-restricted chains of 1, 2, or 3 consecutive cities without changing their internal order. It runs after 2-opt, follows `--opt2_apply_mode` and `--opt2_first_improvement`, and uses `--or_opt_max_passes` (default `0`, meaning continue until no improving relocation exists).

Or-opt also has its own scheduling:

- `--or_opt_every_iters N` runs it on every `N`th iteration (`1` means every iteration, `0` disables scheduled Or-opt).
- `--or_opt_stagnation_iters K` additionally forces Or-opt after `K` consecutive iterations without a new global best (`0` disables this trigger).

When either scheduling option is set, Or-opt is enabled automatically.

3-opt can be enabled with `--opt3_enabled true` and forced every `M` iterations using `--opt3_every_iters M`. `M = 1` runs 3-opt every iteration and `M = 0` disables it; setting `M > 0` also enables 3-opt automatically. `--opt3_max_passes` (default `0`) limits accepted 3-opt passes, where `0` means continue until no improving candidate reconnection exists. 3-opt is applied after 2-opt and Or-opt and follows the existing apply mode and first-improvement setting.

Pheromone Trail Smoothing is independently enabled with `--pts_enabled` (default `false`). After `--pts_stagnation_iters` iterations without a new best length (default `100`), the solver smooths each stored pheromone toward `--tau_max` when configured, otherwise toward the current maximum pheromone. `--pts_delta` (default `0.2`) is the smoothing coefficient and must be in `(0, 1]`. The stagnation counter resets after each smoothing event. Smoothing retains the sparse pheromone representation.

Optional MMAS-style pheromone bounds are `--tau_min X` and `--tau_max X`. If omitted, behavior remains unchanged: the lower bound is `1e-100` and there is no upper bound. `--tau_min` must be finite and non-negative; its effective floor is at least `1e-100` so fallback roulette can take its logarithm. `--tau_max` must be finite, positive, and no lower than the effective floor. If both are set, `tau_min` must not exceed `tau_max`.

## Result conversion

The solver writes a timestamped `ACOTSP01` v3 file into `results/`. Convert it into the assignment artifacts:

```sh
python3 plot_results.py --input results/<result-file>.bin --output-dir plots
```

The output is under `plots/<result-file>.bin/` and contains:

- `iteration_metrics.csv` and `iteration_metrics.txt`, including best-so-far length, average length, and optional gap.
- `best_tour.txt`, containing exactly N city IDs in tour order (no repeated closing city).
- `convergence.png`, with best-so-far, average, and—when known—the optimum line; best length and gap appear in the title.
- `best_tour.png`, whose plotted polyline closes the cycle.

The binary format is unchanged: it embeds city coordinates, ACO/feature parameters, iteration metrics, best tour, and elapsed nanoseconds. The plotter validates the tour is a permutation of all embedded city IDs.

## Qatar benchmark runs

The fixed Qatar runners use `data/light/qa194.tsp` and its known optimum (9,352); they do not accept a heavy-instance input or rebuild the existing executable:

```sh
python3 qatar_run.py
python3 ../lab-3/qatar_runs.py
```

Each runner performs ten seeded trials. ACO binaries, logs, per-run metrics, and its Markdown table are saved under `results/qatar/`; the simulated-annealing artifacts and summary are saved under `../lab-3/results/qatar/`. The `--runs` and `--seed-start` options can adjust the trial count and seed sequence without changing the fixed Qatar input.

## Experiment runner

`run_experiments.py` supports three modes:

```sh
# One input file -> solver -> .bin -> plots and metrics
python3 run_experiments.py --mode single \
  --input data/light/qa194.tsp --optimum 9352 \
  --aco-ants 20 --aco-alpha 1 --aco-beta 3 --aco-rho 0.5 --aco-q 100 \
  --aco-iterations 100 --aco-neighbors 20 --aco-seed 12345 \
  --tau-min 0.000001 --tau-max 0.1 \
  --elitist-ant-enabled false --elitist-ant-weight 1 \
  --opt2-enabled true --opt2-max-passes 10 \
  --opt2-apply-mode best_iteration --opt2-first-improvement false \
  --or-opt-enabled true --or-opt-max-passes 10 \
  --pts-enabled true --pts-stagnation-iters 100 --pts-delta 0.2 \
  --threads 0 --verbose true \
  --results-dir results --plots-dir plots --binary temp/aco

# Short QA checks plus one minimal large-instance smoke test
python3 run_experiments.py --mode test

# User-operated benchmark: 10 QA runs without 2-opt, 10 with 2-opt,
# and one large Ireland run (does not run as part of routine validation)
python3 run_experiments.py --mode full \
  --aco-ants 20 --aco-iterations 100 --aco-neighbors 20 \
  --large-input data/heavy/ei8246.tsp --large-optimum 206171 \
  --large-ants 20 --large-iterations 100 --large-neighbors 20
```

### Complete `single` mode parameter reference

Every runtime option accepted by the C++ solver can be supplied through `--mode single`. Python accepts the dashed names shown below and, for the underscored solver options, also accepts the original C++ spelling (for example `--aco-alpha` or `--aco_alpha`).

| Parameter | Default in `run_experiments.py` | Meaning / constraints |
|---|---:|---|
| `--input PATH` | required in `single` mode | TSPLIB/plain coordinate input `.tsp` file |
| `--aco-ants N` / `--aco_ants N` | `20` | Number of ants; must be positive |
| `--aco-alpha X` / `--aco_alpha X` | `1` | Pheromone exponent; non-negative |
| `--aco-beta X` / `--aco_beta X` | `3` | Distance heuristic exponent; non-negative |
| `--aco-rho X` / `--aco_rho X` | `0.5` | Evaporation rate; `0 <= X < 1` |
| `--aco-q X` / `--aco_q X` | `100` | Deposit constant; must be positive |
| `--aco-iterations N` / `--aco_iterations N` | `100` | Iteration count; must be positive |
| `--aco-neighbors N` / `--aco_neighbors N` | `20` | Candidate count; `1 <= N < city_count` |
| `--aco-seed N` / `--aco_seed N` | `12345` | Non-negative integer seed for repeatability |
| `--tau-min X` / `--tau_min X` | not set | Optional minimum pheromone; finite, non-negative; effective minimum is at least `1e-100` |
| `--tau-max X` / `--tau_max X` | not set | Optional maximum pheromone; finite, positive, and not below the effective minimum |
| `--elitist-ant-enabled [BOOL]` / `--elitist_ant_enabled [BOOL]` | `false` | Enable elitist-ant reinforcement; bare option means `true` |
| `--elitist-ant-weight X` / `--elitist_ant_weight X` | `1` | Elitist deposit multiplier; non-negative |
| `--opt2-enabled [BOOL]` / `--opt2_enabled [BOOL]` | `false` | Enable 2-opt; bare option means `true` |
| `--opt2-max-passes N` / `--opt2_max_passes N` | `10` | Maximum 2-opt reversals per call; `0` means continue until no improving move |
| `--opt2-apply-mode MODE` / `--opt2_apply_mode MODE` | `best_iteration` | `best_iteration`, `best_sofar`, or `all_ants` |
| `--opt2-first-improvement [BOOL]` / `--opt2_first_improvement [BOOL]` | `false` | Accept first improving move instead of best move in a pass |
| `--or-opt-enabled [BOOL]` / `--or_opt_enabled [BOOL]` | `false` | Enable 1-, 2-, and 3-city Or-opt relocations; follows 2-opt apply mode |
| `--or-opt-max-passes N` / `--or_opt_max_passes N` | `0` | Maximum accepted relocations per call; `0` means continue until no improving move |
| `--or-opt-every-iters N` / `--or_opt_every_iters N` | `0` | Run Or-opt every N iterations; `1` means every iteration, `0` disables scheduling |
| `--or-opt-stagnation-iters K` / `--or_opt_stagnation_iters K` | `0` | Run Or-opt after K iterations with no global improvement; `0` disables this trigger |
| `--opt3-enabled [BOOL]` / `--opt3_enabled [BOOL]` | `false` | Enable candidate-restricted 3-opt |
| `--opt3-every-iters M` / `--opt3_every_iters M` | `0` | Run 3-opt every M iterations; `1` means every iteration, `0` disables 3-opt |
| `--opt3-max-passes N` / `--opt3_max_passes N` | `0` | Maximum 3-opt passes per call; `0` means continue until no improving move |
| `--pts-enabled [BOOL]` / `--pts_enabled [BOOL]` | `false` | Enable pheromone smoothing after stagnation |
| `--pts-stagnation-iters N` / `--pts_stagnation_iters N` | `100` | Positive stagnation threshold before smoothing |
| `--pts-delta X` / `--pts_delta X` | `0.2` | Smoothing coefficient; must be in `(0, 1]` |
| `--optimum X` | not set | Optional known optimum; enables gap metrics and optimum plot line; must be positive |
| `--threads N` | `0` | OpenMP thread count; `0` uses runtime default, `1` is single-threaded; values above 1 require OpenMP build |
| `--verbose [BOOL]` / `--no-verbose` | `true` | Print progress line for each iteration; accepts `true/false`, `1/0`, `yes/no`, `on/off` |
| `--results-dir DIR` | `results/experiments` | Root for binary and CSV results; the run is placed under `single/<input-stem>/` |

Boolean options accept `true`, `false`, `1`, `0`, `yes`, `no`, `on`, or `off`; enabled options can also be specified without a value. `--opt2-max-passes` defaults to `10` in both the experiment runner and C++ executable. Set it explicitly to `0` for an unlimited local-search pass count.

ACO `.bin` result files use format v3 and can be inspected with `python3 plot_results.py --input RESULT.bin --print-metrics --print-parameters`. `--print-parameters` emits copyable C++ solver CLI arguments, omitting input/results paths and parameters that equal their defaults. Use `--include-defaults` to print every optimization parameter. Format v2 files remain readable, but cannot provide the full reproduction string because they do not store Or-opt, 3-opt, PTS, or tau-bound settings. Thread count and verbose output are runtime-only and are intentionally not stored.

`--or-opt-max-passes` defaults to `0` in both the runner and solver. The Or-opt pass limit counts accepted relocations. `single` and `full` modes forward the configured Or-opt and PTS options; `test` mode has a bounded QA case that enables both with one Or-opt relocation per call and a one-iteration PTS threshold. The binary format remains `ACOTSP01` v3 and serializes all optimization feature settings needed for reproduction.

The optional `tau` bounds are forwarded to the solver in `single`, `test`, and `full` modes and are stored in the `ACOTSP01` v3 result layout. The reader remains backward-compatible with v2 result files.

The following are runner/converter settings, not C++ solver parameters:

| Parameter | Default | Meaning |
|---|---|---|
| `--mode MODE` | `test` | Choose `single` (one full pipeline), `test` (bounded checks), or `full` (benchmark suite) |
| `--binary PATH` | `temp/aco` | Existing compiled C++ solver executable |
| `--plots-dir DIR` | `plots/experiments` | Root for graphs, tours, and iteration metrics |

`--input` is required; `--optimum` is optional. The solver executable must already be built. The command prints paths to the `.bin`, generated artifact directory, and summary CSV after verifying the exported tour and plot files. Outputs are saved under `<results-dir>/single/<input-stem>/` and `<plots-dir>/single/<input-stem>/<result-bin-name>/`.

The full mode uses paired QA seeds for the two ACO variants and runs the large-instance variant with 2-opt. It writes raw rows to `results/experiments/experiment_runs.csv` and an aggregate table (best, average length, average gap, average time, and CPU specification) to `experiment_summary.csv`. The listed running time comes from each solver's elapsed time and includes preprocessing. Full mode is intended for the user to run; these commands are not part of the bounded verification.

The repository contains no verified Simulated Annealing results, so the runner deliberately does not fabricate SA rows. Add a comparison only when those measured SA results and hardware details are available.
