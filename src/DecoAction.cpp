#include "DecoAction.hpp"
#include "DecoCatalog.hpp"

#include <Geode/binding/ColorAction.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GJEffectManager.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/LevelSettingsObject.hpp>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <limits>
#include <unordered_set>

using namespace geode::prelude;

namespace {
    deco::Kind kindOf(GameObject* obj) {
        if (obj->m_isNoTouch) return deco::Kind::Other; // deja de la deco
        switch (obj->m_objectType) {
            case GameObjectType::Solid:
            case GameObjectType::Slope:
                return deco::Kind::Solid;
            case GameObjectType::Hazard:
                return deco::Kind::Hazard;
            default:
                return deco::Kind::Other;
        }
    }

    bool isTrigger(GameObject* obj) {
        return obj->m_objectType == GameObjectType::Modifier;
    }

    void setColor(ColorAction* action, deco::StartColor const& c) {
        if (!action) return;
        ccColor3B col = {(GLubyte)c.color.r, (GLubyte)c.color.g, (GLubyte)c.color.b};
        action->m_color = col;
        action->m_fromColor = col;
        action->m_toColor = col;
        action->m_blending = c.blending;
        action->m_playerColor = 0;
        action->m_copyID = 0;
        action->m_currentOpacity = (float)c.opacity;
        action->m_fromOpacity = (float)c.opacity;
        action->m_toOpacity = (float)c.opacity;
    }

    // Couleurs de depart du niveau (comme dans le menu Color de l'editeur)
    void applyStartColors(LevelEditorLayer* layer, std::vector<deco::StartColor> const& colors) {
        if (!layer) return;
        for (auto const& c : colors) {
            if (layer->m_levelSettings && layer->m_levelSettings->m_effectManager) {
                setColor(layer->m_levelSettings->m_effectManager->getColorAction(c.channel), c);
            }
            if (layer->m_effectManager) {
                setColor(layer->m_effectManager->getColorAction(c.channel), c);
            }
        }
        layer->updateLevelColors();
    }
}

double speedUnits(int speedIndex) {
    switch (speedIndex) {
        case 0: return 251.16; // 0.5x
        case 2: return 387.42; // 2x
        case 3: return 468.0;  // 3x
        case 4: return 576.0;  // 4x
        default: return 311.58; // 1x
    }
}

char const* speedName(int speedIndex) {
    switch (speedIndex) {
        case 0: return "Vitesse : 0.5x";
        case 2: return "Vitesse : 2x";
        case 3: return "Vitesse : 3x";
        case 4: return "Vitesse : 4x";
        default: return "Vitesse : 1x";
    }
}

SelectionInfo analyzeSelection(CCArray* selection) {
    SelectionInfo info;
    if (!selection) return info;
    float minX = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    for (auto obj : CCArrayExt<GameObject*>(selection)) {
        info.total++;
        if (isTrigger(obj)) continue;
        switch (kindOf(obj)) {
            case deco::Kind::Solid: info.solids++; break;
            case deco::Kind::Hazard: info.hazards++; break;
            default: info.others++; break;
        }
        auto pos = obj->getPosition();
        minX = std::min(minX, pos.x);
        maxX = std::max(maxX, pos.x);
    }
    if (maxX >= minX) info.widthUnits = maxX - minX + 30.0;
    return info;
}

deco::Options optionsFromSettings() {
    auto mod = Mod::get();
    deco::Options opt;
    opt.colorBase = (int)mod->getSettingValue<int64_t>("color-base");
    opt.maxObjects = (int)mod->getSettingValue<int64_t>("max-objects");
    opt.bpm = (int)mod->getSettingValue<int64_t>("default-bpm");
    return opt;
}

ApplyResult applyDeco(EditorUI* ui, CCArray* selection, deco::Options opt) {
    ApplyResult out;
    if (!ui || !ui->m_editorLayer || !selection || selection->count() == 0) {
        out.message = "Selectionne d'abord une partie de ton gameplay.";
        return out;
    }

    std::vector<GameObject*> objs;
    for (auto obj : CCArrayExt<GameObject*>(selection)) {
        if (!isTrigger(obj)) objs.push_back(obj);
    }
    if (objs.empty()) {
        out.message = "La selection ne contient que des triggers.";
        return out;
    }

    auto const& assets = getDecoCatalog();
    if (assets.glow.empty() && assets.particle.empty() && assets.hanging.empty() && assets.shape.empty()) {
        out.message = "Aucun objet de deco trouve (" + getDecoCatalogStats() + ")";
        return out;
    }

    // Positions au format chaine (comme Ctrl+C), pour placer la deco
    // dans le meme espace que le copier / coller du jeu.
    auto arr = CCArray::create();
    for (auto obj : objs) arr->addObject(obj);
    auto entries = deco::parseObjects(ui->copyObjects(arr, true, false));
    if (entries.empty()) {
        out.message = "Impossible de lire la selection.";
        return out;
    }

    // Decalage entre la position reelle et celle de la chaine (via les minimums,
    // ce qui ne depend pas de l'ordre des objets).
    double minAX = 1e18, minAY = 1e18, minSX = 1e18, minSY = 1e18;
    for (auto obj : objs) {
        auto p = obj->getPosition();
        minAX = std::min(minAX, (double)p.x);
        minAY = std::min(minAY, (double)p.y);
    }
    for (auto const& e : entries) {
        minSX = std::min(minSX, e.getNum("2", 0));
        minSY = std::min(minSY, e.getNum("3", 0));
    }
    double dx = minAX - minSX;
    double dy = minAY - minSY;

    // Associe chaque objet a sa chaine (meme ID, position la plus proche)
    std::vector<bool> used(entries.size(), false);
    std::vector<deco::SourceObj> src;
    for (auto obj : objs) {
        auto p = obj->getPosition();
        double ex = p.x - dx, ey = p.y - dy;
        int best = -1;
        double bestDist = 1e18;
        for (size_t i = 0; i < entries.size(); ++i) {
            if (used[i]) continue;
            if ((int)entries[i].getNum("1", -1) != obj->m_objectID) continue;
            double ddx = entries[i].getNum("2", 0) - ex;
            double ddy = entries[i].getNum("3", 0) - ey;
            double dist = ddx * ddx + ddy * ddy;
            if (dist < bestDist) {
                bestDist = dist;
                best = (int)i;
            }
        }
        if (best < 0) continue;
        used[best] = true;

        auto const& e = entries[best];
        deco::SourceObj s;
        s.kind = kindOf(obj);
        s.x = e.getNum("2", 0);
        s.y = e.getNum("3", 0);
        s.halfW = 15.0 * std::abs(deco::entryScaleX(e));
        s.halfH = 15.0 * std::abs(deco::entryScaleY(e));
        src.push_back(s);
    }
    if (src.empty()) {
        out.message = "Impossible d'analyser la selection.";
        return out;
    }

    // Groupes libres pour animer particules et formes
    if (opt.animations) {
        std::unordered_set<int> taken;
        opt.groupParticles = ui->m_editorLayer->getNextFreeGroupID(taken);
        taken.insert(opt.groupParticles);
        opt.groupShapes = ui->m_editorLayer->getNextFreeGroupID(taken);
        if (opt.groupShapes == opt.groupParticles) opt.groupShapes = opt.groupParticles + 1;
    }

    opt.seed = (unsigned)std::time(nullptr) ^ (unsigned)(src.size() * 2654435761u);
    auto res = deco::generate(src, assets, opt);
    if (res.objects.empty()) {
        out.message = "Rien a generer : active au moins une couche de deco.";
        return out;
    }

    auto pasted = ui->pasteObjects(deco::buildString(res.objects), true, false);
    if (!pasted || pasted->count() == 0) {
        out.message = "Le jeu a refuse de coller la deco.";
        return out;
    }

    // Securite : tout ce qui n'est pas un trigger est rendu non touchable.
    double minIX = 1e18, minIY = 1e18;
    for (auto const& e : res.objects) {
        minIX = std::min(minIX, e.getNum("2", 0));
        minIY = std::min(minIY, e.getNum("3", 0));
    }
    double minPX = 1e18, minPY = 1e18;
    for (auto obj : CCArrayExt<GameObject*>(pasted)) {
        if (!isTrigger(obj)) obj->m_isNoTouch = true;
        auto p = obj->getPosition();
        minPX = std::min(minPX, (double)p.x);
        minPY = std::min(minPY, (double)p.y);
    }

    // Si le jeu a recentre le collage, on remet tout a sa place.
    double fixX = (minIX + dx) - minPX;
    double fixY = (minIY + dy) - minPY;
    if (std::abs(fixX) > 1.0 || std::abs(fixY) > 1.0) {
        for (auto obj : CCArrayExt<GameObject*>(pasted)) {
            ui->moveObject(obj, ccp((float)fixX, (float)fixY));
        }
    }

    applyStartColors(ui->m_editorLayer, res.startColors);

    ui->deselectAll();
    ui->selectObjects(pasted, true);
    ui->updateButtons();
    ui->updateObjectInfoLabel();

    out.ok = true;
    out.stats = res;
    out.message = fmt::format(
        "{} objets de deco + {} triggers ajoutes{}",
        res.glow + res.hanging + res.particles + res.shapes,
        res.triggers,
        res.capped ? " (limite atteinte)" : ""
    );
    return out;
}
