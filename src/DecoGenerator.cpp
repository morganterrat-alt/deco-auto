#include "DecoGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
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

    // ---------- Outils internes ----------

    namespace {
        constexpr double CELL = 30.0;

        std::string num(double v) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.2f", v);
            std::string s = buf;
            // retire les zeros inutiles : 15.00 -> 15, 1.50 -> 1.5
            if (s.find('.') != std::string::npos) {
                while (!s.empty() && s.back() == '0') s.pop_back();
                if (!s.empty() && s.back() == '.') s.pop_back();
            }
            if (s == "-0") s = "0";
            return s;
        }

        std::string withGroup(std::string const& groups, int group) {
            if (group <= 0) return groups;
            auto g = std::to_string(group);
            if (groups.empty()) return g;
            // evite les doublons
            std::stringstream ss(groups);
            std::string part;
            while (std::getline(ss, part, '.')) {
                if (part == g) return groups;
            }
            return groups + "." + g;
        }

        using Cell = std::pair<int, int>;

        struct Grid {
            double ox = 0, oy = 0; // origine de la grille

            int cx(double x) const { return (int)std::floor((x - ox) / CELL); }
            int cy(double y) const { return (int)std::floor((y - oy) / CELL); }
            double centerX(int c) const { return ox + c * CELL + CELL / 2; }
            double centerY(int c) const { return oy + c * CELL + CELL / 2; }
        };

        // Marque toutes les cases couvertes par un objet (on retrecit un peu le
        // rectangle pour ne pas deborder sur les cases voisines).
        void markCells(Grid const& g, SourceObj const& o, std::set<Cell>& out) {
            double inset = 2.0;
            double hw = std::max(1.0, o.halfW - inset);
            double hh = std::max(1.0, o.halfH - inset);
            int x0 = g.cx(o.x - hw), x1 = g.cx(o.x + hw);
            int y0 = g.cy(o.y - hh), y1 = g.cy(o.y + hh);
            // garde-fou contre des objets geants
            if (x1 - x0 > 400 || y1 - y0 > 400) return;
            for (int x = x0; x <= x1; ++x)
                for (int y = y0; y <= y1; ++y) out.insert({x, y});
        }

        ObjEntry makeObject(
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
            if (scale != 1.0) {
                e.set("128", num(scale));
                e.set("129", num(scale));
            }
            if (group > 0) e.set("57", std::to_string(group));
            return e;
        }
    }

    // ---------- Generation ----------

    Result generate(std::vector<SourceObj> const& src, Options const& opt) {
        Result res;
        if (src.empty()) return res;

        std::mt19937 rng(opt.seed);
        auto randf = [&](double a, double b) {
            return std::uniform_real_distribution<double>(a, b)(rng);
        };
        auto chance = [&](double p) { return randf(0, 1) < p; };

        int const colHalo = opt.colorBase;
        int const colParticle = opt.colorBase + 1;
        int const colPillar = opt.colorBase + 2;
        int const colShape = opt.colorBase + 3;

        // Origine de grille : calee sur le premier bloc solide (sinon le premier objet)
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

        // Plus basse case solide de chaque colonne = le "sol" de cette colonne
        std::vector<std::pair<int, int>> floorOfColumn; // (colonne, case)
        {
            std::set<int> cols;
            for (auto const& c : solid) cols.insert(c.first);
            for (int col : cols) {
                int lowest = 1 << 30;
                for (auto const& c : solid)
                    if (c.first == col) lowest = std::min(lowest, c.second);
                floorOfColumn.emplace_back(col, lowest);
            }
        }
        auto floorAt = [&](int col) -> int {
            for (auto const& [c, f] : floorOfColumn)
                if (c == col) return f;
            return -(1 << 30);
        };

        int const budget = opt.maxObjects;
        auto full = [&]() {
            if ((int)res.objects.size() >= budget) {
                res.capped = true;
                return true;
            }
            return false;
        };

        // 1) Halo neon : une copie agrandie et non touchable derriere chaque bloc / pic
        if (opt.halo) {
            for (auto const& o : src) {
                if (o.kind == Kind::Other) continue;
                if (full()) break;
                ObjEntry h = o.entry;
                double sx = entryScaleX(h), sy = entryScaleY(h);
                double pad = 10.0; // ~5 unites de chaque cote
                h.erase("32");
                h.set("128", num((CELL * sx + pad) / CELL));
                h.set("129", num((CELL * sy + pad) / CELL));
                h.set("21", std::to_string(colHalo));
                h.set("22", std::to_string(colHalo));
                int z = (int)h.getNum("25", 0);
                h.set("25", std::to_string(z - 10));
                // pas de liens / ID speciaux sur une copie de deco
                h.erase("108");
                h.set("57", withGroup(h.get("57"), opt.group));
                if (h.get("57").empty()) h.erase("57");
                res.objects.push_back(std::move(h));
                res.halo++;
            }
        }

        // 2) Piliers : remplissage sous la plateforme la plus basse de chaque colonne
        if (opt.pillars && !floorOfColumn.empty()) {
            int depth = opt.density == 0 ? 4 : (opt.density == 1 ? 7 : 11);
            // Si beaucoup de colonnes partagent la meme rangee la plus basse,
            // c'est un sol continu : rien a remplir dessous (on ne verrait rien).
            int baseRow = 1 << 30;
            for (auto const& [col, floor] : floorOfColumn) baseRow = std::min(baseRow, floor);
            int baseCount = 0;
            for (auto const& [col, floor] : floorOfColumn)
                if (floor == baseRow) baseCount++;
            bool hasGround = baseCount >= std::max(3, (int)(floorOfColumn.size() * 0.4));

            for (auto const& [col, floor] : floorOfColumn) {
                if (hasGround && floor == baseRow) continue;
                for (int k = 1; k <= depth; ++k) {
                    Cell c{col, floor - k};
                    if (hasGround && c.second < baseRow) break;
                    if (occupied.count(c)) break;
                    if (full()) break;
                    res.objects.push_back(makeObject(
                        opt.pillarID, grid.centerX(c.first), grid.centerY(c.second), 0, 1.0,
                        colPillar, -1 /* B3 */, -5, opt.group
                    ));
                    res.pillars++;
                }
            }
        }

        // 3) Formes de fond : grands carres en arriere-plan (B4)
        if (opt.shapes) {
            double step = CELL * (opt.density == 0 ? 10 : (opt.density == 1 ? 7 : 4));
            for (double x = minX; x <= maxX + 1; x += step) {
                if (full()) break;
                double sx = x + randf(-step * 0.3, step * 0.3);
                double sy = randf(minY - 2 * CELL, maxY + 3 * CELL);
                double scale = randf(2.5, 5.0);
                int r = (int)randf(0, 3);
                double rot = r == 0 ? 0 : (r == 1 ? 45 : std::round(randf(0, 90)));
                res.objects.push_back(makeObject(
                    opt.shapeID, sx, sy, rot, scale, colShape, -3 /* B4 */, -20, opt.group
                ));
                res.shapes++;
            }
        }

        // 4) Particules : petits losanges dans l'air, jamais collees au gameplay
        if (opt.particles) {
            double p = opt.density == 0 ? 0.035 : (opt.density == 1 ? 0.07 : 0.13);
            int cx0 = grid.cx(minX) - 1, cx1 = grid.cx(maxX) + 1;
            int cy0 = grid.cy(minY), cy1 = grid.cy(maxY) + 3;
            auto nearGameplay = [&](int x, int y) {
                for (int dx = -1; dx <= 1; ++dx)
                    for (int dy = -1; dy <= 1; ++dy)
                        if (occupied.count({x + dx, y + dy})) return true;
                return false;
            };
            for (int x = cx0; x <= cx1 && !full(); ++x) {
                int fl = floorAt(x);
                for (int y = cy0; y <= cy1; ++y) {
                    if (y <= fl) continue; // pas dans le sol / les piliers
                    if (nearGameplay(x, y)) continue;
                    if (!chance(p)) continue;
                    if (full()) break;
                    double scale = randf(0.2, 0.45);
                    double rot = chance(0.6) ? 45 : std::round(randf(0, 90));
                    res.objects.push_back(makeObject(
                        opt.particleID,
                        grid.centerX(x) + randf(-8, 8),
                        grid.centerY(y) + randf(-8, 8),
                        rot, scale, colParticle, 1 /* B2 */, -2, opt.group
                    ));
                    res.particles++;
                }
            }
        }

        return res;
    }
}
