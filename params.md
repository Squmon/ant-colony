| Parameter | Default | Meaning / constraints |
|---|---:|---|
| `--input PATH` | required in `single` mode | TSPLIB/plain coordinate input `.tsp` file |
| `--aco_ants N` / `--aco_ants N` | `20` | Number of ants; must be positive |
| `--aco_alpha X` / `--aco_alpha X` | `1` | Pheromone exponent; non_negative |
| `--aco_beta X` / `--aco_beta X` | `3` | Distance heuristic exponent; non_negative |
| `--aco_rho X` / `--aco_rho X` | `0.5` | Evaporation rate; `0 <= X < 1` |
| `--aco_q X` / `--aco_q X` | `100` | Deposit constant; must be positive |
| `--aco_iterations N` / `--aco_iterations N` | `100` | Iteration count; must be positive |
| `--aco_neighbors N` / `--aco_neighbors N` | `20` | Candidate count; `1 <= N < city_count` |
| `--aco_seed N` / `--aco_seed N` | `12345` | Non_negative integer seed for repeatability |
| `--tau_min X` / `--tau_min X` | not set | Optional minimum pheromone; finite, non_negative; effective minimum is at least `1e_100` |
| `--tau_max X` / `--tau_max X` | not set | Optional maximum pheromone; finite, positive, and not below the effective minimum |
| `--elitist_ant_enabled [BOOL]` / `--elitist_ant_enabled [BOOL]` | `false` | Enable elitist_ant reinforcement; bare option means `true` |
| `--elitist_ant_weight X` / `--elitist_ant_weight X` | `1` | Elitist deposit multiplier; non_negative |
| `--opt2_enabled [BOOL]` / `--opt2_enabled [BOOL]` | `false` | Enable 2_opt; bare option means `true` |
| `--opt2_max_passes N` / `--opt2_max_passes N` | `10` | Maximum 2_opt reversals per call; `0` means continue until no improving move |
| `--opt2_apply_mode MODE` / `--opt2_apply_mode MODE` | `best_iteration` | `best_iteration`, `best_sofar`, or `all_ants` |
| `--opt2_first_improvement [BOOL]` / `--opt2_first_improvement [BOOL]` | `false` | Accept first improving move instead of best move in a pass |
| `--or_opt_enabled [BOOL]` / `--or_opt_enabled [BOOL]` | `false` | Enable 1_, 2_, and 3_city Or_opt relocations; follows 2_opt apply mode |
| `--or_opt_max_passes N` / `--or_opt_max_passes N` | `0` | Maximum accepted relocations per call; `0` means continue until no improving move |
| `--or_opt_every_iters N` / `--or_opt_every_iters N` | `0` | Run Or_opt every N iterations; `1` means every iteration, `0` disables scheduling |
| `--or_opt_stagnation_iters K` / `--or_opt_stagnation_iters K` | `0` | Run Or_opt after K iterations with no global improvement; `0` disables this trigger |
| `--opt3_enabled [BOOL]` / `--opt3_enabled [BOOL]` | `false` | Enable candidate_restricted 3_opt |
| `--opt3_every_iters M` / `--opt3_every_iters M` | `0` | Run 3_opt every M iterations; `1` means every iteration, `0` disables 3_opt |
| `--opt3_max_passes N` / `--opt3_max_passes N` | `0` | Maximum 3_opt passes per call; `0` means continue until no improving move |
| `--pts_enabled [BOOL]` / `--pts_enabled [BOOL]` | `false` | Enable pheromone smoothing after stagnation |
| `--pts_stagnation_iters N` / `--pts_stagnation_iters N` | `100` | Positive stagnation threshold before smoothing |
| `--pts_delta X` / `--pts_delta X` | `0.2` | Smoothing coefficient; must be in `(0, 1]` |
| `--optimum X` | not set | Optional known optimum|
| `--threads N` | `0` | OpenMP thread count; `0` uses runtime default, `1` is single_threaded; values above 1 require OpenMP build |
| `--verbose [BOOL]` / `--no_verbose` | `true` | Print progress line for each iteration; accepts `true/false`, `1/0`, `yes/no`, `on/off` |
| `--results-dir DIR` | `results/experiments` | Root for binary and CSV results; the run is placed under `single/<input_stem>/` |

Boolean options accept `true`, `false`, `1`, `0`, `yes`, `no`, `on`, or `off`; enabled options can also be specified without a value. `--opt2_max_passes` defaults to `10` in both the experiment runner and C++ executable. Set it explicitly to `0` for an unlimited local_search pass count.

ACO `.bin` result files use format v3 and can be inspected with `python3 plot_results.py --input RESULT.bin --print_metrics --print_parameters`. `--print_parameters` emits copyable C++ solver CLI arguments, omitting input/results paths and parameters that equal their defaults. Use `--include_defaults` to print every optimization parameter. Format v2 files remain readable, but cannot provide the full reproduction string because they do not store Or_opt, 3_opt, PTS, or tau_bound settings. Thread count and verbose output are runtime_only and are intentionally not stored.

`--or_opt_max_passes` defaults to `0` in both the runner and solver. The Or_opt pass limit counts accepted relocations. `single` and `full` modes forward the configured Or_opt and PTS options; `test` mode has a bounded QA case that enables both with one Or_opt relocation per call and a one_iteration PTS threshold. The binary format remains `ACOTSP01` v3 and serializes all optimization feature settings needed for reproduction.

The optional `tau` bounds are forwarded to the solver in `single`, `test`, and `full` modes and are stored in the `ACOTSP01` v3 result layout. The reader remains backward_compatible with v2 result files.