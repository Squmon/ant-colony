#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <exception>
#include <queue>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

struct City {
    std::int32_t id;
    double x;
    double y;
};

struct Candidate {
    std::size_t city;
    std::uint64_t distance;
};

enum class Opt2ApplyMode : std::uint32_t {
    BestIteration = 0,
    BestSoFar = 1,
    AllAnts = 2,
};

struct Config {
    std::string inputPath;
    std::filesystem::path resultsDirectory = "results";
    std::uint32_t acoAnts = 20;
    std::uint32_t acoIterations = 100;
    std::uint32_t acoNeighbors = 20;
    std::uint32_t threads = 0;
    std::uint64_t acoSeed = 12345;
    double acoAlpha = 1.0;
    double acoBeta = 3.0;
    double acoRho = 0.5;
    double acoQ = 100.0;
    bool elitistAntEnabled = false;
    double elitistAntWeight = 1.0;
    bool opt2Enabled = false;
    std::uint32_t opt2MaxPasses = 10;
    Opt2ApplyMode opt2ApplyMode = Opt2ApplyMode::BestIteration;
    bool opt2FirstImprovement = false;
    bool orOptEnabled = false;
    std::uint32_t orOptMaxPasses = 0;
    std::uint32_t orOptEveryIters = 0;
    std::uint32_t orOptStagnationIters = 0;
    bool opt3Enabled = false;
    std::uint32_t opt3EveryIters = 0;
    std::uint32_t opt3MaxPasses = 0;
    bool ptsEnabled = false;
    std::uint32_t ptsStagnationIters = 100;
    double ptsDelta = 0.2;
    bool hasOptimum = false;
    double optimum = 0.0;
    bool verbose = true;
    bool hasTauMin = false;
    double tauMin = 0.0;
    bool hasTauMax = false;
    double tauMax = 0.0;
};

struct Tour {
    std::vector<std::size_t> cities;
    double length = 0.0;
};

struct IterationMetrics {
    double iterationBest;
    double bestSoFar;
    double averageLength;
    double gapPercent;
};

struct RunResult {
    std::vector<IterationMetrics> history;
    std::vector<std::size_t> bestTour;
    double bestLength = std::numeric_limits<double>::infinity();
    std::uint64_t elapsedNanoseconds = 0;
};

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::uint64_t parseUnsigned(const std::string& text, const std::string& name) {
    if (text.empty() || text.front() == '-') {
        throw std::invalid_argument(name + " must be a non-negative integer");
    }
    std::size_t parsed = 0;
    const auto value = std::stoull(text, &parsed);
    if (parsed != text.size()) {
        throw std::invalid_argument("invalid integer for " + name + ": " + text);
    }
    return value;
}

double parseDouble(const std::string& text, const std::string& name) {
    std::size_t parsed = 0;
    const double value = std::stod(text, &parsed);
    if (parsed != text.size() || !std::isfinite(value)) {
        throw std::invalid_argument("invalid finite number for " + name + ": " + text);
    }
    return value;
}

class ArgumentReader {
public:
    static Config parse(int argc, char** argv) {
        Config config;
        std::unordered_set<std::string> seen;
        for (int i = 1; i < argc; ++i) {
            const std::string option = argv[i];
            if (option == "--help" || option == "-h") {
                printUsage();
                std::exit(0);
            }
            if (option.rfind("--", 0) != 0) {
                throw std::invalid_argument("expected an option, got: " + option);
            }
            if (i + 1 >= argc) {
                throw std::invalid_argument("missing value for " + option);
            }
            if (!seen.insert(option).second) {
                throw std::invalid_argument("option specified more than once: " + option);
            }
            const std::string value = argv[++i];
            if (option == "--input") {
                config.inputPath = value;
            } else if (option == "--results-dir") {
                config.resultsDirectory = value;
            } else if (option == "--aco_ants") {
                config.acoAnts = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--aco_iterations") {
                config.acoIterations = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--aco_neighbors") {
                config.acoNeighbors = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--threads") {
                config.threads = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--aco_seed") {
                config.acoSeed = parseUnsigned(value, option);
            } else if (option == "--aco_alpha") {
                config.acoAlpha = parseDouble(value, option);
            } else if (option == "--aco_beta") {
                config.acoBeta = parseDouble(value, option);
            } else if (option == "--aco_rho") {
                config.acoRho = parseDouble(value, option);
            } else if (option == "--aco_q") {
                config.acoQ = parseDouble(value, option);
            } else if (option == "--elitist_ant_enabled") {
                config.elitistAntEnabled = parseBool(value, option);
            } else if (option == "--elitist_ant_weight") {
                config.elitistAntWeight = parseDouble(value, option);
            } else if (option == "--opt2_enabled") {
                config.opt2Enabled = parseBool(value, option);
            } else if (option == "--opt2_max_passes") {
                config.opt2MaxPasses = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--opt2_apply_mode") {
                config.opt2ApplyMode = parseOpt2ApplyMode(value);
            } else if (option == "--opt2_first_improvement") {
                config.opt2FirstImprovement = parseBool(value, option);
            } else if (option == "--or_opt_enabled") {
                config.orOptEnabled = parseBool(value, option);
            } else if (option == "--or_opt_max_passes") {
                config.orOptMaxPasses = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--or_opt_every_iters") {
                config.orOptEveryIters = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--or_opt_stagnation_iters") {
                config.orOptStagnationIters = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--opt3_enabled") {
                config.opt3Enabled = parseBool(value, option);
            } else if (option == "--opt3_every_iters") {
                config.opt3EveryIters = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--opt3_max_passes") {
                config.opt3MaxPasses = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--pts_enabled") {
                config.ptsEnabled = parseBool(value, option);
            } else if (option == "--pts_stagnation_iters") {
                config.ptsStagnationIters = checkedUint32(parseUnsigned(value, option), option);
            } else if (option == "--pts_delta") {
                config.ptsDelta = parseDouble(value, option);
            } else if (option == "--optimum") {
                config.hasOptimum = true;
                config.optimum = parseDouble(value, option);
            } else if (option == "--verbose") {
                config.verbose = parseBool(value, option);
            } else if (option == "--tau_min") {
                config.hasTauMin = true;
                config.tauMin = parseDouble(value, option);
            } else if (option == "--tau_max") {
                config.hasTauMax = true;
                config.tauMax = parseDouble(value, option);
            } else {
                throw std::invalid_argument("unknown option: " + option);
            }
        }

        if (seen.find("--input") == seen.end()) {
            throw std::invalid_argument("required option missing: --input");
        }
        if (config.orOptEveryIters > 0 || config.orOptStagnationIters > 0) {
            config.orOptEnabled = true;
        }
        if (config.opt3EveryIters > 0) {
            config.opt3Enabled = true;
        }
        validate(config);
        return config;
    }

    static void printUsage() {
        std::cout
            << "Usage: aco --input FILE\n"
            << "           [--aco_ants N] [--aco_iterations N] [--aco_neighbors N]\n"
            << "           [--aco_alpha X] [--aco_beta X] [--aco_rho X] [--aco_q X] [--aco_seed N]\n"
            << "           [--elitist_ant_enabled 0|1 --elitist_ant_weight X]\n"
            << "           [--opt2_enabled 0|1 --opt2_max_passes N]\n"
            << "           [--opt2_apply_mode best_iteration|best_sofar|all_ants]\n"
            << "           [--opt2_first_improvement 0|1] [--optimum X]\n"
            << "           [--or_opt_enabled 0|1 --or_opt_max_passes N]\n"
            << "           [--or_opt_every_iters N --or_opt_stagnation_iters N]\n"
            << "           [--opt3_enabled 0|1 --opt3_every_iters M --opt3_max_passes N]\n"
            << "           [--pts_enabled 0|1 --pts_stagnation_iters N --pts_delta X]\n"
            << "           [--threads N] [--verbose 0|1] [--tau_min X] [--tau_max X]\n"
            << "           [--results-dir DIR]\n";
    }

private:
    static std::uint32_t checkedUint32(std::uint64_t value, const std::string& name) {
        if (value > std::numeric_limits<std::uint32_t>::max()) {
            throw std::invalid_argument(name + " exceeds the supported range");
        }
        return static_cast<std::uint32_t>(value);
    }

    static bool parseBool(const std::string& value, const std::string& name) {
        if (value == "1" || value == "true") {
            return true;
        }
        if (value == "0" || value == "false") {
            return false;
        }
        throw std::invalid_argument(name + " must be 0, 1, true, or false");
    }

    static Opt2ApplyMode parseOpt2ApplyMode(const std::string& value) {
        if (value == "best_iteration") {
            return Opt2ApplyMode::BestIteration;
        }
        if (value == "best_sofar") {
            return Opt2ApplyMode::BestSoFar;
        }
        if (value == "all_ants") {
            return Opt2ApplyMode::AllAnts;
        }
        throw std::invalid_argument(
            "--opt2_apply_mode must be best_iteration, best_sofar, or all_ants");
    }

    static void validate(const Config& config) {
        if (config.inputPath.empty()) {
            throw std::invalid_argument("--input cannot be empty");
        }
        if (config.acoAnts == 0 || config.acoIterations == 0) {
            throw std::invalid_argument(
                "--aco_ants and --aco_iterations must be greater than zero");
        }
        if (config.acoAlpha < 0.0 || config.acoBeta < 0.0) {
            throw std::invalid_argument("--aco_alpha and --aco_beta must be non-negative");
        }
        if (config.acoRho < 0.0 || config.acoRho >= 1.0) {
            throw std::invalid_argument("--aco_rho must be in [0, 1)");
        }
        if (config.acoQ <= 0.0) {
            throw std::invalid_argument("--aco_q must be greater than zero");
        }
        if (config.elitistAntWeight < 0.0) {
            throw std::invalid_argument("--elitist_ant_weight must be non-negative");
        }
        if (config.hasOptimum && config.optimum <= 0.0) {
            throw std::invalid_argument("--optimum must be greater than zero");
        }
        if (config.ptsStagnationIters == 0) {
            throw std::invalid_argument("--pts_stagnation_iters must be greater than zero");
        }
        if (config.ptsDelta <= 0.0 || config.ptsDelta > 1.0) {
            throw std::invalid_argument("--pts_delta must be in (0, 1]");
        }
        if (config.hasTauMin && config.tauMin < 0.0) {
            throw std::invalid_argument("--tau_min must be non-negative");
        }
        if (config.hasTauMax && config.tauMax <= 0.0) {
            throw std::invalid_argument("--tau_max must be greater than zero");
        }
        if (config.hasTauMin && config.hasTauMax && config.tauMin > config.tauMax) {
            throw std::invalid_argument("--tau_min must not exceed --tau_max");
        }
        const double lowerPheromoneBound =
            config.hasTauMin ? std::max(config.tauMin, 1e-100) : 1e-100;
        if (config.hasTauMax && lowerPheromoneBound > config.tauMax) {
            throw std::invalid_argument(
                "--tau_max must be at least the effective minimum pheromone (1e-100)");
        }
#ifndef _OPENMP
        if (config.threads > 1) {
            throw std::invalid_argument(
                "--threads greater than 1 requires compiling with OpenMP (-fopenmp)");
        }
#endif
    }
};

class TspReader {
public:
    static std::vector<City> read(const std::string& path) {
        std::ifstream input(path);
        if (!input) {
            throw std::runtime_error("cannot open TSP input: " + path);
        }

        std::vector<City> cities;
        bool inCoordinateSection = false;
        std::uint64_t declaredDimension = 0;
        bool hasDeclaredDimension = false;
        std::string line;
        std::size_t lineNumber = 0;

        while (std::getline(input, line)) {
            ++lineNumber;
            const std::string record = trim(line);
            if (record.empty()) {
                continue;
            }
            if (record == "EOF") {
                break;
            }
            if (record == "NODE_COORD_SECTION") {
                inCoordinateSection = true;
                continue;
            }

            if (!inCoordinateSection) {
                const auto dimensionPosition = record.find("DIMENSION");
                if (dimensionPosition != std::string::npos) {
                    const auto separator = record.find(':', dimensionPosition);
                    if (separator != std::string::npos) {
                        const std::string value = trim(record.substr(separator + 1));
                        declaredDimension = parseUnsigned(value, "DIMENSION");
                        hasDeclaredDimension = true;
                        continue;
                    }
                }

                std::istringstream numericRecord(record);
                std::int64_t id = 0;
                double x = 0.0;
                double y = 0.0;
                std::string extra;
                if (numericRecord >> id >> x >> y && !(numericRecord >> extra)) {
                    cities.push_back(makeCity(id, x, y, lineNumber));
                }
                continue;
            }

            std::istringstream coordinateRecord(record);
            std::int64_t id = 0;
            double x = 0.0;
            double y = 0.0;
            std::string extra;
            if (!(coordinateRecord >> id >> x >> y) || (coordinateRecord >> extra)) {
                throw std::runtime_error("invalid coordinate record at line " +
                                         std::to_string(lineNumber));
            }
            cities.push_back(makeCity(id, x, y, lineNumber));
        }

        if (cities.empty()) {
            throw std::runtime_error("no coordinate records found in TSP input: " + path);
        }
        if (hasDeclaredDimension && declaredDimension != cities.size()) {
            throw std::runtime_error("DIMENSION does not match the number of coordinate records");
        }

        std::sort(cities.begin(), cities.end(), [](const City& left, const City& right) {
            return left.id < right.id;
        });
        for (std::size_t i = 1; i < cities.size(); ++i) {
            if (cities[i - 1].id == cities[i].id) {
                throw std::runtime_error("duplicate city number: " + std::to_string(cities[i].id));
            }
        }
        if (cities.size() < 3) {
            throw std::runtime_error("TSP input must contain at least three cities");
        }
        if (cities.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw std::runtime_error("TSP input contains too many cities");
        }
        return cities;
    }

    static std::uint64_t distance(const City& left, const City& right) {
        const double dx = left.x - right.x;
        const double dy = left.y - right.y;
        const double euclidean = std::sqrt(dx * dx + dy * dy);
        if (!std::isfinite(euclidean) ||
            euclidean >= static_cast<double>(std::numeric_limits<long long>::max()) - 0.5) {
            throw std::runtime_error("coordinate distance is outside the supported range");
        }
        return static_cast<std::uint64_t>(std::llround(euclidean));
    }

private:
    static City makeCity(std::int64_t id, double x, double y, std::size_t lineNumber) {
        if (id <= 0 || id > std::numeric_limits<std::int32_t>::max() ||
            !std::isfinite(x) || !std::isfinite(y)) {
            throw std::runtime_error("invalid city number or coordinates at line " +
                                     std::to_string(lineNumber));
        }
        return {static_cast<std::int32_t>(id), x, y};
    }
};

class TourImprovementStep {
public:
    virtual ~TourImprovementStep() = default;
    virtual void improveTours(std::vector<Tour>& tours) const = 0;
    virtual void improveBestTour(std::vector<std::size_t>& tour, double& length) const = 0;
};

class TwoOptImprovement final : public TourImprovementStep {
public:
    TwoOptImprovement(const Config& config, const std::vector<City>& cities,
                      const std::vector<std::vector<Candidate>>& candidates)
        : config_(config), cities_(cities), candidates_(candidates) {}

    void improveTours(std::vector<Tour>& tours) const override {
        if (config_.opt2ApplyMode == Opt2ApplyMode::AllAnts) {
            for (auto& tour : tours) {
                improve(tour.cities, tour.length);
            }
        } else if (config_.opt2ApplyMode == Opt2ApplyMode::BestIteration) {
            const auto best = std::min_element(
                tours.begin(), tours.end(),
                [](const Tour& left, const Tour& right) { return left.length < right.length; });
            if (best != tours.end()) {
                improve(best->cities, best->length);
            }
        }
    }

    void improveBestTour(std::vector<std::size_t>& tour, double& length) const override {
        if (config_.opt2ApplyMode == Opt2ApplyMode::BestSoFar && !tour.empty()) {
            improve(tour, length);
        }
    }

private:
    void improve(std::vector<std::size_t>& tour, double& tourLength) const {
        std::vector<std::size_t> position(tour.size());
        for (std::size_t i = 0; i < tour.size(); ++i) {
            position[tour[i]] = i;
        }
        std::vector<std::size_t> candidateJ;
        candidateJ.reserve(candidates_.front().size() * 2);
        std::vector<std::uint8_t> dontLook(tour.size(), 0);

        std::uint32_t pass = 0;
        while (config_.opt2MaxPasses == 0 || pass < config_.opt2MaxPasses) {
            ++pass;
            bool foundMove = false;
            std::size_t selectedI = 0;
            std::size_t selectedJ = 0;
            __uint128_t bestGain = 0;

            for (std::size_t i = 1; i + 1 < tour.size(); ++i) {
                const auto city = tour[i - 1];
                if (dontLook[city] != 0) {
                    continue;
                }
                bool improvedAtI = false;
                candidateJ.clear();
                for (const auto& neighbor : candidates_[city]) {
                    const auto j = position[neighbor.city];
                    if (i < j && j < tour.size()) {
                        candidateJ.push_back(j);
                    }
                }
                for (const auto& neighbor : candidates_[tour[i]]) {
                    const auto nextPosition = position[neighbor.city];
                    const auto j = nextPosition == 0 ? tour.size() - 1 : nextPosition - 1;
                    if (i < j && j < tour.size()) {
                        candidateJ.push_back(j);
                    }
                }
                std::sort(candidateJ.begin(), candidateJ.end());
                candidateJ.erase(std::unique(candidateJ.begin(), candidateJ.end()),
                                 candidateJ.end());

                for (const auto j : candidateJ) {
                    const auto oldFirst =
                        TspReader::distance(cities_[tour[i - 1]], cities_[tour[i]]);
                    const auto oldSecond = TspReader::distance(
                        cities_[tour[j]], cities_[tour[(j + 1) % tour.size()]]);
                    const auto newFirst =
                        TspReader::distance(cities_[tour[i - 1]], cities_[tour[j]]);
                    const auto newSecond = TspReader::distance(
                        cities_[tour[i]], cities_[tour[(j + 1) % tour.size()]]);
                    const __uint128_t oldCost =
                        static_cast<__uint128_t>(oldFirst) + oldSecond;
                    const __uint128_t newCost =
                        static_cast<__uint128_t>(newFirst) + newSecond;
                    if (oldCost <= newCost) {
                        continue;
                    }

                    improvedAtI = true;
                    const __uint128_t gain = oldCost - newCost;
                    if (config_.opt2FirstImprovement) {
                        selectedI = i;
                        selectedJ = j;
                        bestGain = gain;
                        foundMove = true;
                        break;
                    }
                    if (!foundMove || gain > bestGain) {
                        selectedI = i;
                        selectedJ = j;
                        bestGain = gain;
                        foundMove = true;
                    }
                }
                dontLook[city] = improvedAtI ? 0 : 1;
                if (foundMove && config_.opt2FirstImprovement) {
                    break;
                }
            }

            if (!foundMove) {
                break;
            }
            std::reverse(tour.begin() + static_cast<std::ptrdiff_t>(selectedI),
                         tour.begin() + static_cast<std::ptrdiff_t>(selectedJ + 1));
            for (std::size_t i = selectedI; i <= selectedJ; ++i) {
                position[tour[i]] = i;
            }
            dontLook[tour[selectedI - 1]] = 0;
            dontLook[tour[selectedI]] = 0;
            dontLook[tour[selectedJ]] = 0;
            dontLook[tour[(selectedJ + 1) % tour.size()]] = 0;
            tourLength -= static_cast<double>(bestGain);
            if (!std::isfinite(tourLength) || tourLength <= 0.0) {
                throw std::runtime_error("tour length must be finite and greater than zero");
            }
        }
    }

    const Config& config_;
    const std::vector<City>& cities_;
    const std::vector<std::vector<Candidate>>& candidates_;
};

class OrOptImprovement final : public TourImprovementStep {
public:
    OrOptImprovement(const Config& config, const std::vector<City>& cities,
                     const std::vector<std::vector<Candidate>>& candidates)
        : config_(config), cities_(cities), candidates_(candidates) {}

    void improveTours(std::vector<Tour>& tours) const override {
        if (config_.opt2ApplyMode == Opt2ApplyMode::AllAnts) {
            for (auto& tour : tours) {
                improve(tour.cities, tour.length);
            }
        } else if (config_.opt2ApplyMode == Opt2ApplyMode::BestIteration) {
            const auto best = std::min_element(
                tours.begin(), tours.end(),
                [](const Tour& left, const Tour& right) { return left.length < right.length; });
            if (best != tours.end()) {
                improve(best->cities, best->length);
            }
        }
    }

    void improveBestTour(std::vector<std::size_t>& tour, double& length) const override {
        if (config_.opt2ApplyMode == Opt2ApplyMode::BestSoFar && !tour.empty()) {
            improve(tour, length);
        }
    }

private:
    void improve(std::vector<std::size_t>& tour, double& tourLength) const {
        const auto cityCount = tour.size();
        if (cityCount < 4) {
            return;
        }

        std::vector<std::size_t> position(cityCount);
        __uint128_t exactLength = 0;
        for (std::size_t i = 0; i < cityCount; ++i) {
            position[tour[i]] = i;
            exactLength += TspReader::distance(cities_[tour[i]], cities_[tour[(i + 1) % cityCount]]);
        }
        std::vector<std::size_t> candidateEdges;
        candidateEdges.reserve(candidates_.front().size() * 2);

        std::uint32_t pass = 0;
        while (config_.orOptMaxPasses == 0 || pass < config_.orOptMaxPasses) {
            ++pass;
            bool foundMove = false;
            std::size_t selectedStart = 0;
            std::size_t selectedLength = 0;
            std::size_t selectedPredecessor = 0;
            __uint128_t bestGain = 0;

            for (std::size_t blockLength = 1; blockLength <= 3 && blockLength < cityCount;
                 ++blockLength) {
                for (std::size_t start = 0; start < cityCount; ++start) {
                    const auto first = tour[start];
                    const auto last = tour[(start + blockLength - 1) % cityCount];
                    const auto left = tour[(start + cityCount - 1) % cityCount];
                    const auto right = tour[(start + blockLength) % cityCount];
                    const auto reducedStart = (start + blockLength) % cityCount;
                    const auto reducedSize = cityCount - blockLength;
                    candidateEdges.clear();

                    const auto isRemoved = [&](std::size_t city) {
                        const auto offset =
                            (position[city] + cityCount - start) % cityCount;
                        return offset < blockLength;
                    };
                    const auto reducedPosition = [&](std::size_t city) {
                        return (position[city] + cityCount - reducedStart) % cityCount;
                    };

                    for (const auto& neighbor : candidates_[first]) {
                        if (!isRemoved(neighbor.city)) {
                            candidateEdges.push_back(reducedPosition(neighbor.city));
                        }
                    }
                    for (const auto& neighbor : candidates_[last]) {
                        if (!isRemoved(neighbor.city)) {
                            const auto target = reducedPosition(neighbor.city);
                            candidateEdges.push_back((target + reducedSize - 1) % reducedSize);
                        }
                    }
                    std::sort(candidateEdges.begin(), candidateEdges.end());
                    candidateEdges.erase(
                        std::unique(candidateEdges.begin(), candidateEdges.end()),
                        candidateEdges.end());

                    for (const auto edgePosition : candidateEdges) {
                        const auto predecessor =
                            tour[(reducedStart + edgePosition) % cityCount];
                        const auto successor =
                            tour[(reducedStart + (edgePosition + 1) % reducedSize) %
                                 cityCount];
                        if (predecessor == left && successor == right) {
                            continue;
                        }

                        const __uint128_t oldCost =
                            static_cast<__uint128_t>(
                                TspReader::distance(cities_[left], cities_[first])) +
                            TspReader::distance(cities_[last], cities_[right]) +
                            TspReader::distance(cities_[predecessor], cities_[successor]);
                        const __uint128_t newCost =
                            static_cast<__uint128_t>(
                                TspReader::distance(cities_[left], cities_[right])) +
                            TspReader::distance(cities_[predecessor], cities_[first]) +
                            TspReader::distance(cities_[last], cities_[successor]);
                        if (oldCost <= newCost) {
                            continue;
                        }

                        const __uint128_t gain = oldCost - newCost;
                        if (config_.opt2FirstImprovement) {
                            selectedStart = start;
                            selectedLength = blockLength;
                            selectedPredecessor = predecessor;
                            bestGain = gain;
                            foundMove = true;
                            break;
                        }
                        if (!foundMove || gain > bestGain) {
                            selectedStart = start;
                            selectedLength = blockLength;
                            selectedPredecessor = predecessor;
                            bestGain = gain;
                            foundMove = true;
                        }
                    }
                    if (foundMove && config_.opt2FirstImprovement) {
                        break;
                    }
                }
                if (foundMove && config_.opt2FirstImprovement) {
                    break;
                }
            }

            if (!foundMove) {
                break;
            }
            const auto reducedStart = (selectedStart + selectedLength) % cityCount;
            std::vector<std::size_t> reordered;
            reordered.reserve(cityCount);
            for (std::size_t offset = 0; offset < cityCount - selectedLength; ++offset) {
                const auto city = tour[(reducedStart + offset) % cityCount];
                reordered.push_back(city);
                if (city == selectedPredecessor) {
                    for (std::size_t blockOffset = 0; blockOffset < selectedLength; ++blockOffset) {
                        reordered.push_back(
                            tour[(selectedStart + blockOffset) % cityCount]);
                    }
                }
            }
            if (reordered.size() != cityCount || bestGain >= exactLength) {
                throw std::logic_error("invalid Or-opt move");
            }
            tour.swap(reordered);
            exactLength -= bestGain;
            tourLength = static_cast<double>(exactLength);
            if (!std::isfinite(tourLength) || tourLength <= 0.0) {
                throw std::runtime_error("tour length must be finite and greater than zero");
            }
            for (std::size_t i = 0; i < cityCount; ++i) {
                position[tour[i]] = i;
            }
        }
    }

    const Config& config_;
    const std::vector<City>& cities_;
    const std::vector<std::vector<Candidate>>& candidates_;
};

class ThreeOptImprovement final : public TourImprovementStep {
public:
    ThreeOptImprovement(const Config& config, const std::vector<City>& cities,
                        const std::vector<std::vector<Candidate>>& candidates)
        : config_(config), cities_(cities), candidates_(candidates) {}

    void improveTours(std::vector<Tour>& tours) const override {
        if (config_.opt2ApplyMode == Opt2ApplyMode::AllAnts) {
            for (auto& tour : tours) {
                improve(tour.cities, tour.length);
            }
        } else if (config_.opt2ApplyMode == Opt2ApplyMode::BestIteration) {
            const auto best = std::min_element(
                tours.begin(), tours.end(),
                [](const Tour& left, const Tour& right) { return left.length < right.length; });
            if (best != tours.end()) {
                improve(best->cities, best->length);
            }
        }
    }

    void improveBestTour(std::vector<std::size_t>& tour, double& length) const override {
        if (config_.opt2ApplyMode == Opt2ApplyMode::BestSoFar && !tour.empty()) {
            improve(tour, length);
        }
    }

private:
    enum class Segment : std::uint8_t {
        A,
        B,
        C,
        D,
    };

    void improve(std::vector<std::size_t>& tour, double& tourLength) const {
        const auto cityCount = tour.size();
        if (cityCount < 6) {
            return;
        }
        std::vector<std::size_t> position(cityCount);
        for (std::size_t i = 0; i < cityCount; ++i) {
            position[tour[i]] = i;
        }
        __uint128_t exactLength = 0;
        for (std::size_t i = 0; i < cityCount; ++i) {
            exactLength += TspReader::distance(
                cities_[tour[i]], cities_[tour[(i + 1) % cityCount]]);
        }

        std::vector<std::size_t> candidateJ;
        std::vector<std::size_t> candidateK;
        std::uint32_t pass = 0;
        while (config_.opt3MaxPasses == 0 || pass < config_.opt3MaxPasses) {
            ++pass;
            bool foundMove = false;
            std::size_t selectedI = 0;
            std::size_t selectedJ = 0;
            std::size_t selectedK = 0;
            std::uint8_t selectedPattern = 0;
            __uint128_t bestGain = 0;

            for (std::size_t i = 1; i + 4 < cityCount; ++i) {
                candidateJ.clear();
                for (const auto& neighbor : candidates_[tour[i - 1]]) {
                    const auto j = position[neighbor.city];
                    if (i < j && j + 2 < cityCount) {
                        candidateJ.push_back(j);
                    }
                }
                for (const auto& neighbor : candidates_[tour[i]]) {
                    const auto j = position[neighbor.city];
                    if (i < j && j + 2 < cityCount) {
                        candidateJ.push_back(j);
                    }
                }
                std::sort(candidateJ.begin(), candidateJ.end());
                candidateJ.erase(std::unique(candidateJ.begin(), candidateJ.end()),
                                 candidateJ.end());

                for (const auto j : candidateJ) {
                    candidateK.clear();
                    for (const auto& neighbor : candidates_[tour[j - 1]]) {
                        const auto k = position[neighbor.city];
                        if (j < k && k + 1 < cityCount) {
                            candidateK.push_back(k);
                        }
                    }
                    for (const auto& neighbor : candidates_[tour[j]]) {
                        const auto k = position[neighbor.city];
                        if (j < k && k + 1 < cityCount) {
                            candidateK.push_back(k);
                        }
                    }
                    std::sort(candidateK.begin(), candidateK.end());
                    candidateK.erase(std::unique(candidateK.begin(), candidateK.end()),
                                     candidateK.end());

                    for (const auto k : candidateK) {
                        const __uint128_t oldCross = cutCost(tour, i, j, k);
                        for (std::uint8_t pattern = 0; pattern < 7; ++pattern) {
                            const __uint128_t newCross =
                                patternCrossCost(tour, i, j, k, pattern);
                            if (oldCross <= newCross) {
                                continue;
                            }
                            const __uint128_t gain = oldCross - newCross;
                            if (config_.opt2FirstImprovement) {
                                selectedI = i;
                                selectedJ = j;
                                selectedK = k;
                                selectedPattern = pattern;
                                bestGain = gain;
                                foundMove = true;
                                break;
                            }
                            if (!foundMove || gain > bestGain) {
                                selectedI = i;
                                selectedJ = j;
                                selectedK = k;
                                selectedPattern = pattern;
                                bestGain = gain;
                                foundMove = true;
                            }
                        }
                        if (foundMove && config_.opt2FirstImprovement) {
                            break;
                        }
                    }
                    if (foundMove && config_.opt2FirstImprovement) {
                        break;
                    }
                }
                if (foundMove && config_.opt2FirstImprovement) {
                    break;
                }
            }

            if (!foundMove) {
                break;
            }
            std::vector<std::size_t> reordered =
                patternTour(tour, selectedI, selectedJ, selectedK, selectedPattern);
            if (reordered.size() != cityCount || bestGain >= exactLength) {
                throw std::logic_error("invalid 3-opt move");
            }
            tour.swap(reordered);
            exactLength -= bestGain;
            tourLength = static_cast<double>(exactLength);
            if (!std::isfinite(tourLength) || tourLength <= 0.0) {
                throw std::runtime_error("tour length must be finite and greater than zero");
            }
            for (std::size_t i = 0; i < cityCount; ++i) {
                position[tour[i]] = i;
            }
        }
    }

    __uint128_t cutCost(const std::vector<std::size_t>& tour,
                        std::size_t i, std::size_t j, std::size_t k) const {
        return static_cast<__uint128_t>(
                   TspReader::distance(cities_[tour[i - 1]], cities_[tour[i]])) +
               TspReader::distance(cities_[tour[j - 1]], cities_[tour[j]]) +
               TspReader::distance(cities_[tour[k - 1]], cities_[tour[k]]) +
               TspReader::distance(cities_[tour.back()], cities_[tour.front()]);
    }

    __uint128_t patternCrossCost(const std::vector<std::size_t>& tour,
                                 std::size_t i, std::size_t j, std::size_t k,
                                 std::uint8_t pattern) const {
        const std::vector<std::size_t> reordered =
            patternTour(tour, i, j, k, pattern);
        __uint128_t cost = 0;
        for (std::size_t index = 0; index < reordered.size(); ++index) {
            cost += TspReader::distance(
                cities_[reordered[index]],
                cities_[reordered[(index + 1) % reordered.size()]]);
        }
        return cost -
               segmentInternalCost(tour, i, j, k);
    }

    __uint128_t segmentInternalCost(const std::vector<std::size_t>& tour,
                                    std::size_t i, std::size_t j,
                                    std::size_t k) const {
        __uint128_t cost = 0;
        const std::size_t boundaries[] = {0, i, j, k, tour.size()};
        for (std::size_t segment = 0; segment < 4; ++segment) {
            const auto begin = boundaries[segment];
            const auto end = boundaries[segment + 1];
            for (std::size_t index = begin + 1; index < end; ++index) {
                cost += TspReader::distance(
                    cities_[tour[index - 1]], cities_[tour[index]]);
            }
        }
        return cost;
    }

    std::vector<std::size_t> patternTour(const std::vector<std::size_t>& tour,
                                         std::size_t i, std::size_t j, std::size_t k,
                                         std::uint8_t pattern) const {
        std::vector<std::size_t> reordered;
        reordered.reserve(tour.size());
        auto appendSegment = [&](std::size_t begin, std::size_t end, bool reverse) {
            if (reverse) {
                for (std::size_t offset = end - begin; offset > 0; --offset) {
                    reordered.push_back(tour[begin + offset - 1]);
                }
            } else {
                for (std::size_t index = begin; index < end; ++index) {
                    reordered.push_back(tour[index]);
                }
            }
        };

        appendSegment(0, i, false);
        switch (pattern) {
            case 0: appendSegment(i, j, true); appendSegment(j, k, false); appendSegment(k, tour.size(), false); break;
            case 1: appendSegment(i, j, false); appendSegment(j, k, true); appendSegment(k, tour.size(), false); break;
            case 2: appendSegment(i, j, true); appendSegment(j, k, true); appendSegment(k, tour.size(), false); break;
            case 3: appendSegment(j, k, false); appendSegment(i, j, false); appendSegment(k, tour.size(), false); break;
            case 4: appendSegment(j, k, true); appendSegment(i, j, true); appendSegment(k, tour.size(), false); break;
            case 5: appendSegment(j, k, true); appendSegment(i, j, false); appendSegment(k, tour.size(), false); break;
            default: appendSegment(j, k, false); appendSegment(i, j, true); appendSegment(k, tour.size(), false); break;
        }
        appendSegment(0, 0, false);
        return reordered;
    }

    const Config& config_;
    const std::vector<City>& cities_;
    const std::vector<std::vector<Candidate>>& candidates_;
};

class SparsePheromoneStore {
    struct Entry {
        double value;
        std::uint64_t updatedAt;
    };

public:
    SparsePheromoneStore(std::size_t cityCount, const Config& config)
        : cityCount_(cityCount), remaining_(1.0 - config.acoRho),
          hasTauMin_(config.hasTauMin), tauMin_(config.tauMin),
          hasTauMax_(config.hasTauMax), tauMax_(config.tauMax),
          decayFactors_{1.0} {
        defaultValue_ = clamp(1.0);
    }

    void advance() {
        defaultValue_ = clamp(defaultValue_ * remaining_);
        decayFactors_.push_back(decayFactors_.back() * remaining_);
        ++currentIterations_;
    }

    double value(std::size_t from, std::size_t to) const {
        const auto found = values_.find(key(from, to));
        if (found == values_.end()) {
            return defaultValue_;
        }
        const auto age = currentIterations_ - found->second.updatedAt;
        const double decay = decayFactors_[static_cast<std::size_t>(age)];
        return clamp(found->second.value * decay);
    }

    void deposit(std::size_t from, std::size_t to, double amount) {
        if (!std::isfinite(amount) || amount < 0.0) {
            throw std::runtime_error("pheromone deposit must be finite and non-negative");
        }
        const double updated = clamp(value(from, to) + amount);
        if (!std::isfinite(updated)) {
            throw std::runtime_error("pheromone value overflowed; reduce --aco_q or --aco_ants");
        }
        values_[key(from, to)] = {updated, currentIterations_};
    }

    void smooth(double delta) {
        double target = hasTauMax_ ? tauMax_ : defaultValue_;
        if (!hasTauMax_) {
            for (const auto& entry : values_) {
                target = std::max(target, currentValue(entry.second));
            }
        }
        target = clamp(target);
        defaultValue_ = smoothValue(defaultValue_, target, delta);
        for (auto entry = values_.begin(); entry != values_.end();) {
            const double smoothed = smoothValue(currentValue(entry->second), target, delta);
            if (smoothed == defaultValue_) {
                entry = values_.erase(entry);
            } else {
                entry->second = {smoothed, 0};
                ++entry;
            }
        }
        currentIterations_ = 0;
        decayFactors_.assign(1, 1.0);
    }

private:
    double clamp(double value) const {
        const double lowerBound =
            hasTauMin_ ? std::max(tauMin_, minimumPheromone_) : minimumPheromone_;
        const double upperBound =
            hasTauMax_ ? tauMax_ : std::numeric_limits<double>::infinity();
        return std::clamp(value, lowerBound, upperBound);
    }

    double currentValue(const Entry& entry) const {
        const auto age = currentIterations_ - entry.updatedAt;
        const double decay = decayFactors_[static_cast<std::size_t>(age)];
        return clamp(entry.value * decay);
    }

    double smoothValue(double value, double target, double delta) const {
        return clamp(value + delta * (target - value));
    }

    std::uint64_t key(std::size_t from, std::size_t to) const {
        if (from > to) {
            std::swap(from, to);
        }
        return static_cast<std::uint64_t>(from) * static_cast<std::uint64_t>(cityCount_) +
               static_cast<std::uint64_t>(to);
    }

    static constexpr double minimumPheromone_ = 1e-100;
    std::size_t cityCount_;
    double remaining_;
    bool hasTauMin_;
    double tauMin_;
    bool hasTauMax_;
    double tauMax_;
    double defaultValue_ = 1.0;
    std::uint64_t currentIterations_ = 0;
    std::vector<double> decayFactors_;
    std::unordered_map<std::uint64_t, Entry> values_;
};

class PheromoneReinforcementStep {
public:
    virtual ~PheromoneReinforcementStep() = default;
    virtual void reinforce(SparsePheromoneStore& pheromones,
                           const std::vector<std::size_t>& bestTour,
                           double bestLength) const = 0;
};

class ElitistAntReinforcement final : public PheromoneReinforcementStep {
public:
    explicit ElitistAntReinforcement(const Config& config) : config_(config) {}

    void reinforce(SparsePheromoneStore& pheromones,
                   const std::vector<std::size_t>& bestTour,
                   double bestLength) const override {
        if (bestTour.empty() || !std::isfinite(bestLength) || bestLength <= 0.0) {
            return;
        }
        const double deposit = config_.elitistAntWeight * (config_.acoQ / bestLength);
        if (!std::isfinite(deposit)) {
            throw std::runtime_error("elitist pheromone deposit overflowed");
        }
        for (std::size_t i = 0; i < bestTour.size(); ++i) {
            const auto from = bestTour[i];
            const auto to = bestTour[(i + 1) % bestTour.size()];
            pheromones.deposit(from, to, deposit);
        }
    }

private:
    const Config& config_;
};

class IterationFeaturePipeline {
public:
    IterationFeaturePipeline(
        const Config& config, const std::vector<City>& cities,
        const std::vector<std::vector<Candidate>>& candidates) {
        if (config.opt2Enabled) {
            twoOptImprovement_ =
                std::make_unique<TwoOptImprovement>(config, cities, candidates);
        }
        if (config.orOptEnabled) {
            orOptImprovement_ =
                std::make_unique<OrOptImprovement>(config, cities, candidates);
        }
        if (config.opt3Enabled) {
            threeOptImprovement_ =
                std::make_unique<ThreeOptImprovement>(config, cities, candidates);
        }
        if (config.elitistAntEnabled) {
            pheromoneReinforcement_ = std::make_unique<ElitistAntReinforcement>(config);
        }
    }

    void improveTours(std::vector<Tour>& tours, bool runOrOpt, bool runOpt3) const {
        if (twoOptImprovement_) {
            twoOptImprovement_->improveTours(tours);
        }
        if (runOrOpt && orOptImprovement_) {
            orOptImprovement_->improveTours(tours);
        }
        if (runOpt3 && threeOptImprovement_) {
            threeOptImprovement_->improveTours(tours);
        }
    }

    void improveBestTour(std::vector<std::size_t>& tour, double& length,
                         bool runOrOpt, bool runOpt3) const {
        if (twoOptImprovement_) {
            twoOptImprovement_->improveBestTour(tour, length);
        }
        if (runOrOpt && orOptImprovement_) {
            orOptImprovement_->improveBestTour(tour, length);
        }
        if (runOpt3 && threeOptImprovement_) {
            threeOptImprovement_->improveBestTour(tour, length);
        }
    }

    void reinforcePheromones(SparsePheromoneStore& pheromones,
                             const std::vector<std::size_t>& bestTour,
                             double bestLength) const {
        if (pheromoneReinforcement_) {
            pheromoneReinforcement_->reinforce(pheromones, bestTour, bestLength);
        }
    }

private:
    std::unique_ptr<TourImprovementStep> twoOptImprovement_;
    std::unique_ptr<TourImprovementStep> orOptImprovement_;
    std::unique_ptr<TourImprovementStep> threeOptImprovement_;
    std::unique_ptr<PheromoneReinforcementStep> pheromoneReinforcement_;
};

class AntColonySolver {
public:
    AntColonySolver(const Config& config, const std::vector<City>& cities)
        : config_(config), cities_(cities), cityCount_(cities.size()),
          pheromones_(cityCount_, config),
          candidates_(buildCandidateLists()),
          heuristicWeights_(buildHeuristicWeights()),
          choiceInfo_(candidates_.size()),
          features_(config, cities, candidates_) {
        for (std::size_t city = 0; city < cityCount_; ++city) {
            choiceInfo_[city].resize(candidates_[city].size());
        }
    }

    RunResult solve() {
        RunResult result;
        result.history.reserve(config_.acoIterations);
        std::uint32_t noImprovementIterations = 0;
        std::uint32_t ptsStagnationIterations = 0;

        for (std::uint32_t iteration = 0; iteration < config_.acoIterations; ++iteration) {
            const double bestBeforeIteration = result.bestLength;
            const std::uint32_t iterationNumber = iteration + 1;
            const bool runOrOpt =
                config_.orOptEnabled &&
                ((config_.orOptEveryIters > 0 &&
                  iterationNumber % config_.orOptEveryIters == 0) ||
                 (config_.orOptStagnationIters > 0 &&
                  noImprovementIterations >= config_.orOptStagnationIters));
            const bool runOpt3 =
                config_.opt3Enabled &&
                config_.opt3EveryIters > 0 &&
                iterationNumber % config_.opt3EveryIters == 0;
            updateChoiceInfo();
            double iterationBest = std::numeric_limits<double>::infinity();
            std::vector<Tour> tours(config_.acoAnts);
            constructTours(iteration, tours);

            features_.improveTours(tours, runOrOpt, runOpt3);
            double totalLength = 0.0;
            for (const auto& tour : tours) {
                iterationBest = std::min(iterationBest, tour.length);
                totalLength += tour.length;
                if (tour.length < result.bestLength) {
                    result.bestLength = tour.length;
                    result.bestTour = tour.cities;
                }
            }
            features_.improveBestTour(
                result.bestTour, result.bestLength, runOrOpt, runOpt3);
            updatePheromones(tours, result.bestTour, result.bestLength);
            if (result.bestLength < bestBeforeIteration) {
                noImprovementIterations = 0;
            } else {
                ++noImprovementIterations;
            }
            if (config_.ptsEnabled) {
                if (result.bestLength < bestBeforeIteration) {
                    ptsStagnationIterations = 0;
                } else if (ptsStagnationIterations < config_.ptsStagnationIters) {
                    ++ptsStagnationIterations;
                }
                if (ptsStagnationIterations >= config_.ptsStagnationIters) {
                    pheromones_.smooth(config_.ptsDelta);
                    ptsStagnationIterations = 0;
                }
            }
            const double gap = config_.hasOptimum
                                   ? (result.bestLength - config_.optimum) / config_.optimum * 100.0
                                   : std::numeric_limits<double>::quiet_NaN();
            result.history.push_back({
                iterationBest,
                result.bestLength,
                totalLength / static_cast<double>(config_.acoAnts),
                gap,
            });
            if (config_.verbose) {
                std::cout << "Iter " << (iteration + 1) << '/' << config_.acoIterations
                          << " | Best: " << std::fixed << std::setprecision(0)
                          << result.bestLength << " | Avg: " << std::setprecision(2)
                          << totalLength / static_cast<double>(config_.acoAnts) << " | Gap: ";
                if (config_.hasOptimum) {
                    std::cout << std::setprecision(2) << gap << '%';
                } else {
                    std::cout << "N/A";
                }
                std::cout << '\n';
            }
        }

        return result;
    }

private:
    std::vector<std::vector<Candidate>> buildCandidateLists() const {
        std::vector<std::vector<Candidate>> lists(cityCount_);
        for (std::size_t source = 0; source < cityCount_; ++source) {
            using DistanceAndCity = std::pair<std::uint64_t, std::size_t>;
            std::priority_queue<DistanceAndCity> nearest;
            for (std::size_t destination = 0; destination < cityCount_; ++destination) {
                if (destination == source) {
                    continue;
                }
                const DistanceAndCity candidate{
                    TspReader::distance(cities_[source], cities_[destination]), destination};
                if (nearest.size() < config_.acoNeighbors) {
                    nearest.push(candidate);
                } else if (candidate < nearest.top()) {
                    nearest.pop();
                    nearest.push(candidate);
                }
            }
            while (!nearest.empty()) {
                lists[source].push_back({nearest.top().second, nearest.top().first});
                nearest.pop();
            }
            std::sort(lists[source].begin(), lists[source].end(),
                      [this](const Candidate& left, const Candidate& right) {
                          if (left.distance != right.distance) {
                              return left.distance < right.distance;
                          }
                          return cities_[left.city].id < cities_[right.city].id;
                      });
        }
        return lists;
    }

    std::vector<std::vector<double>> buildHeuristicWeights() const {
        std::vector<std::vector<double>> weights(cityCount_);
        for (std::size_t city = 0; city < cityCount_; ++city) {
            weights[city].reserve(candidates_[city].size());
            for (const auto& candidate : candidates_[city]) {
                const double distance = static_cast<double>(
                    std::max<std::uint64_t>(1, candidate.distance));
                weights[city].push_back(std::pow(1.0 / distance, config_.acoBeta));
            }
        }
        return weights;
    }

    void updateChoiceInfo() {
        for (std::size_t city = 0; city < cityCount_; ++city) {
            for (std::size_t candidateIndex = 0;
                 candidateIndex < candidates_[city].size(); ++candidateIndex) {
                const double tau =
                    pheromones_.value(city, candidates_[city][candidateIndex].city);
                const double attractiveness =
                    std::pow(tau, config_.acoAlpha) * heuristicWeights_[city][candidateIndex];
                if (!std::isfinite(attractiveness) || attractiveness < 0.0) {
                    throw std::runtime_error("invalid candidate transition attractiveness");
                }
                choiceInfo_[city][candidateIndex] = attractiveness;
            }
        }
    }

    void constructTours(std::uint32_t iteration, std::vector<Tour>& tours) const {
        std::exception_ptr constructionError;
#ifdef _OPENMP
        const int threadCount =
            config_.threads == 0 ? omp_get_max_threads() : static_cast<int>(config_.threads);
#pragma omp parallel for schedule(static) num_threads(threadCount)
#endif
        for (std::int64_t antIndex = 0;
             antIndex < static_cast<std::int64_t>(config_.acoAnts); ++antIndex) {
            try {
                auto tour = constructTour(iteration, static_cast<std::uint32_t>(antIndex));
                const double length = tourLength(tour);
                if (!std::isfinite(length) || length <= 0.0) {
                    throw std::runtime_error("tour length must be finite and greater than zero");
                }
                tours[static_cast<std::size_t>(antIndex)] = {std::move(tour), length};
            } catch (...) {
#ifdef _OPENMP
#pragma omp critical(aco_construction_error)
#endif
                {
                    if (!constructionError) {
                        constructionError = std::current_exception();
                    }
                }
            }
        }
        if (constructionError) {
            std::rethrow_exception(constructionError);
        }
    }

    std::uint64_t antSeed(std::uint32_t iteration, std::uint32_t ant) const {
        auto mix = [](std::uint64_t value) {
            value += 0x9e3779b97f4a7c15ULL;
            value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
            value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
            return value ^ (value >> 31U);
        };
        return mix(config_.acoSeed ^ mix(iteration) ^ mix(ant));
    }

    std::vector<std::size_t> constructTour(std::uint32_t iteration,
                                           std::uint32_t ant) const {
        std::mt19937_64 random(antSeed(iteration, ant));
        std::uniform_int_distribution<std::size_t> startDistribution(0, cityCount_ - 1);
        std::vector<std::size_t> tour;
        tour.reserve(cityCount_);
        std::vector<std::uint8_t> visited(cityCount_, 0);

        std::size_t current = startDistribution(random);
        tour.push_back(current);
        visited[current] = 1;

        while (tour.size() < cityCount_) {
            std::size_t eligibleCount = 0;
            double maximumWeight = 0.0;
            for (std::size_t i = 0; i < candidates_[current].size(); ++i) {
                if (visited[candidates_[current][i].city] == 0) {
                    ++eligibleCount;
                    maximumWeight = std::max(maximumWeight, choiceInfo_[current][i]);
                }
            }
            std::size_t next = cityCount_;
            if (eligibleCount == 0) {
                next = rouletteChooseFallback(
                    current, visited, random, false);
            } else if (maximumWeight > 0.0) {
                next = rouletteChooseCandidate(current, visited, maximumWeight, random);
            } else {
                next = rouletteChooseFallback(
                    current, visited, random, true);
            }
            tour.push_back(next);
            visited[next] = 1;
            current = next;
        }
        return tour;
    }

    std::size_t rouletteChooseCandidate(std::size_t current,
                                        const std::vector<std::uint8_t>& visited,
                                        double maximumWeight, std::mt19937_64& random) const {
        double totalWeight = 0.0;
        for (std::size_t i = 0; i < candidates_[current].size(); ++i) {
            if (visited[candidates_[current][i].city] == 0) {
                totalWeight += choiceInfo_[current][i] / maximumWeight;
            }
        }
        std::uniform_real_distribution<double> distribution(0.0, totalWeight);
        const double draw = distribution(random);
        double cumulativeWeight = 0.0;
        std::size_t lastEligible = cityCount_;
        for (std::size_t i = 0; i < candidates_[current].size(); ++i) {
            const auto city = candidates_[current][i].city;
            if (visited[city] != 0) {
                continue;
            }
            lastEligible = city;
            cumulativeWeight += choiceInfo_[current][i] / maximumWeight;
            if (draw < cumulativeWeight) {
                return city;
            }
        }
        if (lastEligible == cityCount_) {
            throw std::logic_error("candidate roulette called without an eligible city");
        }
        return lastEligible;
    }

    std::size_t rouletteChooseFallback(std::size_t current,
                                       const std::vector<std::uint8_t>& visited,
                                       std::mt19937_64& random,
                                       bool candidatesOnly) const {
        std::vector<std::pair<std::size_t, double>> logWeights;
        logWeights.reserve(candidatesOnly ? candidates_[current].size() : cityCount_);
        double maximumLogWeight = -std::numeric_limits<double>::infinity();
        auto addCandidate = [&](std::size_t city) {
            if (visited[city] == 0) {
                const double pheromone =
                        pheromones_.value(current, city);
                const double heuristicDistance = static_cast<double>(
                    std::max<std::uint64_t>(
                        1, TspReader::distance(cities_[current], cities_[city])));
                const double logWeight = config_.acoAlpha * std::log(pheromone) -
                                         config_.acoBeta * std::log(heuristicDistance);
                logWeights.emplace_back(city, logWeight);
                maximumLogWeight = std::max(maximumLogWeight, logWeight);
            }
        };
        if (candidatesOnly) {
            for (const auto& candidate : candidates_[current]) {
                addCandidate(candidate.city);
            }
        } else {
            for (std::size_t city = 0; city < cityCount_; ++city) {
                addCandidate(city);
            }
        }

        double totalWeight = 0.0;
        for (const auto& candidate : logWeights) {
            totalWeight += std::exp(candidate.second - maximumLogWeight);
        }
        if (!(totalWeight > 0.0) || !std::isfinite(totalWeight)) {
            throw std::runtime_error("invalid roulette-wheel probabilities");
        }

        std::uniform_real_distribution<double> distribution(0.0, totalWeight);
        const double draw = distribution(random);
        double cumulativeWeight = 0.0;
        for (const auto& candidate : logWeights) {
            cumulativeWeight += std::exp(candidate.second - maximumLogWeight);
            if (draw < cumulativeWeight) {
                return candidate.first;
            }
        }
        if (logWeights.empty()) {
            throw std::logic_error("no unvisited city is available");
        }
        return logWeights.back().first;
    }

    double tourLength(const std::vector<std::size_t>& tour) const {
        double length = 0.0;
        for (std::size_t i = 0; i < tour.size(); ++i) {
            const auto from = tour[i];
            const auto to = tour[(i + 1) % tour.size()];
            length += static_cast<double>(TspReader::distance(cities_[from], cities_[to]));
        }
        return length;
    }

    void updatePheromones(const std::vector<Tour>& tours,
                          const std::vector<std::size_t>& bestTour, double bestLength) {
        pheromones_.advance();
        for (const auto& tour : tours) {
            const double deposit = config_.acoQ / tour.length;
            for (std::size_t i = 0; i < tour.cities.size(); ++i) {
                const auto from = tour.cities[i];
                const auto to = tour.cities[(i + 1) % tour.cities.size()];
                pheromones_.deposit(from, to, deposit);
            }
        }
        features_.reinforcePheromones(pheromones_, bestTour, bestLength);
    }

    const Config& config_;
    const std::vector<City>& cities_;
    const std::size_t cityCount_;
    SparsePheromoneStore pheromones_;
    std::vector<std::vector<Candidate>> candidates_;
    std::vector<std::vector<double>> heuristicWeights_;
    std::vector<std::vector<double>> choiceInfo_;
    IterationFeaturePipeline features_;
};

class BinaryResultWriter {
public:
    static std::filesystem::path write(const Config& config,
                                       const std::vector<City>& cities,
                                       const RunResult& result) {
        std::filesystem::create_directories(config.resultsDirectory);
        const auto outputPath = makeOutputPath(config);
        std::ofstream output(outputPath, std::ios::binary);
        if (!output) {
            throw std::runtime_error("cannot create result file: " + outputPath.string());
        }

        output.write("ACOTSP01", 8);
        writeU32(output, 3);
        writeU32(output, static_cast<std::uint32_t>(cities.size()));
        writeU32(output, config.acoAnts);
        writeU32(output, config.acoIterations);
        writeU32(output, config.acoNeighbors);
        writeU64(output, config.acoSeed);
        writeDouble(output, config.acoAlpha);
        writeDouble(output, config.acoBeta);
        writeDouble(output, config.acoRho);
        writeDouble(output, config.acoQ);
        writeU32(output, config.elitistAntEnabled ? 1U : 0U);
        writeDouble(output, config.elitistAntWeight);
        writeU32(output, config.opt2Enabled ? 1U : 0U);
        writeU32(output, config.opt2MaxPasses);
        writeU32(output, static_cast<std::uint32_t>(config.opt2ApplyMode));
        writeU32(output, config.opt2FirstImprovement ? 1U : 0U);
        writeU32(output, config.hasOptimum ? 1U : 0U);
        writeDouble(output, config.optimum);
        writeU64(output, result.elapsedNanoseconds);
        writeU32(output, config.orOptEnabled ? 1U : 0U);
        writeU32(output, config.orOptMaxPasses);
        writeU32(output, config.orOptEveryIters);
        writeU32(output, config.orOptStagnationIters);
        writeU32(output, config.opt3Enabled ? 1U : 0U);
        writeU32(output, config.opt3EveryIters);
        writeU32(output, config.opt3MaxPasses);
        writeU32(output, config.ptsEnabled ? 1U : 0U);
        writeU32(output, config.ptsStagnationIters);
        writeDouble(output, config.ptsDelta);
        writeU32(output, config.hasTauMin ? 1U : 0U);
        writeDouble(output, config.tauMin);
        writeU32(output, config.hasTauMax ? 1U : 0U);
        writeDouble(output, config.tauMax);
        writeString(output, config.inputPath);
        writeString(output, "EUC_2D_ROUNDED");

        for (const auto& city : cities) {
            writeI32(output, city.id);
            writeDouble(output, city.x);
            writeDouble(output, city.y);
        }
        for (const auto& metrics : result.history) {
            writeDouble(output, metrics.iterationBest);
            writeDouble(output, metrics.bestSoFar);
            writeDouble(output, metrics.averageLength);
            writeDouble(output, metrics.gapPercent);
        }
        writeU32(output, static_cast<std::uint32_t>(result.bestTour.size()));
        for (const auto cityIndex : result.bestTour) {
            writeI32(output, cities[cityIndex].id);
        }
        writeDouble(output, result.bestLength);
        output.flush();
        if (!output) {
            throw std::runtime_error("failed while writing result file: " + outputPath.string());
        }
        return outputPath;
    }

private:
    static std::filesystem::path makeOutputPath(const Config& config) {
        const auto now = std::time(nullptr);
        std::tm localTime{};
        if (localtime_r(&now, &localTime) == nullptr) {
            throw std::runtime_error("could not convert current time for result filename");
        }
        std::ostringstream timestamp;
        timestamp << std::put_time(&localTime, "%Y%m%d_%H%M%S");
        const std::filesystem::path input(config.inputPath);
        const std::string stem = input.stem().string().empty() ? "tsp" : input.stem().string();
        auto output = config.resultsDirectory / (timestamp.str() + "_" + stem + ".bin");
        for (std::uint32_t suffix = 1; std::filesystem::exists(output); ++suffix) {
            output = config.resultsDirectory /
                     (timestamp.str() + "_" + stem + "_" + std::to_string(suffix) + ".bin");
        }
        return output;
    }

    static void writeU32(std::ostream& output, std::uint32_t value) {
        for (unsigned int shift = 0; shift < 32; shift += 8) {
            output.put(static_cast<char>((value >> shift) & 0xffU));
        }
    }

    static void writeI32(std::ostream& output, std::int32_t value) {
        writeU32(output, static_cast<std::uint32_t>(value));
    }

    static void writeU64(std::ostream& output, std::uint64_t value) {
        for (unsigned int shift = 0; shift < 64; shift += 8) {
            output.put(static_cast<char>((value >> shift) & 0xffU));
        }
    }

    static void writeDouble(std::ostream& output, double value) {
        static_assert(sizeof(double) == sizeof(std::uint64_t), "binary format requires 64-bit doubles");
        std::uint64_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        writeU64(output, bits);
    }

    static void writeString(std::ostream& output, const std::string& value) {
        if (value.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw std::runtime_error("string is too long for the binary result format");
        }
        writeU32(output, static_cast<std::uint32_t>(value.size()));
        output.write(value.data(), static_cast<std::streamsize>(value.size()));
    }
};

}  // namespace

int main(int argc, char** argv) {
    try {
        const Config config = ArgumentReader::parse(argc, argv);
        const auto cities = TspReader::read(config.inputPath);
        if (config.acoNeighbors == 0 || config.acoNeighbors >= cities.size()) {
            throw std::invalid_argument("--aco_neighbors must satisfy 1 <= N < city_count");
        }
        if (config.threads > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
            throw std::invalid_argument("--threads exceeds the supported range");
        }

        const auto start = std::chrono::steady_clock::now();
        AntColonySolver solver(config, cities);
        RunResult result = solver.solve();
        const auto end = std::chrono::steady_clock::now();
        result.elapsedNanoseconds = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
        const auto output = BinaryResultWriter::write(config, cities, result);
        std::cout << std::fixed << std::setprecision(0)
                  << "Final | Best: " << result.bestLength;
        if (config.hasOptimum) {
            std::cout << " | Gap: " << std::setprecision(2)
                      << (result.bestLength - config.optimum) / config.optimum * 100.0 << '%';
        }
        std::cout << " | Time: " << std::setprecision(3)
                  << static_cast<double>(result.elapsedNanoseconds) / 1e9 << " s\n";
        std::cout << output.string() << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
