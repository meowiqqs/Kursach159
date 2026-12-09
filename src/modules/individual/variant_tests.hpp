#pragma once
#include "variant_mine.hpp"
#include <vector>

namespace TaskVariant {
struct Case { std::string name; bool ok; };

inline std::vector<Case> run_tests() {
    const auto sample = parse(R"({"budget":20000000,"beneficiaries":8000,"goal_achievement":0.5,"admin_share":0.4,"satisfaction":0.6})");
    const auto out = calculate(sample);
    const Input minimum{1e6, 100, 0.1, 0.05, 0.1, ""};
    const Input maximum{1e9, 1e6, 1, 0.5, 1, ""};
    const Input expensive{1e9, 100, 0.7, 0.5, 0.1, ""};
    const Input corrected{5e7, 15000, 0.85, 0.5, 0.9, ""};
    const Input invalid{5e7, 15000, 0.85, 0.7, 0.9, ""};
    const Input fraction{1e6, 100.5, 1, 0.05, 1, ""};
    const Input strong{5e7, 15000, 0.85, 0.2, 0.9, ""};
    return {
        {"valid JSON", validate(sample).empty()},
        {"sample 2 cost and coverage", out.cost == 2500 && out.coverage == 50},
        {"sample 2 index", std::abs(out.index - 0.5875) < 1e-12},
        {"sample 2 effect and advice", out.effect == "средний" && out.recommendation == "пересмотреть критерии отбора"},
        {"inclusive extremes", validate(minimum).empty() && validate(maximum).empty()},
        {"sample 1 rejected", !validate(invalid).empty()},
        {"corrected sample 1", std::abs(calculate(corrected).index - 0.7475) < 1e-12},
        {"fractional beneficiaries rejected", !validate(fraction).empty()},
        {"missing, duplicate and invalid JSON", !validate(parse("{}")).empty() &&
            !validate(parse(R"({"budget":1000000,"budget":2000000})")).empty() &&
            !validate(parse(R"({"budget":1,})")).empty()},
        {"all effect boundaries", effect_level(0.8) == "очень высокий" &&
            effect_level(0.6) == "высокий" && effect_level(0.4) == "средний" &&
            effect_level(0.2) == "низкий" && effect_level(0) == "очень низкий"},
        {"negative index", calculate(expensive).index < 0 && calculate(expensive).effect == "очень низкий"},
        {"strong program", calculate(strong).recommendation == "продлить программу"}
    };
}

inline std::string tests_json() {
    int passed = 0, failed = 0;
    JArr details;
    for (const auto& test : run_tests()) {
        test.ok ? ++passed : ++failed;
        JObj item;
        item.str("name", test.name);
        item.raw("ok", test.ok ? "true" : "false");
        details.add(item.str());
    }
    JObj report;
    report.int_("passed", passed);
    report.int_("failed", failed);
    report.raw("tests", details.str());
    return report.str();
}
}
