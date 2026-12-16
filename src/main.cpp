#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/binding/StartPosObject.hpp>
#include <Geode/binding/LevelSettingsObject.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include "RunsPopup.hpp"

using namespace geode::prelude;

class $modify(TrackedPlayLayer, PlayLayer) {
    struct Fields {
        std::vector<Ref<StartPosObject>> startPositions;
        float startPercent = 0.f;
        bool active = false; // an attempt is running and should be recorded
    };

    void addObject(GameObject* object) {
        PlayLayer::addObject(object);
        if (object && object->m_objectID == 31) {
            m_fields->startPositions.push_back(static_cast<StartPosObject*>(object));
        }
    }

    // Same maths the game uses for the percentage counter
    float percentAt(CCPoint position) {
        float percent = 0.f;
        if (m_level->m_timestamp > 0) {
            float seconds = this->timeForPos(position, 0, 0, true, 0);
            percent = seconds * 240.f / m_level->m_timestamp * 100.f;
        }
        else if (m_levelLength > 0.f) {
            percent = position.x / m_levelLength * 100.f;
        }
        return std::clamp(percent, 0.f, 100.f);
    }

    std::vector<float> startPosPercents() {
        std::vector<float> percents;
        for (auto const& startPos : m_fields->startPositions) {
            auto settings = startPos->m_startSettings;
            if (settings && settings->m_disableStartPos) continue;
            percents.push_back(this->percentAt(startPos->getPosition()));
        }
        return percents;
    }

    void finishAttempt(float endPercent) {
        if (!m_fields->active) return;
        m_fields->active = false;

        int from = tracker::startKey(m_fields->startPercent);
        int to = tracker::endKey(endPercent);
        if (to <= from) return;

        auto key = storage::levelKey(m_level);
        auto runs = storage::load(key);
        runs[from][to]++;
        storage::save(key, runs);
    }

    // for attempts that haven't finished the level
    void finishHere() {
        if (!m_fields->active) return;
        this->finishAttempt(std::min(this->getCurrentPercent(), 99.99f));
    }

    void resetLevel() {
        this->finishHere(); // manual restart counts too
        PlayLayer::resetLevel();

        m_fields->active = !m_isPracticeMode && !m_isPlatformer;
        m_fields->startPercent = m_startPosObject
            ? this->percentAt(m_startPosObject->getPosition())
            : 0.f;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (object == m_anticheatSpike) return;
        // noclip hacks call this without killing anyone
        if ((m_player1 && m_player1->m_isDead) || (m_player2 && m_player2->m_isDead)) {
            this->finishHere();
        }
    }

    void levelComplete() {
        this->finishAttempt(100.f);
        PlayLayer::levelComplete();
    }

    void togglePracticeMode(bool practiceMode) {
        if (practiceMode) this->finishHere();
        PlayLayer::togglePracticeMode(practiceMode);
    }

    void onQuit() {
        this->finishHere();
        PlayLayer::onQuit();
    }
};

class $modify(TrackedPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto playLayer = PlayLayer::get();
        if (!playLayer || playLayer->m_isPlatformer) return;

        auto sprite = ButtonSprite::create("Runs");
        sprite->setScale(.6f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(TrackedPauseLayer::onRuns)
        );

        auto menu = CCMenu::create();
        menu->setPosition({ 35.f, 25.f });
        menu->addChild(button);
        menu->setID("runs-menu"_spr);
        this->addChild(menu, 10);
    }

    void onRuns(CCObject*) {
        auto playLayer = static_cast<TrackedPlayLayer*>(PlayLayer::get());
        if (!playLayer) return;
        RunsPopup::create(
            storage::levelKey(playLayer->m_level), playLayer->startPosPercents()
        )->show();
    }
};
