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

    // Un objet de deco du jeu (sans hitbox), avec la taille de son image.
    struct Asset {
        int id = 0;
        double w = 30, h = 30;
        bool pointy = false; // pic / epine : a retourner quand il pend
    };

    struct Assets {
        std::vector<Asset> glowEdge; // degrades lumineux droits (contours)
        std::vector<Asset> filler;   // blocs de deco pour la structure
        std::vector<Asset> hanging;  // chaines, epines qui pendent
        std::vector<Asset> topDetail;// herbe, petits details poses sur les blocs
        std::vector<Asset> particle; // petits objets dans l'air
        std::vector<Asset> sparkle;  // objets animes par le jeu (anneaux, boules qui tournent)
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
        // couches de deco
        bool contours = true;   // glows colles aux bords des blocs
        bool structure = true;  // remplissage / chaines sous les plateformes
        bool details = true;    // herbe et details sur le dessus des blocs
        bool particles = true;  // particules et objets animes dans l'air
        bool shapes = true;     // grandes formes de fond
        // effets
        bool beatFx = true;     // pulses au BPM, particules qui flottent, formes qui tournent
        bool flash = true;      // flash du fond + tremblement camera sur les temps forts
        bool entrance = true;   // la deco apparait en fondu en glissant
        bool parallax = true;   // le fond defile plus lentement (effet de profondeur)
        bool zoom = true;       // petit zoom camera sur les temps forts
        bool gradients = true;  // degrades de couleurs (deco + fond et sol)

        int density = 1;        // 0 legere, 1 normale, 2 dense
        int colorBase = 50;     // contours = base, particules +1, structure +2, formes +3, details +4, fond lointain +5
        std::vector<int> groups;// groupes libres fournis par l'editeur (animations)
        int bpm = 140;
        double unitsPerSecond = 311.58; // vitesse 1x
        int maxObjects = 5000;
        unsigned seed = 1;
    };

    struct Result {
        std::vector<ObjEntry> objects;
        std::vector<StartColor> startColors;
        int contours = 0, structure = 0, details = 0, particles = 0, shapes = 0, triggers = 0;
        int farShapes = 0, floaters = 0;
        int skippedOverlap = 0;
        bool capped = false;
    };

    Result generate(std::vector<SourceObj> const& src, Assets const& assets, Options const& opt);

    // Palette du style (4 couleurs).
    std::vector<RGB> paletteFor(Style style);

    // Nombre de groupes que generate() peut utiliser au maximum.
    constexpr int MAX_GROUPS = 34;

    // Echelle d'un objet lue dans sa chaine (128/129 en 2.2, 32 en legacy).
    double entryScaleX(ObjEntry const& e);
    double entryScaleY(ObjEntry const& e);
}
