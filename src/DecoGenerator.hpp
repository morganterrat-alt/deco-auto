#pragma once

// Logique pure de generation de deco : aucune dependance a Geode ou au jeu.
// Tout se passe dans l'espace de coordonnees des "chaines d'objets" de GD
// (format copier/coller : "1,ID,2,X,3,Y,...;1,ID,...").

#include <string>
#include <utility>
#include <vector>

namespace deco {

    // Un objet sous forme de paires cle/valeur, dans l'ordre d'origine.
    struct ObjEntry {
        std::vector<std::pair<std::string, std::string>> kv;

        std::string get(std::string const& key, std::string const& def = "") const;
        double getNum(std::string const& key, double def) const;
        void set(std::string const& key, std::string const& value);
        void erase(std::string const& key);
        std::string serialize() const;
    };

    std::vector<ObjEntry> parseObjects(std::string const& str);
    std::string buildString(std::vector<ObjEntry> const& objects);

    enum class Kind { Solid, Hazard, Other };

    struct SourceObj {
        ObjEntry entry; // chaine de l'objet de gameplay d'origine
        Kind kind = Kind::Other;
        double x = 0, y = 0;         // centre (espace chaine)
        double halfW = 15, halfH = 15; // demi-taille approximative
    };

    struct Options {
        bool halo = true;
        bool pillars = true;
        bool particles = true;
        bool shapes = false;
        int density = 1; // 0 legere, 1 normale, 2 dense
        int colorBase = 50; // halo = base, particules = base+1, piliers = base+2, formes = base+3
        int group = 0;      // 0 = pas de groupe
        int particleID = 1;
        int pillarID = 1;
        int shapeID = 1;
        int maxObjects = 3000;
        unsigned seed = 1;
    };

    struct Result {
        std::vector<ObjEntry> objects;
        int halo = 0, pillars = 0, particles = 0, shapes = 0;
        bool capped = false;
    };

    Result generate(std::vector<SourceObj> const& src, Options const& opt);

    // Echelle d'un objet lue dans sa chaine (128/129 en 2.2, 32 en legacy).
    double entryScaleX(ObjEntry const& e);
    double entryScaleY(ObjEntry const& e);
}
