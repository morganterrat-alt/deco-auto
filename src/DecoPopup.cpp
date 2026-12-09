#include "DecoPopup.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

namespace {
    char const* PRESET_NAMES[4] = {"Neon", "Structure", "Abstrait", "Demon"};
    char const* LAYER_NAMES[4] = {"Halo neon", "Piliers", "Particules", "Formes de fond"};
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
    if (!Popup::init(380.f, 290.f)) return false;

    m_ui = ui;
    // copie de la selection : elle reste valable meme si l'editeur la modifie
    m_selection = CCArray::create();
    if (selection) m_selection->addObjectsFromArray(selection);
    m_opt = optionsFromSettings();
    m_info = analyzeSelection(m_selection);

    this->setTitle("Deco Auto");

    // --- Resume de la selection ---
    auto info = Label::createRich(
        fmt::format(
            "Selection : <cg>{}</c> blocs, <cr>{}</c> pics, <cy>{}</c> autres  |  ~{:.1f} s de niveau",
            m_info.solids, m_info.hazards, m_info.others, m_info.seconds
        ),
        "chatFont.fnt"
    );
    info->setScale(0.7f);
    m_mainLayer->addChildAtPosition(info, Anchor::Top, {0.f, -48.f});

    // --- Styles predefinis ---
    for (int i = 0; i < 4; ++i) {
        auto spr = ButtonSprite::create(PRESET_NAMES[i], "goldFont.fnt", "GJ_button_04.png", 0.8f);
        spr->setScale(0.7f);
        m_presetSprites[i] = spr;
        auto btn = Button::createWithNode(spr, [this, i](Button*) {
            this->applyPreset(i);
        });
        m_mainLayer->addChildAtPosition(btn, Anchor::Center, {-132.f + i * 88.f, 72.f});
    }

    // --- Couches activables ---
    for (int i = 0; i < 4; ++i) {
        float x = (i % 2 == 0) ? -150.f : 25.f;
        float y = (i < 2) ? 32.f : 2.f;
        auto toggler = Toggler::createWithStandardSprites(0.6f, [this, i](Toggler*, bool on) {
            switch (i) {
                case 0: m_opt.halo = on; break;
                case 1: m_opt.pillars = on; break;
                case 2: m_opt.particles = on; break;
                case 3: m_opt.shapes = on; break;
            }
            m_preset = -1;
            for (auto spr : m_presetSprites) {
                if (spr) spr->updateBGImage("GJ_button_04.png");
            }
            this->refreshTip();
        });
        m_toggles[i] = toggler;
        m_mainLayer->addChildAtPosition(toggler, Anchor::Center, {x, y});

        auto label = Label::create(LAYER_NAMES[i], "bigFont.fnt");
        label->setScale(0.4f);
        m_mainLayer->addChildAtPosition(label, Anchor::Center, {x + 18.f, y}, {0.f, 0.5f});
    }

    // --- Densite ---
    m_densitySpr = ButtonSprite::create(DENSITY_NAMES[1], "bigFont.fnt", "GJ_button_05.png", 0.6f);
    m_densitySpr->setScale(0.7f);
    auto densityBtn = Button::createWithNode(m_densitySpr, [this](Button*) {
        m_opt.density = (m_opt.density + 1) % 3;
        this->updateDensityLabel();
        this->refreshTip();
    });
    m_mainLayer->addChildAtPosition(densityBtn, Anchor::Center, {0.f, -32.f});

    // --- Indications ---
    m_tip = Label::createRich("", "chatFont.fnt");
    m_tip->setMaxWidth(340.f / 0.65f);
    m_tip->setAlignment(Label::Alignment::Center);
    m_tip->setScale(0.65f);
    m_mainLayer->addChildAtPosition(m_tip, Anchor::Center, {0.f, -72.f});

    // --- Bouton generer ---
    auto genSpr = ButtonSprite::create("Generer", "goldFont.fnt", "GJ_button_01.png", 0.9f);
    auto genBtn = Button::createWithNode(genSpr, [this](Button*) {
        this->onGenerate();
    });
    m_mainLayer->addChildAtPosition(genBtn, Anchor::Bottom, {0.f, 26.f});

    this->applyPreset(0);
    return true;
}

void DecoPopup::applyPreset(int preset) {
    m_preset = preset;
    switch (preset) {
        case 0: // Neon
            m_opt.halo = true; m_opt.pillars = false; m_opt.particles = true; m_opt.shapes = false;
            m_opt.density = 1;
            break;
        case 1: // Structure
            m_opt.halo = true; m_opt.pillars = true; m_opt.particles = false; m_opt.shapes = false;
            m_opt.density = 1;
            break;
        case 2: // Abstrait
            m_opt.halo = false; m_opt.pillars = false; m_opt.particles = true; m_opt.shapes = true;
            m_opt.density = 1;
            break;
        default: // Demon
            m_opt.halo = true; m_opt.pillars = true; m_opt.particles = true; m_opt.shapes = true;
            m_opt.density = 2;
            break;
    }
    for (int i = 0; i < 4; ++i) {
        if (m_presetSprites[i]) {
            m_presetSprites[i]->updateBGImage(i == preset ? "GJ_button_01.png" : "GJ_button_04.png");
        }
    }
    this->syncToggles();
    this->updateDensityLabel();
    this->refreshTip();
}

void DecoPopup::syncToggles() {
    bool values[4] = {m_opt.halo, m_opt.pillars, m_opt.particles, m_opt.shapes};
    for (int i = 0; i < 4; ++i) {
        if (m_toggles[i]) m_toggles[i]->setToggled(values[i], false);
    }
}

void DecoPopup::updateDensityLabel() {
    if (m_densitySpr) m_densitySpr->setString(DENSITY_NAMES[m_opt.density]);
}

void DecoPopup::refreshTip() {
    if (!m_tip) return;
    int c = m_opt.colorBase;
    std::string tip;

    if (m_info.total == 0) {
        tip = "<cr>Rien n'est selectionne.</c> Ferme, selectionne ton gameplay (blocs + pics) puis reviens.";
    }
    else if (m_info.solids == 0 && (m_opt.halo || m_opt.pillars)) {
        tip = "<cr>Aucun bloc solide</c> dans la selection : le halo et les piliers auront peu d'effet.";
    }
    else {
        switch (m_preset) {
            case 0:
                tip = fmt::format("Canal <cy>{}</c> : couleur vive avec Blending. Canal <cy>{}</c> : blanc.", c, c + 1);
                break;
            case 1:
                tip = fmt::format("Canal <cy>{}</c> : couleur sombre proche du fond pour donner de la profondeur.", c + 2);
                break;
            case 2:
                tip = fmt::format("Canal <cy>{}</c> : opacite faible (20 a 40%) pour garder le gameplay lisible.", c + 3);
                break;
            case 3:
                tip = "Mode Demon : verifie que pics et orbes ressortent bien sur la deco.";
                break;
            default:
                tip = fmt::format("Canaux utilises : <cy>{}</c> halo, <cy>{}</c> particules, <cy>{}</c> piliers, <cy>{}</c> formes.", c, c + 1, c + 2, c + 3);
                break;
        }
        if (m_info.seconds > 20.0 && m_opt.density == 2) {
            tip += " <co>Longue selection en dense : pense a la limite d'objets.</c>";
        }
    }
    tip += "\n<cl>Ctrl+Z annule. La deco creee reste selectionnee.</c>";
    m_tip->setRichText(tip);
}

void DecoPopup::onGenerate() {
    auto result = applyDeco(m_ui, m_selection, m_opt);
    if (result.ok) {
        Notification::create(result.message, NotificationIcon::Success)->show();
        this->onClose(nullptr);
    }
    else {
        Notification::create(result.message, NotificationIcon::Warning)->show();
    }
}
