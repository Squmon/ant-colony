# ACO runs on Qatar (qa194)

- Runs: 10
- Cities: 194
- Known optimum: 9352
- Per-run gap: `(best_length - 9352) / 9352 * 100%`
- Runtime: solver-reported elapsed time, including candidate-list construction and solving.

| Measure | Best of runs | Mean of runs |
|---|---:|---:|
| Best tour length | 9726 | 9794.70 |
| Gap (%) | 3.9991 | 4.7337 |
| Runtime (s) | 6.297 | 8.363 |

## Run-by-run results

| Seed | Best length | Gap (%) | Runtime (s) | Binary result |
|---:|---:|---:|---:|---|
| 12345 | 9834 | 5.1540 | 7.696 | `results/qatar/aco/seed_12345/20261217_023542_qa194.bin` |
| 12346 | 9795 | 4.7370 | 8.009 | `results/qatar/aco/seed_12346/20261217_023550_qa194.bin` |
| 12347 | 9772 | 4.4910 | 7.856 | `results/qatar/aco/seed_12347/20261217_023558_qa194.bin` |
| 12348 | 9791 | 4.6942 | 9.521 | `results/qatar/aco/seed_12348/20261217_023607_qa194.bin` |
| 12349 | 9805 | 4.8439 | 10.364 | `results/qatar/aco/seed_12349/20261217_023618_qa194.bin` |
| 12350 | 9784 | 4.6193 | 9.468 | `results/qatar/aco/seed_12350/20261217_023627_qa194.bin` |
| 12351 | 9889 | 5.7421 | 9.289 | `results/qatar/aco/seed_12351/20261217_023636_qa194.bin` |
| 12352 | 9767 | 4.4376 | 6.297 | `results/qatar/aco/seed_12352/20261217_023643_qa194.bin` |
| 12353 | 9784 | 4.6193 | 7.673 | `results/qatar/aco/seed_12353/20261217_023650_qa194.bin` |
| 12354 | 9726 | 3.9991 | 7.459 | `results/qatar/aco/seed_12354/20261217_023658_qa194.bin` |

## Parameters

```text
aco_ants = 50
aco_alpha = 1
aco_beta = 3
aco_rho = 0.25
aco_q = 100
aco_iterations = 3000
aco_neighbors = 20
tau_min = None
tau_max = None
elitist_ant_enabled = True
elitist_ant_weight = 1
opt2_enabled = True
opt2_max_passes = 10
opt2_apply_mode = best_iteration
opt2_first_improvement = False
optimum = 9352
threads = 0
verbose = False
seeds = 12345 ... 12354 (one distinct seed per run)
```

Host: `pop-os`; platform: `Linux-7.1.5-76070105-generic-x86_64-with-glibc2.39`; processor: `x86_64`; logical CPUs: `6`.
