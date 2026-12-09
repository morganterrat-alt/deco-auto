#pragma once

#include "DecoAction.hpp"
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/Toggler.hpp>
#include <Geode/ui/Label.hpp>

class DecoPopup : public geode::Popup {
protected:
    static constexpr int LAYERS = 10;

    EditorUI* m_ui = nullptr;
    geode::Ref<cocos2d::CCArray> m_selection;
    deco::Options m_opt;
    SelectionInfo m_info;
    int m_speedIndex = 1;
    int m_preset = 0;

    geode::Toggler* m_toggles[LAYERS] = {};
    ButtonSprite* m_presetSprites[4] = {};
    ButtonSprite* m_densitySpr = nullptr;
    ButtonSprite* m_speedSpr = nullptr;
    geode::Label* m_bpmLabel = nullptr;
    geode::Label* m_tip = nullptr;

    bool init(EditorUI* ui, cocos2d::CCArray* selection);

    bool* layerFlag(int index);
    void applyPreset(int preset);
    void syncToggles();
    void updateLabels();
    void refreshTip();
    void onGenerate();

public:
    static DecoPopup* create(EditorUI* ui, cocos2d::CCArray* selection);
};
