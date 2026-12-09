#include "DecoPopup.hpp"
#include "DecoCatalog.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

namespace {
    char const* PRESET_NAMES[4] = {"Neon", "Sombre", "Pastel", "Demon"};
    char const* LAYER_NAMES[6] = {"Glow", "Suspensions", "Particules", "Formes de fond", "Effets musique", "Degrades"};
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
    if (!Popup::init(420.f, 320.f)) return false;

    m_ui = ui;
    m_selection = CCArray::create();
    if (selection) m_selection->addObjectsFromArray(selection);
    m_opt = optionsFromSettings();
    m_info = analyzeSelection(m_selection);

    this->setTitle("Deco Auto v2.1");

    // --- Resume de la selection ---
    auto info = Label::createRich(
        fmt::format(
            "Selection : <cg>{}</c> blocs, <cr>{}</c> pics, <cy>{}</c> autres",
            m_info.solids, m_info.hazards, m_info.others
        ),
        "chatFont.fnt"
    );
    info->setScale(0.7f);
    m_mainLayer->addChildAtPosition(info, Anchor::Top, {0.f, -44.f});

    // --- Objets de deco trouves dans le jeu ---
    auto const& cat = getDecoCatalog();
    m_info2 = Label::createRich(
        fmt::format(
            "Objets deco du jeu : <cj>{}</c> glows, <cj>{}</c> particules, <cj>{}</c> suspensions, <cj>{}</c> formes",
            cat.glow.size(), cat.particle.size(), cat.hanging.size(), cat.shape.size()
        ),
        "chatFont.fnt"
    );
    m_info2->setScale(0.55f);
    if (cat.glow.empty() && cat.particle.empty() && cat.hanging.empty() && cat.shape.empty()) {
        m_info2->setRichText("<cr>Aucun objet deco trouve</c> : " + getDecoCatalogStats() + ". Envoie une capture !");
    }
    m_mainLayer->addChildAtPosition(m_info2, Anchor::Top, {0.f, -60.f});

    // --- Styles ---
    for (int i = 0; i < 4; ++i) {
        auto spr = ButtonSprite::create(PRESET_NAMES[i], "goldFont.fnt", "GJ_button_04.png", 0.8f);
        spr->setScale(0.7f);
        m_presetSprites[i] = spr;
        auto btn = Button::createWithNode(spr, [this, i](Button*) {
            this->applyPreset(i);
        });
        m_mainLayer->addChildAtPosition(btn, Anchor::Center, {-150.f + i * 100.f, 78.f});
    }

    // --- Couches (2 colonnes x 3 lignes) ---
    for (int i = 0; i < 6; ++i) {
        float x = (i % 2 == 0) ? -180.f : 20.f;
        float y = 46.f - (i / 2) * 26.f;
        auto toggler = Toggler::createWithStandardSprites(0.55f, [this, i](Toggler*, bool on) {
            this->setLayer(i, on);
            m_preset = -1;
            for (auto spr : m_presetSprites) {
                if (spr) spr->updateBGImage("GJ_button_04.png");
            }
            this->refreshTip();
        });
        m_toggles[i] = toggler;
        m_mainLayer->addChildAtPosition(toggler, Anchor::Center, {x, y});

        auto label = Label::create(LAYER_NAMES[i], "bigFont.fnt");
        label->setScale(0.38f);
        m_mainLayer->addChildAtPosition(label, Anchor::Center, {x + 16.f, y}, {0.f, 0.5f});
    }

    // --- Densite et vitesse ---
    m_densitySpr = ButtonSprite::create(DENSITY_NAMES[1], "bigFont.fnt", "GJ_button_05.png", 0.6f);
    m_densitySpr->setScale(0.6f);
    auto densityBtn = Button::createWithNode(m_densitySpr, [this](Button*) {
        m_opt.density = (m_opt.density + 1) % 3;
        this->updateLabels();
        this->refreshTip();
    });
    m_mainLayer->addChildAtPosition(densityBtn, Anchor::Center, {-95.f, -38.f});

    m_speedSpr = ButtonSprite::create(speedName(1), "bigFont.fnt", "GJ_button_05.png", 0.6f);
    m_speedSpr->setScale(0.6f);
    auto speedBtn = Button::createWithNode(m_speedSpr, [this](Button*) {
        m_speedIndex = (m_speedIndex + 1) % 5;
        this->updateLabels();
        this->refreshTip();
    });
    m_mainLayer->addChildAtPosition(speedBtn, Anchor::Center, {95.f, -38.f});

    // --- BPM ---
    auto minusSpr = ButtonSprite::create("-", "bigFont.fnt", "GJ_button_04.png", 0.6f);
    minusSpr->setScale(0.6f);
    auto minusBtn = Button::createWithNode(minusSpr, [this](Button*) {
        m_opt.bpm = std::max(60, m_opt.bpm - 5);
        this->updateLabels();
    });
    m_mainLayer->addChildAtPosition(minusBtn, Anchor::Center, {-70.f, -68.f});

    m_bpmLabel = Label::create("BPM : 140", "bigFont.fnt");
    m_bpmLabel->setScale(0.45f);
    m_mainLayer->addChildAtPosition(m_bpmLabel, Anchor::Center, {0.f, -68.f});

    auto plusSpr = ButtonSprite::create("+", "bigFont.fnt", "GJ_button_04.png", 0.6f);
    plusSpr->setScale(0.6f);
    auto plusBtn = Button::createWithNode(plusSpr, [this](Button*) {
        m_opt.bpm = std::min(300, m_opt.bpm + 5);
        this->updateLabels();
    });
    m_mainLayer->addChildAtPosition(plusBtn, Anchor::Center, {70.f, -68.f});

    // --- Indications ---
    m_tip = Label::createRich("", "chatFont.fnt");
    m_tip->setMaxWidth(390.f / 0.6f);
    m_tip->setAlignment(Label::Alignment::Center);
    m_tip->setScale(0.6f);
    m_mainLayer->addChildAtPosition(m_tip, Anchor::Center, {0.f, -100.f});

    // --- Generer ---
    auto genSpr = ButtonSprite::create("Generer", "goldFont.fnt", "GJ_button_01.png", 0.9f);
    auto genBtn = Button::createWithNode(genSpr, [this](Button*) {
        this->onGenerate();
    });
    m_mainLayer->addChildAtPosition(genBtn, Anchor::Bottom, {0.f, 24.f});

    this->applyPreset(0);
    return true;
}

void DecoPopup::setLayer(int index, bool on) {
    switch (index) {
        case 0: m_opt.glow = on; break;
        case 1: m_opt.hanging = on; break;
        case 2: m_opt.particles = on; break;
        case 3: m_opt.shapes = on; break;
        case 4: m_opt.animations = on; break;
        case 5: m_opt.gradients = on; break;
    }
}

void DecoPopup::applyPreset(int preset) {
    m_preset = preset;
    m_opt.style = static_cast<deco::Style>(preset);
    // Toutes les couches sont actives, seule la densite change
    m_opt.glow = m_opt.hanging = m_opt.particles = m_opt.shapes = true;
    m_opt.animations = m_opt.gradients = true;
    m_opt.density = preset == 3 ? 2 : 1;
    if (preset == 2) m_opt.hanging = false; // pastel : plus epure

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
    bool values[6] = {m_opt.glow, m_opt.hanging, m_opt.particles, m_opt.shapes, m_opt.animations, m_opt.gradients};
    for (int i = 0; i < 6; ++i) {
        if (m_toggles[i]) m_toggles[i]->setToggled(values[i], false);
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
        tip = "<cr>Rien n'est selectionne.</c> Ferme, selectionne ton gameplay puis reviens.";
    }
    else if (m_info.solids == 0 && (m_opt.glow || m_opt.hanging)) {
        tip = "<cr>Aucun bloc solide</c> : le glow et les suspensions auront peu d'effet.";
    }
    else {
        tip = fmt::format(
            "Section de ~{:.1f} s. Mets le <cy>BPM de ta musique</c> et la <cy>vitesse</c> de cette partie pour que les effets tombent en rythme.",
            seconds
        );
        if (m_opt.gradients) tip += " Les degrades changent aussi le fond et le sol.";
    }
    tip += "\n<cl>Ctrl+Z enleve la deco. Les couleurs de depart restent : change-les dans Color.</c>";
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
