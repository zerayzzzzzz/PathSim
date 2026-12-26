#pragma once
#include"include.h"

struct Vertex { 
    glm::vec3 pos;
    glm::vec4 color; 
};
struct Vert_Point { 
    glm::vec3 pos;
    glm::vec3 conter;
    glm::vec4 color; 
};
struct Vert_Text { 
    glm::vec3 pos;// 屏幕空间 NDC 坐标
    glm::vec2 uv;// 指向图集里的字形
    glm::vec4 color;// RGBA 文字颜色
};

enum class PosTypeFlag {
    Pos = 1,
    Point,
    OnlyInt,
    OnlyFloat,
    Char
};

inline glm::vec3 getVec3byCS(std::vector<float> pos, glm::ivec3 CoordinateSys) {
    glm::vec3 pt = {};
    int place = 0;
    if (CoordinateSys.x) {
        if (pos.size() <= place) {
            if (logs)logs->AddRemind("节点设置错误:位置在\"getVec3byCS\"");
            return pt;
        }
        pt.x = pos[place++];
    }
    if (CoordinateSys.y) {
        if (pos.size() <= place) {
            if (logs)logs->AddRemind("节点设置错误:位置在\"getVec3byCS\"");
            return pt;
        }
        pt.y = pos[place++];
    }
    if (CoordinateSys.z) {
        if (pos.size() <= place) {
            if (logs)logs->AddRemind("节点设置错误:位置在\"getVec3byCS\"");
            return pt;
        }
        pt.z = pos[place++];
    }
    return pt;
}
inline glm::ivec3 getiVec3byCS(std::vector<int> pos, glm::ivec3 CoordinateSys) {
    glm::vec3 pt = {};
    int place = 0;
    if (CoordinateSys.x) {
        if (pos.size() <= place) {
            if (logs)logs->AddRemind("节点设置错误:位置在\"getiVec3byCS\"");
            return pt;
        }
        pt.x = pos[place++];
    }
    if (CoordinateSys.y) {
        if (pos.size() <= place) {
            if (logs)logs->AddRemind("节点设置错误:位置在\"getiVec3byCS\"");
            return pt;
        }
        pt.y = pos[place++];
    }
    if (CoordinateSys.z) {
        if (pos.size() <= place) {
            if (logs)logs->AddRemind("节点设置错误:位置在\"getiVec3byCS\"");
            return pt;
        }
        pt.z = pos[place++];
    }
    return pt;
}
inline glm::ivec2 getiVec2byCS(std::vector<int> pos, glm::ivec3 CoordinateSys) {
    glm::vec2 pt = {};
    std::vector<int>poss = pos;
    for (int i = poss.size() - 1; i >= 0; --i) {
        if (!CoordinateSys.x && i == 0 || !CoordinateSys.y && i == 1 || !CoordinateSys.z && i == 2) poss.erase(poss.begin() + i);
    }
    if (poss.size() < 2) { if (logs)logs->AddRemind("节点设置错误:位置在\"getiVec2byCS\""); return {}; }
    for (int i = 0; i < poss.size(); ++i) {
        if (i == 0)pt.x = poss[i];
        else if (i == 1)pt.y = poss[i];
    }
    return pt;
}

inline void pushTriangle(std::vector<Vertex>& poss, std::vector<glm::vec3>& lposs,glm::vec4 color, bool needSort = false) {
    if (lposs.size() < 3)return;
    std::vector<glm::vec3>& lp = lposs;
    if (needSort) {
        std::sort(lp.begin(), lp.end(), [](const glm::vec3& a, const glm::vec3& b) {
            if (a.x != b.x) return a.x < b.x;
            else if (a.y != b.y) return a.y < b.y;
            return a.z < b.z;
            });
    }
    for (int i = 0; i < lp.size() - 2; ++i) {
        poss.push_back({ lp[i],color });
        poss.push_back({ lp[i + 1],color });
        poss.push_back({ lp[i + 2],color });
    }
}
inline void pushTriangle(std::vector<Vert_Text>& poss, std::vector<glm::vec3>& lposs, std::vector<glm::vec2> uv, glm::vec4 color, bool needSort = false) {
    if (lposs.size() < 3)return;
    if (lposs.size() != uv.size())return;
    std::vector<glm::vec3>& lp = lposs;
    if (needSort) {
        std::sort(lp.begin(), lp.end(), [](const glm::vec3& a, const glm::vec3& b) {
            if (a.x != b.x) return a.x < b.x;
            else if (a.y != b.y) return a.y < b.y;
            return a.z < b.z;
            });
    }
    for (int i = 0; i < lp.size() - 2; ++i) {
        poss.push_back({ lp[i],uv[i],color });
        poss.push_back({ lp[i + 1],uv[i + 1],color });
        poss.push_back({ lp[i + 2],uv[i + 2],color });
    }
}
inline void pushLine(std::vector<Vertex>& poss, glm::vec3 begin, glm::vec3 end, glm::vec4 color, bool ct = false, glm::vec4 colort = {}) {
    poss.push_back({ begin,color });
    if (!ct) poss.push_back({ end  ,color });
    else poss.push_back({ end  ,colort });
}
inline void pushLines(std::vector<Vertex>& poss, std::vector<glm::vec3>lines, glm::vec4 color, bool ct = false, glm::vec4 colort = {}) {
    if (lines.size() < 2)return;
    for (int i = 0; i < lines.size(); i += 2) {
        poss.push_back({ lines[i],color });
        if (!ct) poss.push_back({ lines[i + 1]  ,color });
        else poss.push_back({ lines[i + 1]  ,colort });
    }
}
inline void pushPoints(std::vector<Vert_Point>& poss, std::vector<glm::vec3>&points, glm::vec3 center, glm::vec4 color, bool needSort = false) {
    if (points.size() < 3)return;
    std::vector<glm::vec3>& lp = points;
    if (needSort) {
        std::sort(lp.begin(), lp.end(), [](const glm::vec3& a, const glm::vec3& b) {
            if (a.x != b.x) return a.x < b.x;
            else if (a.y != b.y) return a.y < b.y;
            return a.z < b.z;
            });
    }
    for (int i = 0; i < lp.size() - 2; ++i) {
        poss.push_back({ lp[i],center,color });
        poss.push_back({ lp[i + 1],center,color });
        poss.push_back({ lp[i + 2],center,color });
    }
}

class PosBase {
private:
    struct IPos {
        virtual ~IPos() = default;
        virtual bool IsFlag(const std::string&flag) = 0;
        virtual bool IsPosFlag(PosTypeFlag flag) = 0;
        virtual void clearPos() = 0;
        int place = 0;
    };
    template<typename PosT>
    struct PossUnit :public IPos {
        std::vector<PosT>vertices = {};
        std::string flag = {};
        PosTypeFlag posflag;
        bool IsFlag(const std::string& flag)override {
            if (flag == this->flag)return true;
            return false;
        }
        bool IsPosFlag(PosTypeFlag flag)override {
            if (posflag == flag)return true;
            return false;
        }
        void clearPos()override { vertices.clear(); }
    };
    std::vector<std::unique_ptr<IPos>>posunits;
    std::mutex vert_mutex;
public:
    void pushVerts(std::string flag, PosTypeFlag posflag, int place = 1) {
        std::unique_lock<std::mutex> lock_th(vert_mutex);
        for (int i = 0; i < posunits.size(); ++i) { if (posunits[i]->IsFlag(flag))return; }
        if (posflag == PosTypeFlag::Pos) {
            auto p = std::make_unique<PossUnit<Vertex>>();
            p->flag = flag;
            p->posflag = posflag;
            p->place = place;
            posunits.emplace_back(std::move(p));
        }
        else if (posflag == PosTypeFlag::Point) {
            auto p = std::make_unique<PossUnit<Vert_Point>>();
            p->flag = flag;
            p->posflag = posflag;
            p->place = place;
            posunits.emplace_back(std::move(p));
        }
        else if (posflag == PosTypeFlag::OnlyInt) {
            auto p = std::make_unique<PossUnit<int>>();
            p->flag = flag;
            p->posflag = posflag;
            p->place = place;
            posunits.emplace_back(std::move(p));
        }
        else if (posflag == PosTypeFlag::OnlyFloat) {
            auto p = std::make_unique<PossUnit<float>>();
            p->flag = flag;
            p->posflag = posflag;
            p->place = place;
            posunits.emplace_back(std::move(p));
        }
        else if (posflag == PosTypeFlag::Char) {
            auto p = std::make_unique<PossUnit<Vert_Text>>();
            p->flag = flag;
            p->posflag = posflag;
            p->place = place;
            posunits.emplace_back(std::move(p));
        }
    }

    void setVerts(std::string flag, PosTypeFlag posflag, std::any verts) {
        std::unique_lock<std::mutex> lock_th(vert_mutex);
        for (auto& u : posunits) {
            if (u->IsFlag(flag)) {
                switch (posflag) {
                case PosTypeFlag::Pos: {
                    if (u->IsPosFlag(PosTypeFlag::Pos)) {
                        auto v = std::any_cast<std::vector<Vertex>>(&verts);
                        if (v) {
                            auto p = dynamic_cast<PossUnit<Vertex>*>(u.get());
                            if (p) {
                                p->vertices.clear();
                                p->vertices = *v;
                            }
                        }
                    }
                    break;
                }
                case PosTypeFlag::Point: {
                    if (u->IsPosFlag(PosTypeFlag::Point)) {
                        auto v = std::any_cast<std::vector<Vert_Point>>(&verts);
                        if (v) {
                            auto p = dynamic_cast<PossUnit<Vert_Point>*>(u.get());
                            if (p) {
                                p->vertices.clear();
                                p->vertices = *v;
                            }
                        }
                    }
                    break;
                }
                case PosTypeFlag::OnlyInt: {
                    if (u->IsPosFlag(PosTypeFlag::OnlyInt)) {
                        auto v = std::any_cast<std::vector<int>>(&verts);
                        if (v) {
                            auto p = dynamic_cast<PossUnit<int>*>(u.get());
                            if (p) {
                                p->vertices.clear();
                                p->vertices = *v;
                            }
                        }
                    }
                    break;
                }
                case PosTypeFlag::OnlyFloat: {
                    if (u->IsPosFlag(PosTypeFlag::OnlyFloat)) {
                        auto v = std::any_cast<std::vector<float>>(&verts);
                        if (v) {
                            auto p = dynamic_cast<PossUnit<float>*>(u.get());
                            if (p) {
                                p->vertices.clear();
                                p->vertices = *v;
                            }
                        }
                    }
                    break;
                }
                case PosTypeFlag::Char: {
                    if (u->IsPosFlag(PosTypeFlag::Char)) {
                        auto v = std::any_cast<std::vector<Vert_Text>>(&verts);
                        if (v) {
                            auto p = dynamic_cast<PossUnit<Vert_Text>*>(u.get());
                            if (p) {
                                p->vertices.clear();
                                p->vertices = *v;
                            }
                        }
                    }
                    break;
                }
                }
                break;
            }
        }
    }

    template<typename PosT>
    const std::vector<PosT>& getVerts(std::string flag) {
        for (auto& u : posunits) {
            if (u->IsFlag(flag)) {
                auto p = dynamic_cast<PossUnit<PosT>*>(u.get());
                if (p) { return p->vertices;/*返回指针，零拷贝*/ }
            }
        }
        static std::vector<PosT>vp = {};
        return vp;
    }

    void deleteAVerts(std::string flag) {
        std::unique_lock<std::mutex> lock_th(vert_mutex);
        for (int i = 0; i < posunits.size(); ++i) {
            if (posunits[i]->IsFlag(flag)) {
                posunits.erase(posunits.begin() + i);
                break;
            }
        }
    }
    void clear(int mod = 0) {
        std::unique_lock<std::mutex> lock_th(vert_mutex);
        if (mod == 0) { posunits.clear(); }
        else if (mod == 1) {
            for (int i = posunits.size() - 1; i >= 0; --i) {
                if (posunits[i]->place == 2) {
                    posunits.erase(posunits.begin() + i);
                }
            }
        }
    }
    void clearPoss() { for (int i = 0; i < posunits.size(); ++i) { posunits[i]->clearPos(); } }
};
