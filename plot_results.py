#!/usr/bin/env python3
"""Convert an ACO result binary to assignment data files and plots."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from result_binary import AcoResultReader


def load_result(path: Path) -> dict:
    reader = AcoResultReader(path)
    result = reader.load()
    parameters = result["parameters"]
    result.update({
        "node_count": result["node_count"],
        "ants": parameters["aco_ants"],
        "iterations_count": parameters["aco_iterations"],
        "neighbors": parameters["aco_neighbors"],
        "seed": parameters["aco_seed"],
        "alpha": parameters["aco_alpha"],
        "beta": parameters["aco_beta"],
        "rho": parameters["aco_rho"],
        "q": parameters["aco_q"],
        "elitist_ant_enabled": parameters["elitist_ant_enabled"],
        "elitist_ant_weight": parameters["elitist_ant_weight"],
        "opt2_enabled": parameters["opt2_enabled"],
        "opt2_max_passes": parameters["opt2_max_passes"],
        "opt2_apply_mode": parameters["opt2_apply_mode"],
        "opt2_first_improvement": parameters["opt2_first_improvement"],
        "has_optimum": parameters["has_optimum"],
        "optimum": parameters["optimum"],
    })
    return result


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
    parser.add_argument("--print-metrics", action="store_true",
                        help="Print the metrics exposed by AcoResultReader")
    parser.add_argument("--print-parameters", action="store_true",
                        help="Print copyable C++ solver CLI parameters")
    parser.add_argument("--include-defaults", action="store_true",
                        help="Include parameters whose values match solver defaults")
    return parser.parse_args()


def main() -> None:
    arguments = parse_arguments()
    result = load_result(arguments.input)
    if arguments.print_metrics or arguments.print_parameters:
        reader = AcoResultReader(arguments.input)
        reader.result = result
        if arguments.print_metrics:
            print(reader.get_metrics())
        if arguments.print_parameters:
            print(reader.get_reproduction_string(
                include_defaults=arguments.include_defaults
            ))
    output_dir = arguments.output_dir / arguments.input.name
    output_dir.mkdir(parents=True, exist_ok=True)
    write_data_files(result, output_dir)
    write_plots(result, output_dir)


if __name__ == "__main__":
    main()
