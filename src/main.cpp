#include "DecoPopup.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

class $modify(DecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto spr = ButtonSprite::create("Deco", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        spr->setScale(0.75f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecoEditorUI::onDecoAuto));
        btn->setID("deco-button"_spr);

        // A cote des boutons Annuler / Refaire (fourni par Node IDs)
        if (auto menu = this->getChildByID("undo-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        else {
            // Secours si Node IDs est absent
            auto winSize = CCDirector::get()->getWinSize();
            auto fallbackMenu = CCMenu::create();
            fallbackMenu->setID("deco-menu"_spr);
            fallbackMenu->setPosition({winSize.width / 2.f - 150.f, winSize.height - 22.f});
            fallbackMenu->addChild(btn);
            this->addChild(fallbackMenu, 10);
        }
        return true;
    }

    void onDecoAuto(CCObject*) {
        auto selection = this->getSelectedObjects();
        if (!selection || selection->count() == 0) {
            Notification::create(
                "Selectionne d'abord ton gameplay (blocs et pics)",
                NotificationIcon::Info
            )->show();
            return;
        }
        if (auto popup = DecoPopup::create(this, selection)) {
            popup->show();
        }
    }
};
