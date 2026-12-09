#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <regex>
#include <sstream>
#include <string>
#include <optional>
#include <stdexcept>

#include "../../json.hpp"

namespace TaskVariant {
struct Input {
    double budget = 0, beneficiaries = 0, goal_achievement = 0;
    double admin_share = 0, satisfaction = 0;
    std::string parse_error;
};

struct Output {
    double index, cost, coverage;
    std::string effect, recommendation;
};

inline const std::array<std::string, 5> keys = {
    "budget", "beneficiaries", "goal_achievement", "admin_share", "satisfaction"};

// The accepted JSON contract is a flat object with exactly five numeric fields.
inline Input parse(const std::string& body) {
    Input in;
    const std::regex object(R"(^[ \t\r\n]*\{([\s\S]*)\}[ \t\r\n]*$)");
    const std::regex field(R"rx(^[ \t\r\n]*"([a-z_]+)"[ \t\r\n]*:[ \t\r\n]*(-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)[ \t\r\n]*(,|$))rx");
    std::smatch m;
    if (body.size() > 4096 || !std::regex_match(body,m,object)) {
        in.parse_error = "Expected a JSON object (max 4096 bytes)";
        return in;
    }
    std::string rest = m[1];
    std::array<double*,5> dest = {&in.budget, &in.beneficiaries,
        &in.goal_achievement, &in.admin_share, &in.satisfaction};
    std::array<bool,5> seen{};
    while (rest.find_first_not_of(" \t\r\n") != std::string::npos) {
        if (!std::regex_search(rest,m,field)) {
            in.parse_error = "Invalid numeric JSON field"; return in;
        }
        auto it = std::find(keys.begin(),keys.end(),m[1].str());
        if (it == keys.end()) { in.parse_error = "Unknown field"; return in; }
        size_t i = static_cast<size_t>(it-keys.begin());
        if (seen[i]) { in.parse_error = "Duplicate field: " + keys[i]; return in; }
        std::istringstream number(m[2].str()); number.imbue(std::locale::classic());
        if (!(number >> *dest[i]) || !std::isfinite(*dest[i])) {
            in.parse_error = "Invalid number: " + keys[i]; return in;
        }
        seen[i] = true;
        bool comma = m[3] == ",";
        rest = m.suffix().str();
        if (comma && rest.find_first_not_of(" \t\r\n") == std::string::npos) {
            in.parse_error = "Trailing comma"; return in;
        }
    }
    for (size_t i=0;i<seen.size();++i) if (!seen[i]) {
        in.parse_error = "Missing field: " + keys[i]; break;
    }
    return in;
}
inline std::string validate(const Input& in) {
    if (!in.parse_error.empty()) return in.parse_error;
    const std::array<double, 5> values = {
        in.budget, in.beneficiaries, in.goal_achievement, in.admin_share, in.satisfaction};
    constexpr std::array<double, 5> minimum = {1e6, 100, 0.1, 0.05, 0.1};
    constexpr std::array<double, 5> maximum = {1e9, 1e6, 1, 0.5, 1};
    for (size_t i = 0; i < values.size(); ++i) {
        if (!std::isfinite(values[i]) || values[i] < minimum[i] || values[i] > maximum[i])
            return "Значение вне допустимого диапазона: " + keys[i];
    }
    if (std::trunc(in.beneficiaries) != in.beneficiaries)
        return "Количество получателей должно быть целым";
    return "";
}

inline std::string effect_level(double index) {
    if (index >= 0.8) return "очень высокий";
    if (index >= 0.6) return "высокий";
    if (index >= 0.4) return "средний";
    if (index >= 0.2) return "низкий";
    return "очень низкий";
}

inline std::string recommend(const Input& in, double cost, double index) {
    if (in.goal_achievement < 0.6) return "пересмотреть критерии отбора";
    if (cost > 10000) return "проверить причины высокой стоимости поддержки";
    if (in.admin_share > 0.3) return "снизить административные расходы";
    if (in.satisfaction < 0.6) return "собрать обратную связь и улучшить обслуживание";
    if (index >= 0.6) return "продлить программу";
    return "пересмотреть план реализации программы";
}

inline Output calculate(const Input& in) {
    const double cost = in.budget / in.beneficiaries;
    const double normalized_cost = 1 - cost / 10000;
    const double index = 0.35 * in.goal_achievement + 0.25 * (1 - in.admin_share)
                       + 0.25 * in.satisfaction + 0.15 * normalized_cost;
    return {index, cost, 100 * in.goal_achievement, effect_level(index), recommend(in, cost, index)};
}

inline std::string fixed(double value, int precision) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

inline std::string to_json(const Output& out) {
    JArr result;
    const auto add = [&result](const std::string& value) {
        result.add("\"" + jesc(value) + "\"");
    };
    add("Индекс эффективности: " + fixed(out.index, 2));
    add("Стоимость на бенефициара: " + fixed(out.cost, 0) + " руб.");
    auto coverage = fixed(out.coverage, 2);
    while (coverage.back() == '0') coverage.pop_back();
    if (coverage.back() == '.') coverage.pop_back();
    add("Целевой охват: " + coverage + "%");
    add("Социальный эффект: " + out.effect);
    add("Рекомендация: " + out.recommendation);
    return result.str();
}
}
