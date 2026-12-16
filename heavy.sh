
temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --threads 0 \
  --verbose true \
  --results-dir results \
\
  --aco_ants 10 \
  --aco_alpha 3 \
  --aco_beta 6 \
  --aco_rho 0.90 \
  --aco_q 300 \
  --aco_iterations 950 \
  --aco_neighbors 200 \
  --aco_seed 12345 \
\
  --tau_min 0.00002 \
  --tau_max 0.05 \
\
  --elitist_ant_enabled true \
  --elitist_ant_weight 1.0 \
\
  --opt2_enabled true \
  --opt2_max_passes 0 \
  --opt2_apply_mode best_iteration \
  --opt2_first_improvement true \
\
  --or_opt_enabled true \
  --or_opt_stagnation_iters 100 \
  --or_opt_every_iters 200