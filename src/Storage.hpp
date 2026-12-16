#pragma once
#include <Geode/Geode.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <charconv>
#include "Tracker.hpp"

namespace storage {
    using namespace geode::prelude;

    inline std::string levelKey(GJGameLevel* level) {
        int id = level->m_levelID.value();
        if (id != 0) return fmt::format("level-{}", id);
        // local copies have no ID, so go by name
        return fmt::format("local-{}", std::string(level->m_levelName));
    }

    inline int toInt(std::string const& text) {
        int value = 0;
        std::from_chars(text.data(), text.data() + text.size(), value);
        return value;
    }

    inline tracker::Runs load(std::string const& key) {
        tracker::Runs runs;
        auto saved = Mod::get()->getSavedValue<matjson::Value>(key);
        if (!saved.isObject()) return runs;
        for (auto const& ends : saved) {
            int from = toInt(ends.getKey().value_or("0"));
            for (auto const& count : ends) {
                int to = toInt(count.getKey().value_or("0"));
                runs[from][to] = static_cast<int>(count.asInt().unwrapOr(0));
            }
        }
        return runs;
    }

    inline void save(std::string const& key, tracker::Runs const& runs) {
        auto root = matjson::Value::object();
        for (auto const& [from, ends] : runs) {
            auto object = matjson::Value::object();
            for (auto const& [to, count] : ends) {
                object.set(std::to_string(to), count);
            }
            root.set(std::to_string(from), object);
        }
        Mod::get()->setSavedValue<matjson::Value>(key, root);
    }
}
