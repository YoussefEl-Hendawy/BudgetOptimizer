#include "engine/json_codec.hpp"
#include "algorithms/sorting.hpp"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <utility>

namespace bo {

namespace {

// --- Minimal recursive-descent JSON DOM for input parsing ---
struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool boolVal = false;
    double numVal = 0.0;
    std::string strVal;
    std::vector<JsonValue> arrVal;
    std::vector<std::pair<std::string, JsonValue>> objVal;

    const JsonValue* find(const std::string& key) const {
        if (type != Type::Object) return nullptr;
        for (std::size_t i = 0; i < objVal.size(); ++i) {
            if (objVal[i].first == key) {
                return &objVal[i].second;
            }
        }
        return nullptr;
    }

    double asDouble(double def = 0.0) const {
        if (type == Type::Number) return numVal;
        return def;
    }

    int asInt(int def = 0) const {
        if (type == Type::Number) return static_cast<int>(std::llround(numVal));
        return def;
    }

    std::uint64_t asUInt64(std::uint64_t def = 0) const {
        if (type == Type::Number && numVal >= 0.0) {
            return static_cast<std::uint64_t>(numVal);
        }
        return def;
    }

    bool asBool(bool def = false) const {
        if (type == Type::Bool) return boolVal;
        return def;
    }

    std::string asString(const std::string& def = "") const {
        if (type == Type::String) return strVal;
        return def;
    }
};

class JsonParser {
public:
    explicit JsonParser(const std::string& src) : src_(src), pos_(0) {}

    bool parse(JsonValue& out, std::string& err) {
        skipWs();
        if (!parseValue(out, err)) return false;
        skipWs();
        if (pos_ != src_.size()) {
            err = "Unexpected trailing characters at position " + std::to_string(pos_);
            return false;
        }
        return true;
    }

private:
    const std::string& src_;
    std::size_t pos_;

    void skipWs() {
        if (pos_ == 0 && src_.size() >= 3 &&
            static_cast<unsigned char>(src_[0]) == 0xEF &&
            static_cast<unsigned char>(src_[1]) == 0xBB &&
            static_cast<unsigned char>(src_[2]) == 0xBF) {
            pos_ = 3;
        }
        while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_]))) {
            ++pos_;
        }
    }

    bool parseValue(JsonValue& out, std::string& err) {
        skipWs();
        if (pos_ >= src_.size()) {
            err = "Unexpected end of JSON input";
            return false;
        }
        const char ch = src_[pos_];
        if (ch == '{') return parseObject(out, err);
        if (ch == '[') return parseArray(out, err);
        if (ch == '"') {
            out.type = JsonValue::Type::String;
            return parseString(out.strVal, err);
        }
        if (ch == 't') return parseLiteral("true", true, out, err);
        if (ch == 'f') return parseLiteral("false", false, out, err);
        if (ch == 'n') {
            if (src_.compare(pos_, 4, "null") == 0) {
                pos_ += 4;
                out.type = JsonValue::Type::Null;
                return true;
            }
            err = "Invalid token near 'n'";
            return false;
        }
        if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch))) {
            return parseNumber(out, err);
        }
        err = std::string("Unexpected character '") + ch + "' at position " + std::to_string(pos_);
        return false;
    }

    bool parseLiteral(const char* lit, bool val, JsonValue& out, std::string& err) {
        const std::size_t len = std::string(lit).size();
        if (src_.compare(pos_, len, lit) == 0) {
            pos_ += len;
            out.type = JsonValue::Type::Bool;
            out.boolVal = val;
            return true;
        }
        err = std::string("Expected ") + lit;
        return false;
    }

    bool parseString(std::string& out, std::string& err) {
        if (src_[pos_] != '"') {
            err = "Expected '\"'";
            return false;
        }
        ++pos_;
        out.clear();
        while (pos_ < src_.size()) {
            const char c = src_[pos_++];
            if (c == '"') return true;
            if (c == '\\') {
                if (pos_ >= src_.size()) {
                    err = "Unterminated escape sequence";
                    return false;
                }
                const char esc = src_[pos_++];
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        if (pos_ + 4 > src_.size()) {
                            err = "Incomplete \\uXXXX escape";
                            return false;
                        }
                        unsigned int cp = 0;
                        for (int k = 0; k < 4; ++k) {
                            const char h = src_[pos_++];
                            cp <<= 4;
                            if (h >= '0' && h <= '9') cp |= static_cast<unsigned int>(h - '0');
                            else if (h >= 'a' && h <= 'f') cp |= static_cast<unsigned int>(h - 'a' + 10);
                            else if (h >= 'A' && h <= 'F') cp |= static_cast<unsigned int>(h - 'A' + 10);
                            else { err = "Invalid hex digit in \\u"; return false; }
                        }
                        if (cp < 0x80) {
                            out.push_back(static_cast<char>(cp));
                        } else {
                            out.push_back('?');
                        }
                        break;
                    }
                    default:
                        out.push_back(esc);
                        break;
                }
            } else {
                out.push_back(c);
            }
        }
        err = "Unterminated JSON string";
        return false;
    }

    bool parseNumber(JsonValue& out, std::string& err) {
        const std::size_t start = pos_;
        if (src_[pos_] == '-') ++pos_;
        while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        if (pos_ < src_.size() && src_[pos_] == '.') {
            ++pos_;
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        }
        if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < src_.size() && (src_[pos_] == '+' || src_[pos_] == '-')) ++pos_;
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        }
        const std::string numStr = src_.substr(start, pos_ - start);
        char* endPtr = nullptr;
        const double val = std::strtod(numStr.c_str(), &endPtr);
        if (endPtr == numStr.c_str()) {
            err = "Invalid JSON number: " + numStr;
            return false;
        }
        out.type = JsonValue::Type::Number;
        out.numVal = val;
        return true;
    }

    bool parseArray(JsonValue& out, std::string& err) {
        ++pos_; // '['
        out.type = JsonValue::Type::Array;
        skipWs();
        if (pos_ < src_.size() && src_[pos_] == ']') {
            ++pos_;
            return true;
        }
        while (true) {
            JsonValue elem;
            if (!parseValue(elem, err)) return false;
            out.arrVal.push_back(elem);
            skipWs();
            if (pos_ >= src_.size()) {
                err = "Unterminated JSON array";
                return false;
            }
            if (src_[pos_] == ']') {
                ++pos_;
                return true;
            }
            if (src_[pos_] != ',') {
                err = "Expected ',' or ']' in array";
                return false;
            }
            ++pos_;
        }
    }

    bool parseObject(JsonValue& out, std::string& err) {
        ++pos_; // '{'
        out.type = JsonValue::Type::Object;
        skipWs();
        if (pos_ < src_.size() && src_[pos_] == '}') {
            ++pos_;
            return true;
        }
        while (true) {
            skipWs();
            if (pos_ >= src_.size() || src_[pos_] != '"') {
                err = "Expected string key in JSON object";
                return false;
            }
            std::string key;
            if (!parseString(key, err)) return false;
            skipWs();
            if (pos_ >= src_.size() || src_[pos_] != ':') {
                err = "Expected ':' after object key";
                return false;
            }
            ++pos_;
            JsonValue val;
            if (!parseValue(val, err)) return false;
            out.objVal.push_back(std::make_pair(key, val));
            skipWs();
            if (pos_ >= src_.size()) {
                err = "Unterminated JSON object";
                return false;
            }
            if (src_[pos_] == '}') {
                ++pos_;
                return true;
            }
            if (src_[pos_] != ',') {
                err = "Expected ',' or '}' in object";
                return false;
            }
            ++pos_;
        }
    }
};

// --- Serialization helpers ---
std::string escapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    out += ' ';
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    return out;
}

void writeStr(std::ostringstream& os, const std::string& s) {
    os << '"' << escapeJson(s) << '"';
}

void writeNum(std::ostringstream& os, double v) {
    if (!std::isfinite(v)) {
        os << "0";
        return;
    }
    os << std::setprecision(10) << v;
}

void writeStepTraces(std::ostringstream& os, const std::vector<StepTrace>& steps) {
    os << "[";
    for (std::size_t i = 0; i < steps.size(); ++i) {
        if (i > 0) os << ",";
        os << "{"
           << "\"stepIndex\":" << steps[i].stepIndex << ","
           << "\"action\":"; writeStr(os, steps[i].action); os << ","
           << "\"detail\":"; writeStr(os, steps[i].detail); os << ","
           << "\"budgetRemaining\":"; writeNum(os, steps[i].budgetRemaining); os << ","
           << "\"cumulativeBenefit\":"; writeNum(os, steps[i].cumulativeBenefit);
        os << "}";
    }
    os << "]";
}

void writeDPTable(std::ostringstream& os, const DPTableSnapshot& snap) {
    os << "{"
       << "\"fullRows\":" << snap.fullRows << ","
       << "\"fullCols\":" << snap.fullCols << ","
       << "\"unitStep\":"; writeNum(os, snap.unitStep); os << ","
       << "\"rowLabels\":[";
    for (std::size_t i = 0; i < snap.rowLabels.size(); ++i) {
        if (i > 0) os << ",";
        writeStr(os, snap.rowLabels[i]);
    }
    os << "],\"colBudgets\":[";
    for (std::size_t i = 0; i < snap.colBudgets.size(); ++i) {
        if (i > 0) os << ",";
        writeNum(os, snap.colBudgets[i]);
    }
    os << "],\"values\":[";
    for (std::size_t r = 0; r < snap.values.size(); ++r) {
        if (r > 0) os << ",";
        os << "[";
        for (std::size_t c = 0; c < snap.values[r].size(); ++c) {
            if (c > 0) os << ",";
            writeNum(os, snap.values[r][c]);
        }
        os << "]";
    }
    os << "]}";
}

void writeMonteCarlo(std::ostringstream& os, const MonteCarloResult& mc) {
    os << "{"
       << "\"targetAlgorithmId\":"; writeStr(os, mc.targetAlgorithmId); os << ","
       << "\"trials\":" << mc.trials << ","
       << "\"nominalCost\":"; writeNum(os, mc.nominalCost); os << ","
       << "\"nominalBenefit\":"; writeNum(os, mc.nominalBenefit); os << ","
       << "\"budgetLimit\":"; writeNum(os, mc.budgetLimit); os << ","
       << "\"withinBudgetProbabilityPct\":"; writeNum(os, mc.withinBudgetProbabilityPct); os << ","
       << "\"meanSimulatedCost\":"; writeNum(os, mc.meanSimulatedCost); os << ","
       << "\"meanSimulatedBenefit\":"; writeNum(os, mc.meanSimulatedBenefit); os << ","
       << "\"p5Benefit\":"; writeNum(os, mc.p5Benefit); os << ","
       << "\"p50Benefit\":"; writeNum(os, mc.p50Benefit); os << ","
       << "\"p95Benefit\":"; writeNum(os, mc.p95Benefit); os << ","
       << "\"maxObservedCost\":"; writeNum(os, mc.maxObservedCost); os << ","
       << "\"expectedCostOverrunPct\":"; writeNum(os, mc.expectedCostOverrunPct); os << ","
       << "\"executionTimeUs\":"; writeNum(os, mc.executionTimeUs); os << ","
       << "\"operationsCount\":" << mc.operationsCount << ","
       << "\"histogramBinEdges\":[";
    for (std::size_t i = 0; i < mc.histogramBinEdges.size(); ++i) {
        if (i > 0) os << ",";
        writeNum(os, mc.histogramBinEdges[i]);
    }
    os << "],\"histogramCounts\":[";
    for (std::size_t i = 0; i < mc.histogramCounts.size(); ++i) {
        if (i > 0) os << ",";
        os << mc.histogramCounts[i];
    }
    os << "]}";
}

} // namespace

bool parseOptimizationInputJson(
    const std::string& jsonText,
    OptimizationInput& outInput,
    std::string& outError
) {
    JsonValue root;
    JsonParser parser(jsonText);
    if (!parser.parse(root, outError)) {
        return false;
    }
    if (root.type != JsonValue::Type::Object) {
        outError = "Root JSON value must be an object";
        return false;
    }

    if (const JsonValue* cfg = root.find("config")) {
        if (const JsonValue* v = cfg->find("totalBudget")) outInput.config.totalBudget = v->asDouble(100.0);
        if (const JsonValue* v = cfg->find("budgetStep")) outInput.config.budgetStep = v->asDouble(1.0);
        if (const JsonValue* v = cfg->find("sortCriterion")) {
            outInput.config.sortCriterion = parseSortCriterion(v->asString("roi"));
        }
        if (const JsonValue* v = cfg->find("sortAlgorithm")) {
            outInput.config.sortAlgorithm = v->asString("merge_sort");
        }
        if (const JsonValue* v = cfg->find("includeTopDownDP")) {
            outInput.config.includeTopDownDP = v->asBool(true);
        }
        if (const JsonValue* v = cfg->find("enforceConstraints")) {
            outInput.config.enforceConstraints = v->asBool(true);
        }
        if (const JsonValue* v = cfg->find("enableInfrastructureMST")) {
            outInput.config.enableInfrastructureMST = v->asBool(false);
        }
        if (const JsonValue* v = cfg->find("mstAlgorithm")) {
            outInput.config.mstAlgorithm = v->asString("kruskal");
        }
        if (const JsonValue* v = cfg->find("targetBenefitThreshold")) {
            outInput.config.targetBenefitThreshold = v->asDouble(0.0);
        }
        if (const JsonValue* v = cfg->find("sensitivityPoints")) {
            outInput.config.sensitivityPoints = v->asInt(10);
        }
        if (const JsonValue* v = cfg->find("monteCarloTrials")) {
            outInput.config.monteCarloTrials = v->asInt(1000);
        }
        if (const JsonValue* v = cfg->find("costVolatilityPct")) {
            outInput.config.costVolatilityPct = v->asDouble(15.0);
        }
        if (const JsonValue* v = cfg->find("benefitVolatilityPct")) {
            outInput.config.benefitVolatilityPct = v->asDouble(10.0);
        }
        if (const JsonValue* v = cfg->find("randomSeed")) {
            outInput.config.randomSeed = v->asUInt64(42);
        }
    }

    outInput.projects.clear();
    if (const JsonValue* arr = root.find("projects")) {
        if (arr->type == JsonValue::Type::Array) {
            for (std::size_t i = 0; i < arr->arrVal.size(); ++i) {
                const JsonValue& item = arr->arrVal[i];
                if (item.type != JsonValue::Type::Object) continue;
                Project p;
                if (const JsonValue* v = item.find("id")) p.id = v->asInt(static_cast<int>(i + 1));
                else p.id = static_cast<int>(i + 1);
                if (const JsonValue* v = item.find("name")) p.name = v->asString("Project");
                if (const JsonValue* v = item.find("sector")) p.sector = v->asString("General");
                if (const JsonValue* v = item.find("cost")) p.cost = v->asDouble(0.0);
                if (const JsonValue* v = item.find("expectedBenefit")) p.expectedBenefit = v->asDouble(0.0);
                if (const JsonValue* v = item.find("divisible")) p.divisible = v->asBool(false);
                if (const JsonValue* v = item.find("priority")) p.priority = v->asInt(3);
                if (const JsonValue* v = item.find("timeframe")) p.timeframe = v->asString("Medium-Term");
                if (const JsonValue* v = item.find("maxUnits")) p.maxUnits = v->asInt(1);
                if (const JsonValue* v = item.find("dependsOnId")) p.dependsOnId = v->asInt(-1);
                if (const JsonValue* v = item.find("mutexGroup")) p.mutexGroup = v->asString("");
                outInput.projects.push_back(p);
            }
        }
    }

    outInput.sectorConstraints.clear();
    if (const JsonValue* arr = root.find("sectorConstraints")) {
        if (arr->type == JsonValue::Type::Array) {
            for (std::size_t i = 0; i < arr->arrVal.size(); ++i) {
                const JsonValue& item = arr->arrVal[i];
                if (item.type != JsonValue::Type::Object) continue;
                SectorConstraint sc;
                if (const JsonValue* v = item.find("sector")) sc.sector = v->asString("");
                if (const JsonValue* v = item.find("minBudget")) sc.minBudget = v->asDouble(0.0);
                if (const JsonValue* v = item.find("maxBudget")) sc.maxBudget = v->asDouble(1e12);
                if (!sc.sector.empty()) {
                    outInput.sectorConstraints.push_back(sc);
                }
            }
        }
    }

    outInput.infraNodes.clear();
    if (const JsonValue* arr = root.find("infraNodes")) {
        if (arr->type == JsonValue::Type::Array) {
            for (std::size_t i = 0; i < arr->arrVal.size(); ++i) {
                const JsonValue& item = arr->arrVal[i];
                if (item.type != JsonValue::Type::Object) continue;
                InfrastructureNode node;
                if (const JsonValue* v = item.find("id")) node.id = v->asInt(static_cast<int>(i + 1));
                if (const JsonValue* v = item.find("name")) node.name = v->asString("Hub");
                if (const JsonValue* v = item.find("sector")) node.sector = v->asString("Infrastructure");
                outInput.infraNodes.push_back(node);
            }
        }
    }

    outInput.infraEdges.clear();
    if (const JsonValue* arr = root.find("infraEdges")) {
        if (arr->type == JsonValue::Type::Array) {
            for (std::size_t i = 0; i < arr->arrVal.size(); ++i) {
                const JsonValue& item = arr->arrVal[i];
                if (item.type != JsonValue::Type::Object) continue;
                InfrastructureEdge edge;
                if (const JsonValue* v = item.find("fromId")) edge.fromId = v->asInt(0);
                if (const JsonValue* v = item.find("toId")) edge.toId = v->asInt(0);
                if (const JsonValue* v = item.find("cost")) edge.cost = v->asDouble(0.0);
                if (const JsonValue* v = item.find("label")) edge.label = v->asString("");
                outInput.infraEdges.push_back(edge);
            }
        }
    }

    return true;
}

std::string serializeComparisonReportJson(const ComparisonReport& report) {
    std::ostringstream os;
    os << "{";
    os << "\"requestedBudget\":"; writeNum(os, report.requestedBudget); os << ",";
    os << "\"effectiveProjectBudget\":"; writeNum(os, report.effectiveProjectBudget); os << ",";
    os << "\"dpUnitStep\":"; writeNum(os, report.dpUnitStep); os << ",";
    os << "\"greedy01OptimalityGap\":"; writeNum(os, report.greedy01OptimalityGap); os << ",";
    os << "\"greedy01OptimalityGapPct\":"; writeNum(os, report.greedy01OptimalityGapPct); os << ",";
    os << "\"greedyFailureAnalysis\":"; writeStr(os, report.greedyFailureAnalysis); os << ",";

    // Warnings
    os << "\"warnings\":[";
    for (std::size_t i = 0; i < report.warnings.size(); ++i) {
        if (i > 0) os << ",";
        writeStr(os, report.warnings[i]);
    }
    os << "],";

    // MST Result
    os << "\"mstResult\":{"
       << "\"enabled\":" << (report.mstResult.enabled ? "true" : "false") << ","
       << "\"connected\":" << (report.mstResult.connected ? "true" : "false") << ","
       << "\"algorithmUsed\":"; writeStr(os, report.mstResult.algorithmUsed); os << ","
       << "\"totalBaselineCost\":"; writeNum(os, report.mstResult.totalBaselineCost); os << ","
       << "\"remainingBudgetForProjects\":"; writeNum(os, report.mstResult.remainingBudgetForProjects); os << ","
       << "\"executionTimeUs\":"; writeNum(os, report.mstResult.executionTimeUs); os << ","
       << "\"operationsCount\":" << report.mstResult.operationsCount << ","
       << "\"edges\":[";
    for (std::size_t i = 0; i < report.mstResult.edgeFromIds.size(); ++i) {
        if (i > 0) os << ",";
        os << "{\"fromId\":" << report.mstResult.edgeFromIds[i]
           << ",\"toId\":" << report.mstResult.edgeToIds[i]
           << ",\"cost\":"; writeNum(os, report.mstResult.edgeCosts[i]);
        os << ",\"label\":"; writeStr(os, report.mstResult.edgeLabels[i]); os << "}";
    }
    os << "],\"steps\":"; writeStepTraces(os, report.mstResult.steps); os << "},";

    // Sorting Benchmark
    os << "\"sortingBenchmark\":{"
       << "\"criterion\":"; writeStr(os, report.sortingBenchmark.criterion); os << ","
       << "\"mergeSortComplexity\":"; writeStr(os, report.sortingBenchmark.mergeSortComplexity); os << ","
       << "\"mergeSortTimeUs\":"; writeNum(os, report.sortingBenchmark.mergeSortTimeUs); os << ","
       << "\"mergeSortComparisons\":" << report.sortingBenchmark.mergeSortComparisons << ","
       << "\"mergeSortWrites\":" << report.sortingBenchmark.mergeSortWrites << ","
       << "\"quickSortComplexity\":"; writeStr(os, report.sortingBenchmark.quickSortComplexity); os << ","
       << "\"quickSortTimeUs\":"; writeNum(os, report.sortingBenchmark.quickSortTimeUs); os << ","
       << "\"quickSortComparisons\":" << report.sortingBenchmark.quickSortComparisons << ","
       << "\"quickSortSwaps\":" << report.sortingBenchmark.quickSortSwaps << ","
       << "\"rankedProjectIds\":[";
    for (std::size_t i = 0; i < report.sortingBenchmark.rankedProjectIds.size(); ++i) {
        if (i > 0) os << ",";
        os << report.sortingBenchmark.rankedProjectIds[i];
    }
    os << "],\"trace\":"; writeStepTraces(os, report.sortingBenchmark.trace); os << "},";

    // Algorithm Results
    os << "\"algorithmResults\":[";
    for (std::size_t a = 0; a < report.algorithmResults.size(); ++a) {
        if (a > 0) os << ",";
        const AlgorithmResult& ar = report.algorithmResults[a];
        os << "{"
           << "\"algorithmId\":"; writeStr(os, ar.algorithmId); os << ","
           << "\"algorithmName\":"; writeStr(os, ar.algorithmName); os << ","
           << "\"category\":"; writeStr(os, ar.category); os << ","
           << "\"timeComplexity\":"; writeStr(os, ar.timeComplexity); os << ","
           << "\"spaceComplexity\":"; writeStr(os, ar.spaceComplexity); os << ","
           << "\"feasible\":" << (ar.feasible ? "true" : "false") << ","
           << "\"feasibilityNote\":"; writeStr(os, ar.feasibilityNote); os << ","
           << "\"effectiveBudget\":"; writeNum(os, ar.effectiveBudget); os << ","
           << "\"totalCostUsed\":"; writeNum(os, ar.totalCostUsed); os << ","
           << "\"totalBenefit\":"; writeNum(os, ar.totalBenefit); os << ","
           << "\"budgetUtilizationPct\":"; writeNum(os, ar.budgetUtilizationPct); os << ","
           << "\"executionTimeUs\":"; writeNum(os, ar.executionTimeUs); os << ","
           << "\"operationsCount\":" << ar.operationsCount << ","
           << "\"allocations\":[";
        for (std::size_t k = 0; k < ar.allocations.size(); ++k) {
            if (k > 0) os << ",";
            const AllocatedProject& ap = ar.allocations[k];
            os << "{"
               << "\"projectId\":" << ap.projectId << ","
               << "\"name\":"; writeStr(os, ap.name); os << ","
               << "\"sector\":"; writeStr(os, ap.sector); os << ","
               << "\"unitCost\":"; writeNum(os, ap.unitCost); os << ","
               << "\"unitBenefit\":"; writeNum(os, ap.unitBenefit); os << ","
               << "\"fractionOrUnits\":"; writeNum(os, ap.fractionOrUnits); os << ","
               << "\"allocatedCost\":"; writeNum(os, ap.allocatedCost); os << ","
               << "\"achievedBenefit\":"; writeNum(os, ap.achievedBenefit); os << ","
               << "\"roi\":"; writeNum(os, ap.roi); os << ","
               << "\"divisible\":" << (ap.divisible ? "true" : "false")
               << "}";
        }
        os << "],\"steps\":"; writeStepTraces(os, ar.steps); os << ","
           << "\"dpTable\":"; writeDPTable(os, ar.dpTable);
        os << "}";
    }
    os << "],";

    // Binary Search Result
    os << "\"binarySearchResult\":{"
       << "\"targetBenefit\":"; writeNum(os, report.binarySearchResult.targetBenefit); os << ","
       << "\"achievable\":" << (report.binarySearchResult.achievable ? "true" : "false") << ","
       << "\"minimumBudgetRequired\":"; writeNum(os, report.binarySearchResult.minimumBudgetRequired); os << ","
       << "\"achievedBenefitAtMinBudget\":"; writeNum(os, report.binarySearchResult.achievedBenefitAtMinBudget); os << ","
       << "\"iterations\":" << report.binarySearchResult.iterations << ","
       << "\"executionTimeUs\":"; writeNum(os, report.binarySearchResult.executionTimeUs); os << ","
       << "\"operationsCount\":" << report.binarySearchResult.operationsCount << ","
       << "\"searchSteps\":"; writeStepTraces(os, report.binarySearchResult.searchSteps); os << ","
       << "\"sensitivityCurve\":[";
    for (std::size_t i = 0; i < report.binarySearchResult.sensitivityCurve.size(); ++i) {
        if (i > 0) os << ",";
        const SensitivityPoint& sp = report.binarySearchResult.sensitivityCurve[i];
        os << "{\"budget\":"; writeNum(os, sp.budget);
        os << ",\"dpBenefit\":"; writeNum(os, sp.dpBenefit);
        os << ",\"fractionalBenefit\":"; writeNum(os, sp.fractionalBenefit);
        os << ",\"greedy01Benefit\":"; writeNum(os, sp.greedy01Benefit); os << "}";
    }
    os << "]},";

    // Monte Carlo Results
    os << "\"monteCarloDP\":"; writeMonteCarlo(os, report.monteCarloDP); os << ",";
    os << "\"monteCarloGreedy\":"; writeMonteCarlo(os, report.monteCarloGreedy); os << ",";

    // Scaling Benchmark
    os << "\"scalingBenchmark\":[";
    for (std::size_t i = 0; i < report.scalingBenchmark.size(); ++i) {
        if (i > 0) os << ",";
        const ScalingBenchmarkPoint& pt = report.scalingBenchmark[i];
        os << "{\"numProjects\":" << pt.numProjects
           << ",\"dpCapacityUnits\":" << pt.dpCapacityUnits
           << ",\"dpTimeUs\":"; writeNum(os, pt.dpTimeUs);
        os << ",\"dpOps\":" << pt.dpOps
           << ",\"greedyTimeUs\":"; writeNum(os, pt.greedyTimeUs);
        os << ",\"greedyOps\":" << pt.greedyOps << "}";
    }
    os << "]";

    os << "}";
    return os.str();
}

} // namespace bo
