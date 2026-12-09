#pragma once

// Logique pure de generation de deco : aucune dependance a Geode ou au jeu.
// Tout se passe dans l'espace de coordonnees des "chaines d'objets" de GD
// (format copier/coller : "1,ID,2,X,3,Y,...;1,ID,...").
// Les numeros de proprietes viennent des bindings Geode de GD 2.2091.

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
        Kind kind = Kind::Other;
        double x = 0, y = 0;           // centre (espace chaine)
        double halfW = 15, halfH = 15; // demi-taille approximative
    };

    // Un objet de deco du jeu (verifie sans hitbox), avec sa taille d'origine.
    struct Asset {
        int id = 0;
        double w = 30, h = 30;
        bool pointy = false; // pic / stalactite : a retourner quand il pend
    };

    struct Assets {
        std::vector<Asset> glow;     // halos lumineux, degrades
        std::vector<Asset> particle; // petits objets
        std::vector<Asset> hanging;  // pics, chaines... qui pendent sous les plateformes
        std::vector<Asset> shape;    // grandes formes de fond
    };

    struct RGB {
        int r = 255, g = 255, b = 255;
    };

    // Couleur de depart a appliquer a un canal du niveau.
    struct StartColor {
        int channel = 0;
        RGB color;
        bool blending = false;
        double opacity = 1.0;
    };

    enum class Style { Neon = 0, Sombre = 1, Pastel = 2, Demon = 3 };

    struct Options {
        Style style = Style::Neon;
        bool glow = true;
        bool hanging = true;
        bool particles = true;
        bool shapes = true;
        bool animations = true; // pulses au BPM + mouvements
        bool gradients = true;  // degrades de couleurs (deco + fond et sol)
        int density = 1;        // 0 legere, 1 normale, 2 dense
        int colorBase = 50;     // glow = base, particules = +1, suspensions = +2, formes = +3
        int groupParticles = 0; // groupes pour les animations (0 = pas d'animation)
        int groupShapes = 0;
        int bpm = 140;
        double unitsPerSecond = 311.58; // vitesse 1x
        int maxObjects = 4000;
        unsigned seed = 1;
    };

    struct Result {
        std::vector<ObjEntry> objects;
        std::vector<StartColor> startColors;
        int glow = 0, hanging = 0, particles = 0, shapes = 0, triggers = 0;
        bool capped = false;
    };

    Result generate(std::vector<SourceObj> const& src, Assets const& assets, Options const& opt);

    // Palette du style (4 couleurs) : utile aussi pour l'interface.
    std::vector<RGB> paletteFor(Style style);

    // Echelle d'un objet lue dans sa chaine (128/129 en 2.2, 32 en legacy).
    double entryScaleX(ObjEntry const& e);
    double entryScaleY(ObjEntry const& e);
}
