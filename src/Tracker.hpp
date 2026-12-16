#pragma once
// Run bookkeeping. No game code in here, so it can be tested on its own.
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace tracker {
    // Percentages are stored as integer hundredths: 80.25% -> 8025.
    // Outer key: where the attempt started. Inner: where it ended -> how often.
    using Runs = std::map<int, std::map<int, int>>;

    inline int startKey(float pct) { return static_cast<int>(std::lround(pct * 100.f)); }
    inline int endKey(float pct) { return static_cast<int>(std::floor(pct * 100.f)); }

    // 0, every start position, 100
    inline std::vector<int> boundaries(std::vector<float> const& startPosPercents) {
        std::vector<int> out { 0, 10000 };
        for (float p : startPosPercents) {
            int k = startKey(p);
            if (k > 0 && k < 10000) out.push_back(k);
        }
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        return out;
    }

    // Attempts from `from` that got to at least `to`
    inline int completions(Runs const& runs, int from, int to) {
        auto it = runs.find(from);
        if (it == runs.end()) return 0;
        int count = 0;
        for (auto const& [end, n] : it->second) {
            if (end >= to) count += n;
        }
        return count;
    }

    struct Best {
        int percent = 0; // whole percent reached
        int count = 0;   // times reached; 0 means no attempts
    };

    inline Best best(Runs const& runs, int from) {
        Best result;
        auto it = runs.find(from);
        if (it == runs.end() || it->second.empty()) return result;
        result.percent = it->second.rbegin()->first / 100;
        for (auto const& [end, n] : it->second) {
            if (end / 100 == result.percent) result.count += n;
        }
        return result;
    }

    // "SP3", "Start" or "End"
    inline std::string name(std::size_t index, std::size_t count) {
        if (index == 0) return "Start";
        if (index + 1 == count) return "End";
        return "SP" + std::to_string(index);
    }
}
