#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

namespace neon {
    inline bool enabled() {
        return Mod::get()->getSettingValue<bool>("new-design");
    }

    inline ccColor3B accent() {
        return Mod::get()->getSettingValue<ccColor3B>("accent-color");
    }

    // Accent mixed with white, so button art stays readable.
    inline ccColor3B soft() {
        auto c = accent();
        return ccc3((c.r + 255) / 2, (c.g + 255) / 2, (c.b + 255) / 2);
    }

    // Tints button backgrounds only; icons on top of them keep their colors.
    inline void tint(CCNode* node, ccColor3B color) {
        if (!node) return;
        if (!typeinfo_cast<ButtonSprite*>(node)) {
            if (auto sprite = typeinfo_cast<CCSprite*>(node)) return sprite->setColor(color);
            if (auto slice = typeinfo_cast<CCScale9Sprite*>(node)) return slice->setColor(color);
        }
        if (auto children = node->getChildren()) {
            for (auto child : CCArrayExt<CCNode*>(children)) tint(child, color);
        }
    }

    inline CCMenuItemSpriteExtra* button(char const* text, CCObject* target, SEL_MenuHandler handler, float scale) {
        auto sprite = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_05.png", .8f);
        sprite->setScale(scale);
        return CCMenuItemSpriteExtra::create(sprite, target, handler);
    }

    inline void addModButton(CCNode* parent, CCObject* target, SEL_MenuHandler handler, CCPoint position) {
        auto menu = CCMenu::create();
        menu->setID("menu"_spr);
        menu->setPosition(position);
        menu->addChild(button("Neon Editor", target, handler, .55f));
        parent->addChild(menu, 20);
    }
}
