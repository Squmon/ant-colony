#!/usr/bin/env python3
"""Run one complete ACO pipeline, bounded smoke tests, or the full benchmark suite."""

import argparse
import csv
import math
import os
import platform
import statistics
import subprocess
import sys
import time
from pathlib import Path

from plot_results import load_result


ROOT = Path(__file__).resolve().parent
QA_OPTIMUM = 9352
DEFAULT_LARGE_OPTIMUM = 206171


def parse_bool(value: str | bool) -> bool:
    if isinstance(value, bool):
        return value
    normalized = value.lower()
    if normalized in ("1", "true", "yes", "on"):
        return True
    if normalized in ("0", "false", "no", "off"):
        return False
    raise argparse.ArgumentTypeError(
        "expected one of: 1, 0, true, false, yes, no, on, off")


def cpu_description() -> str:
    model = ""
    try:
        with Path("/proc/cpuinfo").open(encoding="utf-8") as stream:
            for line in stream:
                if line.lower().startswith("model name"):
                    model = line.split(":", 1)[1].strip()
                    break
    except OSError:
        pass
    if not model:
        model = platform.processor() or platform.machine() or "unknown CPU"
    return f"{model} ({os.cpu_count() or 'unknown'} logical CPUs)"


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mode", choices=("single", "test", "full"), default="test")
    parser.add_argument("--binary", type=Path, default=Path("temp/aco"))
    parser.add_argument("--input", type=Path, help="TSP input for --mode single")
    parser.add_argument("--qa-input", type=Path, default=Path("data/light/qa194.tsp"))
    parser.add_argument("--large-input", type=Path, default=Path("data/heavy/ei8246.tsp"))
    parser.add_argument("--optimum", type=float, help="Known optimum for --mode single")
    parser.add_argument("--large-optimum", type=float, default=DEFAULT_LARGE_OPTIMUM)
    parser.add_argument("--results-dir", type=Path, default=Path("results/experiments"))
    parser.add_argument("--plots-dir", type=Path, default=Path("plots/experiments"))
    parser.add_argument("--aco-ants", "--aco_ants", type=int, default=20)
    parser.add_argument("--aco-alpha", "--aco_alpha", type=float, default=1.0)
    parser.add_argument("--aco-beta", "--aco_beta", type=float, default=3.0)
    parser.add_argument("--aco-rho", "--aco_rho", type=float, default=0.5)
    parser.add_argument("--aco-q", "--aco_q", type=float, default=100.0)
    parser.add_argument("--aco-iterations", "--aco_iterations", type=int, default=100)
    parser.add_argument("--aco-neighbors", "--aco_neighbors", type=int, default=20)
    parser.add_argument("--aco-seed", "--aco_seed", type=int, default=12345)
    parser.add_argument("--tau-min", "--tau_min", type=float)
    parser.add_argument("--tau-max", "--tau_max", type=float)
    parser.add_argument("--elitist-ant-enabled", "--elitist_ant_enabled",
                        nargs="?", const=True, default=False, type=parse_bool)
    parser.add_argument("--elitist-ant-weight", "--elitist_ant_weight",
                        type=float, default=1.0)
    parser.add_argument("--opt2-enabled", "--opt2_enabled",
                        nargs="?", const=True, default=False, type=parse_bool)
    parser.add_argument("--opt2-max-passes", "--opt2_max_passes", type=int, default=10)
    parser.add_argument("--opt2-apply-mode", "--opt2_apply_mode",
                        choices=("best_iteration", "best_sofar", "all_ants"),
                        default="best_iteration")
    parser.add_argument("--opt2-first-improvement", "--opt2_first_improvement",
                        nargs="?", const=True, default=False, type=parse_bool)
    parser.add_argument("--or-opt-enabled", "--or_opt_enabled",
                        nargs="?", const=True, default=False, type=parse_bool)
    parser.add_argument("--or-opt-max-passes", "--or_opt_max_passes", type=int, default=0)
    parser.add_argument("--or-opt-every-iters", "--or_opt_every_iters", type=int, default=0)
    parser.add_argument("--or-opt-stagnation-iters", "--or_opt_stagnation_iters",
                        type=int, default=0)
    parser.add_argument("--opt3-enabled", "--opt3_enabled",
                        nargs="?", const=True, default=False, type=parse_bool)
    parser.add_argument("--opt3-every-iters", "--opt3_every_iters", type=int, default=0)
    parser.add_argument("--opt3-max-passes", "--opt3_max_passes", type=int, default=0)
    parser.add_argument("--pts-enabled", "--pts_enabled",
                        nargs="?", const=True, default=False, type=parse_bool)
    parser.add_argument("--pts-stagnation-iters", "--pts_stagnation_iters",
                        type=int, default=100)
    parser.add_argument("--pts-delta", "--pts_delta", type=float, default=0.2)
    parser.add_argument("--threads", type=int, default=0,
                        help="OpenMP thread count (0 uses the runtime default)")
    parser.add_argument("--verbose", nargs="?", const=True, default=True, type=parse_bool,
                        help="Print one progress line per iteration (default: true)")
    parser.add_argument("--no-verbose", dest="verbose", action="store_false",
                        help="Disable per-iteration progress output")
    parser.add_argument("--large-ants", type=int, default=20)
    parser.add_argument("--large-iterations", type=int, default=100)
    parser.add_argument("--large-neighbors", type=int, default=20)
    return parser.parse_args()


def run_one(arguments: argparse.Namespace, *, label: str, input_path: Path,
            optimum: float | None, ants: int, iterations: int, neighbors: int, seed: int,
            opt2: bool, elitist: bool, opt2_max_passes: int,
            deadline: float | None = None,
            opt2_apply_mode: str = "best_iteration",
            opt2_first_improvement: bool = False,
            or_opt_enabled: bool = False, or_opt_max_passes: int = 0,
            or_opt_every_iters: int = 0, or_opt_stagnation_iters: int = 0,
            opt3_enabled: bool = False, opt3_every_iters: int = 0,
            opt3_max_passes: int = 0,
            pts_enabled: bool = False, pts_stagnation_iters: int = 100,
            pts_delta: float = 0.2,
            alpha: float = 1.0, beta: float = 3.0, rho: float = 0.5,
            q_value: float = 100.0, elitist_weight: float = 1.0,
            verbose: bool = True) -> dict:
    if not arguments.binary.is_file():
        raise FileNotFoundError(f"solver binary not found: {arguments.binary}")
    if not input_path.is_file():
        raise FileNotFoundError(f"TSP input not found: {input_path}")

    result_dir = arguments.results_dir / label
    result_dir.mkdir(parents=True, exist_ok=True)
    before = set(result_dir.glob("*.bin"))
    command = [
        str(arguments.binary.resolve()),
        "--input", str(input_path),
        "--aco_ants", str(ants),
        "--aco_alpha", str(alpha),
        "--aco_beta", str(beta),
        "--aco_rho", str(rho),
        "--aco_q", str(q_value),
        "--aco_iterations", str(iterations),
        "--aco_neighbors", str(neighbors),
        "--aco_seed", str(seed),
        "--elitist_ant_enabled", str(elitist).lower(),
        "--elitist_ant_weight", str(elitist_weight),
        "--opt2_enabled", str(opt2).lower(),
        "--opt2_max_passes", str(opt2_max_passes),
        "--opt2_apply_mode", opt2_apply_mode,
        "--opt2_first_improvement", str(opt2_first_improvement).lower(),
        "--or_opt_enabled", str(or_opt_enabled).lower(),
        "--or_opt_max_passes", str(or_opt_max_passes),
        "--or_opt_every_iters", str(or_opt_every_iters),
        "--or_opt_stagnation_iters", str(or_opt_stagnation_iters),
        "--opt3_enabled", str(opt3_enabled).lower(),
        "--opt3_every_iters", str(opt3_every_iters),
        "--opt3_max_passes", str(opt3_max_passes),
        "--pts_enabled", str(pts_enabled).lower(),
        "--pts_stagnation_iters", str(pts_stagnation_iters),
        "--pts_delta", str(pts_delta),
        "--threads", str(arguments.threads),
        "--verbose", str(verbose).lower(),
        "--results-dir", str(result_dir),
    ]
    if optimum is not None:
        command.extend(["--optimum", str(optimum)])
    if arguments.tau_min is not None:
        command.extend(["--tau_min", str(arguments.tau_min)])
    if arguments.tau_max is not None:
        command.extend(["--tau_max", str(arguments.tau_max)])
    timeout = None if deadline is None else max(0.1, deadline - time.monotonic())
    subprocess.run(command, cwd=ROOT, check=True, timeout=timeout)

    new_results = set(result_dir.glob("*.bin")) - before
    if len(new_results) != 1:
        raise RuntimeError(f"{label}: expected exactly one new result file, found {len(new_results)}")
    result_path = new_results.pop()

    plot_dir = arguments.plots_dir / label
    remaining = None if deadline is None else max(0.1, deadline - time.monotonic())
    subprocess.run(
        [
            sys.executable, str(ROOT / "plot_results.py"),
            "--input", str(result_path),
            "--output-dir", str(plot_dir),
        ],
        cwd=ROOT,
        check=True,
        timeout=remaining,
    )
    result = load_result(result_path)
    artifact_dir = plot_dir / result_path.name
    tour_path = artifact_dir / "best_tour.txt"
    tour_ids = [int(value) for value in tour_path.read_text(encoding="utf-8").split()]
    expected_ids = {city_id for city_id, _, _ in result["cities"]}
    if len(tour_ids) != result["node_count"] or set(tour_ids) != expected_ids:
        raise RuntimeError(f"{label}: exported tour is not a permutation of all city IDs")
    coordinates = {city_id: (x, y) for city_id, x, y in result["cities"]}
    measured_length = 0
    for index, city_id in enumerate(tour_ids):
        next_id = tour_ids[(index + 1) % len(tour_ids)]
        x1, y1 = coordinates[city_id]
        x2, y2 = coordinates[next_id]
        dx = x1 - x2
        dy = y1 - y2
        measured_length += math.floor(math.sqrt(dx * dx + dy * dy) + 0.5)
    if measured_length != result["best_length"]:
        raise RuntimeError(
            f"{label}: stored best length {result['best_length']} "
            f"does not match exported tour length {measured_length}"
        )
    for artifact in ("convergence.png", "best_tour.png", "iteration_metrics.csv",
                     "iteration_metrics.txt"):
        path = artifact_dir / artifact
        if not path.is_file() or path.stat().st_size == 0:
            raise RuntimeError(f"{label}: missing or empty artifact: {path}")

    if deadline is not None and time.monotonic() > deadline:
        raise TimeoutError("test mode exceeded its 30-second budget")
    return {
        "label": label,
        "dataset": input_path.stem,
        "seed": seed,
        "method": "ACO" + (" + 2-opt" if opt2 else "") +
                  (" + Or-opt" if or_opt_enabled else "") +
                  (" + 3-opt" if opt3_enabled else "") +
                  (" + PTS" if pts_enabled else ""),
        "best_length": result["best_length"],
        "gap_percent": (
            (result["best_length"] - optimum) / optimum * 100.0
            if optimum is not None else None
        ),
        "running_time_s": result["elapsed_ns"] / 1e9,
        "cpu_specs": cpu_description(),
        "result_file": str(result_path),
        "artifacts_dir": str(artifact_dir),
    }


def write_summaries(records: list[dict], output_dir: Path) -> None:
    output_dir.mkdir(parents=True, exist_ok=True)
    fields = ("label", "dataset", "method", "seed", "best_length", "gap_percent",
              "running_time_s", "cpu_specs", "result_file", "artifacts_dir")
    with (output_dir / "experiment_runs.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(records)

    groups: dict[tuple[str, str], list[dict]] = {}
    for record in records:
        groups.setdefault((record["dataset"], record["method"]), []).append(record)
    summary_fields = ("dataset", "method", "runs", "best_length", "average_length",
                      "average_gap_percent", "average_running_time_s", "cpu_specs")
    with (output_dir / "experiment_summary.csv").open(
            "w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=summary_fields)
        writer.writeheader()
        for (dataset, method), group in sorted(groups.items()):
            lengths = [record["best_length"] for record in group]
            gaps = [record["gap_percent"] for record in group
                    if record["gap_percent"] is not None]
            average_gap = statistics.mean(gaps) if gaps else None
            average_time = statistics.mean(record["running_time_s"] for record in group)
            writer.writerow({
                "dataset": dataset,
                "method": method,
                "runs": len(group),
                "best_length": f"{min(lengths):.10g}",
                "average_length": f"{statistics.mean(lengths):.10g}",
                "average_gap_percent": (
                    f"{average_gap:.10g}" if average_gap is not None else ""
                ),
                "average_running_time_s": f"{average_time:.10g}",
                "cpu_specs": group[0]["cpu_specs"],
            })


def run_test(arguments: argparse.Namespace) -> None:
    started = time.monotonic()
    deadline = started + 27.0
    records = []
    records.append(run_one(
        arguments, label="test/qa_base", input_path=arguments.qa_input,
        optimum=QA_OPTIMUM, ants=5, iterations=5, neighbors=20, seed=19401,
        opt2=False, elitist=False, opt2_max_passes=0, deadline=deadline))
    records.append(run_one(
        arguments, label="test/qa_features", input_path=arguments.qa_input,
        optimum=QA_OPTIMUM, ants=5, iterations=5, neighbors=20, seed=19402,
        opt2=True, elitist=True, opt2_max_passes=2, deadline=deadline,
        or_opt_enabled=True, or_opt_max_passes=1, pts_enabled=True,
        or_opt_every_iters=1, or_opt_stagnation_iters=1,
        opt3_enabled=True, opt3_every_iters=2, opt3_max_passes=1,
        pts_stagnation_iters=1, pts_delta=0.2))
    for mode, seed, first_improvement in (
            ("best_sofar", 19403, False), ("all_ants", 19404, True)):
        records.append(run_one(
            arguments, label=f"test/qa_{mode}", input_path=arguments.qa_input,
            optimum=QA_OPTIMUM, ants=5, iterations=5, neighbors=20, seed=seed,
            opt2=True, elitist=False, opt2_max_passes=2, deadline=deadline,
            opt2_apply_mode=mode, opt2_first_improvement=first_improvement))
    records.append(run_one(
        arguments, label="test/large_smoke", input_path=arguments.large_input,
        optimum=arguments.large_optimum, ants=5, iterations=2, neighbors=20, seed=824601,
        opt2=True, elitist=False, opt2_max_passes=1, deadline=deadline))
    print(f"Test mode passed: {len(records)} runs, {time.monotonic() - started:.2f} s")


def run_full(arguments: argparse.Namespace) -> None:
    records = []
    for opt2 in (False, True):
        for run_number in range(10):
            records.append(run_one(
                arguments,
                label=f"full/qa_{'opt2' if opt2 else 'base'}/run_{run_number + 1:02d}",
                input_path=arguments.qa_input,
                optimum=QA_OPTIMUM,
                ants=arguments.aco_ants,
                iterations=arguments.aco_iterations,
                neighbors=arguments.aco_neighbors,
                seed=19400 + run_number,
                opt2=opt2,
                elitist=False,
                opt2_max_passes=arguments.opt2_max_passes,
                opt2_apply_mode=arguments.opt2_apply_mode,
                opt2_first_improvement=arguments.opt2_first_improvement,
                or_opt_enabled=arguments.or_opt_enabled,
                or_opt_max_passes=arguments.or_opt_max_passes,
                or_opt_every_iters=arguments.or_opt_every_iters,
                or_opt_stagnation_iters=arguments.or_opt_stagnation_iters,
                opt3_enabled=arguments.opt3_enabled,
                opt3_every_iters=arguments.opt3_every_iters,
                opt3_max_passes=arguments.opt3_max_passes,
                pts_enabled=arguments.pts_enabled,
                pts_stagnation_iters=arguments.pts_stagnation_iters,
                pts_delta=arguments.pts_delta,
                alpha=arguments.aco_alpha,
                beta=arguments.aco_beta,
                rho=arguments.aco_rho,
                q_value=arguments.aco_q,
            ))
    records.append(run_one(
        arguments,
        label="full/large_ireland",
        input_path=arguments.large_input,
        optimum=arguments.large_optimum,
        ants=arguments.large_ants,
        iterations=arguments.large_iterations,
        neighbors=arguments.large_neighbors,
        seed=824601,
        opt2=True,
        elitist=False,
        opt2_max_passes=1,
        opt2_apply_mode=arguments.opt2_apply_mode,
        opt2_first_improvement=arguments.opt2_first_improvement,
        or_opt_enabled=arguments.or_opt_enabled,
        or_opt_max_passes=arguments.or_opt_max_passes,
        or_opt_every_iters=arguments.or_opt_every_iters,
        or_opt_stagnation_iters=arguments.or_opt_stagnation_iters,
        opt3_enabled=arguments.opt3_enabled,
        opt3_every_iters=arguments.opt3_every_iters,
        opt3_max_passes=arguments.opt3_max_passes,
        pts_enabled=arguments.pts_enabled,
        pts_stagnation_iters=arguments.pts_stagnation_iters,
        pts_delta=arguments.pts_delta,
        alpha=arguments.aco_alpha,
        beta=arguments.aco_beta,
        rho=arguments.aco_rho,
        q_value=arguments.aco_q,
    ))
    write_summaries(records, arguments.results_dir)
    print(f"Full experiment summaries: {arguments.results_dir / 'experiment_summary.csv'}")
    print("Simulated Annealing rows are not included because verified SA metrics were not supplied.")


def run_single(arguments: argparse.Namespace) -> None:
    if arguments.input is None:
        raise ValueError("--input is required when --mode single is selected")
    if arguments.aco_ants < 1 or arguments.aco_iterations < 1:
        raise ValueError("--aco-ants and --aco-iterations must be greater than zero")
    if arguments.aco_neighbors < 1:
        raise ValueError("--aco-neighbors must be greater than zero")
    if arguments.aco_alpha < 0 or arguments.aco_beta < 0:
        raise ValueError("--aco-alpha and --aco-beta must be non-negative")
    if not 0 <= arguments.aco_rho < 1 or arguments.aco_q <= 0:
        raise ValueError("--aco-rho must be in [0, 1) and --aco-q must be positive")
    if arguments.elitist_ant_weight < 0:
        raise ValueError("--elitist-ant-weight must be non-negative")
    if arguments.or_opt_max_passes < 0:
        raise ValueError("--or-opt-max-passes must be non-negative")
    if arguments.or_opt_every_iters < 0 or arguments.or_opt_stagnation_iters < 0:
        raise ValueError("--or-opt-every-iters and --or-opt-stagnation-iters must be non-negative")
    if arguments.opt3_max_passes < 0:
        raise ValueError("--opt3-max-passes must be non-negative")
    if arguments.opt3_every_iters < 0:
        raise ValueError("--opt3-every-iters must be non-negative")
    if arguments.pts_stagnation_iters < 1:
        raise ValueError("--pts-stagnation-iters must be greater than zero")
    if not 0 < arguments.pts_delta <= 1:
        raise ValueError("--pts-delta must be in (0, 1]")
    if arguments.optimum is not None and arguments.optimum <= 0:
        raise ValueError("--optimum must be greater than zero")

    record = run_one(
        arguments,
        label=f"single/{arguments.input.stem}",
        input_path=arguments.input,
        optimum=arguments.optimum,
        ants=arguments.aco_ants,
        iterations=arguments.aco_iterations,
        neighbors=arguments.aco_neighbors,
        seed=arguments.aco_seed,
        opt2=arguments.opt2_enabled,
        elitist=arguments.elitist_ant_enabled,
        opt2_max_passes=arguments.opt2_max_passes,
        opt2_apply_mode=arguments.opt2_apply_mode,
        opt2_first_improvement=arguments.opt2_first_improvement,
        or_opt_enabled=arguments.or_opt_enabled,
        or_opt_max_passes=arguments.or_opt_max_passes,
        or_opt_every_iters=arguments.or_opt_every_iters,
        or_opt_stagnation_iters=arguments.or_opt_stagnation_iters,
        opt3_enabled=arguments.opt3_enabled,
        opt3_every_iters=arguments.opt3_every_iters,
        opt3_max_passes=arguments.opt3_max_passes,
        pts_enabled=arguments.pts_enabled,
        pts_stagnation_iters=arguments.pts_stagnation_iters,
        pts_delta=arguments.pts_delta,
        alpha=arguments.aco_alpha,
        beta=arguments.aco_beta,
        rho=arguments.aco_rho,
        q_value=arguments.aco_q,
        elitist_weight=arguments.elitist_ant_weight,
        verbose=arguments.verbose,
    )
    write_summaries([record], arguments.results_dir)
    print(f"Result binary: {record['result_file']}")
    print(f"Metrics and plots: {record['artifacts_dir']}")
    print(f"Run summary: {arguments.results_dir / 'experiment_summary.csv'}")


def main() -> None:
    arguments = parse_arguments()
    if not 0 <= arguments.or_opt_max_passes <= 0xFFFFFFFF:
        raise ValueError("--or-opt-max-passes must fit an unsigned 32-bit integer")
    for name in ("or_opt_every_iters", "or_opt_stagnation_iters",
                 "opt3_every_iters", "opt3_max_passes"):
        if not 0 <= getattr(arguments, name) <= 0xFFFFFFFF:
            raise ValueError(f"--{name.replace('_', '-')} must fit an unsigned 32-bit integer")
    if not 1 <= arguments.pts_stagnation_iters <= 0xFFFFFFFF:
        raise ValueError("--pts-stagnation-iters must be a positive unsigned 32-bit integer")
    if not 0 < arguments.pts_delta <= 1:
        raise ValueError("--pts-delta must be in (0, 1]")
    for name in ("binary", "input", "qa_input", "large_input", "results_dir", "plots_dir"):
        path = getattr(arguments, name)
        if path is not None and not path.is_absolute():
            setattr(arguments, name, ROOT / path)
    if arguments.mode == "single":
        run_single(arguments)
    elif arguments.mode == "test":
        run_test(arguments)
    else:
        run_full(arguments)


if __name__ == "__main__":
    main()
