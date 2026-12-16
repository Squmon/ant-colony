```sh
./temp/aco \
  --input data/light/qa194.tsp \
  --aco_ants 50 \
  --aco_alpha 1 \
  --aco_beta 3 \
  --aco_rho 0.25 \
  --aco_q 100 \
  --aco_iterations 3000 \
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





./temp/aco \
  --input data/heavy/ei8246.tsp \
  --aco_ants 25 \
  --aco_alpha 1 \
  --aco_beta 3 \
  --aco_rho 0.25 \
  --aco_q 100 \
  --aco_iterations 300 \
  --aco_neighbors 20 \
  --aco_seed 12345 \
  --elitist_ant_enabled true \
  --elitist_ant_weight 1 \
  --opt2_enabled true \
  --opt2_max_passes 10 \
  --opt2_apply_mode best_iteration \
  --opt2_first_improvement false \
  --optimum 206171 \
  --results-dir results
```




```sh


python3 run_experiments.py --mode single \
  --input data/light/qa194.tsp --optimum 9352 \
  --aco-ants 10 --aco-alpha 1 --aco-beta 3 --aco-rho 0.99 --aco-q 50 \
  --aco-iterations 20000 --aco-neighbors 10 --aco-seed 42 \
  --opt2-enabled --opt2-max-passes 50 --threads 4




python3 run_experiments.py --mode single \
  --input data/heavy/ei8246.tsp --optimum 206171 \
  --aco-ants 10 --aco-alpha 1 --aco-beta 3 --aco-rho 0.95 --aco-q 100 \
  --aco-iterations 1000 --aco-neighbors 20 --aco-seed 42 \
  --opt2-enabled --opt2-max-passes 5 --threads 6


// 12.5% ~ 100

python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 40 \
  --aco-alpha 1 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 100 \
  --aco-iterations 1000 \
  --aco-neighbors 30 \
  --aco-seed 12345 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 2 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// 25.5% ~420

python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 30 \
  --aco-alpha 1 \
  --aco-beta 3.5 \
  --aco-rho 0.12 \
  --aco-q 10000 \
  --aco-iterations 1000 \
  --aco-neighbors 50 \
  --aco-seed 12345 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement false \
  --threads 4 \
  --verbose true \
  --results-dir results \
  --plots-dir plots



python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 25 \
  --aco-alpha 1 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 500 \
  --aco-iterations 1500 \
  --aco-neighbors 30 \
  --aco-seed 12345 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.5 \
  --opt2-enabled true \
  --opt2-max-passes 20 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots



//12.94 ~ 600

python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 40 \
  --aco-alpha 1 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 300 \
  --aco-iterations 600 \
  --aco-neighbors 50 \
  --aco-seed 12345 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 2 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_sofar \
  --opt2-first-improvement true \
  --threads 4 \
  --verbose true \
  --results-dir results \
  --plots-dir plots




//12.92
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 40 \
  --aco-alpha 1 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 50 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.5 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// 11.42 % ~ 70 | 10.59 ~ 130 | 
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 30 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// 10.58 ~ 80
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 50 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// 9.96% ~ 100
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 100 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// 9.68 ~ 30 | 9.28 ~ 60 | 
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.25 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots

// 8.25 ~ 100 | 
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.95 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots

// ??
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.95 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.002 \
  --tau-max 0.5 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// 6.96% ~ 729 | Time: 517.281 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots




// 7.11% ~ 600 | Final | Best: 220723 | Gap: 7.06% | Time: 530.551 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 2 \
  --aco-beta 4 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.0002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// Final | Best: 220074 | Gap: 6.74% | Time: 438.582 s , stuck on 6.74% when 685/1000
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// beta alpha * 2 -> Final | Best: 220129 | Gap: 6.77% | Time: 427.730 s maybe needs more time
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 20 \
  --aco-alpha 4 \
  --aco-beta 8 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// less ants -> Final | Best: 219942 | Gap: 6.68% | Time: 381.296 s -> not stuck, needs more iterations
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots



// 5 ants -> Final | Best: 221139 | Gap: 7.26% | Time: 367.443 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 5 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots



// 2000 iterations, 10 ants -> Iter 1473/2000 | Gap: 6.55% -> Iter 1567/2000 | Gap: 6.47% -> Iter 1640/2000 | Gap: 6.36% -> Iter 1678/2000 | Gap: 6.26%, accedentaly cancelled
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 2000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// 2500 iterations same as last -> Final | Best: 218547 | Gap: 6.00% | Time: 1028.315 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 2500 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots



After PTS and orOpt
---



// new optimizations -> Final | Best: 219883 | Gap: 6.65% | Time: 371.239 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --or-opt-enabled true \
  --or-opt-max-passes 10 \
  --pts-enabled true \
  --pts-stagnation-iters 250 \
  --pts-delta 0.2 \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// less PTS tolerance and more or-opt passes and pts-delta = 0.5 -> Final | Best: 218857 | Gap: 6.15% | Time: 464.944 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --or-opt-enabled true \
  --or-opt-max-passes 400 \
  --pts-enabled true \
  --pts-stagnation-iters 20 \
  --pts-delta 0.5 \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


// more agressive -> Iter 16 | 5.55% -> Iter 29/1000 | Best: 217579 | Avg: 259623.10 | Gap: 5.53%
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --or-opt-enabled true \
  --or-opt-max-passes 800 \
  --pts-enabled true \
  --pts-stagnation-iters 100 \
  --pts-delta 0.9 \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots




// Final | Best: 217842 | Gap: 5.66% | Time: 1484.151 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 40 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --or-opt-enabled true \
  --or-opt-max-passes 0 \
  --pts-enabled true \
  --pts-stagnation-iters 5 \
  --pts-delta 0.99 \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots



// Final | Best: 217579 | Gap: 5.53% | Time: 568.615 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 40 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
  --tau-min 0.00002 \
  --tau-max 0.05 \
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
  --or-opt-enabled true \
  --or-opt-max-passes 800 \
  --pts-enabled true \
  --pts-stagnation-iters 10 \
  --pts-delta 0.99 \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots


2-opt only after stagnation
---


Final | Best: 215109 | Gap: 4.34% | Time: 1595.036 s
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots \
\
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
\
  --tau-min 0.00002 \
  --tau-max 0.05 \
\
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
\
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
\
  --or-opt-enabled true \
  --or-opt-stagnation-iters 100 \
  --or-opt-every-iters 200








// ???
python3 run_experiments.py \
  --mode single \
  --binary temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --threads 0 \
  --verbose true \
  --results-dir results \
  --plots-dir plots \
\
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
\
  --tau-min 0.00002 \
  --tau-max 0.05 \
\
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
\
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
\
  --or-opt-enabled true \
  --or-opt-stagnation-iters 100 \
  --or-opt-every-iters 200 \
  --or-opt-max-passes 800 \
\
  --pts-enabled true \
  --pts-stagnation-iters 20 \
  --pts-delta 0.6
```






# Final One

```sh
temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --threads 0 \
  --verbose true \
  --results-dir results \
\
  --aco-ants 10 \
  --aco-alpha 3 \
  --aco-beta 6 \
  --aco-rho 0.90 \
  --aco-q 300 \
  --aco-iterations 1000 \
  --aco-neighbors 200 \
  --aco-seed 12345 \
\
  --tau-min 0.00002 \
  --tau-max 0.05 \
\
  --elitist-ant-enabled true \
  --elitist-ant-weight 1.0 \
\
  --opt2-enabled true \
  --opt2-max-passes 0 \
  --opt2-apply-mode best_iteration \
  --opt2-first-improvement true \
\
  --or-opt-enabled true \
  --or-opt-stagnation-iters 100 \
  --or-opt-every-iters 200
```




