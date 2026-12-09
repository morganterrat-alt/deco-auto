#include "DecoCatalog.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/ObjectToolbox.hpp>
#include <algorithm>
#include <cctype>
#include <string>

using namespace geode::prelude;

namespace {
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
        if (!toolbox) return out;

        int checked = 0;
        for (auto const& [id, frameRaw] : toolbox->m_allKeys) {
            if (id <= 0) continue;
            std::string frame = lower(frameRaw);
            if (frame.empty()) continue;
            // triggers et objets speciaux de l'editeur
            if (frame.rfind("edit_", 0) == 0) continue;
            if (hasAny(frame, {"trigger", "portal", "checkpoint", "collectible", "coin", "key_"})) continue;

            bool isDecoName = frame.rfind("d_", 0) == 0 || frame.find("/d_") != std::string::npos;
            bool glowWord = hasAny(frame, {"glow", "gradient", "light", "fade"});
            bool particleWord = hasAny(frame, {"ball", "circle", "dot", "star", "spark", "diamond", "bubble", "flake", "particle"});
            bool hangingWord = hasAny(frame, {"spike", "chain", "link", "vine", "icicle", "stalac"});
            bool shapeWord = hasAny(frame, {"cloud", "ring", "art", "wave", "swirl", "sun", "moon", "gear", "wheel", "planet"});
            if (!isDecoName && !glowWord && !particleWord && !hangingWord && !shapeWord) continue;

            // On cree l'objet pour verifier que le jeu le classe en Decoration :
            // seuls ces objets sont garantis sans hitbox.
            auto obj = GameObject::createWithKey(id);
            checked++;
            if (!obj) continue;
            if (obj->m_objectType != GameObjectType::Decoration) continue;

            auto size = obj->getContentSize();
            if (size.width < 2.f || size.height < 2.f) continue;
            deco::Asset a;
            a.id = id;
            a.w = size.width;
            a.h = size.height;
            a.pointy = hasAny(frame, {"spike", "icicle", "stalac"});
            double maxDim = std::max(a.w, a.h);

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

        log::info(
            "Catalogue deco : {} objets verifies, {} glows, {} particules, {} suspensions, {} formes",
            checked, out.glow.size(), out.particle.size(), out.hanging.size(), out.shape.size()
        );
        return out;
    }
}

deco::Assets const& getDecoCatalog() {
    static deco::Assets catalog = buildCatalog();
    return catalog;
}
