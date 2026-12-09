#pragma once

#include "DecoAction.hpp"
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/Toggler.hpp>
#include <Geode/ui/Label.hpp>

class DecoPopup : public geode::Popup {
protected:
    EditorUI* m_ui = nullptr;
    geode::Ref<cocos2d::CCArray> m_selection;
    deco::Options m_opt;
    SelectionInfo m_info;

    geode::Toggler* m_toggles[4] = {};
    ButtonSprite* m_presetSprites[4] = {};
    ButtonSprite* m_densitySpr = nullptr;
    geode::Label* m_tip = nullptr;
    int m_preset = 0;

    bool init(EditorUI* ui, cocos2d::CCArray* selection);

    void applyPreset(int preset);
    void syncToggles();
    void updateDensityLabel();
    void refreshTip();
    void onGenerate();

public:
    static DecoPopup* create(EditorUI* ui, cocos2d::CCArray* selection);
};
