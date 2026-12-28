#include "common.hpp"
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/OptionsLayer.hpp>

// "Neon Editor" button in the game settings.
class $modify(NeonOptions, OptionsLayer) {
    void customSetup() {
        OptionsLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        neon::addModButton(m_mainLayer, this, menu_selector(NeonOptions::onNeon), { win.width - 75.f, 22.f });
    }
    void onNeon(CCObject*) { openSettingsPopup(Mod::get()); }
};

class $modify(NeonPause, EditorPauseLayer) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorPauseLayer::init(layer)) return false;
        auto win = CCDirector::get()->getWinSize();
        neon::addModButton(this, this, menu_selector(NeonPause::onNeon), { win.width / 2, win.height - 18.f });
        return true;
    }
    void onNeon(CCObject*) { openSettingsPopup(Mod::get()); }
};

// The "Create" screen of the main menu.
class $modify(NeonCreator, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        if (neon::enabled()) {
            if (auto bg = typeinfo_cast<CCSprite*>(this->getChildByID("background"))) {
                bg->setColor(ccc3(22, 24, 56));
            }
            neon::tint(this->getChildByID("creator-buttons-menu"), neon::soft());
        }
        auto win = CCDirector::get()->getWinSize();
        neon::addModButton(this, this, menu_selector(NeonCreator::onNeon), { win.width / 2, win.height - 18.f });
        return true;
    }
    void onNeon(CCObject*) { openSettingsPopup(Mod::get()); }
};
