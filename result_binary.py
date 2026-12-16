#!/usr/bin/env python3
"""Read ACOTSP01 result binaries and expose metrics and reproduction parameters."""

import math
import struct
from pathlib import Path


MAGIC = b"ACOTSP01"
CURRENT_VERSION = 3
SUPPORTED_VERSIONS = (2, CURRENT_VERSION)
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


class AcoResultReader(BinaryReader):
    """Binary reader for ACO result files with typed result/parameter APIs."""

    def __init__(self, path: Path):
        super().__init__(path)
        self.result = None

    def get_metrics(self) -> dict:
        if self.result is None:
            self.result = self.load()
        return {
            "node_count": self.result["node_count"],
            "elapsed_ns": self.result["elapsed_ns"],
            "history": self.result["history"],
            "best_tour": self.result["best_tour"],
            "best_length": self.result["best_length"],
        }

    def get_parameters(self, include_defaults: bool = False) -> dict:
        if self.result is None:
            self.result = self.load()

        parameters = dict(self.result["parameters"])
        if include_defaults:
            return parameters

        defaults = {
            "aco_ants": 20,
            "aco_iterations": 100,
            "aco_neighbors": 20,
            "aco_seed": 12345,
            "aco_alpha": 1.0,
            "aco_beta": 3.0,
            "aco_rho": 0.5,
            "aco_q": 100.0,
            "elitist_ant_enabled": False,
            "elitist_ant_weight": 1.0,
            "opt2_enabled": False,
            "opt2_max_passes": 10,
            "opt2_apply_mode": "best_iteration",
            "opt2_first_improvement": False,
            "or_opt_enabled": False,
            "or_opt_max_passes": 0,
            "or_opt_every_iters": 0,
            "or_opt_stagnation_iters": 0,
            "opt3_enabled": False,
            "opt3_every_iters": 0,
            "opt3_max_passes": 0,
            "pts_enabled": False,
            "pts_stagnation_iters": 100,
            "pts_delta": 0.2,
        }
        return {
            name: value
            for name, value in parameters.items()
            if name not in defaults or parameters[name] != defaults[name]
        }

    def get_reproduction_string(self, include_defaults: bool = False) -> str:
        if self.result is None:
            self.result = self.load()
        if not self.result["reproduction_complete"]:
            raise ValueError(
                f"{self.path}: format v{self.result['version']} does not contain "
                "all optimization parameters; use a format v3 result"
            )

        parameters = self.get_parameters(include_defaults=include_defaults)
        arguments = []
        for name, value in parameters.items():
            if name == "has_optimum":
                continue
            if name == "optimum":
                if parameters.get("has_optimum"):
                    arguments.extend(["--optimum", self._format_number(value)])
                continue

            cli_name = "--" + name
            if isinstance(value, bool):
                arguments.extend([cli_name, "true" if value else "false"])
            elif isinstance(value, float):
                arguments.extend([cli_name, self._format_number(value)])
            else:
                arguments.extend([cli_name, str(value)])
        return " ".join(arguments)

    def load(self) -> dict:
        try:
            if self.read_exact(8) != MAGIC:
                raise ValueError(f"{self.path}: unsupported result file signature")
            (version,) = self.unpack("I")
            if version not in SUPPORTED_VERSIONS:
                raise ValueError(f"{self.path}: unsupported result format version {version}")

            node_count, ants, iterations, neighbors = self.unpack("IIII")
            seed = self.unpack("Q")[0]
            alpha, beta, rho, q_value = self.unpack("dddd")
            elitist_ant_enabled = self.unpack("I")[0]
            elitist_ant_weight = self.unpack("d")[0]
            opt2_enabled, opt2_max_passes, opt2_apply_mode, opt2_first_improvement = (
                self.unpack("IIII")
            )
            has_optimum = self.unpack("I")[0]
            optimum = self.unpack("d")[0]
            elapsed_ns = self.unpack("Q")[0]

            if version >= CURRENT_VERSION:
                or_opt_enabled, or_opt_max_passes, or_opt_every_iters, or_opt_stagnation_iters = (
                    self.unpack("IIII")
                )
                opt3_enabled, opt3_every_iters, opt3_max_passes = self.unpack("III")
                pts_enabled, pts_stagnation_iters = self.unpack("II")
                pts_delta = self.unpack("d")[0]
                has_tau_min = self.unpack("I")[0]
                tau_min = self.unpack("d")[0]
                has_tau_max = self.unpack("I")[0]
                tau_max = self.unpack("d")[0]
                reproduction_complete = True
            else:
                or_opt_enabled = or_opt_max_passes = or_opt_every_iters = 0
                or_opt_stagnation_iters = opt3_enabled = opt3_every_iters = opt3_max_passes = 0
                pts_enabled = 0
                pts_stagnation_iters = 100
                pts_delta = 0.2
                has_tau_min = 0
                tau_min = 0.0
                has_tau_max = 0
                tau_max = 0.0
                reproduction_complete = False

            input_path = self.read_string()
            distance_metric = self.read_string()

            if node_count < 3 or ants == 0 or iterations == 0:
                raise ValueError(f"{self.path}: invalid dimensions or run configuration")
            if neighbors < 1 or neighbors >= node_count:
                raise ValueError(f"{self.path}: invalid nearest-neighbor count")
            if any(flag not in (0, 1) for flag in (
                elitist_ant_enabled, opt2_enabled, opt2_first_improvement, has_optimum,
                or_opt_enabled, opt3_enabled, pts_enabled, has_tau_min, has_tau_max,
            )):
                raise ValueError(f"{self.path}: invalid feature or optimum flag")
            if opt2_apply_mode not in OPT2_APPLY_MODES:
                raise ValueError(f"{self.path}: invalid 2-opt apply mode")
            if not all(math.isfinite(value) for value in (
                alpha, beta, rho, q_value, elitist_ant_weight, optimum,
                pts_delta, tau_min, tau_max,
            )):
                raise ValueError(f"{self.path}: non-finite run configuration")
            if alpha < 0 or beta < 0 or not 0 <= rho < 1 or q_value <= 0:
                raise ValueError(f"{self.path}: invalid run configuration")
            if elitist_ant_weight < 0:
                raise ValueError(f"{self.path}: invalid elitist-ant weight")
            if has_optimum and optimum <= 0:
                raise ValueError(f"{self.path}: invalid optimum value")
            if distance_metric != "EUC_2D_ROUNDED":
                raise ValueError(f"{self.path}: unsupported distance metric {distance_metric!r}")

            cities = []
            city_ids = set()
            for _ in range(node_count):
                city_id, x, y = self.unpack("idd")
                if city_id in city_ids or not math.isfinite(x) or not math.isfinite(y):
                    raise ValueError(f"{self.path}: invalid city coordinate record")
                city_ids.add(city_id)
                cities.append((city_id, x, y))

            history = []
            for _ in range(iterations):
                iteration_best, best_so_far, average_length, gap_percent = self.unpack("dddd")
                if not all(math.isfinite(value) and value > 0
                           for value in (iteration_best, best_so_far, average_length)):
                    raise ValueError(f"{self.path}: non-finite iteration metric")
                if has_optimum and not math.isfinite(gap_percent):
                    raise ValueError(f"{self.path}: missing gap despite an optimum being configured")
                history.append({
                    "iteration_best": iteration_best,
                    "best_so_far": best_so_far,
                    "average_length": average_length,
                    "gap_percent": gap_percent,
                })

            tour_count = self.unpack("I")[0]
            if tour_count != node_count:
                raise ValueError(f"{self.path}: best tour does not contain every city")
            best_tour = struct.unpack(
                f"<{tour_count}i", self.read_exact(tour_count * 4)
            )
            if len(set(best_tour)) != node_count or set(best_tour) != city_ids:
                raise ValueError(f"{self.path}: best tour is not a permutation of input city IDs")
            best_length = self.unpack("d")[0]
            if not math.isfinite(best_length) or best_length <= 0 or elapsed_ns == 0:
                raise ValueError(f"{self.path}: invalid final length or elapsed time")
            if self.stream.read(1):
                raise ValueError(f"{self.path}: unexpected trailing bytes")

            parameters = {
                "aco_ants": ants,
                "aco_iterations": iterations,
                "aco_neighbors": neighbors,
                "aco_seed": seed,
                "aco_alpha": alpha,
                "aco_beta": beta,
                "aco_rho": rho,
                "aco_q": q_value,
                "elitist_ant_enabled": bool(elitist_ant_enabled),
                "elitist_ant_weight": elitist_ant_weight,
                "opt2_enabled": bool(opt2_enabled),
                "opt2_max_passes": opt2_max_passes,
                "opt2_apply_mode": OPT2_APPLY_MODES[opt2_apply_mode],
                "opt2_first_improvement": bool(opt2_first_improvement),
                "or_opt_enabled": bool(or_opt_enabled),
                "or_opt_max_passes": or_opt_max_passes,
                "or_opt_every_iters": or_opt_every_iters,
                "or_opt_stagnation_iters": or_opt_stagnation_iters,
                "opt3_enabled": bool(opt3_enabled),
                "opt3_every_iters": opt3_every_iters,
                "opt3_max_passes": opt3_max_passes,
                "pts_enabled": bool(pts_enabled),
                "pts_stagnation_iters": pts_stagnation_iters,
                "pts_delta": pts_delta,
                "has_optimum": bool(has_optimum),
                "optimum": optimum,
            }
            if has_tau_min:
                parameters["tau_min"] = tau_min
            if has_tau_max:
                parameters["tau_max"] = tau_max

            return {
                "version": version,
                "reproduction_complete": reproduction_complete,
                "node_count": node_count,
                "parameters": parameters,
                "elapsed_ns": elapsed_ns,
                "input_path": input_path,
                "distance_metric": distance_metric,
                "cities": cities,
                "history": history,
                "best_tour": best_tour,
                "best_length": best_length,
            }
        finally:
            self.close()

    @staticmethod
    def _format_number(value: float) -> str:
        if value.is_integer():
            return str(int(value))
        return format(value, ".15g")
