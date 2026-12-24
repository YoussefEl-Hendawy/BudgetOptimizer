#ifndef BUDGET_OPTIMIZER_ENGINE_JSON_CODEC_HPP
#define BUDGET_OPTIMIZER_ENGINE_JSON_CODEC_HPP

#include "models/allocation_result.hpp"
#include "models/project.hpp"

#include <string>

namespace bo {

/**
 * @brief Zero-dependency JSON parser and serializer implemented from scratch in C++.
 *
 * Enables standalone compilation with zero external JSON libraries while supporting
 * structured JSON communication with the decoupled frontend bridge.
 */
bool parseOptimizationInputJson(
    const std::string& jsonText,
    OptimizationInput& outInput,
    std::string& outError
);

std::string serializeComparisonReportJson(const ComparisonReport& report);

} // namespace bo

#endif // BUDGET_OPTIMIZER_ENGINE_JSON_CODEC_HPP
