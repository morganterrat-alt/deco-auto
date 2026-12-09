#include "DecoCatalog.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <map>
#include <vector>

using namespace geode::prelude;

// Objets de deco choisis a la main pour chaque style. Tous sont des objets
// "d_..." (decoration) de la table ID -> image de GD 2.2081 / 2.2091 : ils n'ont
// pas de hitbox. On ne lit dans le jeu que la taille de leur image.

namespace {
    const std::vector<int> POINTY = {
        18, 19, 20, 21,                     // d_spikes
        123, 124, 125, 126, 127, 128,       // d_thorn
        461, 462, 463, 464, 465, 466,       // d_thorn
        151, 152, 153,                      // d_spikeart
        419, 420,                           // d_spikeWave
    };

    struct StyleIds {
        std::vector<int> glowEdge, filler, hanging, topDetail, particle, sparkle, shape;
    };

    StyleIds idsFor(deco::Style style) {
        // objets animes par le jeu : anneaux qui clignotent, boules qui tournent, anneaux qui s'effacent
        std::vector<int> sparkles = {1019, 1020, 1021, 375, 376, 377, 378, 1831, 1832, 1833, 1834};
        switch (style) {
            case deco::Style::Neon:
                return {
                    {503},                                              // degrade droit
                    {916, 917},                                         // blocs blancs (colores)
                    {106, 107, 498, 499, 110, 237, 238, 239},           // chaines
                    {940, 941, 942},                                    // petits details
                    {1764, 1765, 1766, 1767, 1768, 236, 497},           // petites boules, cercles
                    sparkles,
                    {1525, 1526, 1527, 1528, 997, 998, 999, 1000, 1058, 1059, 1060, 1061, 1752},
                };
            case deco::Style::Sombre:
                return {
                    {1011},
                    {113, 114, 115},                                    // briques
                    {123, 124, 125, 126, 127, 128, 18, 19, 20, 21},     // epines, pics
                    {406, 407, 408},                                    // herbe
                    {50, 51, 52, 53, 54, 1764, 1765},
                    {375, 376, 377, 378},
                    {85, 86, 87, 97, 137, 138, 139, 154, 155, 156, 180, 181, 182},
                };
            case deco::Style::Pastel:
                return {
                    {503},
                    {916, 917},
                    {237, 238, 239, 240, 241},
                    {406, 407, 408, 414, 906, 940, 941, 942},           // herbe et fleurs
                    {1764, 1765, 1766, 1767, 1768, 50, 51, 52, 236, 497},
                    {1831, 1832, 1833, 1834},
                    {48, 49, 129, 130, 131, 222, 223, 224, 936, 937, 938},
                };
            case deco::Style::Demon:
            default:
                return {
                    {503, 1011},
                    {916, 917},
                    {18, 19, 20, 21, 123, 124, 125, 151, 152, 153},
                    {940, 941, 942},
                    {150, 1764, 1765, 1766, 236},
                    {1019, 1020, 1021, 1831, 1832},
                    {154, 155, 156, 85, 86, 87, 419, 420},
                };
        }
    }

    bool isPointy(int id) {
        for (int p : POINTY)
            if (p == id) return true;
        return false;
    }

    // Taille de l'image de l'objet (lue une fois dans le jeu)
    deco::Asset makeAsset(int id) {
        static std::map<int, deco::Asset> cache;
        if (auto it = cache.find(id); it != cache.end()) return it->second;

        deco::Asset a;
        a.id = id;
        a.pointy = isPointy(id);
        if (auto obj = GameObject::createWithKey(id)) {
            auto size = obj->getContentSize();
            if (size.width >= 2.f && size.height >= 2.f) {
                a.w = size.width;
                a.h = size.height;
            }
        }
        cache[id] = a;
        return a;
    }

    void fill(std::vector<deco::Asset>& out, std::vector<int> const& ids) {
        for (int id : ids) out.push_back(makeAsset(id));
    }

    deco::Assets build(deco::Style style) {
        deco::Assets out;
        auto ids = idsFor(style);
        fill(out.glowEdge, ids.glowEdge);
        fill(out.filler, ids.filler);
        fill(out.hanging, ids.hanging);
        fill(out.topDetail, ids.topDetail);
        fill(out.particle, ids.particle);
        fill(out.sparkle, ids.sparkle);
        fill(out.shape, ids.shape);
        log::info("Catalogue deco style {} pret", (int)style);
        return out;
    }
}

deco::Assets const& getDecoCatalog(deco::Style style) {
    static std::map<int, deco::Assets> catalogs;
    int key = (int)style;
    auto it = catalogs.find(key);
    if (it == catalogs.end()) {
        it = catalogs.emplace(key, build(style)).first;
    }
    return it->second;
}
