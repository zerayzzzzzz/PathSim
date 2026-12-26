#pragma once

// PathSim_About.json / PathSim_Guide.json 的 C++ 转换接口。
// 只依赖 nlohmann/json；不会自动加载文件，也不会改动界面。
//
// 用法示例：
//   PathSimAboutData about;
//   std::string err;
//   if (!loadPathSimAbout(UTG("./config/PathSim_About.json"), about, &err)) {
//       logs->AddRemind("关于页面加载失败: " + err);
//   }
//
//   PathSimGuideData guide;
//   if (!loadPathSimGuide(UTG("./config/PathSim_Guide.json"), guide, &err)) {
//       logs->AddRemind("指南加载失败: " + err);
//   }

#include "include.h"

// ============================================================
// PathSim_About.json
// ============================================================

struct PathSimAboutFeature {
    std::string title;
    std::string text;
};

struct PathSimAboutTech {
    std::string name;
    std::string role;
};

struct PathSimAboutData {
    std::string schema;
    std::string title;
    std::string subtitle;
    std::string version;
    std::string status;
    std::string author;
    std::string platform;
    std::string summary;
    std::vector<std::string> description;
    std::vector<PathSimAboutFeature> features;
    std::vector<PathSimAboutTech> tech_stack;
    std::vector<std::string> credits;
    std::string license;
    std::string copyright;
};
inline PathSimAboutData PSAbout = {};

inline void from_json(const nlohmann::json& j, PathSimAboutFeature& f) {
    f.title = j.value("title", "");
    f.text = j.value("text", "");
}

inline void from_json(const nlohmann::json& j, PathSimAboutTech& t) {
    t.name = j.value("name", "");
    t.role = j.value("role", "");
}

inline void from_json(const nlohmann::json& j, PathSimAboutData& d) {
    d.schema = j.value("schema", "");
    d.title = j.value("title", "");
    d.subtitle = j.value("subtitle", "");
    d.version = j.value("version", "");
    d.status = j.value("status", "");
    d.author = j.value("author", "");
    d.platform = j.value("platform", "");
    d.summary = j.value("summary", "");
    d.description = j.value("description", std::vector<std::string>{});
    d.features = j.value("features", std::vector<PathSimAboutFeature>{});
    d.tech_stack = j.value("tech_stack", std::vector<PathSimAboutTech>{});
    d.credits = j.value("credits", std::vector<std::string>{});
    d.license = j.value("license", "");
    d.copyright = j.value("copyright", "");
}

inline void to_json(nlohmann::json& j, const PathSimAboutFeature& f) {
    j = nlohmann::json{{"title", f.title}, {"text", f.text}};
}

inline void to_json(nlohmann::json& j, const PathSimAboutTech& t) {
    j = nlohmann::json{{"name", t.name}, {"role", t.role}};
}

inline void to_json(nlohmann::json& j, const PathSimAboutData& d) {
    j = nlohmann::json{
        {"schema", d.schema},
        {"title", d.title},
        {"subtitle", d.subtitle},
        {"version", d.version},
        {"status", d.status},
        {"author", d.author},
        {"platform", d.platform},
        {"summary", d.summary},
        {"description", d.description},
        {"features", d.features},
        {"tech_stack", d.tech_stack},
        {"credits", d.credits},
        {"license", d.license},
        {"copyright", d.copyright}
    };
}

// ============================================================
// PathSim_Guide.json
// ============================================================

struct PathSimGuideTopic {
    std::string title;
    std::vector<std::string> body;
    std::vector<std::string> steps;
    std::vector<std::string> tips;
    std::vector<std::string> examples;
};

struct PathSimGuideSection {
    std::string id;
    std::string title;
    std::string summary;
    std::vector<PathSimGuideTopic> topics;
};

struct PathSimGuideData {
    std::string schema;
    std::string title;
    std::string version;
    std::string language;
    std::string summary;
    std::vector<PathSimGuideSection> sections;
};
inline PathSimGuideData PSGuide = {};

inline void from_json(const nlohmann::json& j, PathSimGuideTopic& t) {
    t.title = j.value("title", "");
    t.body = j.value("body", std::vector<std::string>{});
    t.steps = j.value("steps", std::vector<std::string>{});
    t.tips = j.value("tips", std::vector<std::string>{});
    t.examples = j.value("examples", std::vector<std::string>{});
}

inline void from_json(const nlohmann::json& j, PathSimGuideSection& s) {
    s.id = j.value("id", "");
    s.title = j.value("title", "");
    s.summary = j.value("summary", "");
    s.topics = j.value("topics", std::vector<PathSimGuideTopic>{});
}

inline void from_json(const nlohmann::json& j, PathSimGuideData& d) {
    d.schema = j.value("schema", "");
    d.title = j.value("title", "");
    d.version = j.value("version", "");
    d.language = j.value("language", "");
    d.summary = j.value("summary", "");
    d.sections = j.value("sections", std::vector<PathSimGuideSection>{});
}

inline void to_json(nlohmann::json& j, const PathSimGuideTopic& t) {
    j = nlohmann::json{
        {"title", t.title},
        {"body", t.body},
        {"steps", t.steps},
        {"tips", t.tips},
        {"examples", t.examples}
    };
}

inline void to_json(nlohmann::json& j, const PathSimGuideSection& s) {
    j = nlohmann::json{
        {"id", s.id},
        {"title", s.title},
        {"summary", s.summary},
        {"topics", s.topics}
    };
}

inline void to_json(nlohmann::json& j, const PathSimGuideData& d) {
    j = nlohmann::json{
        {"schema", d.schema},
        {"title", d.title},
        {"version", d.version},
        {"language", d.language},
        {"summary", d.summary},
        {"sections", d.sections}
    };
}

// ============================================================
// 解析 / 读写
// ============================================================

inline bool parsePathSimAbout(const nlohmann::json& j, PathSimAboutData& out,
                              std::string* error = nullptr) {
    try {
        if (!j.is_object()) {
            if (error) *error = "About JSON root must be an object";
            return false;
        }
        out = j.get<PathSimAboutData>();
        return true;
    }
    catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

inline bool parsePathSimGuide(const nlohmann::json& j, PathSimGuideData& out,
                              std::string* error = nullptr) {
    try {
        if (!j.is_object()) {
            if (error) *error = "Guide JSON root must be an object";
            return false;
        }
        out = j.get<PathSimGuideData>();
        return true;
    }
    catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

inline bool readPathSimJsonFile(const std::string& path, nlohmann::json& j,
                                std::string* error = nullptr) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) {
        if (error) *error = "cannot open file: " + path;
        return false;
    }
    try {
        ifs >> j;
    }
    catch (const std::exception& e) {
        if (error) *error = std::string("cannot parse JSON: ") + e.what();
        return false;
    }
    return true;
}

inline bool loadPathSimAbout(const std::string& path, PathSimAboutData& out,
                             std::string* error = nullptr) {
    nlohmann::json j;
    if (!readPathSimJsonFile(path, j, error)) return false;
    return parsePathSimAbout(j, out, error);
}

inline bool loadPathSimGuide(const std::string& path, PathSimGuideData& out,
                             std::string* error = nullptr) {
    nlohmann::json j;
    if (!readPathSimJsonFile(path, j, error)) return false;
    return parsePathSimGuide(j, out, error);
}

inline bool savePathSimAbout(const std::string& path, const PathSimAboutData& data,
                             std::string* error = nullptr) {
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs.is_open()) {
        if (error) *error = "cannot open output file: " + path;
        return false;
    }
    try {
        ofs << nlohmann::json(data).dump(2);
    }
    catch (const std::exception& e) {
        if (error) *error = std::string("cannot serialize About JSON: ") + e.what();
        return false;
    }
    return true;
}

inline bool savePathSimGuide(const std::string& path, const PathSimGuideData& data,
                             std::string* error = nullptr) {
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs.is_open()) {
        if (error) *error = "cannot open output file: " + path;
        return false;
    }
    try {
        ofs << nlohmann::json(data).dump(2);
    }
    catch (const std::exception& e) {
        if (error) *error = std::string("cannot serialize Guide JSON: ") + e.what();
        return false;
    }
    return true;
}

// 用于界面里按分类 id 查找指南分类。
inline const PathSimGuideSection* findGuideSection(const PathSimGuideData& guide,
                                                   const std::string& id) {
    for (const auto& section : guide.sections) {
        if (section.id == id) return &section;
    }
    return nullptr;
}
