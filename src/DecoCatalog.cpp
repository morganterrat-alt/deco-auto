#include "DecoCatalog.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <map>
#include <vector>

using namespace geode::prelude;

// Pourquoi une liste fixe : les versions 2.0 et 2.1 essayaient de reconnaitre la
// deco en creant chaque objet et en lisant son type. Mais un objet cree hors du
// niveau n'a pas encore son type (il est regle quand le niveau le charge), donc
// rien n'etait reconnu. Ici on utilise directement les IDs des objets "d_..."
// (decoration) du jeu, verifies dans la table ID -> image de GD 2.2081 / 2.2091.

namespace {
    // Glows / degrades lumineux (d_gradient, d_gradient_b, d_gradient_c)
    const std::vector<int> GLOWS = {
        503, 504, 505, 1273, 1274, 1291,
        1009, 1010, 1271, 1272, 1292,
        1011, 1012, 1013, 1269, 1270, 1293,
    };

    // Objets pointus (pics et epines de deco) : retournes quand ils pendent
    const std::vector<int> POINTY = {
        18, 19, 20, 21,                     // d_spikes
        123, 124, 125, 126, 127, 128,       // d_thorn
        461, 462, 463, 464, 465, 466,       // d_thorn
        151, 152, 153,                      // d_spikeart
        419, 420,                           // d_spikeWave
    };

    struct StyleIds {
        std::vector<int> particle;
        std::vector<int> hanging;
        std::vector<int> shape;
    };

    StyleIds idsFor(deco::Style style) {
        switch (style) {
            case deco::Style::Neon:
                return {
                    {1764, 1765, 1766, 1767, 1768, 236, 497},          // petites boules, cercles
                    {106, 107, 498, 499, 110, 237, 238, 239},          // chaines
                    {1525, 1526, 1527, 1528, 997, 998, 999, 1000,      // carres, anneaux
                     1058, 1059, 1060, 1061, 1752},                    // spirales
                };
            case deco::Style::Sombre:
                return {
                    {50, 51, 52, 53, 54, 1764, 1765},                  // boules
                    {123, 124, 125, 126, 127, 128, 18, 19, 20, 21},    // epines, pics
                    {85, 86, 87, 97, 137, 138, 139,                    // engrenages, roues
                     154, 155, 156, 180, 181, 182},                    // roues a pics
                };
            case deco::Style::Pastel:
                return {
                    {1764, 1765, 1766, 1767, 1768, 50, 51, 52, 236, 497},
                    {237, 238, 239, 240, 241},                         // chaines legeres
                    {48, 49, 129, 130, 131, 222, 223, 224, 936, 937, 938}, // nuages
                };
            case deco::Style::Demon:
            default:
                return {
                    {150, 1764, 1765, 1766, 236},                      // croix, boules
                    {18, 19, 20, 21, 123, 124, 125, 151, 152, 153},    // pics, epines
                    {154, 155, 156, 1019, 1020, 1021, 85, 86, 87},     // roues a pics, anneaux
                };
        }
    }

    bool isPointy(int id) {
        for (int p : POINTY)
            if (p == id) return true;
        return false;
    }

    // Taille du sprite de l'objet (lue une fois dans le jeu)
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
        fill(out.glow, GLOWS);
        fill(out.particle, ids.particle);
        fill(out.hanging, ids.hanging);
        fill(out.shape, ids.shape);
        log::info(
            "Catalogue deco style {} : {} glows, {} particules, {} suspensions, {} formes",
            (int)style, out.glow.size(), out.particle.size(), out.hanging.size(), out.shape.size()
        );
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
