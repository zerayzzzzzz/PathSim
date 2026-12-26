#pragma once

// 仅依赖 nlohmann/json；不需要把说明塞进 LuaAPI.h。
// 用法：
//   LuaAPIDoc doc;
//   std::string err;
//   if (!loadLuaAPIDocs(UTG("./config/lua_api_docs.json"), doc, &err)) {
//       // 打印 err 或写入日志
//   }
//   // 遍历 doc.groups / group.functions
//
// 如果路径含中文，调用处传 UTG(...) 转成项目使用的窄字符路径。
// 本文件只负责文档 JSON 的读写，不会自动加载说明，也没有改动 Lua 注册。

#include"include.h"

#include <map>
#include <utility>

struct LuaAPIDocParam {
    std::string name;
    std::string type;
    bool optional = false;
    std::string description;
};

struct LuaAPIDocReturn {
    std::string type;
    std::string description;
};

struct LuaAPIDocFunction {
    std::string name;
    std::string signature;
    std::string description;
    std::string notes;
    std::vector<LuaAPIDocParam> params;
    LuaAPIDocReturn returns;
    std::vector<std::string> examples;
};

struct LuaAPIDocGroup {
    std::string id;
    std::string title;
    std::string description;
    std::vector<LuaAPIDocFunction> functions;
};

struct LuaAPIDocMeta {
    std::string title;
    std::string version;
    std::string source;
    int function_count = 0;
    std::map<std::string, std::string> conventions;
};

struct LuaAPIDoc {
    LuaAPIDocMeta meta;
    std::vector<LuaAPIDocGroup> groups;
};
inline LuaAPIDoc lapiDoc = {};

// ---------- json -> C++ ----------
inline void from_json(const json& j, LuaAPIDocParam& p) {
    j.at("name").get_to(p.name);
    j.at("type").get_to(p.type);
    p.optional = j.value("optional", false);
    p.description = j.value("description", "");
}

inline void from_json(const nlohmann::json& j, LuaAPIDocReturn& r) {
    r.type = j.value("type", "");
    r.description = j.value("description", "");
}

inline void from_json(const nlohmann::json& j, LuaAPIDocFunction& f) {
    j.at("name").get_to(f.name);
    j.at("signature").get_to(f.signature);
    f.description = j.value("description", "");
    f.notes = j.value("notes", "");
    f.params = j.value("params", std::vector<LuaAPIDocParam>{});
    f.returns = j.value("returns", LuaAPIDocReturn{});
    f.examples = j.value("examples", std::vector<std::string>{});
}

inline void from_json(const nlohmann::json& j, LuaAPIDocGroup& g) {
    j.at("id").get_to(g.id);
    j.at("title").get_to(g.title);
    g.description = j.value("description", "");
    g.functions = j.value("functions", std::vector<LuaAPIDocFunction>{});
}

inline void from_json(const nlohmann::json& j, LuaAPIDocMeta& m) {
    m.title = j.value("title", "");
    m.version = j.value("version", "");
    m.source = j.value("source", "");
    m.function_count = j.value("function_count", 0);
    m.conventions = j.value("conventions", std::map<std::string, std::string>{});
}

inline void from_json(const nlohmann::json& j, LuaAPIDoc& d) {
    d.meta = j.at("meta").get<LuaAPIDocMeta>();
    d.groups = j.at("groups").get<std::vector<LuaAPIDocGroup>>();
}

// ---------- C++ -> json（需要另存文档时用） ----------
inline void to_json(nlohmann::json& j, const LuaAPIDocParam& p) {
    j = nlohmann::json{{"name", p.name}, {"type", p.type},
                       {"optional", p.optional}, {"description", p.description}};
}

inline void to_json(nlohmann::json& j, const LuaAPIDocReturn& r) {
    j = nlohmann::json{{"type", r.type}, {"description", r.description}};
}

inline void to_json(nlohmann::json& j, const LuaAPIDocFunction& f) {
    j = nlohmann::json{
        {"name", f.name}, {"signature", f.signature},
        {"description", f.description}, {"params", f.params},
        {"returns", f.returns}, {"examples", f.examples}
    };
    if (!f.notes.empty()) j["notes"] = f.notes;
}

inline void to_json(nlohmann::json& j, const LuaAPIDocGroup& g) {
    j = nlohmann::json{{"id", g.id}, {"title", g.title},
                       {"description", g.description}, {"functions", g.functions}};
}

inline void to_json(nlohmann::json& j, const LuaAPIDocMeta& m) {
    j = nlohmann::json{
        {"title", m.title}, {"version", m.version}, {"source", m.source},
        {"function_count", m.function_count}, {"conventions", m.conventions}
    };
}

inline void to_json(nlohmann::json& j, const LuaAPIDoc& d) {
    j = nlohmann::json{{"meta", d.meta}, {"groups", d.groups}};
}

// ---------- 解析 / 读写 ----------
inline bool parseLuaAPIDocs(const nlohmann::json& j, LuaAPIDoc& out, std::string* error = nullptr) {
    try {
        if (!j.is_object()) {
            if (error) *error = "LuaAPI doc JSON root must be an object";
            return false;
        }
        LuaAPIDoc tmp = j.get<LuaAPIDoc>();
        out = std::move(tmp);
        return true;
    }
    catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

inline bool loadLuaAPIDocs(const std::string& path, LuaAPIDoc& out, std::string* error = nullptr) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) {
        if (error) *error = "cannot open LuaAPI doc file: " + path;
        return false;
    }

    nlohmann::json j;
    try {
        ifs >> j;
    }
    catch (const std::exception& e) {
        if (error) *error = std::string("cannot parse LuaAPI doc JSON: ") + e.what();
        return false;
    }
    return parseLuaAPIDocs(j, out, error);
}

inline bool saveLuaAPIDocs(const std::string& path, const LuaAPIDoc& doc, std::string* error = nullptr) {
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs.is_open()) {
        if (error) *error = "cannot open output file: " + path;
        return false;
    }

    try {
        ofs << nlohmann::json(doc).dump(2);
    }
    catch (const std::exception& e) {
        if (error) *error = std::string("cannot serialize LuaAPI doc JSON: ") + e.what();
        return false;
    }
    return true;
}

// 给 UI 查找函数用；按完整名查，例如 "sim.render.pushVerts"。
inline const LuaAPIDocFunction* findLuaAPIDoc(const LuaAPIDoc& doc, const std::string& name) {
    for (const auto& g : doc.groups) {
        for (const auto& f : g.functions) {
            if (f.name == name) return &f;
        }
    }
    return nullptr;
}
