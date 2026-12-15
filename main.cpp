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
#include <queue>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

struct City {
    std::int32_t id;
    double x;
    double y;
};

enum class Opt2ApplyMode : std::uint32_t {
    BestIteration = 0,
    BestSoFar = 1,
    AllAnts = 2,
};

struct Config {
    std::string inputPath;
    std::filesystem::path resultsDirectory = "results";
    std::uint32_t acoAnts = 0;
    std::uint32_t acoIterations = 0;
    std::uint32_t acoNeighbors = 0;
    std::uint64_t acoSeed = 0;
    double acoAlpha = 0.0;
    double acoBeta = 0.0;
    double acoRho = 0.0;
    double acoQ = 0.0;
    bool elitistAntEnabled = false;
    double elitistAntWeight = 1.0;
    bool opt2Enabled = false;
    std::uint32_t opt2MaxPasses = 0;
    Opt2ApplyMode opt2ApplyMode = Opt2ApplyMode::BestIteration;
    bool opt2FirstImprovement = false;
    bool hasOptimum = false;
    double optimum = 0.0;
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
            } else if (option == "--optimum") {
                config.hasOptimum = true;
                config.optimum = parseDouble(value, option);
            } else {
                throw std::invalid_argument("unknown option: " + option);
            }
        }

        for (const std::string& required : {
                 "--input", "--aco_ants", "--aco_iterations", "--aco_neighbors", "--aco_seed",
                 "--aco_alpha", "--aco_beta", "--aco_rho", "--aco_q"}) {
            if (seen.find(required) == seen.end()) {
                throw std::invalid_argument("required option missing: " + required);
            }
        }
        validate(config);
        return config;
    }

    static void printUsage() {
        std::cout
            << "Usage: aco --input FILE --aco_ants N --aco_iterations N --aco_neighbors N\n"
            << "           --aco_alpha X --aco_beta X --aco_rho X --aco_q X --aco_seed N\n"
            << "           [--elitist_ant_enabled 0|1 --elitist_ant_weight X]\n"
            << "           [--opt2_enabled 0|1 --opt2_max_passes N]\n"
            << "           [--opt2_apply_mode best_iteration|best_sofar|all_ants]\n"
            << "           [--opt2_first_improvement 0|1] [--optimum X] [--results-dir DIR]\n";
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
        const double euclidean = std::hypot(left.x - right.x, left.y - right.y);
        if (!std::isfinite(euclidean) ||
            euclidean >= static_cast<double>(std::numeric_limits<std::uint64_t>::max()) - 0.5) {
            throw std::runtime_error("coordinate distance is outside the supported range");
        }
        return static_cast<std::uint64_t>(std::floor(euclidean + 0.5));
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
                      const std::vector<std::vector<std::size_t>>& candidates)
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

        std::uint32_t pass = 0;
        while (config_.opt2MaxPasses == 0 || pass < config_.opt2MaxPasses) {
            ++pass;
            bool foundMove = false;
            std::size_t selectedI = 0;
            std::size_t selectedJ = 0;
            __uint128_t bestGain = 0;

            for (std::size_t i = 1; i + 1 < tour.size(); ++i) {
                candidateJ.clear();
                for (const auto neighbor : candidates_[tour[i - 1]]) {
                    const auto j = position[neighbor];
                    if (i < j && j < tour.size()) {
                        candidateJ.push_back(j);
                    }
                }
                for (const auto neighbor : candidates_[tour[i]]) {
                    const auto nextPosition = position[neighbor];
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
            tourLength -= static_cast<double>(bestGain);
            if (!std::isfinite(tourLength) || tourLength <= 0.0) {
                throw std::runtime_error("tour length must be finite and greater than zero");
            }
        }
    }

    const Config& config_;
    const std::vector<City>& cities_;
    const std::vector<std::vector<std::size_t>>& candidates_;
};

class PheromoneReinforcementStep {
public:
    virtual ~PheromoneReinforcementStep() = default;
    virtual void reinforce(std::vector<double>& pheromones, std::size_t cityCount,
                           const std::vector<std::size_t>& bestTour,
                           double bestLength) const = 0;
};

class ElitistAntReinforcement final : public PheromoneReinforcementStep {
public:
    explicit ElitistAntReinforcement(const Config& config) : config_(config) {}

    void reinforce(std::vector<double>& pheromones, std::size_t cityCount,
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
            pheromones[from * cityCount + to] += deposit;
            pheromones[to * cityCount + from] += deposit;
            if (!std::isfinite(pheromones[from * cityCount + to])) {
                throw std::runtime_error("pheromone value overflowed; reduce --aco_q or weight");
            }
        }
    }

private:
    const Config& config_;
};

class IterationFeaturePipeline {
public:
    IterationFeaturePipeline(
        const Config& config, const std::vector<City>& cities,
        const std::vector<std::vector<std::size_t>>& candidates) {
        if (config.opt2Enabled) {
            tourImprovement_ = std::make_unique<TwoOptImprovement>(config, cities, candidates);
        }
        if (config.elitistAntEnabled) {
            pheromoneReinforcement_ = std::make_unique<ElitistAntReinforcement>(config);
        }
    }

    void improveTours(std::vector<Tour>& tours) const {
        if (tourImprovement_) {
            tourImprovement_->improveTours(tours);
        }
    }

    void improveBestTour(std::vector<std::size_t>& tour, double& length) const {
        if (tourImprovement_) {
            tourImprovement_->improveBestTour(tour, length);
        }
    }

    void reinforcePheromones(std::vector<double>& pheromones, std::size_t cityCount,
                             const std::vector<std::size_t>& bestTour,
                             double bestLength) const {
        if (pheromoneReinforcement_) {
            pheromoneReinforcement_->reinforce(pheromones, cityCount, bestTour, bestLength);
        }
    }

private:
    std::unique_ptr<TourImprovementStep> tourImprovement_;
    std::unique_ptr<PheromoneReinforcementStep> pheromoneReinforcement_;
};

class AntColonySolver {
public:
    AntColonySolver(const Config& config, const std::vector<City>& cities)
        : config_(config), cities_(cities), cityCount_(cities.size()),
          random_(config.acoSeed), pheromones_(cityCount_ * cityCount_, 1.0),
          candidates_(buildCandidateLists()),
          features_(config, cities, candidates_) {
        for (std::size_t city = 0; city < cityCount_; ++city) {
            pheromones_[index(city, city)] = 0.0;
        }
    }

    RunResult solve() {
        RunResult result;
        result.history.reserve(config_.acoIterations);

        for (std::uint32_t iteration = 0; iteration < config_.acoIterations; ++iteration) {
            double iterationBest = std::numeric_limits<double>::infinity();
            double totalLength = 0.0;
            std::vector<Tour> tours;
            tours.reserve(config_.acoAnts);

            for (std::uint32_t ant = 0; ant < config_.acoAnts; ++ant) {
                auto tour = constructTour();
                const double length = tourLength(tour);
                if (!std::isfinite(length) || length <= 0.0) {
                    throw std::runtime_error("tour length must be finite and greater than zero");
                }
                tours.push_back({std::move(tour), length});
            }

            features_.improveTours(tours);
            for (const auto& tour : tours) {
                iterationBest = std::min(iterationBest, tour.length);
                totalLength += tour.length;
                if (tour.length < result.bestLength) {
                    result.bestLength = tour.length;
                    result.bestTour = tour.cities;
                }
            }
            features_.improveBestTour(result.bestTour, result.bestLength);
            updatePheromones(tours, result.bestTour, result.bestLength);
            const double gap = config_.hasOptimum
                                   ? (result.bestLength - config_.optimum) / config_.optimum * 100.0
                                   : std::numeric_limits<double>::quiet_NaN();
            result.history.push_back({
                iterationBest,
                result.bestLength,
                totalLength / static_cast<double>(config_.acoAnts),
                gap,
            });
        }

        return result;
    }

private:
    std::size_t index(std::size_t from, std::size_t to) const {
        return from * cityCount_ + to;
    }

    std::vector<std::vector<std::size_t>> buildCandidateLists() const {
        std::vector<std::vector<std::size_t>> lists(cityCount_);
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
                lists[source].push_back(nearest.top().second);
                nearest.pop();
            }
            std::sort(lists[source].begin(), lists[source].end(),
                      [this, source](std::size_t left, std::size_t right) {
                          const auto leftDistance = TspReader::distance(cities_[source], cities_[left]);
                          const auto rightDistance = TspReader::distance(cities_[source], cities_[right]);
                          if (leftDistance != rightDistance) {
                              return leftDistance < rightDistance;
                          }
                          return cities_[left].id < cities_[right].id;
                      });
        }
        return lists;
    }

    std::vector<std::size_t> constructTour() {
        std::uniform_int_distribution<std::size_t> startDistribution(0, cityCount_ - 1);
        std::vector<std::size_t> tour;
        tour.reserve(cityCount_);
        std::vector<bool> visited(cityCount_, false);

        std::size_t current = startDistribution(random_);
        tour.push_back(current);
        visited[current] = true;

        while (tour.size() < cityCount_) {
            std::vector<std::size_t> eligible;
            eligible.reserve(config_.acoNeighbors);
            for (const auto candidate : candidates_[current]) {
                if (!visited[candidate]) {
                    eligible.push_back(candidate);
                }
            }
            if (eligible.empty()) {
                eligible.reserve(cityCount_ - tour.size());
                for (std::size_t candidate = 0; candidate < cityCount_; ++candidate) {
                    if (!visited[candidate]) {
                        eligible.push_back(candidate);
                    }
                }
            }
            const std::size_t next = rouletteChoose(current, eligible);
            tour.push_back(next);
            visited[next] = true;
            current = next;
        }
        return tour;
    }

    std::size_t rouletteChoose(std::size_t current,
                               const std::vector<std::size_t>& eligible) {
        if (eligible.empty()) {
            throw std::logic_error("no unvisited city is available");
        }

        std::vector<double> logWeights;
        logWeights.reserve(eligible.size());
        double maximumLogWeight = -std::numeric_limits<double>::infinity();
        for (const auto city : eligible) {
            const double pheromone = pheromones_[index(current, city)];
            const double heuristicDistance = static_cast<double>(
                std::max<std::uint64_t>(1, TspReader::distance(cities_[current], cities_[city])));
            const double logWeight = config_.acoAlpha * std::log(pheromone) -
                                     config_.acoBeta * std::log(heuristicDistance);
            logWeights.push_back(logWeight);
            maximumLogWeight = std::max(maximumLogWeight, logWeight);
        }

        std::vector<double> weights;
        weights.reserve(logWeights.size());
        double totalWeight = 0.0;
        for (const double logWeight : logWeights) {
            const double weight = std::exp(logWeight - maximumLogWeight);
            weights.push_back(weight);
            totalWeight += weight;
        }
        if (!(totalWeight > 0.0) || !std::isfinite(totalWeight)) {
            throw std::runtime_error("invalid roulette-wheel probabilities");
        }

        std::uniform_real_distribution<double> distribution(0.0, totalWeight);
        const double draw = distribution(random_);
        double cumulativeWeight = 0.0;
        for (std::size_t i = 0; i < weights.size(); ++i) {
            cumulativeWeight += weights[i];
            if (draw < cumulativeWeight) {
                return eligible[i];
            }
        }
        return eligible.back();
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
        constexpr double minimumPheromone = 1e-100;
        const double remaining = 1.0 - config_.acoRho;
        for (std::size_t from = 0; from < cityCount_; ++from) {
            for (std::size_t to = from + 1; to < cityCount_; ++to) {
                const double updated = std::max(
                    pheromones_[index(from, to)] * remaining, minimumPheromone);
                pheromones_[index(from, to)] = updated;
                pheromones_[index(to, from)] = updated;
            }
        }

        for (const auto& tour : tours) {
            const double deposit = config_.acoQ / tour.length;
            for (std::size_t i = 0; i < tour.cities.size(); ++i) {
                const auto from = tour.cities[i];
                const auto to = tour.cities[(i + 1) % tour.cities.size()];
                pheromones_[index(from, to)] += deposit;
                pheromones_[index(to, from)] += deposit;
                if (!std::isfinite(pheromones_[index(from, to)])) {
                    throw std::runtime_error(
                        "pheromone value overflowed; reduce --aco_q or --aco_ants");
                }
            }
        }
        features_.reinforcePheromones(pheromones_, cityCount_, bestTour, bestLength);
    }

    const Config& config_;
    const std::vector<City>& cities_;
    const std::size_t cityCount_;
    std::mt19937_64 random_;
    std::vector<double> pheromones_;
    std::vector<std::vector<std::size_t>> candidates_;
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
        writeU32(output, 2);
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

        const auto start = std::chrono::steady_clock::now();
        AntColonySolver solver(config, cities);
        RunResult result = solver.solve();
        const auto end = std::chrono::steady_clock::now();
        result.elapsedNanoseconds = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
        const auto output = BinaryResultWriter::write(config, cities, result);
        std::cout << output.string() << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
