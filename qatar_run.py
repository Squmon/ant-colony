#!/usr/bin/env python3
"""Run repeatable Qatar-only ACO trials and summarize their measured results."""

import argparse
import csv
import os
import platform
import statistics
import subprocess
import sys
from pathlib import Path

from result_binary import AcoResultReader


ROOT = Path(__file__).resolve().parent
INPUT = ROOT / "data" / "light" / "qa194.tsp"
OPTIMUM = 9352
ACO = ROOT / "temp" / "aco"
RESULTS = ROOT / "results" / "qatar"
RUNS_DIRECTORY = RESULTS / "aco"

ACO_PARAMETERS = {
    "aco_ants": 50,
    "aco_alpha": 1,
    "aco_beta": 3,
    "aco_rho": 0.25,
    "aco_q": 100,
    "aco_iterations": 3000,
    "aco_neighbors": 20,
    "tau_min": None,
    "tau_max": None,
    "elitist_ant_enabled": True,
    "elitist_ant_weight": 1,
    "opt2_enabled": True,
    "opt2_max_passes": 10,
    "opt2_apply_mode": "best_iteration",
    "opt2_first_improvement": False,
    "optimum": OPTIMUM,
    "threads": 0,
    "verbose": False,
}


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runs", type=int, default=10, help="number of Qatar runs")
    parser.add_argument(
        "--seed-start", type=int, default=12345, help="seed for the first run"
    )
    arguments = parser.parse_args()
    if arguments.runs < 1:
        parser.error("--runs must be positive")
    if arguments.seed_start < 0:
        parser.error("--seed-start must be non-negative")
    return arguments


def row_from_result(seed: int, result_path: Path) -> dict:
    reader = AcoResultReader(result_path)
    result = reader.load()
    if (
        result["input_path"] != str(INPUT)
        or result["node_count"] != 194
        or result["parameters"]["optimum"] != OPTIMUM
    ):
        raise ValueError(f"{result_path} is not a valid Qatar result with optimum {OPTIMUM}")
    parameters = result["parameters"]
    expected_parameters = {
        name: value
        for name, value in ACO_PARAMETERS.items()
        if name not in {"tau_min", "tau_max", "threads", "verbose"}
    }
    expected_parameters["aco_seed"] = seed
    for name, expected in expected_parameters.items():
        if parameters.get(name) != expected:
            raise ValueError(f"{result_path} has unexpected {name}: {parameters.get(name)!r}")

    best_length = result["best_length"]
    return {
        "seed": seed,
        "best_length": best_length,
        "gap_percent": (best_length - OPTIMUM) / OPTIMUM * 100.0,
        "elapsed_seconds": result["elapsed_ns"] / 1e9,
        "result": str(result_path.relative_to(ROOT)),
        "nodes": result["node_count"],
    }


def run_one(seed: int) -> dict:
    run_directory = RUNS_DIRECTORY / f"seed_{seed}"
    existing_results = sorted(run_directory.glob("*.bin"))
    if existing_results:
        if len(existing_results) != 1:
            raise RuntimeError(
                f"Expected at most one ACO result for seed {seed}, found {len(existing_results)}"
            )
        return row_from_result(seed, existing_results[0])
    run_directory.mkdir(parents=True, exist_ok=True)

    command = [
        str(ACO),
        "--input",
        str(INPUT),
        "--results-dir",
        str(run_directory),
        "--aco_ants",
        str(ACO_PARAMETERS["aco_ants"]),
        "--aco_alpha",
        str(ACO_PARAMETERS["aco_alpha"]),
        "--aco_beta",
        str(ACO_PARAMETERS["aco_beta"]),
        "--aco_rho",
        str(ACO_PARAMETERS["aco_rho"]),
        "--aco_q",
        str(ACO_PARAMETERS["aco_q"]),
        "--aco_iterations",
        str(ACO_PARAMETERS["aco_iterations"]),
        "--aco_neighbors",
        str(ACO_PARAMETERS["aco_neighbors"]),
        "--aco_seed",
        str(seed),
        "--elitist_ant_enabled",
        "true",
        "--elitist_ant_weight",
        "1",
        "--opt2_enabled",
        "true",
        "--opt2_max_passes",
        "10",
        "--opt2_apply_mode",
        "best_iteration",
        "--opt2_first_improvement",
        "false",
        "--optimum",
        str(OPTIMUM),
        "--threads",
        "0",
        "--verbose",
        "false",
    ]
    completed = subprocess.run(
        command,
        cwd=ROOT,
        check=True,
        capture_output=True,
        text=True,
    )
    (run_directory / "run.log").write_text(
        "$ " + " ".join(command) + "\n" + completed.stdout + completed.stderr,
        encoding="utf-8",
    )

    result_files = sorted(run_directory.glob("*.bin"))
    if len(result_files) != 1:
        raise RuntimeError(
            f"Expected exactly one ACO binary for seed {seed}, found {len(result_files)}"
        )
    return row_from_result(seed, result_files[0])


def write_summary(rows: list[dict]) -> None:
    RESULTS.mkdir(parents=True, exist_ok=True)
    csv_path = RESULTS / "aco_runs.csv"
    with csv_path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)

    lengths = [row["best_length"] for row in rows]
    gaps = [row["gap_percent"] for row in rows]
    times = [row["elapsed_seconds"] for row in rows]
    summary_path = RESULTS / "aco_summary.md"
    with summary_path.open("w", encoding="utf-8") as stream:
        stream.write("# ACO runs on Qatar (qa194)\n\n")
        stream.write(f"- Runs: {len(rows)}\n- Cities: 194\n- Known optimum: {OPTIMUM}\n")
        stream.write(
            "- Per-run gap: "
            "`(best_length - 9352) / 9352 * 100%`\n"
            "- Runtime: solver-reported elapsed time, including candidate-list "
            "construction and solving.\n\n"
        )
        stream.write("| Measure | Best of runs | Mean of runs |\n")
        stream.write("|---|---:|---:|\n")
        stream.write(
            f"| Best tour length | {min(lengths):.0f} | {statistics.mean(lengths):.2f} |\n"
        )
        stream.write(
            f"| Gap (%) | {min(gaps):.4f} | {statistics.mean(gaps):.4f} |\n"
        )
        stream.write(
            f"| Runtime (s) | {min(times):.3f} | {statistics.mean(times):.3f} |\n\n"
        )
        stream.write("## Run-by-run results\n\n")
        stream.write("| Seed | Best length | Gap (%) | Runtime (s) | Binary result |\n")
        stream.write("|---:|---:|---:|---:|---|\n")
        for row in rows:
            stream.write(
                f"| {row['seed']} | {row['best_length']:.0f} | "
                f"{row['gap_percent']:.4f} | {row['elapsed_seconds']:.3f} | "
                f"`{row['result']}` |\n"
            )
        stream.write("\n## Parameters\n\n")
        stream.write("```text\n")
        for name, value in ACO_PARAMETERS.items():
            stream.write(f"{name} = {value}\n")
        stream.write(
            f"seeds = {rows[0]['seed']} ... {rows[-1]['seed']} "
            "(one distinct seed per run)\n"
        )
        stream.write("```\n\n")
        stream.write(
            f"Host: `{platform.node()}`; platform: `{platform.platform()}`; "
            f"processor: `{platform.processor() or 'not reported'}`; "
            f"logical CPUs: `{os.cpu_count() or 'not reported'}`.\n"
        )
    print(f"ACO run table: {summary_path}")
    print(f"ACO raw metrics: {csv_path}")


def main() -> None:
    arguments = parse_arguments()
    if not INPUT.is_file():
        raise FileNotFoundError(f"Qatar input does not exist: {INPUT}")
    if not ACO.is_file() or not os.access(ACO, os.X_OK):
        raise FileNotFoundError(
            f"Expected the existing executable at {ACO}; this script does not build it"
        )

    RUNS_DIRECTORY.mkdir(parents=True, exist_ok=True)
    rows = []
    for offset in range(arguments.runs):
        seed = arguments.seed_start + offset
        print(f"Running Qatar ACO trial {offset + 1}/{arguments.runs} (seed {seed})")
        rows.append(run_one(seed))
    write_summary(rows)


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        print(error.stdout or "", file=sys.stdout, end="")
        print(error.stderr or "", file=sys.stderr, end="")
        raise