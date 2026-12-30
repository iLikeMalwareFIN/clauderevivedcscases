// Minimal Valve KeyValues helpers (no Windows dependencies)
#pragma once
#include <cctype>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace kv {

struct Tok { std::string s; size_t pos, len; bool brace; };

inline std::vector<Tok> Tokenize(const std::string& t) {
    std::vector<Tok> out;
    size_t i = 0, n = t.size();
    while (i < n) {
        char c = t[i];
        if (isspace((unsigned char)c)) { ++i; continue; }
        if (c == '/' && i + 1 < n && t[i + 1] == '/') {
            while (i < n && t[i] != '\n') ++i;
            continue;
        }
        if (c == '{' || c == '}') { out.push_back({std::string(1, c), i, 1, true}); ++i; continue; }
        if (c == '"') {
            size_t start = ++i;
            while (i < n && t[i] != '"') i += (t[i] == '\\' && i + 1 < n) ? 2 : 1;
            out.push_back({t.substr(start, i - start), start, i - start, false});
            ++i;
        } else {
            size_t start = i;
            while (i < n && !isspace((unsigned char)t[i]) && t[i] != '{' && t[i] != '}' && t[i] != '"') ++i;
            out.push_back({t.substr(start, i - start), start, i - start, false});
        }
    }
    return out;
}

// items_game.txt: case def index -> first associated key def index
inline std::map<std::string, std::string> CaseKeys(const std::string& text) {
    std::map<std::string, std::string> keys;
    const auto toks = Tokenize(text);
    std::vector<std::string> path;
    for (size_t i = 0; i < toks.size(); ++i) {
        const Tok& t = toks[i];
        if (t.brace) {
            if (t.s == "}" && !path.empty()) path.pop_back();
            continue;
        }
        if (i + 1 >= toks.size()) break;
        if (toks[i + 1].brace) {
            if (toks[i + 1].s == "{") { path.push_back(t.s); ++i; }
            continue;
        }
        if (path.size() == 4 && path[1] == "items" && path[3] == "associated_items")
            keys.emplace(path[2], t.s);
        ++i;
    }
    return keys;
}

// (name, value) token pairs inside the "rarity_weights" block
inline std::vector<std::pair<Tok, Tok>> Weights(const std::string& text) {
    std::vector<std::pair<Tok, Tok>> out;
    const auto t = Tokenize(text);
    for (size_t i = 0; i + 1 < t.size(); ++i) {
        if (t[i].s != "rarity_weights" || t[i + 1].s != "{") continue;
        for (size_t j = i + 2; j + 1 < t.size() && !t[j].brace && !t[j + 1].brace; j += 2)
            out.push_back({t[j], t[j + 1]});
        break;
    }
    return out;
}

// Rewrites only the values; comments and layout are kept
inline bool SetWeights(std::string& text, const std::vector<std::string>& values) {
    const auto w = Weights(text);
    if (w.empty() || w.size() != values.size()) return false;
    for (size_t i = w.size(); i-- > 0;)
        text.replace(w[i].second.pos, w[i].second.len, values[i]);
    return true;
}

} // namespace kv
