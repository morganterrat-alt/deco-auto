#include "DecoGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <utility>

namespace deco {

    // ---------- ObjEntry ----------

    std::string ObjEntry::get(std::string const& key, std::string const& def) const {
        for (auto const& [k, v] : kv) {
            if (k == key) return v;
        }
        return def;
    }

    double ObjEntry::getNum(std::string const& key, double def) const {
        auto v = get(key);
        if (v.empty()) return def;
        char* end = nullptr;
        double d = std::strtod(v.c_str(), &end);
        if (end == v.c_str()) return def;
        return d;
    }

    void ObjEntry::set(std::string const& key, std::string const& value) {
        for (auto& [k, v] : kv) {
            if (k == key) {
                v = value;
                return;
            }
        }
        kv.emplace_back(key, value);
    }

    void ObjEntry::erase(std::string const& key) {
        kv.erase(
            std::remove_if(kv.begin(), kv.end(), [&](auto const& p) { return p.first == key; }),
            kv.end()
        );
    }

    std::string ObjEntry::serialize() const {
        std::string out;
        bool first = true;
        for (auto const& [k, v] : kv) {
            if (!first) out += ',';
            first = false;
            out += k;
            out += ',';
            out += v;
        }
        return out;
    }

    std::vector<ObjEntry> parseObjects(std::string const& str) {
        std::vector<ObjEntry> out;
        std::stringstream objStream(str);
        std::string objStr;
        while (std::getline(objStream, objStr, ';')) {
            if (objStr.empty()) continue;
            std::vector<std::string> parts;
            std::stringstream partStream(objStr);
            std::string part;
            while (std::getline(partStream, part, ',')) parts.push_back(part);
            ObjEntry e;
            for (size_t i = 0; i + 1 < parts.size(); i += 2) {
                e.kv.emplace_back(parts[i], parts[i + 1]);
            }
            if (!e.get("1").empty()) out.push_back(std::move(e));
        }
        return out;
    }

    std::string buildString(std::vector<ObjEntry> const& objects) {
        std::string out;
        for (auto const& o : objects) {
            out += o.serialize();
            out += ';';
        }
        return out;
    }

    double entryScaleX(ObjEntry const& e) {
        double legacy = e.getNum("32", 1.0);
        return e.getNum("128", legacy);
    }

    double entryScaleY(ObjEntry const& e) {
        double legacy = e.getNum("32", 1.0);
        return e.getNum("129", legacy);
    }


    std::vector<RGB> paletteFor(Style style) {
        switch (style) {
            case Style::Neon:   return {{0, 240, 255}, {255, 40, 200}, {140, 70, 255}, {40, 110, 255}};
            case Style::Sombre: return {{255, 120, 30}, {220, 30, 50}, {255, 200, 70}, {150, 40, 20}};
            case Style::Pastel: return {{255, 150, 205}, {150, 205, 255}, {170, 255, 215}, {255, 230, 150}};
            case Style::Demon:  return {{255, 0, 40}, {150, 0, 200}, {255, 90, 0}, {255, 255, 255}};
        }
        return {{255, 255, 255}};
    }

    // ---------- Outils internes ----------

    namespace {
        constexpr double CELL = 30.0;

        // IDs des triggers (table ID -> image du jeu) et proprietes (bindings Geode)
        constexpr int ID_COLOR = 899;
        constexpr int ID_MOVE = 901;
        constexpr int ID_PULSE = 1006;
        constexpr int ID_ALPHA = 1007;
        constexpr int ID_ROTATE = 1346;
        constexpr int ID_SHAKE = 1520;
        constexpr int ID_ZOOM = 1913;
        constexpr int CH_LINE = 1002;
        constexpr int CH_BG = 1000;
        constexpr int CH_GROUND = 1001;

        // Z layers (enum ZLayer des bindings)
        constexpr int B5 = -5, B4 = -3, B3 = -1, B2 = 1, T1 = 5;

        std::string num(double v) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.2f", v);
            std::string s = buf;
            if (s.find('.') != std::string::npos) {
                while (!s.empty() && s.back() == '0') s.pop_back();
                if (!s.empty() && s.back() == '.') s.pop_back();
            }
            if (s == "-0") s = "0";
            return s;
        }

        RGB scaleColor(RGB c, double f) {
            auto cl = [](double v) { return (int)std::clamp(std::round(v), 0.0, 255.0); };
            return {cl(c.r * f), cl(c.g * f), cl(c.b * f)};
        }

        RGB mixWhite(RGB c, double t) {
            auto m = [&](int v) { return (int)std::round(v + (255 - v) * t); };
            return {m(c.r), m(c.g), m(c.b)};
        }

        using Cell = std::pair<int, int>;

        struct Grid {
            double ox = 0, oy = 0;
            int cx(double x) const { return (int)std::floor((x - ox) / CELL); }
            int cy(double y) const { return (int)std::floor((y - oy) / CELL); }
            double left(int c) const { return ox + c * CELL; }
            double bottom(int c) const { return oy + c * CELL; }
            double centerX(int c) const { return left(c) + CELL / 2; }
            double centerY(int c) const { return bottom(c) + CELL / 2; }
        };

        void markCells(Grid const& g, SourceObj const& o, std::set<Cell>& out) {
            double inset = 2.0;
            double hw = std::max(1.0, o.halfW - inset);
            double hh = std::max(1.0, o.halfH - inset);
            int x0 = g.cx(o.x - hw), x1 = g.cx(o.x + hw);
            int y0 = g.cy(o.y - hh), y1 = g.cy(o.y + hh);
            if (x1 - x0 > 400 || y1 - y0 > 400) return;
            for (int x = x0; x <= x1; ++x)
                for (int y = y0; y <= y1; ++y) out.insert({x, y});
        }

        std::string groupList(std::vector<int> const& groups) {
            std::string s;
            for (int g : groups) {
                if (g <= 0) continue;
                if (!s.empty()) s += '.';
                s += std::to_string(g);
            }
            return s;
        }

        // Objet de deco (jamais touchable : propriete 121 "No Touch")
        ObjEntry makeDeco(
            int id, double x, double y, double rot, double sx, double sy,
            int color, int zLayer, int zOrder, std::vector<int> const& groups
        ) {
            ObjEntry e;
            e.set("1", std::to_string(id));
            e.set("2", num(x));
            e.set("3", num(y));
            if (rot != 0) e.set("6", num(rot));
            e.set("21", std::to_string(color));
            e.set("22", std::to_string(color));
            e.set("24", std::to_string(zLayer));
            e.set("25", std::to_string(zOrder));
            if (std::abs(sx - 1.0) > 0.001) e.set("128", num(sx));
            if (std::abs(sy - 1.0) > 0.001) e.set("129", num(sy));
            auto gl = groupList(groups);
            if (!gl.empty()) e.set("57", gl);
            e.set("121", "1");
            return e;
        }

        ObjEntry makeTrigger(int id, double x, double y) {
            ObjEntry e;
            e.set("1", std::to_string(id));
            e.set("2", num(x));
            e.set("3", num(y));
            return e;
        }

        void setRGB(ObjEntry& e, RGB c) {
            e.set("7", std::to_string(c.r));
            e.set("8", std::to_string(c.g));
            e.set("9", std::to_string(c.b));
        }

        ObjEntry colorTrigger(double x, double y, int channel, RGB c, double duration, bool blending, double opacity) {
            auto e = makeTrigger(ID_COLOR, x, y);
            setRGB(e, c);
            e.set("10", num(duration));
            e.set("23", std::to_string(channel));
            if (blending) e.set("17", "1");
            e.set("35", num(opacity));
            return e;
        }

        ObjEntry pulseTrigger(double x, double y, int channel, RGB c, double in, double hold, double out) {
            auto e = makeTrigger(ID_PULSE, x, y);
            setRGB(e, c);
            e.set("45", num(in));
            e.set("46", num(hold));
            e.set("47", num(out));
            e.set("48", "0"); // mode couleur
            e.set("52", "0"); // cible = canal de couleur
            e.set("51", std::to_string(channel));
            return e;
        }

        ObjEntry moveTrigger(double x, double y, int group, double dx, double dy, double duration, int easing) {
            auto e = makeTrigger(ID_MOVE, x, y);
            e.set("28", num(dx));
            e.set("29", num(dy));
            e.set("10", num(duration));
            if (easing) e.set("30", std::to_string(easing));
            e.set("51", std::to_string(group));
            return e;
        }

        // Le groupe suit le joueur en X a une fraction de sa vitesse : effet de profondeur
        ObjEntry parallaxTrigger(double x, double y, int group, double modX, double duration) {
            auto e = makeTrigger(ID_MOVE, x, y);
            e.set("58", "1");          // lock to player X
            e.set("143", num(modX));   // mod X
            e.set("10", num(duration));
            e.set("51", std::to_string(group));
            return e;
        }

        ObjEntry rotateTrigger(double x, double y, int group, double degrees, double duration) {
            auto e = makeTrigger(ID_ROTATE, x, y);
            e.set("68", num(degrees));
            e.set("10", num(duration));
            e.set("51", std::to_string(group));
            return e;
        }

        ObjEntry alphaTrigger(double x, double y, int group, double opacity, double duration) {
            auto e = makeTrigger(ID_ALPHA, x, y);
            e.set("35", num(opacity));
            e.set("10", num(duration));
            e.set("51", std::to_string(group));
            return e;
        }

        ObjEntry zoomTrigger(double x, double y, double zoom, double duration, int easing) {
            auto e = makeTrigger(ID_ZOOM, x, y);
            e.set("371", num(zoom));
            e.set("10", num(duration));
            if (easing) e.set("30", std::to_string(easing));
            return e;
        }

        ObjEntry shakeTrigger(double x, double y, double strength, double interval, double duration) {
            auto e = makeTrigger(ID_SHAKE, x, y);
            e.set("75", num(strength));
            e.set("84", num(interval));
            e.set("10", num(duration));
            return e;
        }

        double fitScale(Asset const& a, double target, double lo, double hi) {
            double size = std::max({a.w, a.h, 1.0});
            return std::clamp(target / size, lo, hi);
        }
    }

    // ---------- Generation ----------

    Result generate(std::vector<SourceObj> const& src, Assets const& assets, Options const& opt) {
        Result res;
        if (src.empty()) return res;

        std::mt19937 rng(opt.seed);
        auto randf = [&](double a, double b) {
            if (b <= a) return a;
            return std::uniform_real_distribution<double>(a, b)(rng);
        };
        auto chance = [&](double p) { return randf(0, 1) < p; };

        // Un "theme" : 2 ou 3 objets par categorie, pour une deco coherente.
        auto pickTheme = [&](std::vector<Asset> const& list, size_t n) {
            std::vector<Asset> copy = list;
            std::shuffle(copy.begin(), copy.end(), rng);
            if (copy.size() > n) copy.resize(n);
            return copy;
        };
        auto pick = [&](std::vector<Asset> const& theme) -> Asset const& {
            return theme[(size_t)(randf(0, (double)theme.size() - 0.001))];
        };

        auto const palette = paletteFor(opt.style);
        int const chContour = opt.colorBase;
        int const chParticle = opt.colorBase + 1;
        int const chStructure = opt.colorBase + 2;
        int const chShape = opt.colorBase + 3;
        int const chDetail = opt.colorBase + 4;
        int const chFar = opt.colorBase + 5;
        int const d = std::clamp(opt.density, 0, 2);
        bool const pastel = opt.style == Style::Pastel;

        // --- Couleurs de depart ---
        RGB contourColor = palette[0];
        RGB particleColor = mixWhite(palette[1], 0.35);
        RGB structureColor = pastel ? mixWhite(palette[3], 0.3) : scaleColor(palette[3], 0.22);
        RGB shapeColor = palette[2];
        RGB detailColor = pastel ? palette[2] : scaleColor(palette[0], 0.7);
        res.startColors.push_back({chContour, contourColor, true, 1.0});
        res.startColors.push_back({chParticle, particleColor, true, 0.9});
        res.startColors.push_back({chStructure, structureColor, false, 1.0});
        res.startColors.push_back({chShape, shapeColor, true, pastel ? 0.45 : 0.3});
        res.startColors.push_back({chDetail, detailColor, false, 1.0});
        RGB farColor = pastel ? mixWhite(palette[1], 0.4) : palette[1];
        res.startColors.push_back({chFar, farColor, true, pastel ? 0.3 : 0.2});

        // --- Groupes ---
        std::vector<int> freeGroups;
        for (int g : opt.groups)
            if (g > 0) freeGroups.push_back(g);
        size_t nextGroup = 0;
        auto takeGroup = [&]() { return nextGroup < freeGroups.size() ? freeGroups[nextGroup++] : 0; };
        int const groupParticles = takeGroup();
        int const groupShapes = takeGroup();
        int const groupFar = takeGroup();
        int const groupFloat = takeGroup();

        // --- Lecture du niveau ---
        Grid grid;
        {
            SourceObj const* ref = &src.front();
            for (auto const& o : src) {
                if (o.kind == Kind::Solid) {
                    ref = &o;
                    break;
                }
            }
            double left = ref->x - ref->halfW;
            double bottom = ref->y - ref->halfH;
            grid.ox = left - std::floor(left / CELL) * CELL;
            grid.oy = bottom - std::floor(bottom / CELL) * CELL;
        }

        std::set<Cell> occupied, solid;
        double minX = 1e18, maxX = -1e18;
        for (auto const& o : src) {
            markCells(grid, o, occupied);
            if (o.kind == Kind::Solid) markCells(grid, o, solid);
            minX = std::min(minX, o.x - o.halfW);
            maxX = std::max(maxX, o.x + o.halfW);
        }
        int const cx0 = grid.cx(minX), cx1 = grid.cx(maxX - 0.01);

        // Hauteur du gameplay pour chaque colonne, lissee sur les colonnes voisines :
        // c'est la zone que la camera montre quand le joueur passe ici.
        std::map<int, std::pair<int, int>> colRange; // colonne -> (plus bas, plus haut) occupe
        for (auto const& c : occupied) {
            auto it = colRange.find(c.first);
            if (it == colRange.end()) colRange[c.first] = {c.second, c.second};
            else {
                it->second.first = std::min(it->second.first, c.second);
                it->second.second = std::max(it->second.second, c.second);
            }
        }
        int const WIN = 8;
        std::map<int, std::pair<int, int>> band; // colonne -> zone visible (bas, haut)
        for (int x = cx0 - 2; x <= cx1 + 2; ++x) {
            int lo = 1 << 30, hi = -(1 << 30);
            for (int k = x - WIN; k <= x + WIN; ++k) {
                auto it = colRange.find(k);
                if (it == colRange.end()) continue;
                lo = std::min(lo, it->second.first);
                hi = std::max(hi, it->second.second);
            }
            if (lo > hi) continue;
            // l'ecran fait environ 10 blocs de haut : on garde une marge raisonnable
            band[x] = {lo - 2, hi + 3};
        }
        auto inBand = [&](int x, int y) {
            auto it = band.find(x);
            return it != band.end() && y >= it->second.first && y <= it->second.second;
        };

        // plus basse case solide par colonne + detection d'un sol continu
        std::map<int, int> lowestSolid;
        for (auto const& c : solid) {
            auto it = lowestSolid.find(c.first);
            if (it == lowestSolid.end() || c.second < it->second) lowestSolid[c.first] = c.second;
        }
        int baseRow = 1 << 30;
        for (auto const& [col, row] : lowestSolid) baseRow = std::min(baseRow, row);
        int baseCount = 0;
        for (auto const& [col, row] : lowestSolid)
            if (row == baseRow) baseCount++;
        bool const hasGround = !lowestSolid.empty() &&
            baseCount >= std::max(3, (int)(lowestSolid.size() * 0.4));

        // Cases deja prises par de la deco de premier plan (anti-superposition)
        std::set<Cell> used;
        auto cellsOf = [&](double x, double y, double w, double h) {
            std::vector<Cell> cells;
            double inset = 3.0;
            int x0 = grid.cx(x - w / 2 + inset), x1 = grid.cx(x + w / 2 - inset);
            int y0 = grid.cy(y - h / 2 + inset), y1 = grid.cy(y + h / 2 - inset);
            for (int i = x0; i <= x1; ++i)
                for (int j = y0; j <= y1; ++j) cells.push_back({i, j});
            return cells;
        };
        auto isFree = [&](std::vector<Cell> const& cells, bool avoidGameplay) {
            for (auto const& c : cells) {
                if (used.count(c)) return false;
                if (avoidGameplay && occupied.count(c)) return false;
            }
            return true;
        };
        auto reserve = [&](std::vector<Cell> const& cells) {
            for (auto const& c : cells) used.insert(c);
        };

        int const budget = opt.maxObjects;
        auto full = [&]() {
            if ((int)res.objects.size() >= budget) {
                res.capped = true;
                return true;
            }
            return false;
        };

        // Groupes "apparition" : la deco est decoupee en tranches de 8 temps
        double const beatTime = 60.0 / std::max(opt.bpm, 30);
        double const beatUnits = opt.unitsPerSecond * beatTime;
        double const chunkUnits = std::max(beatUnits * 8, CELL * 8);
        std::vector<int> chunkGroups;
        if (opt.entrance) {
            int chunks = (int)std::ceil((maxX - minX) / chunkUnits) + 1;
            for (int i = 0; i < chunks; ++i) {
                int g = takeGroup();
                if (!g) break;
                chunkGroups.push_back(g);
            }
        }
        std::set<int> usedChunkGroups;
        auto entranceGroup = [&](double x) {
            if (chunkGroups.empty()) return 0;
            int idx = (int)std::floor((x - minX) / chunkUnits);
            idx = std::clamp(idx, 0, (int)chunkGroups.size() - 1);
            usedChunkGroups.insert(chunkGroups[idx]);
            return chunkGroups[idx];
        };

        // 1) Contours lumineux : degrades colles aux bords exposes des blocs
        if (opt.contours && !assets.glowEdge.empty()) {
            auto theme = pickTheme(assets.glowEdge, 1);
            auto const& a = theme.front();
            double sx = CELL / std::max(a.w, 1.0);
            double sy = std::clamp(18.0 / std::max(a.h, 1.0), 0.2, 2.0);
            double gh = a.h * sy;
            for (auto const& c : solid) {
                if (full()) break;
                struct Side { int dx, dy; double rot; bool enabled; };
                Side sides[4] = {
                    {0, 1, 0, true},          // dessus
                    {0, -1, 180, d >= 1},     // dessous
                    {-1, 0, 270, d >= 2},     // gauche
                    {1, 0, 90, d >= 2},       // droite
                };
                for (auto const& s : sides) {
                    if (!s.enabled) continue;
                    Cell n{c.first + s.dx, c.second + s.dy};
                    if (solid.count(n)) continue;
                    if (!inBand(n.first, n.second)) continue;             // hors de l'ecran
                    if (s.dy < 0 && hasGround && c.second == baseRow) continue; // sous le sol : invisible
                    if (full()) break;
                    double x = grid.centerX(c.first), y = grid.centerY(c.second);
                    double off = CELL / 2 + gh / 2;
                    x += s.dx * off;
                    y += s.dy * off;
                    res.objects.push_back(makeDeco(a.id, x, y, s.rot, sx, sy, chContour, B2, -6, {}));
                    res.contours++;
                }
            }
        }

        // 2) Structure sous les plateformes
        if (opt.structure) {
            auto fillers = assets.filler.empty() ? std::vector<Asset>{} : pickTheme(assets.filler, 1);
            auto hangs = assets.hanging.empty() ? std::vector<Asset>{} : pickTheme(assets.hanging, 2);
            for (auto const& [col, low] : lowestSolid) {
                if (full()) break;
                if (hasGround && low == baseRow) continue;
                auto bIt = band.find(col);
                int visBottom = bIt == band.end() ? low - 4 : bIt->second.first;

                // Y a-t-il du gameplay plus bas dans cette colonne (zone jouable) ?
                bool playableBelow = false;
                for (int y = low - 1; y >= visBottom; --y)
                    if (occupied.count({col, y})) playableBelow = true;

                if (!playableBelow && !fillers.empty()) {
                    // vide en dessous : on prolonge la plateforme jusqu'en bas de l'ecran
                    auto const& a = fillers.front();
                    double sx = CELL / std::max(a.w, 1.0), sy = CELL / std::max(a.h, 1.0);
                    for (int y = low - 1; y >= visBottom && !full(); --y) {
                        Cell c{col, y};
                        if (occupied.count(c) || used.count(c)) break;
                        res.objects.push_back(makeDeco(a.id, grid.centerX(col), grid.centerY(y), 0, sx, sy,
                            chStructure, B3, -4, {}));
                        used.insert(c);
                        res.structure++;
                    }
                }
                else if (!hangs.empty()) {
                    // zone jouable dessous : juste un detail qui pend, s'il y a de la place
                    bool room = true;
                    for (int k = 1; k <= 3; ++k)
                        if (occupied.count({col, low - k})) room = false;
                    if (!room || col % 2 != 0 || !chance(d == 0 ? 0.4 : (d == 1 ? 0.65 : 0.9))) continue;
                    auto const& a = pick(hangs);
                    double s = fitScale(a, CELL * 0.9, 0.2, 3.0);
                    double h = std::max(a.h, 1.0) * s;
                    double x = grid.centerX(col), y = grid.bottom(low) - h / 2;
                    auto cells = cellsOf(x, y, a.w * s, h);
                    if (!isFree(cells, true)) {
                        res.skippedOverlap++;
                        continue;
                    }
                    reserve(cells);
                    res.objects.push_back(makeDeco(a.id, x, y, a.pointy ? 180 : 0, s, s, chStructure, B3, -3,
                        {entranceGroup(x)}));
                    res.structure++;
                }
            }
            // les plafonds (pas la plus basse case) : details qui pendent, plus rares
            if (!hangs.empty()) {
                for (auto const& c : solid) {
                    if (full()) break;
                    if (solid.count({c.first, c.second - 1})) continue;
                    auto it = lowestSolid.find(c.first);
                    if (it != lowestSolid.end() && it->second == c.second) continue;
                    if (!inBand(c.first, c.second - 1)) continue;
                    bool room = true;
                    for (int k = 1; k <= 3; ++k)
                        if (occupied.count({c.first, c.second - k})) room = false;
                    if (!room || c.first % 3 != 0 || !chance(d == 0 ? 0.25 : 0.45)) continue;
                    auto const& a = pick(hangs);
                    double s = fitScale(a, CELL * 0.8, 0.2, 3.0);
                    double h = std::max(a.h, 1.0) * s;
                    double x = grid.centerX(c.first), y = grid.bottom(c.second) - h / 2;
                    auto cells = cellsOf(x, y, a.w * s, h);
                    if (!isFree(cells, true)) {
                        res.skippedOverlap++;
                        continue;
                    }
                    reserve(cells);
                    res.objects.push_back(makeDeco(a.id, x, y, a.pointy ? 180 : 0, s, s, chStructure, B3, -3,
                        {entranceGroup(x)}));
                    res.structure++;
                }
            }
        }

        // 3) Details poses sur le dessus des blocs (herbe...)
        if (opt.details && !assets.topDetail.empty()) {
            auto theme = pickTheme(assets.topDetail, 2);
            double p = d == 0 ? 0.3 : (d == 1 ? 0.5 : 0.75);
            for (auto const& c : solid) {
                if (full()) break;
                Cell above{c.first, c.second + 1};
                if (occupied.count(above) || used.count(above)) continue;
                if (!chance(p)) continue;
                auto const& a = pick(theme);
                double s = std::clamp(CELL / std::max(a.w, 1.0), 0.2, 2.0);
                double h = std::max(a.h, 1.0) * s;
                if (h > CELL * 0.9) s *= CELL * 0.9 / h, h = CELL * 0.9;
                double x = grid.centerX(c.first) + randf(-3, 3);
                double y = grid.bottom(above.second) + h / 2 - 1;
                used.insert(above);
                res.objects.push_back(makeDeco(a.id, x, y, 0, s, s, chDetail, B2, -1,
                    {entranceGroup(x)}));
                res.details++;
            }
        }

        // 4) Particules dans l'air, seulement dans la zone visible et sans se chevaucher
        if (opt.particles && (!assets.particle.empty() || !assets.sparkle.empty())) {
            auto parts = assets.particle.empty() ? std::vector<Asset>{} : pickTheme(assets.particle, 3);
            auto sparks = assets.sparkle.empty() ? std::vector<Asset>{} : pickTheme(assets.sparkle, 2);
            double p = d == 0 ? 0.04 : (d == 1 ? 0.08 : 0.14);
            auto nearGameplay = [&](int x, int y) {
                for (int dx = -1; dx <= 1; ++dx)
                    for (int dy = -1; dy <= 1; ++dy)
                        if (occupied.count({x + dx, y + dy})) return true;
                return false;
            };
            for (int x = cx0 - 1; x <= cx1 + 1 && !full(); ++x) {
                auto bIt = band.find(x);
                if (bIt == band.end()) continue;
                auto lowIt = lowestSolid.find(x);
                for (int y = bIt->second.first; y <= bIt->second.second; ++y) {
                    if (lowIt != lowestSolid.end() && y <= lowIt->second) continue; // pas dans le sol
                    if (nearGameplay(x, y) || used.count({x, y})) continue;
                    if (!chance(p)) continue;
                    if (full()) break;
                    bool animated = !sparks.empty() && (parts.empty() || chance(0.2));
                    auto const& a = animated ? pick(sparks) : pick(parts);
                    double s = animated ? fitScale(a, randf(18, 28), 0.1, 3.0) : fitScale(a, randf(8, 16), 0.1, 3.0);
                    double px = grid.centerX(x) + randf(-6, 6);
                    double py = grid.centerY(y) + randf(-6, 6);
                    used.insert({x, y});
                    std::vector<int> groups = {groupParticles, entranceGroup(px)};
                    res.objects.push_back(makeDeco(a.id, px, py, std::round(randf(0, 360)), s, s,
                        chParticle, B2, -2, groups));
                    res.particles++;
                }
            }
        }

        // 5) Fond : 3 plans qui bougent a des vitesses differentes
        //    - formes proches (B4), formes lointaines plus petites et plus pales (B5),
        //    - objets qui flottent entre les deux.
        if (opt.shapes && !assets.shape.empty()) {
            struct Placed { double x, y, r; };
            // avec l'effet de profondeur, le fond avance avec le joueur : on le place un peu plus tot
            auto layer = [&](std::vector<Asset> const& theme, double stepCells, double minSize, double maxSize,
                             double spread, int channel, int zLayer, int zOrder, int group, double parallaxMod,
                             int& counter) {
                std::vector<Placed> placed;
                double step = CELL * stepCells;
                double span = (maxX - minX) * (opt.parallax ? (1.0 - parallaxMod) : 1.0);
                for (double x = minX - step; x <= minX + span + step && !full(); x += step) {
                    int col = std::clamp(grid.cx(x), cx0, cx1);
                    auto bIt = band.find(col);
                    if (bIt == band.end()) continue;
                    double lo = grid.bottom(bIt->second.first) - spread;
                    double hi = grid.bottom(bIt->second.second + 1) + spread;
                    double height = hi - lo;
                    for (int tries = 0; tries < 6; ++tries) {
                        auto const& a = pick(theme);
                        double target = std::min(randf(minSize, maxSize), height * 0.8);
                        double sc = fitScale(a, target, 0.15, 12.0);
                        double r = std::max(a.w, a.h) * sc / 2;
                        double px = x + randf(-step * 0.4, step * 0.4);
                        double py = randf(lo + r * 0.3, hi - r * 0.3);
                        bool ok = true;
                        for (auto const& p : placed) {
                            if (std::hypot(p.x - px, p.y - py) < (p.r + r) * 0.55) ok = false;
                        }
                        if (!ok) {
                            res.skippedOverlap++;
                            continue;
                        }
                        placed.push_back({px, py, r});
                        res.objects.push_back(makeDeco(a.id, px, py, std::round(randf(0, 360)), sc, sc,
                            channel, zLayer, zOrder, {group}));
                        counter++;
                        break;
                    }
                }
            };

            auto nearTheme = pickTheme(assets.shape, 3);
            auto farTheme = pickTheme(assets.shape, 3);
            double nearStep = d == 0 ? 6 : (d == 1 ? 4 : 3);
            double farStep = d == 0 ? 4.5 : (d == 1 ? 3 : 2.2);
            layer(nearTheme, nearStep, 70, 150, CELL, chShape, B4, -20, groupShapes, 0.25, res.shapes);
            layer(farTheme, farStep, 40, 100, CELL * 2, chFar, B5, -30, groupFar, 0.5, res.farShapes);

            // objets qui flottent dans le fond (pas de contrainte avec le gameplay : ils sont derriere)
            std::vector<Asset> floatPool = assets.sparkle;
            floatPool.insert(floatPool.end(), assets.particle.begin(), assets.particle.end());
            if (!floatPool.empty()) {
                auto floatTheme = pickTheme(floatPool, 3);
                double fStep = d == 0 ? 3.5 : (d == 1 ? 2.5 : 1.8);
                layer(floatTheme, fStep, 18, 34, CELL, chParticle, B4, -15, groupFloat, 0.12, res.floaters);
            }
        }

        // --- Triggers : places au-dessus de la section ---
        int topRow = -(1 << 30);
        for (auto const& [x, b] : band) topRow = std::max(topRow, b.second);
        double const trigY = grid.bottom(topRow + 4);
        double const startX = minX;
        double const endX = maxX;
        double const sectionTime = (endX - startX) / opt.unitsPerSecond;
        int row = 0;
        auto rowY = [&](int r) { return trigY + r * CELL; };
        auto addTrigger = [&](ObjEntry e) {
            if (full()) return false;
            res.objects.push_back(std::move(e));
            res.triggers++;
            return true;
        };

        // 6) Effets en rythme
        if (opt.beatFx) {
            int beat = 0;
            for (double x = startX; x <= endX; x += beatUnits, ++beat) {
                bool bar = beat % 4 == 0;
                if (res.contours > 0) {
                    if (!addTrigger(pulseTrigger(x, rowY(0), chContour, mixWhite(contourColor, bar ? 0.8 : 0.5),
                        0.0, 0.04, beatTime * (bar ? 0.8 : 0.5)))) break;
                }
                if (bar && res.particles > 0) {
                    if (!addTrigger(pulseTrigger(x, rowY(1), chParticle, {255, 255, 255}, 0.0, 0.05, beatTime * 1.5))) break;
                }
                if (bar && res.shapes > 0) {
                    if (!addTrigger(pulseTrigger(x, rowY(2), chShape, mixWhite(shapeColor, 0.4), 0.0, 0.05, beatTime * 2.0))) break;
                }
            }
            if (groupParticles > 0 && res.particles > 0) {
                bool up = true;
                for (double x = startX; x <= endX; x += beatUnits * 2) {
                    if (!addTrigger(moveTrigger(x, rowY(3), groupParticles, 0, up ? 10 : -10, beatTime * 2, 13))) break;
                    up = !up;
                }
            }
            if (groupShapes > 0 && res.shapes > 0) {
                for (double x = startX; x <= endX; x += beatUnits * 8) {
                    if (!addTrigger(rotateTrigger(x, rowY(4), groupShapes, 45, beatTime * 8))) break;
                }
            }
            // le plan lointain tourne dans l'autre sens et "respire" (transparence)
            if (groupFar > 0 && res.farShapes > 0) {
                bool dim = true;
                for (double x = startX; x <= endX; x += beatUnits * 8) {
                    if (!addTrigger(rotateTrigger(x, rowY(5), groupFar, -30, beatTime * 8))) break;
                }
                for (double x = startX; x <= endX; x += beatUnits * 4) {
                    if (!addTrigger(alphaTrigger(x, rowY(6), groupFar, dim ? 0.45 : 1.0, beatTime * 4))) break;
                    dim = !dim;
                }
            }
            // les objets du fond flottent : vague lente haut / bas + leger balancement
            if (groupFloat > 0 && res.floaters > 0) {
                int k = 0;
                for (double x = startX; x <= endX; x += beatUnits * 4, ++k) {
                    double dy = (k % 2 == 0) ? 20 : -20;
                    double dxs = (k % 4 < 2) ? 8 : -8;
                    if (!addTrigger(moveTrigger(x, rowY(7), groupFloat, dxs, dy, beatTime * 4, 13))) break;
                }
            }
            // la ligne du sol pulse sur chaque mesure
            for (double x = startX; x <= endX; x += beatUnits * 4) {
                if (!addTrigger(pulseTrigger(x, rowY(8), CH_LINE, mixWhite(contourColor, 0.5), 0.0, 0.05, beatTime * 1.5))) break;
            }
        }
        row = 9;

        // 7) Fond qui defile plus lentement que le joueur (profondeur)
        if (opt.parallax) {
            if (groupShapes > 0 && res.shapes > 0)
                addTrigger(parallaxTrigger(startX, rowY(row), groupShapes, 0.25, sectionTime + 2.0));
            if (groupFar > 0 && res.farShapes > 0)
                addTrigger(parallaxTrigger(startX, rowY(row + 1), groupFar, 0.5, sectionTime + 2.0));
            if (groupFloat > 0 && res.floaters > 0)
                addTrigger(parallaxTrigger(startX, rowY(row + 2), groupFloat, 0.12, sectionTime + 2.0));
        }
        row += 3;

        // Zoom camera : petit coup de zoom sur les temps forts, puis retour
        if (opt.zoom) {
            int every = d == 0 ? 32 : (d == 1 ? 16 : 8);
            double strong = d == 2 ? 1.12 : 1.07;
            for (double x = startX + beatUnits * every; x <= endX; x += beatUnits * every) {
                if (!addTrigger(zoomTrigger(x, rowY(row), strong, 0.12, 3))) break;
                if (!addTrigger(zoomTrigger(x + beatUnits, rowY(row + 1), 1.0, beatTime * 2, 13))) break;
            }
        }
        row += 2;

        // 8) Flash du fond + tremblement de camera sur les temps forts
        if (opt.flash) {
            int every = d == 0 ? 32 : (d == 1 ? 16 : 8);
            for (double x = startX; x <= endX; x += beatUnits * every) {
                RGB flashColor = mixWhite(palette[0], 0.6);
                if (!addTrigger(pulseTrigger(x, rowY(row), CH_BG, flashColor, 0.0, 0.03, 0.35))) break;
                if (!addTrigger(shakeTrigger(x, rowY(row + 1), d == 2 ? 2.0 : 1.2, 0.03, 0.25))) break;
            }
        }
        row += 2;

        // 9) Apparition : la deco de chaque tranche arrive en fondu en remontant
        if (opt.entrance && !usedChunkGroups.empty()) {
            double hideX = startX - 3 * CELL;
            double ahead = 330.0; // la deco apparait un peu avant d'entrer a l'ecran
            for (size_t i = 0; i < chunkGroups.size(); ++i) {
                int g = chunkGroups[i];
                if (!usedChunkGroups.count(g)) continue;
                if (!addTrigger(alphaTrigger(hideX, rowY(row), g, 0.0, 0.0))) break;
                if (!addTrigger(moveTrigger(hideX, rowY(row + 1), g, 0, -12, 0.0, 0))) break;
                double showX = std::max(hideX + CELL, minX + i * chunkUnits - ahead);
                if (!addTrigger(alphaTrigger(showX, rowY(row + 2), g, 1.0, 0.5))) break;
                if (!addTrigger(moveTrigger(showX, rowY(row + 3), g, 0, 12, 0.5, 3 /* EaseOut */))) break;
            }
        }
        row += 4;

        // 10) Degrades : les couleurs glissent d'une teinte a l'autre le long du niveau
        if (opt.gradients) {
            double span = beatUnits * 8;
            double dur = beatTime * 8;
            int i = 1;
            for (double x = startX; x <= endX; x += span, ++i) {
                RGB g = palette[i % palette.size()];
                RGB s = palette[(i + 2) % palette.size()];
                if (res.contours > 0 && !addTrigger(colorTrigger(x, rowY(row), chContour, g, dur, true, 1.0))) break;
                if (res.particles > 0 && !addTrigger(colorTrigger(x, rowY(row + 1), chParticle, mixWhite(g, 0.35), dur, true, 0.9))) break;
                if (res.shapes > 0 && !addTrigger(colorTrigger(x, rowY(row + 2), chShape, s, dur, true, pastel ? 0.45 : 0.3))) break;
            }
            double bgSpan = beatUnits * 16;
            int j = 0;
            for (double x = startX; x <= endX; x += bgSpan, ++j) {
                RGB base = palette[j % palette.size()];
                RGB bg = pastel ? mixWhite(base, 0.55) : scaleColor(base, 0.18);
                RGB ground = pastel ? mixWhite(base, 0.3) : scaleColor(base, 0.3);
                if (!addTrigger(colorTrigger(x, rowY(row + 3), CH_BG, bg, beatTime * 16, false, 1.0))) break;
                if (!addTrigger(colorTrigger(x, rowY(row + 4), CH_GROUND, ground, beatTime * 16, false, 1.0))) break;
            }
        }

        (void)T1;
        return res;
    }
}
