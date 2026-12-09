#pragma once

#include "DecoGenerator.hpp"

// Objets de deco choisis a la main pour chaque style, a partir de la table
// officielle ID -> image du jeu (objets "d_..." = decoration, sans hitbox).
// Les tailles sont lues dans le jeu au premier appel.
deco::Assets const& getDecoCatalog(deco::Style style);
