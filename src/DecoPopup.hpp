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
    int m_speedIndex = 1;
    int m_preset = 0;

    geode::Toggler* m_toggles[6] = {};
    ButtonSprite* m_presetSprites[4] = {};
    ButtonSprite* m_densitySpr = nullptr;
    ButtonSprite* m_speedSpr = nullptr;
    geode::Label* m_bpmLabel = nullptr;
    geode::Label* m_info2 = nullptr;
    geode::Label* m_tip = nullptr;

    bool init(EditorUI* ui, cocos2d::CCArray* selection);

    void applyPreset(int preset);
    void setLayer(int index, bool on);
    void syncToggles();
    void updateLabels();
    void refreshTip();
    void onGenerate();

public:
    static DecoPopup* create(EditorUI* ui, cocos2d::CCArray* selection);
};
