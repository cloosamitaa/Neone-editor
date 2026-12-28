#include "common.hpp"
#include <Geode/modify/EditorUI.hpp>

// The toolbar background is the wide sprite glued to the bottom of EditorUI.
static CCNode* findToolbarBG(CCNode* ui) {
    auto win = CCDirector::get()->getWinSize();
    for (auto node : CCArrayExt<CCNode*>(ui->getChildren())) {
        if (!typeinfo_cast<CCSprite*>(node) && !typeinfo_cast<CCScale9Sprite*>(node)) continue;
        auto box = node->boundingBox();
        if (box.size.width >= win.width * .9f && box.size.height > 40.f &&
            box.getMinY() < 5.f && box.getMaxY() < win.height * .5f) return node;
    }
    return nullptr;
}

class $modify(NeonEditorUI, EditorUI) {
    struct Fields {
        CCNode* panel = nullptr;
        CCLayerColor* line = nullptr;
        CCNode* hud = nullptr;
        CCScale9Sprite* pill = nullptr;
        CCLabelBMFont* stats = nullptr;
        CCMenu* tools = nullptr;
        bool designOn = false;
        bool uiHidden = false;
        float session = 0.f;
        float sinceSave = 0.f;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto win = CCDirector::get()->getWinSize();

        if (auto bg = findToolbarBG(this)) {
            auto size = bg->getContentSize();
            float thickness = 2.f / bg->getScaleY();
            auto panel = CCNode::create();
            panel->addChild(CCLayerColor::create(ccc4(12, 14, 32, 230), size.width, size.height));
            auto line = CCLayerColor::create(ccc4(255, 255, 255, 255), size.width, thickness);
            line->setPosition({ 0.f, size.height - thickness });
            panel->addChild(line);
            bg->addChild(panel, 100);
            m_fields->panel = panel;
            m_fields->line = line;
        }
        else {
            log::warn("Toolbar background not found");
        }

        auto hud = CCNode::create();
        hud->setID("hud"_spr);
        hud->setPosition({ win.width / 2, win.height - 40.f });
        auto pill = CCScale9Sprite::create("square02b_001.png");
        pill->setContentSize({ 540.f, 56.f });
        pill->setScale(.4f);
        pill->setOpacity(190);
        auto stats = CCLabelBMFont::create("", "bigFont.fnt");
        hud->addChild(pill);
        hud->addChild(stats);
        this->addChild(hud, 20);

        auto tools = CCMenu::create();
        tools->setID("tools"_spr);
        tools->addChild(neon::button("Save", this, menu_selector(NeonEditorUI::onNeonSave), .4f));
        tools->addChild(neon::button("100%", this, menu_selector(NeonEditorUI::onNeonZoom), .4f));
        tools->addChild(neon::button("UI", this, menu_selector(NeonEditorUI::onNeonHide), .4f));
        tools->addChild(neon::button("Style", this, menu_selector(NeonEditorUI::onNeonStyle), .4f));
        tools->addChild(neon::button("Mod", this, menu_selector(NeonEditorUI::onNeonSettings), .4f));
        tools->alignItemsHorizontallyWithPadding(5.f);
        tools->setPosition({ win.width / 2, win.height - 63.f });
        this->addChild(tools, 20);

        m_fields->hud = hud;
        m_fields->pill = pill;
        m_fields->stats = stats;
        m_fields->tools = tools;

        this->applyNeon(neon::enabled());
        this->neonTick(0.f);
        this->schedule(schedule_selector(NeonEditorUI::neonTick), .25f);
        return true;
    }

    void showUI(bool show) {
        EditorUI::showUI(show);
        m_fields->uiHidden = !show;
    }

    void applyNeon(bool on) {
        m_fields->designOn = on;
        auto color = on ? neon::soft() : ccc3(255, 255, 255);
        for (auto id : { "toolbar-categories-menu", "toolbar-toggles-menu", "build-tabs-menu", "playback-menu", "settings-menu" }) {
            neon::tint(this->getChildByID(id), color);
        }
        if (m_fields->panel) m_fields->panel->setVisible(on);
        if (m_fields->line) m_fields->line->setColor(neon::accent());
        m_fields->pill->setColor(on ? ccc3(18, 20, 48) : ccc3(0, 0, 0));
        m_fields->stats->setColor(color);
    }

    void neonTick(float dt) {
        if (!m_fields->hud) return;
        auto mod = Mod::get();
        bool playing = m_editorLayer->m_playbackMode == PlaybackMode::Playing;

        bool design = neon::enabled();
        // Re-applied while on because the game can rebuild button sprites.
        if (design || m_fields->designOn) this->applyNeon(design);

        m_fields->tools->setVisible(mod->getSettingValue<bool>("show-tools") && !playing);
        m_fields->hud->setVisible(mod->getSettingValue<bool>("show-hud") && !playing && !m_fields->uiHidden);

        m_fields->session += dt;
        int seconds = static_cast<int>(m_fields->session);
        auto selected = this->getSelectedObjects();
        auto text = fmt::format("Obj {}  Sel {}  Zoom {:.0f}%  {}:{:02}",
            m_editorLayer->m_objects->count(),
            selected ? selected->count() : 0u,
            m_editorLayer->m_objectLayer->getScale() * 100.f,
            seconds / 60, seconds % 60);
        m_fields->stats->setString(text.c_str());
        m_fields->stats->limitLabelWidth(200.f, .3f, .1f);

        auto minutes = mod->getSettingValue<int64_t>("autosave-minutes");
        if (minutes <= 0) {
            m_fields->sinceSave = 0.f;
            return;
        }
        m_fields->sinceSave += dt;
        if (m_fields->sinceSave >= minutes * 60) this->neonSave();
    }

    void neonSave() {
        // Never save in the middle of a playtest; autosave retries on the next tick.
        if (m_editorLayer->m_playbackMode != PlaybackMode::Not) return;
        m_fields->sinceSave = 0.f;
        if (auto pause = EditorPauseLayer::create(m_editorLayer)) {
            pause->saveLevel();
            LocalLevelManager::sharedState()->save();
            Notification::create("Level saved", NotificationIcon::Success)->show();
        }
    }

    void onNeonSave(CCObject*) { this->neonSave(); }
    void onNeonZoom(CCObject*) { this->updateZoom(1.f); }
    void onNeonHide(CCObject*) { this->showUI(m_fields->uiHidden); }
    void onNeonSettings(CCObject*) { openSettingsPopup(Mod::get()); }
    void onNeonStyle(CCObject*) {
        Mod::get()->setSettingValue<bool>("new-design", !neon::enabled());
        this->neonTick(0.f);
    }
};
