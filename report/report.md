# Traveling Salesman Problem (TSP) Report: Ant Colony Optimization (ACO)

## Method and Parameter Description

An Ant Colony Optimization (ACO) algorithm was implemented to solve the Traveling Salesman Problem (TSP). The input data contains a list of cities `(id, x, y)`; the distance between cities is calculated as the Euclidean distance rounded to the nearest integer (`llround(sqrt(dx*dx + dy*dy))`), the length of a closed tour L is the sum of the lengths of the cycle edges, including the edge closing the tour at the starting city, and the deviation from the optimum is `gap = (L - L*) / L* * 100%`.

Each ant constructs a route sequentially: the next unvisited city is selected by roulette-wheel selection from a list of nearest neighbors with probability proportional to `tau^alpha * (1/d)^beta` (if the candidate list is empty, it is selected from all remaining cities). After the tours are completed, pheromone evaporation is performed with coefficient `rho` (the remaining coefficient is `1 - rho`), `Q / L` is added to the edges of the tours, and elitist reinforcement of the best tour is applied if enabled, as well as local search (2-opt and optionally Or-opt in the runs used, with 3-opt and PTS disabled).

# ACO + Local Search Algorithm Specification (Final Run Configuration)

## 1. Initialization and Data Preparation
* **TSP Input & Distance:** Read city coordinates $(x_i, y_i)$ from the `.tsp` file (`ei8246.tsp`), validate dimension/IDs, and sort cities by ID. Edge distance between cities $u$ and $v$ is rounded Euclidean distance:
  $$d(u, v) = \text{round}\left(\sqrt{(x_u - x_v)^2 + (y_u - y_v)^2}\right)$$
* **Candidate Lists:** For each city $u$, build a sorted list $\mathcal{C}(u)$ of the $K = 200$ nearest cities (`--aco_neighbors 200`).
* **Heuristic Information:** Precompute heuristic weight for each candidate $v \in \mathcal{C}(u)$ with $\beta = 6$:
  $$\eta(u, v) = \left(\frac{1}{\max(1, d(u, v))}\right)^{\beta}$$
* **Pheromone Initialization & Bounds:** Initialize pheromone values with default $\tau_0 = 1.0$, clamped to $[\tau_{\min,\text{eff}}, \tau_{\max}]$ where $\tau_{\min} = 0.00002$, $\tau_{\max} = 0.05$, and $\tau_{\min,\text{eff}} = \max(\tau_{\min}, 10^{-100})$:
  $$\text{clamp}(x) = \min\Big(\max(x, \tau_{\min,\text{eff}}), \tau_{\max}\Big)$$
* **Edge Attractiveness (Choice Info):** Before each iteration, for each candidate $v \in \mathcal{C}(u)$ with $\alpha = 3$ and $\beta = 6$:
  $$a(u, v) = \tau(u, v)^{\alpha} \cdot \eta(u, v)^{\beta}$$

## 2. Tour Construction (10 Ants, 950 Iterations)
* **Execution & Seeding:** Run `10` ants (`--aco_ants 10`) with `--threads 0` (baseline single-thread runtime when OpenMP is not enabled/used, or all available threads when compiled with OpenMP). Each ant $m$ on iteration $t$ uses a deterministic mixed seed derived from `aco_seed`, $t$, and $m$.
* **Starting City:** Each ant picks a uniformly random starting city and marks it visited.
* **Next-City Selection (Roulette Wheel):** Let $\mathcal{U}$ be the set of unvisited cities and $\mathcal{C}_{\text{unv}}(u) = \mathcal{C}(u) \cap \mathcal{U}$ be unvisited candidates of current city $u$:
  * **Primary Candidate Roulette:** If $\mathcal{C}_{\text{unv}}(u) \neq \emptyset$ and $w_{\max} = \max_{v \in \mathcal{C}_{\text{unv}}(u)} a(u, v) > 0$, each $v \in \mathcal{C}_{\text{unv}}(u)$ has relative weight $\tilde{w}(u, v) = a(u, v) / w_{\max}$ and selection probability:
    $$P(u \to v) = \frac{\tilde{w}(u, v)}{\sum_{z \in \mathcal{C}_{\text{unv}}(u)} \tilde{w}(u, z)}$$
  * **Fallback Log-Weight Roulette:** If $\mathcal{C}_{\text{unv}}(u) = \emptyset$ (select over $\mathcal{U}$) or $w_{\max} = 0$ (select over $\mathcal{C}_{\text{unv}}(u)$), compute log-weights for eligible cities $v$:
    $$\ell(u, v) = \alpha \ln \tau(u, v) - \beta \ln\big(\max(1, d(u, v))\big), \quad \ell_{\max} = \max_z \ell(u, z)$$
    $$P(u \to v) = \frac{\exp(\ell(u, v) - \ell_{\max})}{\sum_{z} \exp(\ell(u, z) - \ell_{\max})}$$



<div class="page"></div>


## 3. Local Search
* **2-opt (`--opt2_enabled true`, `--opt2_apply_mode best_iteration`, `--opt2_first_improvement true`, `--opt2_max_passes 0`):** Applied on every iteration to the best tour of the current iteration, using candidate lists and *don't-look bits* (skipping cities marked as non-improving and resetting flags around modified edges). For an edge $(i-1, i)$ and split index $j > i$, the 2-opt gain of reversing segment $[i..j]$ is:
  $$\Delta_{\text{2-opt}}(i, j) = \Big(d(t_{i-1}, t_i) + d(t_j, t_{(j+1) \bmod n})\Big) - \Big(d(t_{i-1}, t_j) + d(t_i, t_{(j+1) \bmod n})\Big)$$
  The first move with $\Delta_{\text{2-opt}}(i, j) > 0$ is accepted; passes repeat until no improving move exists.
* **Or-opt (`--or_opt_enabled true`, `--or_opt_every_iters 200`, `--or_opt_stagnation_iters 100`, `--or_opt_max_passes 0`):** Applied on iteration $t$ (1-based `iterationNumber`) to the iteration-best tour if `iterationNumber % 200 == 0` or `noImprovementIterations >= 100`. Relocates a contiguous block of length $L \in \{1, 2, 3\}$ from position `start` (with neighbors `left` and `right`, endpoints `first` and `last`) to be inserted between `predecessor` and `successor` in the remaining tour, using candidate edges and first-improvement acceptance (`--opt2_first_improvement true`). Move gain is:
  $$\Delta_{\text{Or-opt}} = \Big(d(\text{left}, \text{first}) + d(\text{last}, \text{right}) + d(\text{predecessor}, \text{successor})\Big) - \Big(d(\text{left}, \text{right}) + d(\text{predecessor}, \text{first}) + d(\text{last}, \text{successor})\Big)$$
  Accepted when $\Delta_{\text{Or-opt}} > 0$; passes repeat until no improving move is found.




## 4. Tour Evaluation, Pheromone Update, and Logging
* **Tour Length & Metrics:** For a tour $T = (c_0, c_1, \dots, c_{n-1})$ of $n$ cities:
  $$L(T) = \sum_{k=0}^{n-1} d(c_k, c_{(k+1) \bmod n})$$
  On each iteration with ant tours $T_1, \dots, T_M$ ($M = 10$):
  * Iteration best: $L_{\text{iter}} = \min_{m=1..M} L(T_m)$
  * Average tour length: $\bar{L} = \frac{1}{M} \sum_{m=1}^M L(T_m)$
  * Best-so-far tour length: $L_{\text{best}} = \min\big(L_{\text{best,prev}}, \min_{m=1..M} L(T_m)\big)$
  * Optimality gap (`--optimum 206171`, denoted $L_{\text{opt}}$):
    $$\text{Gap (\%)} = \frac{L_{\text{best}} - L_{\text{opt}}}{L_{\text{opt}}} \times 100\%$$
  * Stagnation counter: reset to $0$ if $L_{\text{best}} < L_{\text{best,prev}}$, otherwise incremented by $1$.
* **Pheromone Evaporation & Deposit (`--aco_rho 0.90`, `--aco_q 300`, `--elitist_ant_enabled true`, `--elitist_ant_weight 1.0`):**
  1. **Evaporation:** All pheromone values decay by $(1 - \rho) = 1 - 0.90 = 0.10$:
     $$\tau(u, v) \leftarrow \text{clamp}\big((1 - \rho)\,\tau(u, v)\big)$$
  2. **Ant Deposit:** Each ant $m$ deposits on every edge $e \in T_m$:
     $$\Delta \tau_m(e) = \frac{Q}{L(T_m)}, \quad Q = 300$$
  3. **Elitist Ant Deposit:** The best-so-far tour $T_{\text{best}}$ deposits additional pheromone on every edge $e \in T_{\text{best}}$:
     $$\Delta \tau_{\text{elitist}}(e) = w_e \cdot \frac{Q}{L(T_{\text{best}})}, \quad w_e = 1.0$$
  4. All updates are clamped to $[\tau_{\min,\text{eff}}, \tau_{\max}]$.
* **Output & Persistence:** When `--verbose true`, print iteration `Best`, `Avg`, and `Gap` each iteration; after `950` iterations, write the binary result file to `results/`.


<div class="page"></div>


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


<div class="page"></div>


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


<div class="page"></div>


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

<div class="page"></div>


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


<div class="page"></div>


## Appendix: Best Routes Found (Lists of Cities)

* **Ireland — ACO route:** ireland_aco_best_tour.txt
* **Ireland — ACO route (no local search):** ireland_aco_best_tour.txt

