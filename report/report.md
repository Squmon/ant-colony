# Traveling Salesman Problem (TSP) Report: Ant Colony Optimization (ACO)

## Method and Parameter Description

An Ant Colony Optimization (ACO) algorithm was implemented to solve the Traveling Salesman Problem (TSP). The input data contains a list of cities `(id, x, y)`; the distance between cities is calculated as the Euclidean distance rounded to the nearest integer (`llround(sqrt(dx*dx + dy*dy))`), the length of a closed tour L is the sum of the lengths of the cycle edges, including the edge closing the tour at the starting city, and the deviation from the optimum is `gap = (L - L*) / L* * 100%`.

Each ant constructs a route sequentially: the next unvisited city is selected by roulette-wheel selection from a list of nearest neighbors with probability proportional to `tau^alpha * (1/d)^beta` (if the candidate list is empty, it is selected from all remaining cities). After the tours are completed, pheromone evaporation is performed with coefficient `rho` (the remaining coefficient is `1 - rho`), `Q / L` is added to the edges of the tours, and elitist reinforcement of the best tour is applied if enabled, as well as local search (2-opt and optionally Or-opt in the runs used, with 3-opt and PTS disabled).

### Run Parameters

| Parameter | Qatar (10 runs) | Ireland |
|---|---|---|
| Number of ants / iterations | 50 ants, 3000 iterations | 10 ants, 950 iterations |
| `alpha`, `beta` | 1, 3 | 3, 6 |
| `rho`, `Q` | 0.25, 100 | 0.90, 300 |
| Candidate list | 20 neighbors | 200 neighbors |
| Local search | 2-opt on the best ant of the iteration (up to 10 improvements, `best_improvement=false`) | 2-opt (`best_iteration`, `first_improvement=true`, no pass limit) + Or-opt (blocks of 1–3 cities, every 200 iterations or after 100 iterations of stagnation) |
| Elitism and `tau` bounds | Enabled (weight 1); lower bound `1e-100`, no upper bound | Enabled (weight 1.0); `tau_min = 0.00002`, `tau_max = 0.05` |
| Threads / environment | 6 logical CPU threads (Linux, OpenMP by default) | OpenMP by default (`threads=0`), solver runtime 1519.696 s |

## Results and Comparison with Simulated Annealing

### Problem 1: Qatar (`qa194.tsp`, 194 cities, `L* = 9352`, 10 runs)

| Method | Best `L` | Best gap | Average `L` (from the 10 best runs) | Average gap | Average run time |
|---|---:|---:|---:|---:|---:|
| ACO | 9726 | 3.9991% | 9794.70 | 4.7337% | 8.363 s |
| Simulated Annealing (Lab #3) | 9387 | 0.3743% | 9426.00 | 0.7913% | 57.987 s |

**Convergence of the best and average ACO routes for Qatar:**
![Convergence of the best and average ACO routes for Qatar](assets/qatar_aco_convergence.png)


|Best ACO tour for Qatar|Best SA tour for Qatar|
|---|---|
![Best ACO tour for Qatar](assets/qatar_aco_best_tour.png) | ![Best SA tour for Qatar](assets/qatar_sa_best_tour.png)



### Problem 2: Ireland (`ei8246.tsp`, 8246 cities, `L* = 206171`)

| Method | Length `L` | Gap | Time |
|---|---:|---:|---:|
| ACO | 215109 | 4.3352% | 1519.696 s |
| ACO (no local search) | 244551 | 18.62% | 986.784 s |
| Simulated Annealing | 212822 | 3.2260% | 811.891 s |

Parameters for ACO without local search:
```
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
```

### Charts and Route Visualization (Ireland)



| ACO | SA | ACO (no local search) |
|---|---|---|
![ACO](assets/ireland_aco_convergence.png) | ![SA](assets/sa_ireland/ei8246_TSP_solver_knn_2026-12-03_06-01-53_length_vs_temperature.png) | ![](assets/aco_no_opt/convergence.png)
![Ireland ACO result route](assets/ireland_aco_best_tour.png) | ![Best SA route for Ireland](assets/sa_ireland/ei8246_TSP_solver_knn_2026-12-03_06-01-53_best_tour.png) | ![](assets/aco_no_opt/best_tour.png)

## Conclusions

For the large problem (`ei8246.tsp`), expanding the candidate list, tuning the pheromone bound parameters, and enabling local improvements (2-opt and Or-opt) noticeably reduce the gap compared with the earlier ACO configurations. Increasing the number of ants did not always improve the result and sometimes even worsened it because a large number of ants creates noise. PTS (pheromone pairing) did not improve the result.


## Shortened Output (ACO Ireland)
```
1 236897 300582.8 14.90316291
2 231162 280330 12.12149138
3 228741 271890.2 10.94722342
4 228661 270744.4 10.90842068
5 228661 270038 10.90842068
6 228661 268894.2 10.90842068
7 227813 268060.7 10.49711162
8 227813 266850.4 10.49711162
9 227813 265784.1 10.49711162
10 227350 265543.1 10.27254076
11 227350 263822.5 10.27254076
12 227350 263205.4 10.27254076
13 227038 263180.6 10.12121006
14 227038 264824.8 10.12121006
15 227038 262757.3 10.12121006
16 227038 262508.7 10.12121006
...
937 216006 247187.4 4.770312023
938 216006 246049.6 4.770312023
939 215109 245612.8 4.335236284
940 215109 247304.8 4.335236284
941 215109 246823 4.335236284
942 215109 247584.3 4.335236284
943 215109 247158.3 4.335236284
944 215109 248213 4.335236284
945 215109 248929.7 4.335236284
946 215109 248082.7 4.335236284
947 215109 248978.3 4.335236284
948 215109 248024.9 4.335236284
949 215109 248033.2 4.335236284
950 215109 247773 4.335236284
```

## Appendix: Best Routes Found (Lists of Cities)

* **Ireland — ACO route:** ireland_aco_best_tour.txt
* **Ireland — ACO route (no local search):** ireland_aco_best_tour.txt

