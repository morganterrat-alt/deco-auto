#pragma once

#include "DecoGenerator.hpp"
#include <Geode/Geode.hpp>

struct SelectionInfo {
    int total = 0;
    int solids = 0;
    int hazards = 0;
    int others = 0;
    double seconds = 0; // duree approximative a la vitesse choisie
    double widthUnits = 0;
};

// Analyse la selection pour afficher des indications.
SelectionInfo analyzeSelection(cocos2d::CCArray* selection);

struct ApplyResult {
    bool ok = false;
    std::string message;
    deco::Result stats;
};

// Genere la deco et les effets autour des objets selectionnes et les ajoute
// au niveau (une seule action annulable avec Ctrl+Z, sauf les couleurs de depart).
ApplyResult applyDeco(EditorUI* ui, cocos2d::CCArray* selection, deco::Options opt);

// Lit les reglages du mod dans des Options.
deco::Options optionsFromSettings();

// Vitesses de GD (unites par seconde) et leurs noms.
double speedUnits(int speedIndex);
char const* speedName(int speedIndex);
