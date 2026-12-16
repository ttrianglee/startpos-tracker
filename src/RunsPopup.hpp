#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include "Storage.hpp"

using namespace geode::prelude;

class RunsPopup : public Popup {
protected:
    struct Row {
        std::string text;
        ccColor3B color;
        float scale;
    };

    std::string m_key;
    std::vector<int> m_bounds;
    ScrollLayer* m_scroll = nullptr;
    bool m_showBests = false;

    bool init(std::string key, std::vector<float> const& startPosPercents) {
        if (!Popup::init(360.f, 270.f)) return false;
        m_key = std::move(key);
        m_bounds = tracker::boundaries(startPosPercents);
        this->setTitle("StartPos Runs");

        this->addButton("Stages", { 80.f, 222.f }, [this] { m_showBests = false; this->refresh(); });
        this->addButton("Bests", { 180.f, 222.f }, [this] { m_showBests = true; this->refresh(); });
        this->addButton("Reset", { 280.f, 222.f }, [this] { this->confirmReset(); });

        m_scroll = ScrollLayer::create(CCSize { 320.f, 185.f });
        m_scroll->setPosition({ 20.f, 15.f });
        m_mainLayer->addChild(m_scroll);

        this->refresh();
        return true;
    }

    void addButton(char const* text, CCPoint position, geode::Function<void()> action) {
        auto sprite = ButtonSprite::create(text);
        sprite->setScale(.6f);
        auto button = geode::Button::createWithNode(
            sprite, [action = std::move(action)](geode::Button*) mutable { action(); }
        );
        button->setPosition(position);
        m_mainLayer->addChild(button);
    }

    void confirmReset() {
        createQuickPopup(
            "Reset runs", "Delete all tracked runs for this level?", "Cancel", "Delete",
            [this, self = Ref<RunsPopup>(this)](FLAlertLayer*, bool confirmed) {
                if (!confirmed) return;
                storage::save(m_key, {});
                this->refresh();
            }
        );
    }

    std::vector<Row> stageRows(tracker::Runs const& runs) {
        std::vector<Row> rows;
        std::size_t count = m_bounds.size();
        std::size_t segments = count - 1;
        for (std::size_t span = 1; span <= segments; span++) {
            std::vector<Row> stage;
            std::size_t done = 0;
            // latest run first: 10-End, 9-10, 8-9, ...
            for (std::size_t from = segments - span + 1; from-- > 0;) {
                std::size_t to = from + span;
                int times = tracker::completions(runs, m_bounds[from], m_bounds[to]);
                auto text = fmt::format(
                    "{}-{}%  ({} - {})", m_bounds[from] / 100, m_bounds[to] / 100,
                    tracker::name(from, count), tracker::name(to, count)
                );
                if (times > 0) done++;
                if (times > 1) text += fmt::format("  x{}", times);
                stage.push_back({ text, times > 0 ? ccColor3B { 90, 255, 90 } : ccColor3B { 255, 255, 255 }, .4f });
            }
            rows.push_back({
                fmt::format("Stage {}  ({}/{})", span, done, stage.size()),
                done == stage.size() ? ccColor3B { 90, 255, 90 } : ccColor3B { 255, 210, 60 },
                .55f
            });
            rows.insert(rows.end(), stage.begin(), stage.end());
        }
        return rows;
    }

    std::vector<Row> bestRows(tracker::Runs const& runs) {
        std::vector<Row> rows;
        std::size_t count = m_bounds.size();
        for (std::size_t from = 0; from + 1 < count; from++) {
            auto best = tracker::best(runs, m_bounds[from]);
            auto text = fmt::format("{}:  ", tracker::name(from, count));
            if (best.count == 0) text += "no attempts yet";
            else text += fmt::format("{}-{}%", m_bounds[from] / 100, best.percent);
            if (best.count > 1) text += fmt::format("  x{}", best.count);
            rows.push_back({ text, { 255, 255, 255 }, .45f });
        }
        return rows;
    }

    void refresh() {
        auto runs = storage::load(m_key);
        auto rows = m_showBests ? this->bestRows(runs) : this->stageRows(runs);

        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();

        float const rowHeight = 18.f;
        float height = std::max(185.f, rows.size() * rowHeight);
        content->setContentSize({ 320.f, height });

        float y = height - rowHeight / 2;
        for (auto const& row : rows) {
            auto label = CCLabelBMFont::create(row.text.c_str(), "bigFont.fnt");
            label->setColor(row.color);
            label->limitLabelWidth(310.f, row.scale, .1f);
            label->setPosition({ 160.f, y });
            content->addChild(label);
            y -= rowHeight;
        }
        m_scroll->scrollToTop();
    }

public:
    static RunsPopup* create(std::string key, std::vector<float> const& startPosPercents) {
        auto popup = new RunsPopup;
        if (popup->init(std::move(key), startPosPercents)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};
