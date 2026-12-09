#include "DecoCatalog.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/ObjectToolbox.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

using namespace geode::prelude;

namespace {
    std::string g_stats = "catalogue pas encore construit";

    std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        return s;
    }

    bool hasAny(std::string const& s, std::initializer_list<char const*> words) {
        for (auto w : words) {
            if (s.find(w) != std::string::npos) return true;
        }
        return false;
    }

    deco::Assets buildCatalog() {
        deco::Assets out;
        // reserve (pas de nom "small" : c'est une macro Windows)
        std::vector<deco::Asset> smallList, mediumList, bigList;

        auto toolbox = ObjectToolbox::sharedState();
        if (!toolbox) {
            g_stats = "ObjectToolbox introuvable";
            return out;
        }

        int withFrame = 0, created = 0, decoType = 0, decoFlag = 0, kept = 0;

        // On parcourt tous les IDs possibles et on demande au jeu le nom de
        // l'image de chacun (sans dependre d'une liste interne).
        for (int id = 1; id <= 5000; ++id) {
            char const* raw = toolbox->intKeyToFrame(id);
            if (!raw || !raw[0]) continue;
            std::string frame = lower(raw);
            withFrame++;

            // triggers et objets speciaux de l'editeur
            if (frame.rfind("edit_", 0) == 0) continue;
            if (hasAny(frame, {"trigger", "portal", "checkpoint", "collectible", "coin", "key_", "pixelart", "pixelb"})) continue;

            auto obj = GameObject::createWithKey(id);
            if (!obj) continue;
            created++;

            // Deco = type Decoration pour le jeu, ou drapeau "decoration" interne.
            // Ces objets n'ont pas de hitbox.
            bool isType = obj->m_objectType == GameObjectType::Decoration;
            bool isFlag = obj->m_isDecoration || obj->m_isDecoration2;
            if (isType) decoType++;
            if (isFlag) decoFlag++;
            if (!isType && !isFlag) continue;

            auto size = obj->getContentSize();
            if (size.width < 2.f || size.height < 2.f) continue;

            deco::Asset a;
            a.id = id;
            a.w = size.width;
            a.h = size.height;
            a.pointy = hasAny(frame, {"spike", "icicle", "stalac", "thorn"});
            double maxDim = std::max(a.w, a.h);
            kept++;

            bool glowWord = hasAny(frame, {"glow", "gradient", "light", "fade", "shine"});
            bool particleWord = hasAny(frame, {"ball", "circle", "dot", "star", "spark", "diamond", "bubble", "flake", "particle"});
            bool hangingWord = hasAny(frame, {"spike", "chain", "link", "vine", "icicle", "stalac", "thorn", "grass"});
            bool shapeWord = hasAny(frame, {"cloud", "ring", "wave", "swirl", "sun", "moon", "gear", "wheel", "planet"});

            if (glowWord) out.glow.push_back(a);
            else if (hangingWord && maxDim <= 60) out.hanging.push_back(a);
            else if (particleWord && maxDim <= 40) out.particle.push_back(a);
            else if (shapeWord || maxDim >= 60) out.shape.push_back(a);

            if (maxDim <= 24) smallList.push_back(a);
            else if (maxDim >= 60) bigList.push_back(a);
            else mediumList.push_back(a);
        }

        // Si une categorie est vide, on se rabat sur des objets deco de la bonne taille.
        if (out.particle.empty()) out.particle = smallList;
        if (out.shape.empty()) out.shape = bigList;
        if (out.hanging.empty()) {
            for (auto const& a : mediumList)
                if (a.pointy) out.hanging.push_back(a);
        }
        if (out.glow.empty()) {
            // a defaut de vrais glows : des objets deco moyens et ronds
            for (auto const& a : mediumList)
                if (std::abs(a.w - a.h) < 4) out.glow.push_back(a);
        }

        g_stats = fmt::format(
            "{} IDs, {} crees, {} type deco, {} drapeau deco, {} gardes",
            withFrame, created, decoType, decoFlag, kept
        );
        log::info(
            "Catalogue deco : {} | {} glows, {} particules, {} suspensions, {} formes",
            g_stats, out.glow.size(), out.particle.size(), out.hanging.size(), out.shape.size()
        );
        return out;
    }
}

deco::Assets const& getDecoCatalog() {
    static deco::Assets catalog = buildCatalog();
    return catalog;
}

std::string const& getDecoCatalogStats() {
    getDecoCatalog();
    return g_stats;
}
