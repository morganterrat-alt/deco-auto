#include "DecoAction.hpp"

#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GameObject.hpp>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <limits>

using namespace geode::prelude;

namespace {
    // Vitesse 1x de GD : ~311.58 unites par seconde (30 unites = 1 bloc)
    constexpr double SPEED_1X = 311.58;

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
    if (maxX >= minX) {
        info.lengthBlocks = (maxX - minX) / 30.0 + 1.0;
        info.seconds = (maxX - minX + 30.0) / SPEED_1X;
    }
    return info;
}

deco::Options optionsFromSettings() {
    auto mod = Mod::get();
    deco::Options opt;
    opt.colorBase = (int)mod->getSettingValue<int64_t>("color-base");
    opt.group = (int)mod->getSettingValue<int64_t>("deco-group");
    opt.particleID = (int)mod->getSettingValue<int64_t>("particle-id");
    opt.pillarID = (int)mod->getSettingValue<int64_t>("pillar-id");
    opt.shapeID = (int)mod->getSettingValue<int64_t>("shape-id");
    opt.maxObjects = (int)mod->getSettingValue<int64_t>("max-objects");
    return opt;
}

ApplyResult applyDeco(EditorUI* ui, CCArray* selection, deco::Options opt) {
    ApplyResult out;
    if (!ui || !selection || selection->count() == 0) {
        out.message = "Selectionne d'abord une partie de ton gameplay.";
        return out;
    }

    // Objets utiles (on ignore les triggers)
    std::vector<GameObject*> objs;
    for (auto obj : CCArrayExt<GameObject*>(selection)) {
        if (!isTrigger(obj)) objs.push_back(obj);
    }
    if (objs.empty()) {
        out.message = "La selection ne contient que des triggers.";
        return out;
    }

    auto arr = CCArray::create();
    for (auto obj : objs) arr->addObject(obj);

    // Copie des objets au format chaine (comme Ctrl+C)
    std::string copied = ui->copyObjects(arr, true, false);
    auto entries = deco::parseObjects(copied);
    if (entries.empty()) {
        out.message = "Impossible de lire la selection.";
        return out;
    }

    // Decalage entre la position reelle des objets et celle de la chaine.
    // On compare les minimums, ce qui ne depend pas de l'ordre des objets.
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
            double d = ddx * ddx + ddy * ddy;
            if (d < bestDist) {
                bestDist = d;
                best = (int)i;
            }
        }
        if (best < 0) continue;
        used[best] = true;

        deco::SourceObj s;
        s.entry = entries[best];
        s.kind = kindOf(obj);
        s.x = s.entry.getNum("2", 0);
        s.y = s.entry.getNum("3", 0);
        s.halfW = 15.0 * std::abs(deco::entryScaleX(s.entry));
        s.halfH = 15.0 * std::abs(deco::entryScaleY(s.entry));
        src.push_back(std::move(s));
    }
    if (src.empty()) {
        out.message = "Impossible d'analyser la selection.";
        return out;
    }

    opt.seed = (unsigned)std::time(nullptr) ^ (unsigned)(src.size() * 2654435761u);
    auto res = deco::generate(src, opt);
    if (res.objects.empty()) {
        out.message = "Rien a generer : active au moins une couche de deco.";
        return out;
    }

    // Collage en une seule action annulable
    auto pasted = ui->pasteObjects(deco::buildString(res.objects), true, false);
    if (!pasted || pasted->count() == 0) {
        out.message = "Le jeu a refuse de coller la deco.";
        return out;
    }

    // Toute la deco devient non touchable : elle ne change jamais le gameplay.
    double minIX = 1e18, minIY = 1e18;
    for (auto const& e : res.objects) {
        minIX = std::min(minIX, e.getNum("2", 0));
        minIY = std::min(minIY, e.getNum("3", 0));
    }
    double minPX = 1e18, minPY = 1e18;
    for (auto obj : CCArrayExt<GameObject*>(pasted)) {
        obj->m_isNoTouch = true;
        auto p = obj->getPosition();
        minPX = std::min(minPX, (double)p.x);
        minPY = std::min(minPY, (double)p.y);
    }

    // Si le jeu a recentre le collage, on remet la deco a sa place.
    double fixX = (minIX + dx) - minPX;
    double fixY = (minIY + dy) - minPY;
    if (std::abs(fixX) > 1.0 || std::abs(fixY) > 1.0) {
        for (auto obj : CCArrayExt<GameObject*>(pasted)) {
            ui->moveObject(obj, ccp((float)fixX, (float)fixY));
        }
    }

    // On selectionne la deco creee : Suppr pour l'enlever, ou Ctrl+Z.
    ui->deselectAll();
    ui->selectObjects(pasted, true);
    ui->updateButtons();
    ui->updateObjectInfoLabel();

    out.ok = true;
    out.stats = res;
    out.message = fmt::format(
        "{} objets de deco ajoutes{}",
        pasted->count(),
        res.capped ? " (limite atteinte)" : ""
    );
    return out;
}
