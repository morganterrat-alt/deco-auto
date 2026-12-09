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

        // IDs des triggers et numeros de proprietes (bindings Geode, GD 2.2091)
        constexpr int ID_COLOR = 899;
        constexpr int ID_MOVE = 901;
        constexpr int ID_PULSE = 1006;
        constexpr int ID_ROTATE = 1346;
        constexpr int CH_BG = 1000;
        constexpr int CH_GROUND = 1001;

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
            double centerX(int c) const { return ox + c * CELL + CELL / 2; }
            double centerY(int c) const { return oy + c * CELL + CELL / 2; }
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

        // Objet de deco (jamais touchable : propriete 121 "No Touch" en plus)
        ObjEntry makeDeco(
            int id, double x, double y, double rot, double scale,
            int color, int zLayer, int zOrder, int group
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
            if (std::abs(scale - 1.0) > 0.001) {
                e.set("128", num(scale));
                e.set("129", num(scale));
            }
            if (group > 0) e.set("57", std::to_string(group));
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

        ObjEntry colorTrigger(double x, double y, int channel, RGB c, double duration, bool blending, double opacity) {
            auto e = makeTrigger(ID_COLOR, x, y);
            e.set("7", std::to_string(c.r));
            e.set("8", std::to_string(c.g));
            e.set("9", std::to_string(c.b));
            e.set("10", num(duration));
            e.set("23", std::to_string(channel));
            if (blending) e.set("17", "1");
            e.set("35", num(opacity));
            return e;
        }

        ObjEntry pulseTrigger(double x, double y, int channel, RGB c, double in, double hold, double out) {
            auto e = makeTrigger(ID_PULSE, x, y);
            e.set("7", std::to_string(c.r));
            e.set("8", std::to_string(c.g));
            e.set("9", std::to_string(c.b));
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
            e.set("30", std::to_string(easing));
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
            return std::uniform_real_distribution<double>(a, b)(rng);
        };
        auto chance = [&](double p) { return randf(0, 1) < p; };

        // Chaque generation pioche 2 ou 3 objets par categorie : un "theme"
        // coherent, different a chaque fois.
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
        int const chGlow = opt.colorBase;
        int const chParticle = opt.colorBase + 1;
        int const chHanging = opt.colorBase + 2;
        int const chShape = opt.colorBase + 3;
        int const d = std::clamp(opt.density, 0, 2);

        // --- Couleurs de depart ---
        RGB glowColor = palette[0];
        RGB particleColor = mixWhite(palette[1], 0.35);
        RGB hangingColor = scaleColor(palette[3], 0.45);
        RGB shapeColor = palette[2];
        res.startColors.push_back({chGlow, glowColor, true, 1.0});
        res.startColors.push_back({chParticle, particleColor, true, 0.9});
        res.startColors.push_back({chHanging, hangingColor, false, 1.0});
        res.startColors.push_back({chShape, shapeColor, true, opt.style == Style::Pastel ? 0.45 : 0.3});

        // --- Analyse du gameplay ---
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
        double minX = 1e18, maxX = -1e18, minY = 1e18, maxY = -1e18;
        for (auto const& o : src) {
            markCells(grid, o, occupied);
            if (o.kind == Kind::Solid) markCells(grid, o, solid);
            minX = std::min(minX, o.x - o.halfW);
            maxX = std::max(maxX, o.x + o.halfW);
            minY = std::min(minY, o.y - o.halfH);
            maxY = std::max(maxY, o.y + o.halfH);
        }

        // rangee du sol continu (si elle existe)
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
        bool hasGround = !lowestSolid.empty() &&
            baseCount >= std::max(3, (int)(lowestSolid.size() * 0.4));

        int const budget = opt.maxObjects;
        auto full = [&]() {
            if ((int)res.objects.size() >= budget) {
                res.capped = true;
                return true;
            }
            return false;
        };

        // 1) Glow : halo lumineux derriere les blocs en bordure
        if (opt.glow && !assets.glow.empty()) {
            auto theme = pickTheme(assets.glow, 2);
            int step = d == 0 ? 3 : (d == 1 ? 2 : 1);
            for (auto const& c : solid) {
                if (full()) break;
                bool exposed = !solid.count({c.first, c.second + 1}) || !solid.count({c.first, c.second - 1}) ||
                    !solid.count({c.first + 1, c.second}) || !solid.count({c.first - 1, c.second});
                if (!exposed) continue;
                if (((c.first % step) + step) % step != 0) continue;
                auto const& a = pick(theme);
                double scale = fitScale(a, CELL * (d == 2 ? 2.4 : 1.9), 0.2, 8.0);
                res.objects.push_back(makeDeco(
                    a.id, grid.centerX(c.first), grid.centerY(c.second), 0, scale,
                    chGlow, 1 /* B2 */, -8, 0
                ));
                res.glow++;
            }
        }

        // 2) Suspensions : objets qui pendent sous les plateformes flottantes
        if (opt.hanging && !assets.hanging.empty()) {
            auto theme = pickTheme(assets.hanging, 2);
            double p = d == 0 ? 0.35 : (d == 1 ? 0.6 : 0.9);
            for (auto const& c : solid) {
                if (full()) break;
                if (hasGround && c.second == baseRow) continue;
                if (solid.count({c.first, c.second - 1})) continue;
                // il faut de la place dessous, pour ne pas encombrer un couloir
                bool room = true;
                for (int k = 1; k <= 3; ++k)
                    if (occupied.count({c.first, c.second - k})) room = false;
                if (!room || !chance(p)) continue;
                auto const& a = pick(theme);
                double scale = fitScale(a, CELL * 0.95, 0.2, 3.0);
                double h = std::max(a.h, 1.0) * scale;
                double topEdge = grid.oy + c.second * CELL; // bas de la plateforme
                res.objects.push_back(makeDeco(
                    a.id, grid.centerX(c.first), topEdge - h / 2.0,
                    a.pointy ? 180 : 0, scale, chHanging, -1 /* B3 */, -4, 0
                ));
                res.hanging++;
            }
        }

        // 3) Formes de fond : grands objets en arriere-plan (B4)
        if (opt.shapes && !assets.shape.empty()) {
            auto theme = pickTheme(assets.shape, 3);
            double step = CELL * (d == 0 ? 9 : (d == 1 ? 6 : 4));
            for (double x = minX; x <= maxX + 1; x += step) {
                if (full()) break;
                auto const& a = pick(theme);
                double scale = fitScale(a, randf(90, 200), 0.3, 12.0);
                res.objects.push_back(makeDeco(
                    a.id,
                    x + randf(-step * 0.3, step * 0.3),
                    randf(minY - 2 * CELL, maxY + 3 * CELL),
                    std::round(randf(0, 360)), scale,
                    chShape, -3 /* B4 */, -20, opt.groupShapes
                ));
                res.shapes++;
            }
        }

        // 4) Particules : petits objets dans l'air, jamais colles au gameplay
        if (opt.particles && !assets.particle.empty()) {
            auto theme = pickTheme(assets.particle, 3);
            double p = d == 0 ? 0.04 : (d == 1 ? 0.08 : 0.15);
            int cx0 = grid.cx(minX) - 1, cx1 = grid.cx(maxX) + 1;
            int cy0 = grid.cy(minY), cy1 = grid.cy(maxY) + 3;
            auto nearGameplay = [&](int x, int y) {
                for (int dx = -1; dx <= 1; ++dx)
                    for (int dy = -1; dy <= 1; ++dy)
                        if (occupied.count({x + dx, y + dy})) return true;
                return false;
            };
            for (int x = cx0; x <= cx1 && !full(); ++x) {
                auto it = lowestSolid.find(x);
                int floorRow = it == lowestSolid.end() ? cy0 - 1 : it->second;
                for (int y = cy0; y <= cy1; ++y) {
                    if (y <= floorRow) continue;
                    if (nearGameplay(x, y)) continue;
                    if (!chance(p)) continue;
                    if (full()) break;
                    auto const& a = pick(theme);
                    double scale = fitScale(a, randf(8, 18), 0.1, 3.0);
                    res.objects.push_back(makeDeco(
                        a.id,
                        grid.centerX(x) + randf(-8, 8),
                        grid.centerY(y) + randf(-8, 8),
                        std::round(randf(0, 360)), scale,
                        chParticle, 1 /* B2 */, -2, opt.groupParticles
                    ));
                    res.particles++;
                }
            }
        }

        // --- Triggers : places au-dessus de la section, ils se declenchent
        //     quand le joueur passe a leur hauteur en X ---
        double const beatTime = 60.0 / std::max(opt.bpm, 30);
        double const beatUnits = opt.unitsPerSecond * beatTime;
        double const trigY = maxY + 4 * CELL;
        double const startX = minX;
        double const endX = maxX;
        auto addTrigger = [&](ObjEntry e) {
            if (full()) return false;
            res.objects.push_back(std::move(e));
            res.triggers++;
            return true;
        };

        // 5) Animations synchronisees sur la musique
        if (opt.animations) {
            // pulse sur chaque temps (glow), plus fort sur le 1er temps de chaque mesure
            int beat = 0;
            for (double x = startX; x <= endX; x += beatUnits, ++beat) {
                bool bar = beat % 4 == 0;
                if (opt.glow && res.glow > 0) {
                    if (!addTrigger(pulseTrigger(x, trigY, chGlow, mixWhite(glowColor, bar ? 0.8 : 0.5),
                        0.0, 0.04, beatTime * (bar ? 0.8 : 0.5)))) break;
                }
                if (bar && res.particles > 0) {
                    if (!addTrigger(pulseTrigger(x, trigY + CELL, chParticle, {255, 255, 255},
                        0.0, 0.05, beatTime * 1.5))) break;
                }
                if (bar && res.shapes > 0 && d >= 1) {
                    if (!addTrigger(pulseTrigger(x, trigY + 2 * CELL, chShape, mixWhite(shapeColor, 0.4),
                        0.0, 0.05, beatTime * 2.0))) break;
                }
            }
            // les particules flottent : monte / descend toutes les 2 temps
            if (opt.groupParticles > 0 && res.particles > 0) {
                bool up = true;
                for (double x = startX; x <= endX; x += beatUnits * 2) {
                    if (!addTrigger(moveTrigger(x, trigY + 3 * CELL, opt.groupParticles,
                        0, up ? 10 : -10, beatTime * 2, 13 /* SineInOut */))) break;
                    up = !up;
                }
            }
            // les formes de fond tournent lentement : 90 degres toutes les 8 temps
            if (opt.groupShapes > 0 && res.shapes > 0) {
                for (double x = startX; x <= endX; x += beatUnits * 8) {
                    if (!addTrigger(rotateTrigger(x, trigY + 4 * CELL, opt.groupShapes,
                        chance(0.5) ? 90 : -90, beatTime * 8))) break;
                }
            }
        }

        // 6) Degrades : les couleurs glissent d'une teinte a l'autre le long du niveau
        if (opt.gradients) {
            double span = beatUnits * 8;
            double dur = beatTime * 8;
            int i = 1;
            for (double x = startX; x <= endX; x += span, ++i) {
                RGB g = palette[i % palette.size()];
                RGB s = palette[(i + 2) % palette.size()];
                if (res.glow > 0 && !addTrigger(colorTrigger(x, trigY + 5 * CELL, chGlow, g, dur, true, 1.0))) break;
                if (res.particles > 0 && !addTrigger(colorTrigger(x, trigY + 6 * CELL, chParticle, mixWhite(g, 0.35), dur, true, 0.9))) break;
                if (res.shapes > 0 && !addTrigger(colorTrigger(x, trigY + 7 * CELL, chShape, s, dur, true, opt.style == Style::Pastel ? 0.45 : 0.3))) break;
            }
            // fond et sol : versions tres sombres de la palette (pastel : claires)
            double bgSpan = beatUnits * 16;
            int j = 0;
            for (double x = startX; x <= endX; x += bgSpan, ++j) {
                RGB base = palette[j % palette.size()];
                RGB bg = opt.style == Style::Pastel ? mixWhite(base, 0.55) : scaleColor(base, 0.18);
                RGB ground = opt.style == Style::Pastel ? mixWhite(base, 0.3) : scaleColor(base, 0.3);
                if (!addTrigger(colorTrigger(x, trigY + 8 * CELL, CH_BG, bg, beatTime * 16, false, 1.0))) break;
                if (!addTrigger(colorTrigger(x, trigY + 9 * CELL, CH_GROUND, ground, beatTime * 16, false, 1.0))) break;
            }
        }

        return res;
    }
}
