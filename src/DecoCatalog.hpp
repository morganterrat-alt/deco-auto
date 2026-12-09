#pragma once

#include "DecoGenerator.hpp"
#include <string>

// Catalogue des vrais objets de deco du jeu, construit une seule fois a partir
// de la liste interne des objets de Geometry Dash. Chaque objet retenu est cree
// pour verifier que le jeu le classe bien en "Decoration" : ces objets n'ont
// jamais de hitbox et ne peuvent pas tuer le joueur.
deco::Assets const& getDecoCatalog();

// Resume du scan (pour diagnostiquer si rien n'est trouve).
std::string const& getDecoCatalogStats();
