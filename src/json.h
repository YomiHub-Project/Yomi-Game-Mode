// json.h - tiny JSON reader shared by net.cpp, extensions.cpp, search.cpp (owner: Claude). Header-only, no exceptions.
#pragma once
#include "core.h"
#include <cstring>
#include <cstdlib>
#include <algorithm>
namespace yomi {
struct JVal {
    enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
    std::string str; double num = 0; bool b = false;
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;
    const JVal* get(const char* k) const {
        for (auto& kv : obj) if (kv.first == k) return &kv.second;
        return nullptr;
    }
    std::wstring wstr(const char* k) const { auto v = get(k); return v && v->type == Str ? Utf8ToW(v->str) : L""; }
};

struct JParser {
    const char* p; const char* e; int depth = 0;
    void ws() { while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p; }
    bool parse(JVal& v) {
        ws();
        if (p >= e || ++depth > 64) return false;
        bool ok = false;
        if (*p == '{') {
            v.type = JVal::Obj; ++p; ws();
            if (p < e && *p == '}') { ++p; ok = true; }
            else for (;;) {
                JVal k; if (!str(k.str)) break;
                ws(); if (p >= e || *p != ':') break; ++p;
                JVal val; if (!parse(val)) break;
                v.obj.emplace_back(std::move(k.str), std::move(val));
                ws(); if (p < e && *p == ',') { ++p; ws(); continue; }
                if (p < e && *p == '}') { ++p; ok = true; }
                break;
            }
        } else if (*p == '[') {
            v.type = JVal::Arr; ++p; ws();
            if (p < e && *p == ']') { ++p; ok = true; }
            else for (;;) {
                JVal val; if (!parse(val)) break;
                v.arr.push_back(std::move(val));
                ws(); if (p < e && *p == ',') { ++p; continue; }
                if (p < e && *p == ']') { ++p; ok = true; }
                break;
            }
        } else if (*p == '"') {
            v.type = JVal::Str; ok = str(v.str);
        } else if (!strncmp(p, "true", std::min<size_t>(4, e - p))) { v.type = JVal::Bool; v.b = true; p += 4; ok = true; }
        else if (!strncmp(p, "false", std::min<size_t>(5, e - p))) { v.type = JVal::Bool; p += 5; ok = true; }
        else if (!strncmp(p, "null", std::min<size_t>(4, e - p))) { p += 4; ok = true; }
        else {
            char* end = nullptr; v.type = JVal::Num; v.num = strtod(p, &end);
            ok = end && end > p; if (ok) p = end;
        }
        --depth;
        return ok;
    }
    static void putUtf8(std::string& o, unsigned cp) {
        if (cp < 0x80) o += (char)cp;
        else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
        else { o += (char)(0xF0 | (cp >> 18)); o += (char)(0x80 | ((cp >> 12) & 0x3F)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
    }
    bool hex4(unsigned& cp) {
        if (e - p < 4) return false;
        cp = 0;
        for (int i = 0; i < 4; ++i) {
            char c = *p++; cp <<= 4;
            if (c >= '0' && c <= '9') cp |= c - '0';
            else if (c >= 'a' && c <= 'f') cp |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') cp |= c - 'A' + 10;
            else return false;
        }
        return true;
    }
    bool str(std::string& o) {
        ws(); if (p >= e || *p != '"') return false; ++p;
        while (p < e && *p != '"') {
            if (*p == '\\') {
                if (++p >= e) return false;
                char c = *p++;
                switch (c) {
                case 'n': o += '\n'; break; case 't': o += '\t'; break; case 'r': o += '\r'; break;
                case 'b': o += '\b'; break; case 'f': o += '\f'; break;
                case 'u': {
                    unsigned cp; if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp < 0xDC00 && e - p >= 6 && p[0] == '\\' && p[1] == 'u') {
                        p += 2; unsigned lo; if (!hex4(lo)) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    putUtf8(o, cp); break;
                }
                default: o += c;
                }
            } else o += *p++;
        }
        if (p >= e) return false;
        ++p;
        return true;
    }
};

// Parses UTF-8 JSON text; returns false on syntax error.
inline bool ParseJson(const std::string& text, JVal& out) {
    JParser jp{ text.data(), text.data() + text.size() };
    return jp.parse(out);
}
} // namespace yomi
