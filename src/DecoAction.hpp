#pragma once

#include "DecoGenerator.hpp"
#include <Geode/Geode.hpp>

struct SelectionInfo {
    int total = 0;
    int solids = 0;
    int hazards = 0;
    int others = 0;
    double lengthBlocks = 0; // largeur de la selection en blocs
    double seconds = 0;      // duree approximative a vitesse 1x
};

// Analyse la selection pour afficher des indications.
SelectionInfo analyzeSelection(cocos2d::CCArray* selection);

struct ApplyResult {
    bool ok = false;
    std::string message;
    deco::Result stats;
};

// Genere la deco autour des objets selectionnes et l'ajoute au niveau
// (une seule action annulable avec Ctrl+Z).
ApplyResult applyDeco(EditorUI* ui, cocos2d::CCArray* selection, deco::Options opt);

// Lit les reglages du mod dans des Options.
deco::Options optionsFromSettings();
