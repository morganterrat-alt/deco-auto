#include "DecoPopup.hpp"
#include "DecoCatalog.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

namespace {
    char const* PRESET_NAMES[4] = {"Neon", "Sombre", "Pastel", "Demon"};
    // 5 couches de deco (colonne gauche) puis 5 effets (colonne droite)
    char const* LAYER_NAMES[11] = {
        "Contours lumineux", "Structure", "Details sur les bords", "Particules", "Fond anime",
        "Effets en rythme", "Fond en profondeur", "Flash + tremblement", "Zoom camera", "Apparition animee", "Degrades",
    };
    char const* DENSITY_NAMES[3] = {"Densite : Legere", "Densite : Normale", "Densite : Dense"};
}

DecoPopup* DecoPopup::create(EditorUI* ui, CCArray* selection) {
    auto ret = new DecoPopup();
    if (ret->init(ui, selection)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool DecoPopup::init(EditorUI* ui, CCArray* selection) {
    if (!Popup::init(440.f, 340.f)) return false;

    m_ui = ui;
    m_selection = CCArray::create();
    if (selection) m_selection->addObjectsFromArray(selection);
    m_opt = optionsFromSettings();
    m_info = analyzeSelection(m_selection);

    this->setTitle("Deco Auto v3.1");

    // --- Resume de la selection ---
    auto info = Label::createRich(
        fmt::format("<cg>{}</c> blocs  <cr>{}</c> pics  <cy>{}</c> autres", m_info.solids, m_info.hazards, m_info.others),
        "chatFont.fnt"
    );
    info->setScale(0.6f);
    m_mainLayer->addChildAtPosition(info, Anchor::Top, {0.f, -40.f});

    // --- Styles ---
    for (int i = 0; i < 4; ++i) {
        auto spr = ButtonSprite::create(PRESET_NAMES[i], "goldFont.fnt", "GJ_button_04.png", 0.8f);
        spr->setScale(0.7f);
        m_presetSprites[i] = spr;
        auto btn = Button::createWithNode(spr, [this, i](Button*) {
            this->applyPreset(i);
        });
        m_mainLayer->addChildAtPosition(btn, Anchor::Center, {-156.f + i * 104.f, 98.f});
    }

    // --- Titres des colonnes ---
    auto decoTitle = Label::create("Deco", "goldFont.fnt");
    decoTitle->setScale(0.5f);
    m_mainLayer->addChildAtPosition(decoTitle, Anchor::Center, {-120.f, 74.f});
    auto fxTitle = Label::create("Effets", "goldFont.fnt");
    fxTitle->setScale(0.5f);
    m_mainLayer->addChildAtPosition(fxTitle, Anchor::Center, {100.f, 74.f});

    // --- Interrupteurs : 5 a gauche (deco), 5 a droite (effets) ---
    for (int i = 0; i < LAYERS; ++i) {
        float x = i < 5 ? -200.f : 20.f;
        float y = 54.f - (i < 5 ? i : i - 5) * 20.f;
        auto toggler = Toggler::createWithStandardSprites(0.5f, [this, i](Toggler*, bool on) {
            if (auto flag = this->layerFlag(i)) *flag = on;
            this->refreshTip();
        });
        m_toggles[i] = toggler;
        m_mainLayer->addChildAtPosition(toggler, Anchor::Center, {x, y});

        auto label = Label::create(LAYER_NAMES[i], "bigFont.fnt");
        label->setScale(0.32f);
        m_mainLayer->addChildAtPosition(label, Anchor::Center, {x + 14.f, y}, {0.f, 0.5f});
    }

    // --- Densite et vitesse ---
    m_densitySpr = ButtonSprite::create(DENSITY_NAMES[1], "bigFont.fnt", "GJ_button_05.png", 0.6f);
    m_densitySpr->setScale(0.55f);
    auto densityBtn = Button::createWithNode(m_densitySpr, [this](Button*) {
        m_opt.density = (m_opt.density + 1) % 3;
        this->updateLabels();
    });
    m_mainLayer->addChildAtPosition(densityBtn, Anchor::Center, {-100.f, -70.f});

    m_speedSpr = ButtonSprite::create(speedName(1), "bigFont.fnt", "GJ_button_05.png", 0.6f);
    m_speedSpr->setScale(0.55f);
    auto speedBtn = Button::createWithNode(m_speedSpr, [this](Button*) {
        m_speedIndex = (m_speedIndex + 1) % 5;
        this->updateLabels();
        this->refreshTip();
    });
    m_mainLayer->addChildAtPosition(speedBtn, Anchor::Center, {100.f, -70.f});

    // --- BPM ---
    auto minusSpr = ButtonSprite::create("-", "bigFont.fnt", "GJ_button_04.png", 0.6f);
    minusSpr->setScale(0.55f);
    auto minusBtn = Button::createWithNode(minusSpr, [this](Button*) {
        m_opt.bpm = std::max(60, m_opt.bpm - 5);
        this->updateLabels();
    });
    m_mainLayer->addChildAtPosition(minusBtn, Anchor::Center, {-65.f, -96.f});

    m_bpmLabel = Label::create("BPM : 140", "bigFont.fnt");
    m_bpmLabel->setScale(0.42f);
    m_mainLayer->addChildAtPosition(m_bpmLabel, Anchor::Center, {0.f, -96.f});

    auto plusSpr = ButtonSprite::create("+", "bigFont.fnt", "GJ_button_04.png", 0.6f);
    plusSpr->setScale(0.55f);
    auto plusBtn = Button::createWithNode(plusSpr, [this](Button*) {
        m_opt.bpm = std::min(300, m_opt.bpm + 5);
        this->updateLabels();
    });
    m_mainLayer->addChildAtPosition(plusBtn, Anchor::Center, {65.f, -96.f});

    // --- Indications (courtes) ---
    m_tip = Label::createRich("", "chatFont.fnt");
    m_tip->setMaxWidth(400.f / 0.5f);
    m_tip->setAlignment(Label::Alignment::Center);
    m_tip->setScale(0.5f);
    m_mainLayer->addChildAtPosition(m_tip, Anchor::Center, {0.f, -120.f});

    // --- Generer ---
    auto genSpr = ButtonSprite::create("Generer", "goldFont.fnt", "GJ_button_01.png", 0.9f);
    genSpr->setScale(0.9f);
    auto genBtn = Button::createWithNode(genSpr, [this](Button*) {
        this->onGenerate();
    });
    m_mainLayer->addChildAtPosition(genBtn, Anchor::Bottom, {0.f, 22.f});

    this->applyPreset(0);
    return true;
}

bool* DecoPopup::layerFlag(int index) {
    switch (index) {
        case 0: return &m_opt.contours;
        case 1: return &m_opt.structure;
        case 2: return &m_opt.details;
        case 3: return &m_opt.particles;
        case 4: return &m_opt.shapes;
        case 5: return &m_opt.beatFx;
        case 6: return &m_opt.parallax;
        case 7: return &m_opt.flash;
        case 8: return &m_opt.zoom;
        case 9: return &m_opt.entrance;
        case 10: return &m_opt.gradients;
        default: return nullptr;
    }
}

void DecoPopup::applyPreset(int preset) {
    m_preset = preset;
    m_opt.style = static_cast<deco::Style>(preset);
    for (int i = 0; i < LAYERS; ++i) {
        if (auto flag = layerFlag(i)) *flag = true;
    }
    m_opt.density = preset == 3 ? 2 : 1;
    if (preset == 2) m_opt.flash = m_opt.zoom = false; // pastel : plus doux

    for (int i = 0; i < 4; ++i) {
        if (m_presetSprites[i]) {
            m_presetSprites[i]->updateBGImage(i == preset ? "GJ_button_01.png" : "GJ_button_04.png");
        }
    }
    this->syncToggles();
    this->updateLabels();
    this->refreshTip();
}

void DecoPopup::syncToggles() {
    for (int i = 0; i < LAYERS; ++i) {
        auto flag = layerFlag(i);
        if (m_toggles[i] && flag) m_toggles[i]->setToggled(*flag, false);
    }
}

void DecoPopup::updateLabels() {
    if (m_densitySpr) m_densitySpr->setString(DENSITY_NAMES[m_opt.density]);
    if (m_speedSpr) m_speedSpr->setString(speedName(m_speedIndex));
    if (m_bpmLabel) m_bpmLabel->setText(fmt::format("BPM : {}", m_opt.bpm));
}

void DecoPopup::refreshTip() {
    if (!m_tip) return;
    std::string tip;
    double seconds = m_info.widthUnits / speedUnits(m_speedIndex);

    if (m_info.total == 0) {
        tip = "<cr>Rien n'est selectionne.</c>";
    }
    else if (m_info.solids == 0) {
        tip = "<cr>Aucun bloc solide</c> : selectionne aussi les blocs.";
    }
    else {
        tip = fmt::format("Section de ~{:.1f} s. Regle le <cy>BPM</c> et la <cy>vitesse</c>.", seconds);
    }
    tip += "\n<cl>Ctrl+Z enleve la deco.</c>";
    m_tip->setRichText(tip);
}

void DecoPopup::onGenerate() {
    m_opt.unitsPerSecond = speedUnits(m_speedIndex);
    auto result = applyDeco(m_ui, m_selection, m_opt);
    if (result.ok) {
        Notification::create(result.message, NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }
    else {
        Notification::create(result.message, NotificationIcon::Warning)->show();
    }
}
