#!/usr/bin/env python3
"""Convert an ACO result binary to assignment data files and plots."""

import argparse
import csv
import math
import struct
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


MAGIC = b"ACOTSP01"
VERSION = 2
OPT2_APPLY_MODES = {
    0: "best_iteration",
    1: "best_sofar",
    2: "all_ants",
}


class BinaryReader:
    def __init__(self, path: Path):
        self.path = path
        self.stream = path.open("rb")

    def read_exact(self, size: int) -> bytes:
        data = self.stream.read(size)
        if len(data) != size:
            raise ValueError(f"{self.path}: truncated result file")
        return data

    def unpack(self, fmt: str):
        return struct.unpack("<" + fmt, self.read_exact(struct.calcsize("<" + fmt)))

    def read_string(self) -> str:
        (size,) = self.unpack("I")
        try:
            return self.read_exact(size).decode("utf-8")
        except UnicodeDecodeError as error:
            raise ValueError(f"{self.path}: invalid UTF-8 string in result file") from error

    def close(self) -> None:
        self.stream.close()


def load_result(path: Path) -> dict:
    reader = BinaryReader(path)
    try:
        if reader.read_exact(8) != MAGIC:
            raise ValueError(f"{path}: unsupported result file signature")
        (version,) = reader.unpack("I")
        if version != VERSION:
            raise ValueError(f"{path}: unsupported result format version {version}")

        node_count, ants, iterations, neighbors = reader.unpack("IIII")
        (seed,) = reader.unpack("Q")
        alpha, beta, rho, q_value = reader.unpack("dddd")
        (elitist_ant_enabled,) = reader.unpack("I")
        (elitist_ant_weight,) = reader.unpack("d")
        opt2_enabled, opt2_max_passes, opt2_apply_mode, opt2_first_improvement = (
            reader.unpack("IIII")
        )
        (has_optimum,) = reader.unpack("I")
        (optimum,) = reader.unpack("d")
        (elapsed_ns,) = reader.unpack("Q")
        input_path = reader.read_string()
        distance_metric = reader.read_string()

        if node_count < 3 or ants == 0 or iterations == 0:
            raise ValueError(f"{path}: invalid dimensions or run configuration")
        if neighbors < 1 or neighbors >= node_count:
            raise ValueError(f"{path}: invalid nearest-neighbor count")
        if any(flag not in (0, 1) for flag in (
            elitist_ant_enabled, opt2_enabled, opt2_first_improvement, has_optimum
        )):
            raise ValueError(f"{path}: invalid feature or optimum flag")
        if opt2_apply_mode not in OPT2_APPLY_MODES:
            raise ValueError(f"{path}: invalid 2-opt apply mode")
        if not all(math.isfinite(value) for value in (
            alpha, beta, rho, q_value, elitist_ant_weight, optimum
        )):
            raise ValueError(f"{path}: non-finite run configuration")
        if alpha < 0 or beta < 0 or not 0 <= rho < 1 or q_value <= 0:
            raise ValueError(f"{path}: invalid run configuration")
        if elitist_ant_weight < 0:
            raise ValueError(f"{path}: invalid elitist-ant weight")
        if has_optimum and optimum <= 0:
            raise ValueError(f"{path}: invalid optimum value")
        if distance_metric != "EUC_2D_ROUNDED":
            raise ValueError(f"{path}: unsupported distance metric {distance_metric!r}")

        cities = []
        city_ids = set()
        for _ in range(node_count):
            city_id, x, y = reader.unpack("idd")
            if city_id in city_ids or not math.isfinite(x) or not math.isfinite(y):
                raise ValueError(f"{path}: invalid city coordinate record")
            city_ids.add(city_id)
            cities.append((city_id, x, y))

        history = []
        for _ in range(iterations):
            iteration_best, best_so_far, average_length, gap_percent = reader.unpack("dddd")
            if not all(math.isfinite(value) and value > 0
                       for value in (iteration_best, best_so_far, average_length)):
                raise ValueError(f"{path}: non-finite iteration metric")
            if has_optimum and not math.isfinite(gap_percent):
                raise ValueError(f"{path}: missing gap despite an optimum being configured")
            history.append(
                {
                    "iteration_best": iteration_best,
                    "best_so_far": best_so_far,
                    "average_length": average_length,
                    "gap_percent": gap_percent,
                }
            )

        (tour_count,) = reader.unpack("I")
        if tour_count != node_count:
            raise ValueError(f"{path}: best tour does not contain every city")
        best_tour = struct.unpack(f"<{tour_count}i", reader.read_exact(tour_count * 4))
        if len(set(best_tour)) != node_count or set(best_tour) != city_ids:
            raise ValueError(f"{path}: best tour is not a permutation of the input city numbers")
        (best_length,) = reader.unpack("d")
        if not math.isfinite(best_length) or best_length <= 0 or elapsed_ns == 0:
            raise ValueError(f"{path}: invalid final length or elapsed time")
        if reader.stream.read(1):
            raise ValueError(f"{path}: unexpected trailing bytes")

        return {
            "node_count": node_count,
            "ants": ants,
            "iterations_count": iterations,
            "neighbors": neighbors,
            "seed": seed,
            "alpha": alpha,
            "beta": beta,
            "rho": rho,
            "q": q_value,
            "elitist_ant_enabled": bool(elitist_ant_enabled),
            "elitist_ant_weight": elitist_ant_weight,
            "opt2_enabled": bool(opt2_enabled),
            "opt2_max_passes": opt2_max_passes,
            "opt2_apply_mode": OPT2_APPLY_MODES[opt2_apply_mode],
            "opt2_first_improvement": bool(opt2_first_improvement),
            "has_optimum": bool(has_optimum),
            "optimum": optimum,
            "elapsed_ns": elapsed_ns,
            "input_path": input_path,
            "cities": cities,
            "history": history,
            "best_tour": best_tour,
            "best_length": best_length,
        }
    finally:
        reader.close()


def write_data_files(result: dict, output_dir: Path) -> None:
    csv_path = output_dir / "iteration_metrics.csv"
    with csv_path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(["iteration", "best_length", "average_length", "gap_percent"])
        for index, row in enumerate(result["history"], start=1):
            gap = f"{row['gap_percent']:.10g}" if result["has_optimum"] else ""
            writer.writerow(
                [index, f"{row['best_so_far']:.10g}", f"{row['average_length']:.10g}", gap]
            )

    text_path = output_dir / "iteration_metrics.txt"
    with text_path.open("w", encoding="utf-8") as stream:
        for index, row in enumerate(result["history"], start=1):
            gap = f"{row['gap_percent']:.10g}" if result["has_optimum"] else "NA"
            stream.write(
                f"{index} {row['best_so_far']:.10g} "
                f"{row['average_length']:.10g} {gap}\n"
            )

    tour_path = output_dir / "best_tour.txt"
    with tour_path.open("w", encoding="utf-8") as stream:
        stream.write(" ".join(str(city_id) for city_id in result["best_tour"]) + "\n")


def write_plots(result: dict, output_dir: Path) -> None:
    iterations = list(range(1, len(result["history"]) + 1))
    best_lengths = [row["best_so_far"] for row in result["history"]]
    average_lengths = [row["average_length"] for row in result["history"]]

    figure, axis = plt.subplots(figsize=(9, 5))
    axis.plot(iterations, best_lengths, label="Best-so-far length")
    axis.plot(iterations, average_lengths, label="Average ant length")
    if result["has_optimum"]:
        axis.axhline(result["optimum"], color="black", linestyle="--",
                     linewidth=1.0, label=f"Optimum ({result['optimum']:.0f})")
    axis.set_xlabel("Iteration")
    axis.set_ylabel("Tour length")
    if result["has_optimum"]:
        best_gap = (result["best_length"] - result["optimum"]) / result["optimum"] * 100.0
        title = (
            f"{Path(result['input_path']).name} | Best: {result['best_length']:.0f} "
            f"| Gap: {best_gap:.2f}%"
        )
    else:
        title = f"{Path(result['input_path']).name} | Best: {result['best_length']:.0f} | Gap: N/A"
    axis.set_title(title)
    axis.grid(True, alpha=0.3)
    axis.legend()
    figure.tight_layout()
    figure.savefig(output_dir / "convergence.png", dpi=160)
    plt.close(figure)

    city_coordinates = {city_id: (x, y) for city_id, x, y in result["cities"]}
    route = [*result["best_tour"], result["best_tour"][0]]
    route_x = [city_coordinates[city_id][0] for city_id in route]
    route_y = [city_coordinates[city_id][1] for city_id in route]

    figure, axis = plt.subplots(figsize=(8, 8))
    axis.plot(route_x, route_y, "-", linewidth=0.8, alpha=0.8)
    axis.scatter(route_x[:-1], route_y[:-1], s=12, zorder=2)
    first_x, first_y = route_x[0], route_y[0]
    axis.scatter([first_x], [first_y], marker="*", s=90, zorder=3)
    axis.set_xlabel("X coordinate")
    axis.set_ylabel("Y coordinate")
    axis.set_title(f"{Path(result['input_path']).name} - best tour")
    axis.set_aspect("equal", adjustable="datalim")
    axis.grid(True, alpha=0.2)
    figure.tight_layout()
    figure.savefig(output_dir / "best_tour.png", dpi=160)
    plt.close(figure)


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", required=True, type=Path, help="ACO .bin result file")
    parser.add_argument("--output-dir", type=Path, default=Path("plots"))
    return parser.parse_args()


def main() -> None:
    arguments = parse_arguments()
    result = load_result(arguments.input)
    output_dir = arguments.output_dir / arguments.input.name
    output_dir.mkdir(parents=True, exist_ok=True)
    write_data_files(result, output_dir)
    write_plots(result, output_dir)


if __name__ == "__main__":
    main()
