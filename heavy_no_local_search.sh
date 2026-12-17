
temp/aco \
  --input data/heavy/ei8246.tsp \
  --optimum 206171 \
  --threads 4 \
  --verbose true \
  --results-dir results/no_local_search \
\
  --aco_ants 40 \
  --aco_alpha 2 \
  --aco_beta 4 \
  --aco_rho 0.90 \
  --aco_q 300 \
  --aco_iterations 2000 \
  --aco_neighbors 100 \
  --aco_seed 12345 \
\
  --tau_min 0.00002 \
  --tau_max 0.05 \
\
  --elitist_ant_enabled true \
  --elitist_ant_weight 0.2