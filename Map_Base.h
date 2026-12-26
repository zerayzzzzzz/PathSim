#pragma once
#include"include.h"

class IMAP {
public:
    virtual ~IMAP() = default; //析构必须加
    bool IsScript = false;
    std::string scpath = "";
    std::string name = "";//名字
    int mapmask = 0;//地图标识
    virtual std::string GetabeFlag() = 0;
    virtual std::vector<DrawFlag>& GetDrawflags() = 0;
    virtual std::vector<FuncPens>& GetPens() = 0;
    virtual void setDrawConfig() = 0;

    virtual std::any GetMapAny()const = 0;
    virtual std::any GetMapSizeAny() const = 0;
    virtual std::any GetStartAny()const = 0;
    virtual std::any GetEndAny()const = 0;

    virtual std::vector<Vertex> getVerts_Triangle(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys) { return {}; }
    virtual std::vector<Vertex> getVerts_Line(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys) { return {}; }
    virtual std::vector<Vert_Point> getVerts_Point(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys) { return {}; }
    virtual std::vector<Vert_Text> getVerts_Text(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys) { return {}; }

    virtual bool InMapAny(const glm::ivec2& pos)const = 0;

    virtual void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag) = 0;

    virtual bool Save(const std::string path) const = 0;
    virtual bool Load(std::ifstream& ifs) = 0;
    virtual void Clear() = 0;
};
template<typename MapT,typename NodeT,typename PosT, typename NeighborT,typename StrT, typename PriT>
class MAP_BASE:public IMAP {
public:
    virtual ~MAP_BASE() = default;
    
    //获取坐标对应的地图元素位置
    virtual StrT GetRealPos(const PosT& pos)const = 0;
    //判断坐标是否在地图范围内
    virtual bool InMap(const PosT& pos) const = 0;

    //获取pos所有相邻格子（核心接口！四边形4邻/8邻，六边形6邻，由子类实现）
    virtual std::vector<NeighborT> GetNeighbors(const PosT& pos) const { return {}; }
    virtual std::vector<NeighborT> GetNeighbors(const StrT& place) const { return {}; }

    //设置节点代价
    virtual void SetPrice(const PosT& pos, float price) {}
    //获取两个格子之间移动代价（平地=1，障碍=Infinity，可做权重地图）
    virtual PriT GetMovePrice(const PosT& from, const PosT& to) const = 0;
    //获取全图最小代价
    virtual PriT GetMinPrice()const { return PriT(); }

    //设置格子可通行状态
    virtual void SetWalk(const PosT& pos, bool walk) {}
    //检测格子是否可通行
    virtual bool IsWalk(const PosT& pos) const { return bool(); }
    //获取起点与终点
    virtual PosT GetStart()const = 0;
    virtual PosT GetEnd()const = 0;

    //获取地图尺寸
    virtual PosT GetMapSize() const { return PosT(); }
    virtual StrT GetMapSize(StrT) const { return StrT(); }
    //设置地图尺寸
    virtual void SetMapSize(const PosT& size) {}

    //获取单个地图元素
    virtual NodeT GetGrid(const PosT& pos)const = 0;
    virtual NodeT& GetGridptr(const PosT& pos) = 0;
    //获取整个地图数据
    virtual MapT GetMap()const = 0;
    virtual const MapT& GetMapcref()const = 0;
    virtual MapT& GetMapref() = 0;
    virtual const MapT* GetMapcptr()const = 0;
    virtual MapT* GetMapptr() = 0;

    virtual float getScale() const { return 1; }

    //地图与屏幕坐标转换
    virtual StrT WorldToMap(glm::vec4 pos)const = 0;
    virtual glm::vec2 MapToWorld(const PosT& pos)const = 0;

    //保存/导出地图
    virtual bool SaveMap(const std::string path)const { return false; }
    //加载/导入地图
    virtual bool LoadMap(std::ifstream& ifs) { return false; }

    std::any GetMapAny()const override { return GetMap(); }
    std::any GetMapSizeAny() const override { return GetMapSize(); }
    std::any GetStartAny()const override { return GetStart(); }
    std::any GetEndAny()const override { return GetEnd(); }
    bool InMapAny(const glm::ivec2& pos)const override { return InMap(pos); }
    bool Save(const std::string path)const override { return SaveMap(path); }
    bool Load(std::ifstream& ifs) override { return LoadMap(ifs); }
};
class MAP_SCRIPT :public IMAP {
    std::string GetabeFlag()override { return {}; }
    std::vector<DrawFlag>& GetDrawflags()override { static std::vector<DrawFlag>nothing = {}; return nothing; }
    std::vector<FuncPens>& GetPens()override { static std::vector<FuncPens>nothing = {}; return nothing; }
    void setDrawConfig()override {}

    std::any GetMapAny()const override { return std::any(); }
    std::any GetMapSizeAny() const override { return std::any(); }
    std::any GetStartAny()const override { return std::any(); }
    std::any GetEndAny()const override { return std::any(); }

    bool InMapAny(const glm::ivec2& pos)const override { return bool(); }

    void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag)override {}

    bool Save(const std::string path) const override { return bool(); }
    bool Load(std::ifstream& ifs) override { return bool(); }
    void Clear() override {};
};

struct Grid_2D4S {
    glm::ivec2 rbp = {};//网格坐标
    float fprice = 1.0f;//浮点型移动代价
    bool hinder = false;//障碍物
    bool begin = false;
    bool end = false;
    void Save(std::ofstream& ofs) const {
        ofs.write((const char*)&rbp, sizeof(rbp));
        ofs.write((const char*)&fprice, sizeof(fprice));
        ofs.write((const char*)&hinder, sizeof(hinder));
        ofs.write((const char*)&begin, sizeof(begin));
        ofs.write((const char*)&end, sizeof(end));
    }
    void Load(std::ifstream& ifs) {
        ifs.read((char*)&rbp, sizeof(rbp));
        ifs.read((char*)&fprice, sizeof(fprice));
        ifs.read((char*)&hinder, sizeof(hinder));
        ifs.read((char*)&begin, sizeof(begin));
        ifs.read((char*)&end, sizeof(end));
    }
};
class MAP_2D_ARR1D :public MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>{//上层数据结构抽象类
public:
    std::vector<Grid_2D4S> mapgrids = {};
    std::string abeflag = "drawgrid";
    std::vector<DrawFlag>drawflag = { 
        {"grid",PosTypeFlag::Pos,ShaderKindFlag::Triangle,1},
        {"node",PosTypeFlag::Pos,ShaderKindFlag::Triangle,2},
        {"grid_net",PosTypeFlag::Pos,ShaderKindFlag::Line,1 },
        {"price",PosTypeFlag::Char,ShaderKindFlag::Text,1 } };
    std::string GetabeFlag()override { return abeflag; }
    std::vector<DrawFlag>& GetDrawflags()override { return drawflag; }
    int w = 0, h = 0;
    float minprice = FLT_MAX;
    std::vector<FuncPens>pens = { {"空",0},{"地块",1},{"代价",2,1},{"障碍物",3},{"起点",4},{"终点",5},{"橡皮",6} ,{"清除地块",7} };
    std::vector<FuncPens>& GetPens()override { return pens; }

    void setDrawConfig()override {
        shaders.pushABE(abeflag);
        shaders.pushVertcomb(abeflag, "grid", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)}},
            900, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "grid_net", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
            800, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "node", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
            900, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "price", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), 0},
            {1, 2, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), offsetof(Vert_Text,uv)},
            {2, 4, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), offsetof(Vert_Text,color)} },
            900, sizeof(Vert_Text));
    }

    void CreateAMap() {
        SetMapSize({ 30,30 });
        for (int i = 0; i < mapgrids.size(); ++i) {
            mapgrids[i].fprice = rand() % 4 + 1;
            if (rand() % 10 > 4)mapgrids[i].hinder = true;
            mapgrids[i].rbp = GetMapPos(i);
        }
        ComputeMinPrice();
    }
    void PrintMapMsg() {
        for (int i = 0; i < mapgrids.size(); ++i) {
            printf("(%d,%d--%.0f-%d)", mapgrids[i].rbp.x, mapgrids[i].rbp.y, mapgrids[i].fprice, mapgrids[i].hinder);
            if (i % w == (w - 1))std::cout << "\n";
        }
    }
    glm::ivec2 GetMapPos(int mask) {
        return { mask % w,mask / w };
    }
    int GetRealPos(const glm::ivec2& pos)const override {
        if (InMap(pos)) return w * pos.y + pos.x;
        else return -1;
    }
    bool InMap(const glm::ivec2& pos)const override {
        if (pos.x >= 0 && pos.x < w && pos.y >= 0 && pos.y < h)return true;
        return false;
    }

    void SetPrice(const glm::ivec2& pos, float price)override { mapgrids[GetRealPos(pos)].fprice = price; ComputeMinPrice(); }
    float GetMovePrice(const glm::ivec2& from, const glm::ivec2& to)const override {
        if (!IsWalk(to))return -1;
        else {
            if (IsSlant(from, to)) return mapgrids[GetRealPos(to)].fprice * 1.4142f;
            else return mapgrids[GetRealPos(to)].fprice;
        }
    }
    void ComputeMinPrice() {
        minprice = FLT_MAX;
        for (int i = 0; i < mapgrids.size(); ++i) {
            float p = mapgrids[i].fprice;
            if (p > 0 && p < minprice)minprice = p;
        }
        if (minprice == FLT_MAX)minprice = 1;
    }
    float GetMinPrice()const override { return (minprice < 1) ? 1 : ((minprice > INT_MAX - 1) ? 1 : minprice); }

    void SetWalk(const glm::ivec2& pos, bool walk)override { mapgrids[GetRealPos(pos)].hinder = walk; }
    bool IsWalk(const glm::ivec2& pos)const override {
        if (mapgrids[GetRealPos(pos)].hinder)return false;
        else return true;
    }

    void SetBegin(const glm::ivec2& pos, bool begin) {
        if (begin)mapgrids[GetRealPos(pos)].begin = begin;
        else {
            for (int i = 0; i < mapgrids.size(); ++i)if (mapgrids[i].begin)mapgrids[i].begin = false;
        }
    }
    bool IsBegin(const glm::ivec2& pos) {
        if (mapgrids[GetRealPos(pos)].begin)return true;
        else return false;
    }
    void SetEnd(const glm::ivec2& pos, bool end) {
        if (end)mapgrids[GetRealPos(pos)].end = end;
        else {
            for (int i = 0; i < mapgrids.size(); ++i)if (mapgrids[i].end)mapgrids[i].end = false;
        }
    }
    bool IsEnd(const glm::ivec2& pos) {
        if (mapgrids[GetRealPos(pos)].end)return true;
        else return false;
    }

    glm::ivec2 GetStart()const override {
        for (int i = 0; i < mapgrids.size(); ++i)if (mapgrids[i].begin) { return mapgrids[i].rbp; }
        return { -1,-1 };
    }
    glm::ivec2 GetEnd()const override {
        for (int i = 0; i < mapgrids.size(); ++i)if (mapgrids[i].end) { return mapgrids[i].rbp; }
        return { -1,-1 };
    }

    glm::ivec2 GetMapSize()const override { return {w,h}; }
    void SetMapSize(const glm::ivec2& size)override {
        w = size.x;
        h = size.y;
        mapgrids.resize(w * h);
        for (int i = 0; i < w * h; ++i)mapgrids[i].rbp = { i % w,i / w };
    }

    Grid_2D4S GetGrid(const glm::ivec2& pos)const override { return mapgrids[GetRealPos(pos)]; }
    Grid_2D4S& GetGridptr(const glm::ivec2& pos)override { return mapgrids[GetRealPos(pos)]; }
    std::vector<Grid_2D4S> GetMap()const override { return mapgrids; }
    const std::vector<Grid_2D4S>& GetMapcref()const override { return mapgrids; }
    std::vector<Grid_2D4S>& GetMapref()override { return mapgrids; }
    const std::vector<Grid_2D4S>* GetMapcptr()const override { return &mapgrids; }
    std::vector<Grid_2D4S>* GetMapptr()override { return &mapgrids; }

    void Clear() override {
        mapgrids.clear();
        w = 0, h = 0;
        minprice = FLT_MAX;
    }

private:
    bool IsSlant(const glm::ivec2& from, const glm::ivec2& to)const {
        if ((from.x - to.x) != 0 && (from.y - to.y) != 0)return true;
        return false;
    }
};

class MAP_2D4S :public MAP_2D_ARR1D {
public :
    std::vector<glm::ivec2> GetNeighbors(const glm::ivec2& pos)const override {
        std::vector<glm::ivec2>poss = {};
        for (int i = pos.y - 1; i <= pos.y + 1 && i < h; ++i) {
            if (i < 0)continue;
            for (int j = pos.x - 1; j <= pos.x + 1 && j < w; ++j) {
                if (j < 0)continue;
                if (j == pos.x && i == pos.y)continue;
                glm::ivec2 vec = { j,i };
                poss.emplace_back(vec);
            }
        }
        return poss;
    }

    void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag)override {
        if (penmask == 0)return;
        glm::ivec2 mpos = {};
        if (WorldToMap(pos) != -1) mpos = mapgrids[WorldToMap(pos)].rbp;
        else {
            mpos.x = pos.x / pos.w;
            mpos.y = pos.y / pos.w;
            if (pos.x < 0)mpos.x -= 1;
            if (pos.y < 0)mpos.y -= 1;
        }
        switch (eventflag) {
        case PathSim_MouseEvents::PS_MOUSEDOWM: {
            if (penmask == 1) { addGrid(mpos); }
            else if (penmask == 2) {
                if (InMap(mpos)) {
                    if (pens[penmask].sav.fSav >= 1 && pens[penmask].sav.fSav <= 99.9) SetPrice(mpos, pens[penmask].sav.fSav);
                    else {
                        if (logs)logs->AddRemind("代价应设置在[1,99.9)");
                    }
                }
            }
            else if (penmask == 3) { if (InMap(mpos) && IsWalk(mpos)) { SetWalk(mpos, true); } }
            else if (penmask == 4) {
                if (InMap(mpos) && !IsBegin(mpos)) {
                    SetBegin({}, false);
                    SetBegin(mpos, true);
                }
            }
            else if (penmask == 5) {
                if (InMap(mpos) && !IsEnd(mpos)) {
                    SetEnd({}, false);
                    SetEnd(mpos, true);
                }
            }
            else if (penmask == 6) {
                if (InMap(mpos)) {
                    if (!IsWalk(mpos)) SetWalk(mpos, false);
                    if (IsBegin(mpos)) SetBegin(mpos, false);
                    if (IsEnd(mpos)) SetEnd(mpos, false);
                }
            }
            else if (penmask == 7) { delGrid(mpos); }
            break;
        }
        }
    }
    void addGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wp = 0;
        int hp = 0;
        if (mask.x + 1 > w) { wp = mask.x - w + 1; }
        if (wp) {
            Grid_2D4S g2;
            for (int i = h; i > 0; --i) {
                int cnt = wp;
                while (cnt) {
                    mapgrids.insert(mapgrids.begin() + i * w, g2);
                    cnt--;
                }
            }
            w += wp;
        }
        if (mask.y + 1 > h) { hp = mask.y - h + 1; }
        if (hp) {
            Grid_2D4S g2;
            for (int i = 0; i < hp * w; ++i) {
                mapgrids.insert(mapgrids.begin() + mapgrids.size(), g2);
            }
            h += hp;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }
    void delGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wd = 0;
        int hd = 0;
        if (mask.x + 1 <= w) { wd = abs(mask.x - w + 1); }
        if (wd) {
            for (int i = h; i > 0; --i) {
                int cnt = 1;
                while (cnt<=wd) {
                    int num = i * w - cnt;
                    mapgrids.erase(mapgrids.begin() + num);

                    cnt++;
                }
            }
            w -= wd;
        }
        if (mask.y + 1 <= h) { hd = abs(mask.y - h + 1); }
        if (hd) {
            for (int i = 0; i < hd * w; ++i) {
                mapgrids.pop_back();
            }
            h -= hd;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }

    std::vector<Vertex> getVerts_Triangle(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid") {
                    glm::vec2 pos;
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
                                         moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        std::vector<glm::vec3>poss = {};
                        poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
                        if (mapgrids[i].begin) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Begin));
                        }
                        else if (mapgrids[i].end) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::End));
                        }
                        else if (mapgrids[i].hinder) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Obstacle));
                        }
                        else {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid));
                        }
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vertex> getVerts_Line(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid_net") {
                    glm::vec2 pos;
                    if (isDrawBackNet()) {
                        bool xtop = false;
                        bool xdown = false;
                        bool ytop = false;
                        bool ydown = false;
                        bool testc[4] = { true,true,true,true };
                        glm::vec4 vec = { moddle.x ,moddle.x ,moddle.y ,moddle.y };
                        while (!xtop || !xdown || !ytop || !ydown) {
                            if (vec.x < side[2]) {
                                if (testc[0]) {
                                    pushLine(vertices,
                                        getVec3byCS({ vec.x,moddle.y - dside[3] }, CoordinateSys),
                                        getVec3byCS({ vec.x,moddle.y + (dside[1] - dside[3]) }, CoordinateSys),
                                        getDrawColor(GridTheme::X));
                                    testc[0] = false;
                                }
                                else {
                                    pushLine(vertices,
                                        getVec3byCS({ vec.x,moddle.y - dside[3] }, CoordinateSys),
                                        getVec3byCS({ vec.x,moddle.y + (dside[1] - dside[3]) }, CoordinateSys),
                                        getDrawColor(GridTheme::Backgrid));
                                }
                                vec.x += moddle.z;
                            }
                            else xtop = true;
                            if (vec.y > side[0]) {
                                if (testc[1]) {
                                    pushLine(vertices,
                                        getVec3byCS({ vec.y,moddle.y - dside[3] }, CoordinateSys),
                                        getVec3byCS({ vec.y,moddle.y + (dside[1] - dside[3]) }, CoordinateSys),
                                        getDrawColor(GridTheme::X));
                                    testc[1] = false;
                                }
                                else {
                                    pushLine(vertices,
                                        getVec3byCS({ vec.y,moddle.y - dside[3] }, CoordinateSys),
                                        getVec3byCS({ vec.y,moddle.y + (dside[1] - dside[3]) }, CoordinateSys),
                                        getDrawColor(GridTheme::Backgrid));
                                }
                                vec.y -= moddle.z;
                            }
                            else xdown = true;
                            if (vec.z < side[3]) {
                                if (testc[2]) {
                                    pushLine(vertices,
                                        getVec3byCS({ vec[0], vec[1] }, CoordinateSys),
                                        getVec3byCS({ vec[0], vec[3] }, CoordinateSys),
                                        getDrawColor(GridTheme::Y));
                                    testc[2] = false;
                                }
                                else {
                                    pushLine(vertices,
                                        getVec3byCS({ moddle.x - dside[2],vec.z }, CoordinateSys),
                                        getVec3byCS({ moddle.x + (dside[0] - dside[2]),vec.z }, CoordinateSys),
                                        getDrawColor(GridTheme::Backgrid));
                                }
                                vec.z += moddle.z;
                            }
                            else ytop = true;
                            if (vec.w > side[1]) {
                                if (testc[3]) {
                                    pushLine(vertices,
                                        getVec3byCS({ moddle.x - dside[2],vec.w }, CoordinateSys),
                                        getVec3byCS({ moddle.x + (dside[0] - dside[2]),vec.w }, CoordinateSys),
                                        getDrawColor(GridTheme::Y));
                                    testc[3] = false;
                                }
                                else {
                                    pushLine(vertices,
                                        getVec3byCS({ moddle.x - dside[2],vec.w }, CoordinateSys),
                                        getVec3byCS({ moddle.x + (dside[0] - dside[2]),vec.w }, CoordinateSys),
                                        getDrawColor(GridTheme::Backgrid));
                                }
                                vec.w -= moddle.z;
                            }
                            else ydown = true;
                        }
                    }
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
                                         moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        // 左上，右上，右下，左下
                        if (pos.x == 0) {
                            pushLine(vertices,
                                getVec3byCS({ vec[0], vec[1] }, CoordinateSys),
                                getVec3byCS({ vec[0], vec[3] }, CoordinateSys),
                                getDrawColor(GridTheme::Grid_net));
                        }
                        if (pos.y == 0) {
                            pushLine(vertices,
                                getVec3byCS({ vec[0], vec[1] }, CoordinateSys),
                                getVec3byCS({ vec[2], vec[1] }, CoordinateSys),
                                getDrawColor(GridTheme::Grid_net));
                        }
                        pushLines(vertices, {
                            getVec3byCS({vec[2], vec[1]}, CoordinateSys),
                            getVec3byCS({vec[2], vec[3]}, CoordinateSys),
                            getVec3byCS({vec[2], vec[3]}, CoordinateSys),
                            getVec3byCS({vec[0], vec[3]}, CoordinateSys),
                            }, getDrawColor(GridTheme::Grid_net));
                    }
                    {
                        pushLines(vertices, {
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            }, getDrawColor(GridTheme::Backbound));
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vert_Text>getVerts_Text(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vert_Text>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Char && flag == "price" && isDrawObsValue()) {
                    glm::vec2 pos = {};
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = mapgrids[i].rbp;
                        float vec[4] = { moddle.x + (pos.x + 0.02f) * moddle.z,        moddle.y + (pos.y + 0.02f) * moddle.z ,//左上
                                         moddle.x + (pos.x + 1.0f - 0.02f) * moddle.z,        moddle.y + (pos.y + 1.0f - 0.02f) * moddle.z };//右下
                        if ((vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1]))continue;
                        std::vector<char>cs = {};
                        int test_point = 0;
                        for (char& c : std::to_string(mapgrids[i].fprice)) {
                            if (test_point == 1) { cs.emplace_back(c); break; }
                            if (c == '.') test_point++;
                            cs.emplace_back(c);
                        }
                        std::vector<Vert_Text> vt = CharRenderer.getVerts(cs, { vec[0],vec[1],vec[2] - vec[0],vec[3] - vec[1] }, { 0.8f,0.8f,0.8f,0.8f },0.02f * moddle.z);
                        for (auto& v : vt)vertices.emplace_back(v);
                    }
                }
            }
        }
        return vertices;
    }

    int WorldToMap(glm::vec4 pos)const override {
        int x = pos.x / pos.w;
        int y = pos.y / pos.w;
        if (pos.x < 0)x -= 1;
        if (pos.y < 0)y -= 1;
        return GetRealPos({ x,y });
    }
    glm::vec2 MapToWorld(const glm::ivec2& pos)const override {
        return { pos.x,     pos.y };
    }

    bool SaveMap(const std::string path)const override {
        std::string filepath = path + name + ".sav";
        std::ofstream ofs(UTG(filepath), std::ios::binary);
        if (ofs.is_open()) {
            int size = name.size();
            ofs.write((const char*)&size, sizeof(size));
            ofs.write(name.data(), size);
            ofs.write((const char*)&mapmask, sizeof(mapmask));

            ofs.write((const char*)&mapmask, sizeof(mapmask));
            ofs.write((const char*)&w, sizeof(w));
            ofs.write((const char*)&h, sizeof(h));
            ofs.write((const char*)&minprice, sizeof(minprice));
            size = mapgrids.size();
            ofs.write((const char*)&size, sizeof(size));
            for (int i = 0; i < size; ++i)mapgrids[i].Save(ofs);
            ofs.close();
            return true;
        }
        else return false;
    }
    bool LoadMap(std::ifstream &ifs) override {
        ifs.read((char*)&mapmask, sizeof(mapmask));
        ifs.read((char*)&w, sizeof(w));
        ifs.read((char*)&h, sizeof(h));
        ifs.read((char*)&minprice, sizeof(minprice));
        int size = 0;
        ifs.read((char*)&size, sizeof(size));
        for (int i = 0; i < size; ++i) {
            Grid_2D4S gds = {};
            gds.Load(ifs);
            mapgrids.emplace_back(gds);
        }
        return true;
    }
};
class MAP_2D4S_ISOM :public MAP_2D_ARR1D {
public:
    std::vector<glm::ivec2> GetNeighbors(const glm::ivec2& pos)const override {
        std::vector<glm::ivec2>poss = {};
        for (int i = pos.y - 1; i <= pos.y + 1 && i < h; ++i) {
            if (i < 0)continue;
            for (int j = pos.x - 1; j <= pos.x + 1 && j < w; ++j) {
                if (j < 0)continue;
                if (j == pos.x && i == pos.y)continue;
                glm::ivec2 vec = { j,i };
                poss.emplace_back(vec);
            }
        }
        return poss;
    }

    void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag)override {
        if (penmask == 0)return;
        glm::ivec2 mpos = {};
        if (WorldToMap(pos) != -1) mpos = mapgrids[WorldToMap(pos)].rbp;
        else mpos = WorldToMapInc(pos);
        switch (eventflag) {
        case PathSim_MouseEvents::PS_MOUSEDOWM: {
            if (penmask == 1) { addGrid(mpos); }
            else if (penmask == 2) {
                if (InMap(mpos)) {
                    if (pens[penmask].sav.fSav >= 1 && pens[penmask].sav.fSav <= 99.9) SetPrice(mpos, pens[penmask].sav.fSav);
                    else {
                        if (logs)logs->AddRemind("代价应设置在[1,99.9)");
                    }
                }
            }
            else if (penmask == 3) { if (InMap(mpos) && IsWalk(mpos)) { SetWalk(mpos, true); } }
            else if (penmask == 4) {
                if (InMap(mpos) && !IsBegin(mpos)) {
                    SetBegin({}, false);
                    SetBegin(mpos, true);
                }
            }
            else if (penmask == 5) {
                if (InMap(mpos) && !IsEnd(mpos)) {
                    SetEnd({}, false);
                    SetEnd(mpos, true);
                }
            }
            else if (penmask == 6) {
                if (InMap(mpos)) {
                    if (!IsWalk(mpos)) SetWalk(mpos, false);
                    if (IsBegin(mpos)) SetBegin(mpos, false);
                    if (IsEnd(mpos)) SetEnd(mpos, false);
                }
            }
            else if (penmask == 7) { delGrid(mpos); }
            break;
        }
        }
    }
    void addGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wp = 0;
        int hp = 0;
        if (mask.x + 1 > w) { wp = mask.x - w + 1; }
        if (wp) {
            Grid_2D4S g2;
            for (int i = h; i > 0; --i) {
                int cnt = wp;
                while (cnt) {
                    mapgrids.insert(mapgrids.begin() + i * w, g2);
                    cnt--;
                }
            }
            w += wp;
        }
        if (mask.y + 1 > h) { hp = mask.y - h + 1; }
        if (hp) {
            Grid_2D4S g2;
            for (int i = 0; i < hp * w; ++i) {
                mapgrids.insert(mapgrids.begin() + mapgrids.size(), g2);
            }
            h += hp;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }
    void delGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wd = 0;
        int hd = 0;
        if (mask.x + 1 <= w) { wd = abs(mask.x - w + 1); }
        if (wd) {
            for (int i = h; i > 0; --i) {
                int cnt = 1;
                while (cnt <= wd) {
                    int num = i * w - cnt;
                    mapgrids.erase(mapgrids.begin() + num);

                    cnt++;
                }
            }
            w -= wd;
        }
        if (mask.y + 1 <= h) { hd = abs(mask.y - h + 1); }
        if (hd) {
            for (int i = 0; i < hd * w; ++i) {
                mapgrids.pop_back();
            }
            h -= hd;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }

    std::vector<Vertex> getVerts_Triangle(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid") {
                    glm::vec2 pos;
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
                                         moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        std::vector<glm::vec3>poss = {};
                        poss.push_back(getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys));
                        poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z,vec[1] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z,vec[3] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys));
                        if (mapgrids[i].begin) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Begin));
                        }
                        else if (mapgrids[i].end) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::End));
                        }
                        else if (mapgrids[i].hinder) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Obstacle));
                        }
                        else {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid));
                        }
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vertex> getVerts_Line(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid_net") {
                    if (isDrawBackNet()) {
                        //竖线（y）绿横线（x）红
                        glm::vec2 up = { moddle.x ,moddle.y };
                        glm::vec2 down = { moddle.x ,moddle.y };
                        bool upline1_d = false;
                        bool upline2_d = false;
                        bool downline1_t = false;
                        bool downline2_t = false;

                        glm::vec2 left = {};
                        glm::vec2 right = {};
                        while (!upline1_d || !upline2_d || !downline1_t || !downline2_t) {
                            if (!upline1_d) {
                                GetVecsPos(up, { 2,-1 }, { side[0],side[1] }, { 0,1 }, left);
                                if (left.y > side[3]) GetVecsPos(up, { 2,-1 }, { side[2],side[3] }, { 1,0 }, left);
                                GetVecsPos(up, { 2,-1 }, { side[2],side[3] }, { 0,1 }, right);
                                if (right.y > side[3]) upline1_d = true;
                                if (!upline1_d) {
                                    if (up == down) {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::X));
                                    }
                                    else {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::Backgrid));
                                    }
                                }
                            }
                            if (!upline2_d) {
                                GetVecsPos(up, { 2,1 }, { side[2],side[3] }, { 0,1 }, right);
                                if (right.y > side[3]) GetVecsPos(up, { 2,1 }, { side[2],side[3] }, { 1,0 }, right);
                                GetVecsPos(up, { 2,1 }, { side[0],side[1] }, { 0,1 }, left);
                                if (left.y > side[3]) upline2_d = true;
                                if (!upline2_d) {
                                    if (up == down) {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::Y));
                                    }
                                    else {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::Backgrid));
                                    }
                                }
                            }
                            if (!downline1_t) {
                                GetVecsPos(down, { 2,-1 }, { side[0],side[1] }, { 0,1 }, left);
                                if (left.y < side[1]) downline1_t = true;
                                GetVecsPos(down, { 2,-1 }, { side[2],side[3] }, { 0,1 }, right);
                                if (right.y < side[1]) GetVecsPos(down, { 2,-1 }, { side[0],side[1] }, { 1,0 }, right);
                                if (!downline1_t) {
                                    if (up == down) {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::X));
                                    }
                                    else {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::Backgrid));
                                    }
                                }
                            }
                            if (!downline2_t) {
                                GetVecsPos(down, { 2,1 }, { side[2],side[3] }, { 0,1 }, right);
                                if (right.y < side[1]) downline2_t = true;
                                GetVecsPos(down, { 2,1 }, { side[0],side[1] }, { 0,1 }, left);
                                if (left.y < side[1]) GetVecsPos(down, { 2,1 }, { side[0],side[1] }, { 1,0 }, left);
                                if (!downline2_t) {
                                    if (up == down) {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::Y));
                                    }
                                    else {
                                        pushLine(vertices,
                                            getVec3byCS({ left.x,left.y }, CoordinateSys),
                                            getVec3byCS({ right.x,right.y }, CoordinateSys),
                                            getDrawColor(GridTheme::Backgrid));
                                    }
                                }
                            }
                            up.y += 1 * moddle.z;
                            down.y -= 1 * moddle.z;
                        }
                    }
                    glm::vec2 pos;
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
                                         moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        pushLines(vertices, {
                            getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys),
                            getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys),
                            getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys),
                            getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys),
                            getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys),
                            getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys),
                            getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys),
                            }, getDrawColor(GridTheme::Grid_net));
                    }
                    {
                        pushLines(vertices, {
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            }, getDrawColor(GridTheme::Backbound));
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vert_Text>getVerts_Text(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vert_Text>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Char && flag == "price" && isDrawObsValue()) {
                    glm::vec2 pos = {};
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - 1 + 0.02f) * moddle.z,       moddle.y + (pos.y - 0.5 + 0.02f) * moddle.z ,//左上
                                         moddle.x + (pos.x + 1 - 0.02f) * moddle.z,       moddle.y + (pos.y + 0.5 - 0.02f) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        std::vector<char>cs = {};
                        int test_point = 0;
                        for (char& c : std::to_string(mapgrids[i].fprice)) {
                            if (test_point == 1) { cs.emplace_back(c); break; }
                            if (c == '.') test_point++;
                            cs.emplace_back(c);
                        }
                        std::vector<Vert_Text> vt = CharRenderer.getVerts(cs, { vec[0],vec[1],vec[2] - vec[0],vec[3] - vec[1] }, { 0.8f,0.8f,0.8f,0.8f }, 0.02f * moddle.z);
                        for (auto& v : vt)vertices.emplace_back(v);
                    }
                }
            }
        }
        return vertices;
    }

    glm::ivec2 WorldToMapInc(glm::vec4 pos)const {
        float dis = sqrt(5) / 5 * 2;
        float Ax = pos.x / pos.w;
        float Ay = pos.y / pos.w;
        float OBx = hypot(Ax, Ay) * fabs(cosAngle({ Ax,Ay }, { 2, 1 }));
        float OBy = hypot(Ax, Ay) * fabs(cosAngle({ Ax,Ay }, { 2,-1 }));
        int x = sqrt(hypot(Ax, Ay) * hypot(Ax, Ay) - OBy * OBy) / dis;
        int y = sqrt(hypot(Ax, Ay) * hypot(Ax, Ay) - OBx * OBx) / dis;
        if (vecCross({ -2,1 }, { Ax,Ay }) > 0)x = -(x + 1);
        if (vecCross({ 2, 1 }, { Ax,Ay }) < 0)y = -(y + 1);
        return { x,y };
    }
    int WorldToMap(glm::vec4 pos)const override { return GetRealPos(WorldToMapInc(pos)); }
    glm::vec2 MapToWorld(const glm::ivec2& pos)const override {//返回菱形中心点
        glm::vec2 scrpos = { -pos.y,0.5 + pos.y * 0.5 };
        scrpos.x += pos.x * 1;
        scrpos.y += pos.x * 0.5;
        return { scrpos.x,     scrpos.y };
    }

    bool SaveMap(const std::string path)const override {
        std::string filepath = path + name + ".sav";
        std::ofstream ofs(UTG(filepath), std::ios::binary);
        if (ofs.is_open()) {
            int size = name.size();
            ofs.write((const char*)&size, sizeof(size));
            ofs.write(name.data(), size);
            ofs.write((const char*)&mapmask, sizeof(mapmask));

            ofs.write((const char*)&mapmask, sizeof(mapmask));
            ofs.write((const char*)&w, sizeof(w));
            ofs.write((const char*)&h, sizeof(h));
            ofs.write((const char*)&minprice, sizeof(minprice));
            size = mapgrids.size();
            ofs.write((const char*)&size, sizeof(size));
            for (int i = 0; i < size; ++i)mapgrids[i].Save(ofs);
            ofs.close();
            return true;
        }
        else return false;
    }
    bool LoadMap(std::ifstream& ifs) override {
        ifs.read((char*)&mapmask, sizeof(mapmask));
        ifs.read((char*)&w, sizeof(w));
        ifs.read((char*)&h, sizeof(h));
        ifs.read((char*)&minprice, sizeof(minprice));
        int size = 0;
        ifs.read((char*)&size, sizeof(size));
        for (int i = 0; i < size; ++i) {
            Grid_2D4S gds = {};
            gds.Load(ifs);
            mapgrids.emplace_back(gds);
        }
        return true;
    }
};
class MAP_2D6S_FT :public MAP_2D_ARR1D {
public:
    float GetMovePrice(const glm::ivec2& from, const glm::ivec2& to)const override {
        if (!IsWalk(to))return -1;
        else return mapgrids[GetRealPos(to)].fprice;
    }

    std::vector<glm::ivec2> GetNeighbors(const glm::ivec2& pos)const override {
        std::vector<glm::ivec2>poss = {};
        if (pos.x % 2 == 0) {
            poss.push_back({ pos.x - 1,pos.y - 1 });
            poss.push_back({ pos.x,pos.y - 1 });
            poss.push_back({ pos.x + 1,pos.y - 1 });
            poss.push_back({ pos.x - 1,pos.y });
            poss.push_back({ pos.x + 1,pos.y });
            poss.push_back({ pos.x,pos.y + 1 });
        }
        else {
            poss.push_back({ pos.x,pos.y - 1 });
            poss.push_back({ pos.x - 1,pos.y });
            poss.push_back({ pos.x + 1,pos.y });
            poss.push_back({ pos.x - 1,pos.y + 1 });
            poss.push_back({ pos.x,pos.y + 1 });
            poss.push_back({ pos.x + 1,pos.y + 1 });
        }
        for (int i = poss.size() - 1; i >= 0; --i) { if (!InMap(poss[i]))poss.erase(poss.begin() + i); }
        return poss;
    }

    void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag)override {
        if (penmask == 0)return;
        glm::ivec2 mpos = {};
        if (WorldToMap(pos) != -1) mpos = mapgrids[WorldToMap(pos)].rbp;
        else mpos = WorldToMapInc(pos);
        switch (eventflag) {
        case PathSim_MouseEvents::PS_MOUSEDOWM: {
            if (penmask == 1) { addGrid(mpos); }
            else if (penmask == 2) {
                if (InMap(mpos)) {
                    if (pens[penmask].sav.fSav >= 1 && pens[penmask].sav.fSav <= 99.9) SetPrice(mpos, pens[penmask].sav.fSav);
                    else {
                        if (logs)logs->AddRemind("代价应设置在[1,99.9)");
                    }
                }
            }
            else if (penmask == 3) { if (InMap(mpos) && IsWalk(mpos)) { SetWalk(mpos, true); } }
            else if (penmask == 4) {
                if (InMap(mpos) && !IsBegin(mpos)) {
                    SetBegin({}, false);
                    SetBegin(mpos, true);
                }
            }
            else if (penmask == 5) {
                if (InMap(mpos) && !IsEnd(mpos)) {
                    SetEnd({}, false);
                    SetEnd(mpos, true);
                }
            }
            else if (penmask == 6) {
                if (InMap(mpos)) {
                    if (!IsWalk(mpos)) SetWalk(mpos, false);
                    if (IsBegin(mpos)) SetBegin(mpos, false);
                    if (IsEnd(mpos)) SetEnd(mpos, false);
                }
            }
            else if (penmask == 7) { delGrid(mpos); }
            break;
        }
        }
    }
    void addGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wp = 0;
        int hp = 0;
        if (mask.x + 1 > w) { wp = mask.x - w + 1; }
        if (wp) {
            Grid_2D4S g2;
            for (int i = h; i > 0; --i) {
                int cnt = wp;
                while (cnt) {
                    mapgrids.insert(mapgrids.begin() + i * w, g2);
                    cnt--;
                }
            }
            w += wp;
        }
        if (mask.y + 1 > h) { hp = mask.y - h + 1; }
        if (hp) {
            Grid_2D4S g2;
            for (int i = 0; i < hp * w; ++i) {
                mapgrids.insert(mapgrids.begin() + mapgrids.size(), g2);
            }
            h += hp;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }
    void delGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wd = 0;
        int hd = 0;
        if (mask.x + 1 <= w) { wd = abs(mask.x - w + 1); }
        if (wd) {
            for (int i = h; i > 0; --i) {
                int cnt = 1;
                while (cnt <= wd) {
                    int num = i * w - cnt;
                    mapgrids.erase(mapgrids.begin() + num);

                    cnt++;
                }
            }
            w -= wd;
        }
        if (mask.y + 1 <= h) { hd = abs(mask.y - h + 1); }
        if (hd) {
            for (int i = 0; i < hd * w; ++i) {
                mapgrids.pop_back();
            }
            h -= hd;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }

    std::vector<Vertex> getVerts_Triangle(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid") {
                    glm::vec2 pos;
                    moddle.z = moddle.z * scale;
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - 0.5) * moddle.z,       moddle.y + (pos.y - sqrt(3) / 4) * moddle.z ,//左上
                                         moddle.x + (pos.x + 0.5) * moddle.z,       moddle.y + (pos.y + sqrt(3) / 4) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        std::vector<glm::vec3>poss = {};
                        poss.push_back(getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys));
                        poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys));
                        if (mapgrids[i].begin) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Begin));
                        }
                        else if (mapgrids[i].end) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::End));
                        }
                        else if (mapgrids[i].hinder) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Obstacle));
                        }
                        else {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid));
                        }
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vertex> getVerts_Line(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid_net") {
                    glm::vec2 pos;
                    moddle.z = moddle.z * scale;
                    if (isDrawBackNet()) {
                        const glm::ivec4 dround = {
                            (side[0] - moddle.x) / moddle.z / 0.75 - 1,(side[1] - moddle.y) / moddle.z / (sqrt(3) / 2) - 1,
                            (side[2] - moddle.x) / moddle.z / 0.75 + 1,(side[3] - moddle.y) / moddle.z / (sqrt(3) / 2) + 1 };
                        for (int i = dround[1]; i <= dround[3]; ++i) {
                            for (int j = dround[0]; j <= dround[2]; ++j) {
                                if (i == 0) {
                                    pushLine(vertices,
                                        getVec3byCS({ moddle.x,moddle.y - dside[3] }, CoordinateSys),
                                        getVec3byCS({ moddle.x,moddle.y + (dside[1] - dside[3]) }, CoordinateSys),
                                        getDrawColor(GridTheme::X));
                                }
                                if (j == 0) {
                                    pushLine(vertices,
                                        getVec3byCS({ moddle.x,moddle.y - dside[3] }, CoordinateSys),
                                        getVec3byCS({ moddle.x,moddle.y + (dside[1] - dside[3]) }, CoordinateSys),
                                        getDrawColor(GridTheme::Y));
                                }
                                pos = MapToWorld({ j,i });
                                float vec[4] = { moddle.x + (pos.x - 0.5) * moddle.z,       moddle.y + (pos.y - sqrt(3) / 4) * moddle.z ,//左上
                                                 moddle.x + (pos.x + 0.5) * moddle.z,       moddle.y + (pos.y + sqrt(3) / 4) * moddle.z };//右下
                                pushLines(vertices, {
                                    getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                                    getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys),
                                    getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                                    getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                                    getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys),
                                    }, getDrawColor(GridTheme::Backgrid));
                            }
                        }
                    }
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        pos = MapToWorld(GetMapPos(i));   
                        float vec[4] = { moddle.x + (pos.x - 0.5) * moddle.z,       moddle.y + (pos.y - sqrt(3) / 4) * moddle.z ,//左上
                                         moddle.x + (pos.x + 0.5) * moddle.z,       moddle.y + (pos.y + sqrt(3) / 4) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        pushLines(vertices, {
                            getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys),
                            getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                            getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys),
                            getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys),
                            }, getDrawColor(GridTheme::Grid_net));
                    }
                    {
                        pushLines(vertices, {
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            }, getDrawColor(GridTheme::Backbound));
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vert_Text>getVerts_Text(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vert_Text>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Char && flag == "price" && isDrawObsValue()) {
                    glm::vec2 pos = {};
                    moddle.z = moddle.z * scale;
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - 0.5 + 0.02f) * moddle.z,       moddle.y + (pos.y - sqrt(3) / 4 + 0.02f) * moddle.z ,//左上
                                         moddle.x + (pos.x + 0.5 - 0.02f) * moddle.z,       moddle.y + (pos.y + sqrt(3) / 4 - 0.02f) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        std::vector<char>cs = {};
                        int test_point = 0;
                        for (char& c : std::to_string(mapgrids[i].fprice)) {
                            if (test_point == 1) { cs.emplace_back(c); break; }
                            if (c == '.') test_point++;
                            cs.emplace_back(c);
                        }
                        std::vector<Vert_Text> vt = CharRenderer.getVerts(cs, { vec[0],vec[1],vec[2] - vec[0],vec[3] - vec[1] }, { 0.8f,0.8f,0.8f,0.8f }, 0.02f * moddle.z);
                        for (auto& v : vt)vertices.emplace_back(v);
                    }
                }
            }
        }
        return vertices;
    }

    glm::ivec2 WorldToMapInc(glm::vec4 pos)const {
        const static float SQRT3 = sqrt(3);
        const static float HX = 0.5;
        const static float HY = SQRT3 / 4;
        const static float XSIZE = 0.75;

        float px = pos.x / pos.w / scale;
        float py = pos.y / pos.w / scale;

        const float cnt = fabs(fmod(px, XSIZE));

        glm::vec2 mask = {};
        int x = px / XSIZE;
        int y = 0;
        if (cnt < 0.25 || cnt > 0.5) {
            if (cnt > 0.5) {
                if (px >= 0)x++;
                else x--;
            }
            if ((x & 1) == 0)py += HY;
            y = py / (HY * 2);
            if (py < 0)y--;
        }
        else {
            if (px < 0)x--;
            y = py / (HY * 2);
            glm::vec2 poss[3] = {};
            if (x % 2 == 0) {
                x += 1;
                poss[0] = { x,y };
                poss[1] = { x - 1,y };
                poss[2] = { x - 1,y + 1 };
                float d0 = glm::distance(MapToWorld(poss[0]), { px,py });
                float d1 = glm::distance(MapToWorld(poss[1]), { px,py });
                float d2 = glm::distance(MapToWorld(poss[2]), { px,py });
                d0 < d1 ? (d0 < d2 ? mask = poss[0] : (d2 < d1 ? mask = poss[2] : mask)) : (d1 < d2 ? mask = poss[1] : (d2 < d0 ? mask = poss[2] : mask));
            }
            else {
                poss[0] = { x,y };
                poss[1] = { x + 1,y };
                poss[2] = { x + 1,y + 1 };
                float d0 = glm::distance(MapToWorld(poss[0]), { px,py });
                float d1 = glm::distance(MapToWorld(poss[1]), { px,py });
                float d2 = glm::distance(MapToWorld(poss[2]), { px,py });
                d0 < d1 ? (d0 < d2 ? mask = poss[0] : (d2 < d1 ? mask = poss[2] : mask)) : (d1 < d2 ? mask = poss[1] : (d2 < d0 ? mask = poss[2] : mask));
            }
            x = mask.x;
            y = mask.y;
        }
        return { x,y };
    }
    int WorldToMap(glm::vec4 pos)const override { return GetRealPos(WorldToMapInc(pos)); }
    glm::vec2 MapToWorld(const glm::ivec2& pos)const override {//返回六边形中心点
        glm::vec2 scrpos = { pos.x * 0.75,pos.y * sqrt(3) / 2 };
        if (abs(pos.x % 2) == 1) scrpos.y += sqrt(3) / 4;
        return { scrpos.x,scrpos.y };
    }

    bool SaveMap(const std::string path)const override {
        std::string filepath = path + name + ".sav";
        std::ofstream ofs(UTG(filepath), std::ios::binary);
        if (ofs.is_open()) {
            int size = name.size();
            ofs.write((const char*)&size, sizeof(size));
            ofs.write(name.data(), size);
            ofs.write((const char*)&mapmask, sizeof(mapmask));

            ofs.write((const char*)&mapmask, sizeof(mapmask));
            ofs.write((const char*)&w, sizeof(w));
            ofs.write((const char*)&h, sizeof(h));
            ofs.write((const char*)&minprice, sizeof(minprice));
            size = mapgrids.size();
            ofs.write((const char*)&size, sizeof(size));
            for (int i = 0; i < size; ++i)mapgrids[i].Save(ofs);
            ofs.close();
            return true;
        }
        else return false;
    }
    bool LoadMap(std::ifstream& ifs) override {
        ifs.read((char*)&mapmask, sizeof(mapmask));
        ifs.read((char*)&w, sizeof(w));
        ifs.read((char*)&h, sizeof(h));
        ifs.read((char*)&minprice, sizeof(minprice));
        int size = 0;
        ifs.read((char*)&size, sizeof(size));
        for (int i = 0; i < size; ++i) {
            Grid_2D4S gds = {};
            gds.Load(ifs);
            mapgrids.emplace_back(gds);
        }
        return true;
    }

    float getScale()const override { return scale; }
private:
    float scale = 1.5f;
    void BubbleSort(std::vector<glm::vec2>& poss) {
        for (int i = 1; i < poss.size(); ++i) {
            for (int j = 0; j < poss.size() - i; ++j) {
                if (poss[j].x > poss[j + 1].x || (poss[j].x == poss[j + 1].x && poss[j].y < poss[j + 1].y)) {
                    glm::vec2 temp = poss[j];
                    poss[j] = poss[j + 1];
                    poss[j + 1] = temp;
                }
            }
        }
    }
};
class MAP_2D6S_PT :public MAP_2D_ARR1D {
public:
    float GetMovePrice(const glm::ivec2& from, const glm::ivec2& to)const override {
        if (!IsWalk(to))return -1;
        else return mapgrids[GetRealPos(to)].fprice;
    }

    std::vector<glm::ivec2> GetNeighbors(const glm::ivec2& pos)const override {
        std::vector<glm::ivec2>poss = {};
        if (pos.y % 2 == 0) {
            poss.push_back({ pos.x - 1,pos.y - 1 });
            poss.push_back({ pos.x,pos.y - 1 });
            poss.push_back({ pos.x - 1,pos.y });
            poss.push_back({ pos.x + 1,pos.y });
            poss.push_back({ pos.x - 1,pos.y + 1 });
            poss.push_back({ pos.x,pos.y + 1 });
        }
        else {
            poss.push_back({ pos.x,pos.y - 1 });
            poss.push_back({ pos.x + 1,pos.y - 1 });
            poss.push_back({ pos.x - 1,pos.y });
            poss.push_back({ pos.x + 1,pos.y });
            poss.push_back({ pos.x,pos.y + 1 });
            poss.push_back({ pos.x + 1,pos.y + 1 });
        }
        for (int i = poss.size() - 1; i >= 0; --i) { if (!InMap(poss[i]))poss.erase(poss.begin() + i); }
        return poss;
    }

    void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag)override {
        if (penmask == 0)return;
        glm::ivec2 mpos = {};
        if (WorldToMap(pos) != -1) mpos = mapgrids[WorldToMap(pos)].rbp;
        else mpos = WorldToMapInc(pos);
        switch (eventflag) {
        case PathSim_MouseEvents::PS_MOUSEDOWM: {
            if (penmask == 1) { addGrid(mpos); }
            else if (penmask == 2) {
                if (InMap(mpos)) {
                    if (pens[penmask].sav.fSav >= 1 && pens[penmask].sav.fSav <= 99.9) SetPrice(mpos, pens[penmask].sav.fSav);
                    else {
                        if (logs)logs->AddRemind("代价应设置在[1,99.9)");
                    }
                }
            }
            else if (penmask == 3) { if (InMap(mpos) && IsWalk(mpos)) { SetWalk(mpos, true); } }
            else if (penmask == 4) {
                if (InMap(mpos) && !IsBegin(mpos)) {
                    SetBegin({}, false);
                    SetBegin(mpos, true);
                }
            }
            else if (penmask == 5) {
                if (InMap(mpos) && !IsEnd(mpos)) {
                    SetEnd({}, false);
                    SetEnd(mpos, true);
                }
            }
            else if (penmask == 6) {
                if (InMap(mpos)) {
                    if (!IsWalk(mpos)) SetWalk(mpos, false);
                    if (IsBegin(mpos)) SetBegin(mpos, false);
                    if (IsEnd(mpos)) SetEnd(mpos, false);
                }
            }
            else if (penmask == 7) { delGrid(mpos); }
            break;
        }
        }
    }
    void addGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wp = 0;
        int hp = 0;
        if (mask.x + 1 > w) { wp = mask.x - w + 1; }
        if (wp) {
            Grid_2D4S g2;
            for (int i = h; i > 0; --i) {
                int cnt = wp;
                while (cnt) {
                    mapgrids.insert(mapgrids.begin() + i * w, g2);
                    cnt--;
                }
            }
            w += wp;
        }
        if (mask.y + 1 > h) { hp = mask.y - h + 1; }
        if (hp) {
            Grid_2D4S g2;
            for (int i = 0; i < hp * w; ++i) {
                mapgrids.insert(mapgrids.begin() + mapgrids.size(), g2);
            }
            h += hp;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }
    void delGrid(glm::ivec2 mask) {
        if (mask.x < 0 || mask.y < 0)return;
        int wd = 0;
        int hd = 0;
        if (mask.x + 1 <= w) { wd = abs(mask.x - w + 1); }
        if (wd) {
            for (int i = h; i > 0; --i) {
                int cnt = 1;
                while (cnt <= wd) {
                    int num = i * w - cnt;
                    mapgrids.erase(mapgrids.begin() + num);

                    cnt++;
                }
            }
            w -= wd;
        }
        if (mask.y + 1 <= h) { hd = abs(mask.y - h + 1); }
        if (hd) {
            for (int i = 0; i < hd * w; ++i) {
                mapgrids.pop_back();
            }
            h -= hd;
        }

        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                mapgrids[GetRealPos({ j,i })].rbp = { j,i };
            }
        }
    }

    std::vector<Vertex> getVerts_Triangle(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid") {
                    glm::vec2 pos;
                    moddle.z = moddle.z * scale;
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - sqrt(3) / 4) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
                                         moddle.x + (pos.x + sqrt(3) / 4) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        std::vector<glm::vec3>poss = {};
                        poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z,vec[1] }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[0],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[2],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[0],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys));
                        poss.push_back(getVec3byCS({ vec[2],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys));
                        poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z,vec[3] }, CoordinateSys));
                        if (mapgrids[i].begin) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Begin));
                        }
                        else if (mapgrids[i].end) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::End));
                        }
                        else if (mapgrids[i].hinder) {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Obstacle));
                        }
                        else {
                            MAPRUNLOCK();
                            pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid));
                        }
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vertex> getVerts_Line(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "grid_net") {
                    glm::vec2 pos;
                    moddle.z = moddle.z * scale;
                    if (isDrawBackNet()) {
                        const glm::ivec4 dround = {
                            (side[0] - moddle.x) / moddle.z / (sqrt(3) / 2) - 1,(side[1] - moddle.y) / moddle.z / 0.75 - 1,
                            (side[2] - moddle.x) / moddle.z / (sqrt(3) / 2) + 1,(side[3] - moddle.y) / moddle.z / 0.75 + 1 };
                        for (int i = dround[1]; i <= dround[3]; ++i) {
                            for (int j = dround[0]; j <= dround[2]; ++j) {
                                if (i == 0) {
                                    pushLine(vertices,
                                        getVec3byCS({ moddle.x,moddle.y - dside[3] }, CoordinateSys),
                                        getVec3byCS({ moddle.x,moddle.y + (dside[1] - dside[3]) }, CoordinateSys),
                                        getDrawColor(GridTheme::X));
                                }
                                if (j == 0) {
                                    pushLine(vertices,
                                        getVec3byCS({ moddle.x - dside[2],moddle.y }, CoordinateSys),
                                        getVec3byCS({ moddle.x + (dside[0] - dside[2]),moddle.y }, CoordinateSys),
                                        getDrawColor(GridTheme::Y));
                                }
                                pos = MapToWorld({ j,i });
                                float vec[4] = { moddle.x + (pos.x - sqrt(3) / 4) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
                                                 moddle.x + (pos.x + sqrt(3) / 4) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
                                pushLines(vertices, {
                                    getVec3byCS({ moddle.x + pos.x * moddle.z,vec[1] }, CoordinateSys),
                                    getVec3byCS({ vec[0],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ vec[0],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ vec[0],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ vec[0],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ moddle.x + pos.x * moddle.z,vec[3] }, CoordinateSys),
                                    getVec3byCS({ moddle.x + pos.x * moddle.z,vec[3] }, CoordinateSys),
                                    getVec3byCS({ vec[2],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ vec[2],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ vec[2],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ vec[2],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                                    getVec3byCS({ moddle.x + pos.x * moddle.z,vec[1] }, CoordinateSys),
                                    }, getDrawColor(GridTheme::Backgrid));
                            }
                        }
                    }
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - sqrt(3) / 4) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
                                         moddle.x + (pos.x + sqrt(3) / 4) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        pushLines(vertices, {
                            getVec3byCS({ moddle.x + pos.x * moddle.z,vec[1] }, CoordinateSys),
                            getVec3byCS({ vec[0],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[0],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[0],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[0],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ moddle.x + pos.x * moddle.z,vec[3] }, CoordinateSys),
                            getVec3byCS({ moddle.x + pos.x * moddle.z,vec[3] }, CoordinateSys),
                            getVec3byCS({ vec[2],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[2],moddle.y + (pos.y + 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[2],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ vec[2],moddle.y + (pos.y - 0.25f) * moddle.z }, CoordinateSys),
                            getVec3byCS({ moddle.x + pos.x * moddle.z,vec[1] }, CoordinateSys),
                            }, getDrawColor(GridTheme::Grid_net));
                    }
                    {
                        pushLines(vertices, {
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            }, getDrawColor(GridTheme::Backbound));
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vert_Text>getVerts_Text(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vert_Text>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Char && flag == "price" && isDrawObsValue()) {
                    glm::vec2 pos = {};
                    moddle.z = moddle.z * scale;
                    for (int i = 0; i < mapgrids.size(); ++i) {
                        MAPRLOCK();
                        pos = MapToWorld(GetMapPos(i));
                        float vec[4] = { moddle.x + (pos.x - sqrt(3) / 4 + 0.02f) * moddle.z,       moddle.y + (pos.y - 0.5 + 0.02f) * moddle.z ,//左上
                                         moddle.x + (pos.x + sqrt(3) / 4 - 0.02f) * moddle.z,       moddle.y + (pos.y + 0.5 - 0.02f) * moddle.z };//右下
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        std::vector<char>cs = {};
                        int test_point = 0;
                        for (char& c : std::to_string(mapgrids[i].fprice)) {
                            if (test_point == 1) { cs.emplace_back(c); break; }
                            if (c == '.') test_point++;
                            cs.emplace_back(c);
                        }
                        std::vector<Vert_Text> vt = CharRenderer.getVerts(cs, { vec[0],vec[1],vec[2] - vec[0],vec[3] - vec[1] }, { 0.8f,0.8f,0.8f,0.8f }, 0.02f * moddle.z);
                        for (auto& v : vt)vertices.emplace_back(v);
                    }
                }
            }
        }
        return vertices;
    }

    glm::ivec2 WorldToMapInc(glm::vec4 pos)const {
        const static float SQRT3 = sqrt(3);
        const static float HX = SQRT3 / 4;
        const static float HY = 0.5;
        const static float YSIZE = 0.75;

        float px = pos.x / pos.w / scale;
        float py = pos.y / pos.w / scale;

        const float cnt = fabs(fmod(py, YSIZE));

        glm::vec2 mask = {};
        int x = 0;
        int y = py / YSIZE;
        if (cnt < 0.25 || cnt > 0.5) {
            if (cnt > 0.5) {
                if (py >= 0)y++;
                else y--;
            }
            if ((y & 1) == 0)px += HX;
            x = px / (HX * 2);
            if (px < 0)x--;
        }
        else {
            if (py < 0)y--;
            x = px / (HX * 2);
            glm::vec2 poss[3] = {};
            if (y % 2 == 0) {
                y += 1;
                poss[0] = { x,y };
                poss[1] = { x,y - 1 };
                poss[2] = { x + 1,y - 1 };
                float d0 = glm::distance(MapToWorld(poss[0]), { px,py });
                float d1 = glm::distance(MapToWorld(poss[1]), { px,py });
                float d2 = glm::distance(MapToWorld(poss[2]), { px,py });
                d0 < d1 ? (d0 < d2 ? mask = poss[0] : (d2 < d1 ? mask = poss[2] : mask)) : (d1 < d2 ? mask = poss[1] : (d2 < d0 ? mask = poss[2] : mask));
            }
            else {
                poss[0] = { x,y };
                poss[1] = { x,y + 1 };
                poss[2] = { x + 1,y + 1 };
                float d0 = glm::distance(MapToWorld(poss[0]), { px,py });
                float d1 = glm::distance(MapToWorld(poss[1]), { px,py });
                float d2 = glm::distance(MapToWorld(poss[2]), { px,py });
                d0 < d1 ? (d0 < d2 ? mask = poss[0] : (d2 < d1 ? mask = poss[2] : mask)) : (d1 < d2 ? mask = poss[1] : (d2 < d0 ? mask = poss[2] : mask));
            }
            x = mask.x;
            y = mask.y;
        }
        return { x,y };
    }
    int WorldToMap(glm::vec4 pos)const override { return GetRealPos(WorldToMapInc(pos)); }
    glm::vec2 MapToWorld(const glm::ivec2& pos)const override {
        glm::vec2 scrpos = { pos.x * sqrt(3) / 2,pos.y * 0.75 };
        if (abs(pos.y % 2) == 1) scrpos.x += sqrt(3) / 4;
        return { scrpos.x,scrpos.y };
    }

    bool SaveMap(const std::string path)const override {
        std::string filepath = path + name + ".sav";
        std::ofstream ofs(UTG(filepath), std::ios::binary);
        if (ofs.is_open()) {
            int size = name.size();
            ofs.write((const char*)&size, sizeof(size));
            ofs.write(name.data(), size);
            ofs.write((const char*)&mapmask, sizeof(mapmask));

            ofs.write((const char*)&mapmask, sizeof(mapmask));
            ofs.write((const char*)&w, sizeof(w));
            ofs.write((const char*)&h, sizeof(h));
            ofs.write((const char*)&minprice, sizeof(minprice));
            size = mapgrids.size();
            ofs.write((const char*)&size, sizeof(size));
            for (int i = 0; i < size; ++i)mapgrids[i].Save(ofs);
            ofs.close();
            return true;
        }
        else return false;
    }
    bool LoadMap(std::ifstream& ifs) override {
        ifs.read((char*)&mapmask, sizeof(mapmask));
        ifs.read((char*)&w, sizeof(w));
        ifs.read((char*)&h, sizeof(h));
        ifs.read((char*)&minprice, sizeof(minprice));
        int size = 0;
        ifs.read((char*)&size, sizeof(size));
        for (int i = 0; i < size; ++i) {
            Grid_2D4S gds = {};
            gds.Load(ifs);
            mapgrids.emplace_back(gds);
        }
        return true;
    }

    float getScale()const override { return scale; }
private:
    float scale = 1.5f;
};

inline const float radius = 0.25;
struct Graph_Node {
    int id = -1;//节点标识
    std::vector<int>nexts = {};//节点邻接表
    glm::vec2 pos = {};//绘制坐标
    bool hinder = false;//可通行状态
    float price = 0.0;//通行代价
    bool begin = false;//起点
    bool end = false;//终点
    void Save(std::ofstream& ofs) const {
        ofs.write((const char*)&id, sizeof(id));
        ofs.write((const char*)&pos, sizeof(pos));
        ofs.write((const char*)&hinder, sizeof(hinder));
        ofs.write((const char*)&price, sizeof(price));
        ofs.write((const char*)&begin, sizeof(begin));
        ofs.write((const char*)&end, sizeof(end));
        size_t size = nexts.size();
        ofs.write((const char*)&size, sizeof(size));
        for (const int& i : nexts) {
            ofs.write((const char*)&i, sizeof(i));
        }
    }
    void Load(std::ifstream& ifs) {
        ifs.read((char*)&id, sizeof(id));
        ifs.read((char*)&pos, sizeof(pos));
        ifs.read((char*)&hinder, sizeof(hinder));
        ifs.read((char*)&price, sizeof(price));
        ifs.read((char*)&begin, sizeof(begin));
        ifs.read((char*)&end, sizeof(end));
        size_t size = 0;
        ifs.read((char*)&size, sizeof(size));
        nexts.resize(size);
        for (int& i : nexts) {
            ifs.read((char*)&i, sizeof(i));
        }
    }
};
class MAP_2D_GRAPH :public MAP_BASE<std::vector<Graph_Node>, Graph_Node, glm::vec2, int, int, float> {
public://严格规定点的半径是0.25f（在绘图坐标系下，转世界空间需要*zoom）
    std::vector<Graph_Node>mapnodes = {};
    std::string abeflag = "drawgraph";
    std::vector<DrawFlag>drawflag = { 
        {"edge",PosTypeFlag::Pos,ShaderKindFlag::Line,1},
        {"way",PosTypeFlag::Pos,ShaderKindFlag::Line,2},
        {"point",PosTypeFlag::Point,ShaderKindFlag::Point,1},
        {"price",PosTypeFlag::Char,ShaderKindFlag::Text,1 } };
    std::string GetabeFlag()override { return abeflag; }
    std::vector<DrawFlag>& GetDrawflags()override { return drawflag; }
    int nodeSum = 1;
    float minprice = INT_MAX;
    std::vector<FuncPens>pens = { {"空",0},{"节点",1},{"路径",2},{"节点代价",3,1},
        {"阻碍",4},{"起点",5},{"终点",6},{"橡皮",7} ,{"删除路径",8},{"删除节点",9} };
    std::vector<FuncPens>& GetPens()override { return pens; }

    void setDrawConfig()override {
        shaders.pushABE(abeflag);
        shaders.pushVertcomb(abeflag, "point", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), 0},
            {1, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), offsetof (Vert_Point,conter)},
            {2, 4, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), offsetof (Vert_Point,color)} },
            900, sizeof(Vert_Point));
        shaders.pushVertcomb(abeflag, "edge", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
            800, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "way", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
            800, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "price", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), 0},
            {1, 2, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), offsetof(Vert_Text,uv)},
            {2, 4, GL_FLOAT, GL_FALSE, sizeof(Vert_Text), offsetof(Vert_Text,color)} },
            900, sizeof(Vert_Text));
    }

    void CreateAMap() {
        int size = 30;
        for (int i = 0; i < 30; ++i) {
            Graph_Node gn = {};
            gn.id = nodeSum;
            nodeSum++;
            gn.price = 1;
            if (rand() % 10 > 4)gn.hinder = true;
            gn.pos = { SDL_randf() * 20 - 10 ,SDL_randf() * 20 - 10 };
            bool con = false;
            for (int n = 0; n < mapnodes.size(); ++n) {
                if (vecLen(gn.pos - mapnodes[n].pos) < radius * 5) {
                    con = true;
                    nodeSum--;
                    break;
                }
            }
            if (con)continue;
            else {
                if (rand() % 2 == 1 && !mapnodes.empty()) {
                    int edgemask = mapnodes[rand() % mapnodes.size()].id;
                    bool hav = false;
                    for (int& n : gn.nexts) {
                        if (n == edgemask) {
                            hav = true;
                            break;
                        }
                    }
                    if (!hav) gn.nexts.emplace_back(edgemask);
                }
                mapnodes.emplace_back(gn);
            }
        }
        ComputeMinPrice();
    }
    void PrintMapMsg() {
        for (int i = 0; i < mapnodes.size(); ++i) {
            printf("(%.2f,%.2f--%.0f-%d)", mapnodes[i].pos.x, mapnodes[i].pos.y, mapnodes[i].price, mapnodes[i].hinder);
            std::cout << "\n";
        }
    }
    int GetRealPos(const glm::vec2& pos)const override {
        int mask = -1;
        for (int i = 0; i < mapnodes.size(); ++i) {
            if (InPoint(pos, mapnodes[i].pos)) {
                mask = i;
                break;
            }
        }
        return mask;
    }
    bool InMap(const glm::vec2& pos)const override {
        for(int i=0;i<mapnodes.size();++i)if(InPoint(pos,mapnodes[i].pos))return true;
        return false;
    }

    void SetPrice(const glm::vec2& pos, float price)override { mapnodes[GetRealPos(pos)].price = price; }
    float GetMovePrice(const glm::vec2& from, const glm::vec2& to)const override {
        if (!IsWalk(to))return -1;
        else { 
            float len = vecLen(mapnodes[GetRealPos(from)].pos - mapnodes[GetRealPos(to)].pos);
            if (!IsSameFloat(mapnodes[GetRealPos(to)].price, 0) && mapnodes[GetRealPos(to)].price > 0) len += mapnodes[GetRealPos(to)].price;
            return len;
        }
    }
    void ComputeMinPrice() {
        for (int i = 0; i < mapnodes.size(); ++i) {
            int p = mapnodes[i].price;
            if (p > 0 && p < minprice)minprice = p;
        }
        if (minprice == INT_MAX)minprice = 1;
    }
    float GetMinPrice()const override { return minprice; }

    void SetWalk(const glm::vec2& pos, bool walk)override { mapnodes[GetRealPos(pos)].hinder = walk; }
    bool IsWalk(const glm::vec2& pos)const override {
        if (mapnodes[GetRealPos(pos)].hinder)return false;
        else return true;
    }

    void SetBegin(const glm::vec2& pos, bool begin) {
        if (begin)mapnodes[GetRealPos(pos)].begin = begin;
        else {
            for (int i = 0; i < mapnodes.size(); ++i)if (mapnodes[i].begin)mapnodes[i].begin = false;
        }
    }
    bool IsBegin(const glm::vec2& pos) {
        if (mapnodes[GetRealPos(pos)].begin)return true;
        else return false;
    }
    void SetEnd(const glm::vec2& pos, bool end) {
        if (end)mapnodes[GetRealPos(pos)].end = end;
        else {
            for (int i = 0; i < mapnodes.size(); ++i)if (mapnodes[i].end)mapnodes[i].end = false;
        }
    }
    bool IsEnd(const glm::vec2& pos) {
        if (mapnodes[GetRealPos(pos)].end)return true;
        else return false;
    }

    glm::vec2 GetStart()const override {
        for (int i = 0; i < mapnodes.size(); ++i)if (mapnodes[i].begin) { return mapnodes[i].pos; }
        return { -1,-1 };
    }
    glm::vec2 GetEnd()const override {
        for (int i = 0; i < mapnodes.size(); ++i)if (mapnodes[i].end) { return mapnodes[i].pos; }
        return { -1,-1 };
    }

    int GetMapSize(int)const override { return mapnodes.size(); }

    Graph_Node GetGrid(const glm::vec2& pos)const override { return mapnodes[GetRealPos(pos)]; }
    Graph_Node& GetGridptr(const glm::vec2& pos)override { return mapnodes[GetRealPos(pos)]; }
    std::vector<Graph_Node> GetMap()const override { return mapnodes; }
    const std::vector<Graph_Node>& GetMapcref()const override { return mapnodes; }
    std::vector<Graph_Node>& GetMapref()override { return mapnodes; }
    const std::vector<Graph_Node>* GetMapcptr()const override { return &mapnodes; }
    std::vector<Graph_Node>* GetMapptr()override { return &mapnodes; }

    void Clear() override {
        mapnodes.clear();
        minprice = INT_MAX;
    }

    bool InPointRound(const glm::vec2& pos, const glm::vec2& ppos)const {
        float dis = glm::distance(ppos, pos);
        if (dis < radius * 2)return true;
        return false;
    }


    std::vector<int> GetNeighbors(const int& place)const override {
        std::vector<int> places = {};
        for (int i = 0; i < mapnodes[place].nexts.size(); ++i) {
            for (int j = 0; j < mapnodes.size(); ++j) {
                if (mapnodes[j].id == mapnodes[place].nexts[i]) {
                    places.emplace_back(j);
                    break;
                }
            }
        }
        return places;
    }

    int GetNodePos(int id) {
        for (int i = 0; i < mapnodes.size(); ++i) {
            if (mapnodes[i].id == id)return i;
        }
        return -1;
    }

    void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag)override {
        if (penmask == 0)return;
        glm::vec2 mpos = { pos.x / pos.w,pos.y / pos.w };
        switch (eventflag) {
        case PathSim_MouseEvents::PS_MOUSEDOWM: {
            if (penmask == 1) { addNode(mpos); }
            else if (penmask == 2) {
                if (!pens[penmask].sav.bSav && WorldToMap(pos) >= 0) {
                    pens[penmask].sav.iSav = mapnodes[WorldToMap(pos)].id;
                    pens[penmask].sav.vSav_down = pens[penmask].sav.vSav_motion = { mapnodes[WorldToMap(pos)].pos ,0 };
                    if (pens[penmask].sav.iSav >= 0)pens[penmask].sav.bSav = true;
                    else pens[penmask].sav.clear();
                }
            }
            else if (penmask == 3) {
                if (InMap(mpos)) {
                    if (pens[penmask].sav.fSav >= 1 && pens[penmask].sav.fSav <= 99.9) SetPrice(mpos, pens[penmask].sav.fSav);
                    else {
                        if (logs)logs->AddRemind("代价应设置在[1,99.9)");
                    }
                }
            }
            else if (penmask == 4) { if (InMap(mpos) && IsWalk(mpos)) { SetWalk(mpos, true); } }
            else if (penmask == 5) {
                if (InMap(mpos) && !IsBegin(mpos)) {
                    SetBegin({}, false);
                    SetBegin(mpos, true);
                }
            }
            else if (penmask == 6) {
                if (InMap(mpos) && !IsEnd(mpos)) {
                    SetEnd({}, false);
                    SetEnd(mpos, true);
                }
            }
            else if (penmask == 7) {
                if (InMap(mpos)) {
                    if (!IsWalk(mpos)) SetWalk(mpos, false);
                    if (IsBegin(mpos)) SetBegin(mpos, false);
                    if (IsEnd(mpos)) SetEnd(mpos, false);
                }
            }
            else if (penmask == 8) {
                if (!pens[penmask].sav.bSav) {
                    pens[penmask].sav.vSav_down = { mpos,0 };
                    pens[penmask].sav.vSav_motion = { mpos,0 };
                    pens[penmask].sav.bSav = true;
                }
            }
            else if (penmask == 9) { delNode(mpos); }
            break;
        }
        case PathSim_MouseEvents::PS_MOUSEMOTION: {
            if (penmask == 2)pens[penmask].sav.vSav_motion = { mpos,0 };
            else if (penmask == 8)pens[penmask].sav.vSav_motion = { mpos,0 };
            break;
        }
        case PathSim_MouseEvents::PS_MOUSEUP: {
            if (penmask == 2) {
                bool nodel = false;
                for (int i = 0; i < mapnodes.size(); ++i) {
                    if (mapnodes[i].id == pens[penmask].sav.iSav) {
                        nodel = true;
                        break;
                    }
                }
                if (nodel) {
                    int nodeflag = WorldToMap(pos);
                    if (nodeflag >= 0) {
                        nodeflag = mapnodes[nodeflag].id;
                        if (nodeflag != pens[penmask].sav.iSav && GetNodePos(pens[penmask].sav.iSav) >= 0) {
                            bool hav = false;
                            for (int n = 0; n < mapnodes[GetNodePos(pens[penmask].sav.iSav)].nexts.size(); ++n) {
                                if (mapnodes[GetNodePos(pens[penmask].sav.iSav)].nexts[n] == nodeflag) {
                                    hav = true;
                                    break;
                                }
                            }
                            if (!hav) { mapnodes[GetNodePos(pens[penmask].sav.iSav)].nexts.emplace_back(nodeflag); }
                            pens[penmask].sav.clear();
                        }
                    }
                    else { pens[penmask].sav.clear(); }
                }
                else { pens[penmask].sav.clear(); }
            }
            else if (penmask == 8) {
                pens[penmask].sav.vSav_up = { mpos,0 };
                glm::vec2 p1 = { pens[penmask].sav.vSav_down.x,pens[penmask].sav.vSav_down.y };
                glm::vec2 p2 = { pens[penmask].sav.vSav_up.x,pens[penmask].sav.vSav_up.y };
                glm::vec2 s = {};
                for (int i = 0; i < mapnodes.size(); ++i) {
                    for (int n = mapnodes[i].nexts.size() - 1; n >= 0; --n) {
                        if (GetNodePos(mapnodes[i].nexts[n]) >= 0) {
                            if (GetLinesPos(p1, p2, mapnodes[i].pos, mapnodes[GetNodePos(mapnodes[i].nexts[n])].pos, s)) {
                                mapnodes[i].nexts.erase(mapnodes[i].nexts.begin() + n);
                            }
                        }
                    }
                }
                pens[penmask].sav.clear();
            }
            break;
        }
        }
    }
    void addNode(glm::vec2 mask) {
        if (InMap(mask))return;
        for (int i = 0; i < mapnodes.size(); ++i)if (InPointRound(mask, mapnodes[i].pos))return;
        Graph_Node gn = {};
        gn.pos = mask;
        gn.id = nodeSum;
        nodeSum++;
        mapnodes.emplace_back(gn);
    }
    void delNode(glm::vec2 mask) {
        if (!InMap(mask))return;
        int nodepos = GetRealPos(mask);
        int nodeId = mapnodes[nodepos].id;
        mapnodes.erase(mapnodes.begin() + nodepos);
        for (int i = 0; i < mapnodes.size(); ++i) {
            for (int n = mapnodes[i].nexts.size() - 1; n >= 0; --n) {
                if (mapnodes[i].nexts[n] == nodeId) {
                    mapnodes[i].nexts.erase(mapnodes[i].nexts.begin() + n);
                    break;//按道理来说找到一个删掉就可以了，这需要在增加边的函数里判重
                }
            }
        }
    }

    std::vector<Vert_Point> getVerts_Point(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vert_Point>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Point && flag == "point") {
                    glm::vec2 pos;
                    std::vector<glm::vec3>poss = {};
                    for (int i = 0; i < mapnodes.size(); ++i) {
                        MAPRLOCK();
                        pos = mapnodes[i].pos;
                        float vec[6] = { moddle.x + (pos.x - radius) * moddle.z,       moddle.y + (pos.y - radius) * moddle.z ,//左上
                                         moddle.x + (pos.x + radius) * moddle.z, moddle.y + (pos.y + radius) * moddle.z,//右下
                                         moddle.x + pos.x * moddle.z,moddle.y + pos.y * moddle.z };
                        if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
                        poss = { getVec3byCS({vec[0],vec[1]},CoordinateSys),getVec3byCS({vec[0],vec[3]},CoordinateSys),
                            getVec3byCS({vec[2],vec[1]},CoordinateSys),getVec3byCS({vec[2],vec[3]},CoordinateSys) };
                        if (mapnodes[i].begin) {
                            MAPRUNLOCK(); 
                            pushPoints(vertices, poss, getVec3byCS({ vec[4],vec[5] }, CoordinateSys), getDrawColor(GridTheme::Begin));
                        }
                        else if (mapnodes[i].end) {
                            MAPRUNLOCK();
                            pushPoints(vertices, poss, getVec3byCS({ vec[4],vec[5] }, CoordinateSys), getDrawColor(GridTheme::End));
                        }
                        else if (mapnodes[i].hinder) {
                            MAPRUNLOCK();
                            pushPoints(vertices, poss, getVec3byCS({ vec[4],vec[5] }, CoordinateSys), getDrawColor(GridTheme::Obstacle));
                        }
                        else {
                            MAPRUNLOCK();
                            pushPoints(vertices, poss, getVec3byCS({ vec[4],vec[5] }, CoordinateSys), getDrawColor(GridTheme::Node));
                        }
                        poss.clear();
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vertex> getVerts_Line(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "edge") {
                    glm::vec2 pos = {};
                    glm::vec2 epos = {};
                    for (int i = 0; i < mapnodes.size(); ++i) {
                        MAPRLOCK();
                        pos = mapnodes[i].pos;
                        MAPRUNLOCK();
                        float vec[6] = { moddle.x + (pos.x - radius) * moddle.z,        moddle.y + (pos.y - radius) * moddle.z ,//左上
                                         moddle.x + (pos.x + radius) * moddle.z,        moddle.y + (pos.y + radius) * moddle.z,//右下
                                         moddle.x + pos.x * moddle.z,                   moddle.y + pos.y * moddle.z };
                        for (int n = 0; n < mapnodes[i].nexts.size(); ++n) {
                            bool get = false;
                            MAPRLOCK();
                            for (int j = 0; j < mapnodes.size(); ++j) {
                                if (mapnodes[j].id == mapnodes[i].nexts[n]) {
                                    epos = mapnodes[j].pos;
                                    get = true;
                                    break;
                                }
                            }
                            MAPRUNLOCK();
                            if (get) {
                                float evec[6] = { moddle.x + (epos.x - radius) * moddle.z,          moddle.y + (epos.y - radius) * moddle.z ,
                                              moddle.x + (epos.x + radius) * moddle.z,          moddle.y + (epos.y + radius) * moddle.z ,
                                              moddle.x + epos.x * moddle.z,                      moddle.y + epos.y * moddle.z };
                                if ((vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1]) &&
                                    (evec[0] > side[2] || evec[2] < side[0] || evec[1] >  side[3] || evec[3] < side[1]))continue;
                                pushLine(vertices,
                                    getVec3byCS({ vec[4] , vec[5] }, CoordinateSys),
                                    getVec3byCS({ evec[4],evec[5] }, CoordinateSys),
                                    getDrawColor(GridTheme::Edge_begin), true, getDrawColor(GridTheme::Edge_end));
                            }
                        }
                    }
                    for (int i = 0; i < pens.size(); ++i) {
                        if (pens[i].sav.bSav) {
                            if (pens[i].flag == 2 || pens[i].flag == 8) {
                                float pos[4] = { moddle.x + pens[i].sav.vSav_down.x * moddle.z,        moddle.y + pens[i].sav.vSav_down.y * moddle.z ,//左上
                                                 moddle.x + pens[i].sav.vSav_motion.x * moddle.z,      moddle.y + pens[i].sav.vSav_motion.y * moddle.z };
                                pushLine(vertices,
                                    getVec3byCS({ pos[0],      pos[1] }, CoordinateSys),
                                    getVec3byCS({ pos[2],      pos[3] }, CoordinateSys),
                                    { 1.0f,1.0f,1.0f,1.0f });
                                break;
                            }
                        }
                    }
                    {
                        pushLines(vertices, {
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            }, getDrawColor(GridTheme::Backbound));
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vert_Text>getVerts_Text(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vert_Text>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Char && flag == "price" && isDrawObsValue()) {
                    glm::vec2 pos = {};//节点连线的中段
                    glm::vec2 epos = {};
                    for (int i = 0; i < mapnodes.size(); ++i) {
                        MAPRLOCK();
                        pos = mapnodes[i].pos;
                        float vec[4] = { moddle.x + (pos.x + 0.02f) * moddle.z,        moddle.y + (pos.y + 0.02f) * moddle.z ,//左上
                                         moddle.x + (pos.x + 1.0f - 0.02f) * moddle.z,        moddle.y + (pos.y + 1.0f - 0.02f) * moddle.z };//右下
                        if ((vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1]))continue;
                        std::vector<char>cs = {};
                        int test_point = 0;
                        for (char& c : std::to_string(mapnodes[i].price)) {
                            if (test_point == 1) { cs.emplace_back(c); break; }
                            if (c == '.') test_point++;
                            cs.emplace_back(c);
                        }
                        std::vector<Vert_Text> vt = CharRenderer.getVerts(cs, { vec[0],vec[1],vec[2] - vec[0],vec[3] - vec[1] }, { 0.8f,0.8f,0.8f,0.8f }, 0.02f * moddle.z);
                        for (auto& v : vt)vertices.emplace_back(v);
                    }
                }
            }
        }
        return vertices;
    }

    int WorldToMap(glm::vec4 pos)const override { return GetRealPos({ pos.x / pos.w,pos.y / pos.w }); }
    glm::vec2 MapToWorld(const glm::vec2& pos)const override { return { pos.x,pos.y }; }

    bool SaveMap(const std::string path)const override {
        std::string filepath = path + name + ".sav";
        std::ofstream ofs(UTG(filepath), std::ios::binary);
        if (ofs.is_open()) {
            int size = name.size();
            ofs.write((const char*)&size, sizeof(size));
            ofs.write(name.data(), size);
            ofs.write((const char*)&mapmask, sizeof(mapmask));

            ofs.write((const char*)&mapmask, sizeof(mapmask));
            ofs.write((const char*)&minprice, sizeof(minprice));
            ofs.write((const char*)&nodeSum, sizeof(nodeSum));
            size = mapnodes.size();
            ofs.write((const char*)&size, sizeof(size));
            for (int i = 0; i < size; ++i)mapnodes[i].Save(ofs);
            ofs.close();
            return true;
        }
        else return false;
    }
    bool LoadMap(std::ifstream& ifs) override {
        ifs.read((char*)&mapmask, sizeof(mapmask));
        ifs.read((char*)&minprice, sizeof(minprice));
        ifs.read((char*)&nodeSum, sizeof(nodeSum));
        int size = 0;
        ifs.read((char*)&size, sizeof(size));
        for (int i = 0; i < size; ++i) {
            Graph_Node gn = {};
            gn.Load(ifs);
            mapnodes.emplace_back(gn);
        }
        return true;
    }
private:
    bool InPoint(const glm::vec2& pos, const glm::vec2& ppos)const {
        float dis = glm::distance(ppos, pos);
        if (dis < radius)return true;
        return false;
    }
};

inline const float min_interval = 0.5;
struct NavPoly {
    int id = -1;
    std::vector<glm::vec2>poss = {};
    glm::vec2 center = {};
    struct Edge {
        int id = -1;
        int p1 = 0, p2 = 0;//另一个多边形的poss边坐标位置
    };
    std::vector<Edge>nexts = {};

    glm::vec2 getMaskNextEdge(int id)const {
        for (int i = 0; i < nexts.size(); ++i) if (nexts[i].id == id) {
            glm::vec2 edge = { nexts[i].p1,nexts[i].p2 };
            return edge;
        }
        return {};
    }

    void Save(std::ofstream& ofs) const {
        ofs.write((const char*)&id, sizeof(id));
        ofs.write((const char*)&center, sizeof(center));
        size_t size = poss.size();
        ofs.write((const char*)&size, sizeof(size));
        for (const glm::vec2& i : poss) { ofs.write((const char*)&i, sizeof(i)); }
        size = nexts.size();
        ofs.write((const char*)&size, sizeof(size));
        for (const Edge& i : nexts) {
            ofs.write((const char*)&i, sizeof(i));
        }
    }
    void Load(std::ifstream& ifs) {
        ifs.read((char*)&id, sizeof(id));
        ifs.read((char*)&center, sizeof(center));
        size_t size = 0;
        ifs.read((char*)&size, sizeof(size));
        poss.resize(size);
        for (glm::vec2& i : poss) { ifs.read((char*)&i, sizeof(i)); }
        size = 0;
        ifs.read((char*)&size, sizeof(size));
        nexts.resize(size);
        for (Edge& i : nexts) { ifs.read((char*)&i, sizeof(i)); }
    }
};
class MAP_2D_NAVMESH :public MAP_BASE<std::vector<NavPoly>, NavPoly, glm::vec2, int, int, float> {
private:
    enum class ControlFlag {
        Point = 1,//拖动点
        Line,//按下左键时鼠标在线上
        Null//在非点线区域点击
    };
public:
    std::vector<NavPoly>polys = {};
    glm::vec3 begin = { 0,0,-1 };
    glm::vec3 end = { 0,0,-1 };

    std::string abeflag = "drawnavmesh";
    std::vector<DrawFlag>drawflag = {
        {"poly",PosTypeFlag::Pos,ShaderKindFlag::Triangle,1},//绘制地图面片和障碍
        {"poly_exp",PosTypeFlag::Pos,ShaderKindFlag::Triangle,2},//探索面片重新染色
        {"poly_net",PosTypeFlag::Pos,ShaderKindFlag::Line,1},//给图形加边框
        {"path",PosTypeFlag::Pos,ShaderKindFlag::Line,2},//最终路径绘制，路径是线
        {"point",PosTypeFlag::Point,ShaderKindFlag::Point,1} };//起点终点等点绘制
    std::string GetabeFlag()override { return abeflag; }
    std::vector<DrawFlag>& GetDrawflags()override { return drawflag; }
    int nodeSum = 1;
    std::vector<FuncPens>pens = { {"空",0},{"地形",1},{"空洞",2},{"起点",3},{"终点",4},{"橡皮",5},{"删除地形",6} };
    std::vector<FuncPens>& GetPens()override { return pens; }

    void setDrawConfig()override {
        shaders.pushABE(abeflag);
        shaders.pushVertcomb(abeflag, "poly", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)}},
            900, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "poly_exp", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
            900, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "poly_net", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
            800, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "path", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 0},
            {1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), offsetof(Vertex,color)} },
            800, sizeof(Vertex));
        shaders.pushVertcomb(abeflag, "point", {
            {0, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), 0},
            {1, 3, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), offsetof(Vert_Point,conter)},
            {2, 4, GL_FLOAT, GL_FALSE, sizeof(Vert_Point), offsetof(Vert_Point,color)} },
            20, sizeof(Vert_Point));
    }

    int GetRealPos(const glm::vec2& pos)const override {
        int mask = -1;
        for (int i = 0; i < polys.size(); ++i) {
            if (InPoly(polys[i].poss, pos)) {
                mask = i;
                break;
            }
        }
        return mask;
    }
    bool InMap(const glm::vec2& pos)const override {
        for (int i = 0; i < polys.size(); ++i)if (InPoly(polys[i].poss, pos))return true;
        return false;
    }

    float GetMovePrice(const glm::vec2& from, const glm::vec2& to)const override { return vecLen(polys[GetRealPos(from)].center - polys[GetRealPos(to)].center); }

    void SetBegin(const glm::vec2& pos, bool begin) {
        if (begin)this->begin = { pos.x,pos.y,1 };
        else this->begin = { 0,0,-1 };
    }
    bool havBegin()const {
        if (begin.z > 0)return true;
        else return false;
    }
    void SetEnd(const glm::vec2& pos, bool end) {
        if (end)this->end = { pos.x,pos.y,1 };
        else this->end = { 0,0,-1 };
    }
    bool havEnd()const {
        if (end.z > 0)return true;
        else return false;
    }

    glm::vec2 GetStart()const override {
        if (havBegin())return { begin.x,begin.y };
        else return { -1,-1 };
    }
    glm::vec2 GetEnd()const override {
        if (havEnd())return { end.x,end.y };
        else return { -1,-1 };
    }

    int GetMapSize(int)const override { return polys.size(); }

    NavPoly GetGrid(const glm::vec2& pos)const override { return polys[GetRealPos(pos)]; }
    NavPoly& GetGridptr(const glm::vec2& pos)override { return polys[GetRealPos(pos)]; }
    std::vector<NavPoly> GetMap()const override { return polys; }
    const std::vector<NavPoly>& GetMapcref()const override { return polys; }
    std::vector<NavPoly>& GetMapref()override { return polys; }
    const std::vector<NavPoly>* GetMapcptr()const override { return &polys; }
    std::vector<NavPoly>* GetMapptr()override { return &polys; }

    void Clear() override { 
        polys.clear();
        state = {};
        terrain.clear();
        for (auto& pen : pens)pen.sav.clear();
    }

    bool InPointRound(const glm::vec2& pos, const glm::vec2& ppos)const {
        float dis = glm::distance(ppos, pos);
        if (dis < min_interval * 2)return true;
        return false;
    }


    std::vector<int> GetNeighbors(const int& place)const override {
        std::vector<int> places = {};
        for (int i = 0; i < polys[place].nexts.size(); ++i) {
            for (int j = 0; j < polys.size(); ++j) {
                if (polys[j].id == polys[place].nexts[i].id) {
                    places.emplace_back(j);
                    break;
                }
            }
        }
        return places;
    }

    void EditMap(glm::vec4 pos, int penmask, PathSim_MouseEvents eventflag)override {
        if (penmask == 0)return;
        glm::vec2 mpos = { pos.x / pos.w,pos.y / pos.w };
        switch (eventflag) {
        case PathSim_MouseEvents::PS_MOUSEDOWM: {
            if (penmask == 1) {
                if (!pens[penmask].sav.bSav) {
                    pens[penmask].sav.vSav_down = { mpos.x,mpos.y,0 };
                    pens[penmask].sav.vSav_motion = { mpos.x,mpos.y,0 };
                    pens[penmask].sav.bSav = true;
                    TestLines(penmask);
                }
                else {
                    pens[penmask].sav.clear();
                    state = {};
                }
            }
            else if (penmask == 2) {
                if (!pens[penmask].sav.bSav) {
                    pens[penmask].sav.vSav_down = { mpos.x,mpos.y,0 };
                    pens[penmask].sav.vSav_motion = { mpos.x,mpos.y,0 };
                    pens[penmask].sav.bSav = true;
                    TestLines(penmask);
                }
                else {
                    pens[penmask].sav.clear();
                    state = {};
                }
            }
            else if (penmask == 3) { if (InMap(mpos))SetBegin(mpos, true); }
            else if (penmask == 4) { if (InMap(mpos))SetEnd(mpos, true); }
            else if (penmask == 5) {
                if (InPoint(mpos, begin))SetBegin({}, false);
                if (InPoint(mpos, end))SetEnd({}, false);
            }
            else if (penmask == 6) {
                if (!pens[penmask].sav.bSav) {
                    pens[penmask].sav.vSav_down = { mpos.x,mpos.y,0 };
                    pens[penmask].sav.vSav_motion = { mpos.x,mpos.y,0 };
                    pens[penmask].sav.bSav = true;
                }
                else pens[penmask].sav.clear();
            }
            state.print(1);
            break;
        }
        case PathSim_MouseEvents::PS_MOUSEMOTION: {
            if (penmask == 1)pens[penmask].sav.vSav_motion = { mpos.x,mpos.y,0 };
            else if (penmask == 2)pens[penmask].sav.vSav_motion = { mpos.x,mpos.y,0 };
            else if (penmask == 6)pens[penmask].sav.vSav_motion = { mpos.x,mpos.y,0 };
            break;
        }
        case PathSim_MouseEvents::PS_MOUSEUP: {
            if (penmask == 1 || penmask == 2) {
                state.print(2);
                if (pens[penmask].sav.bSav) {
                    pens[penmask].sav.vSav_up = { mpos.x,mpos.y,0 };
                    flashLands(penmask);
                    pens[penmask].sav.clear();
                }
                state.print(3);
            }
            else if (penmask == 6) {
                if (pens[penmask].sav.bSav) {
                    pens[penmask].sav.vSav_up = { mpos.x,mpos.y,0 };
                    for (int i = terrain.size() - 1; i >= 0; --i) {
                        bool terdel = false;
                        for (int j = 0; j < terrain[i].outline.size(); ++j) {
                            if (testLinesPos(pens[penmask].sav.vSav_up, pens[penmask].sav.vSav_down, terrain[i].outline[j].pos1, terrain[i].outline[j].pos2)) {
                                terrain.erase(terrain.begin() + i);
                                terdel = true;
                                break;
                            }
                        }
                        if (terdel)continue;
                        for (int j = terrain[i].hinders.size() - 1; j >= 0; --j) {
                            for (int k = 0; k < terrain[i].hinders[j].size(); ++k) {
                                if (testLinesPos(pens[penmask].sav.vSav_up, pens[penmask].sav.vSav_down,
                                    terrain[i].hinders[j][k].pos1, terrain[i].hinders[j][k].pos2)) {
                                    terrain[i].hinders.erase(terrain[i].hinders.begin() + j);
                                    break;
                                }
                            }
                        }
                    }
                    pens[penmask].sav.clear();
                    flashLands(penmask);
                }
            }
            state = {};
            break;
        }
        }
    }
    void TestLines(int penflag) {
        glm::vec2 pos = pens[penflag].sav.vSav_down;
        if (penflag == 1) {
            for (int i = 0; i < terrain.size(); ++i) {
                for (int j = 0; j < terrain[i].outline.size(); ++j) {
                    //点只检测pos1即可
                    if (InPoint(pos, terrain[i].outline[j].pos1)) {
                        state.cf = ControlFlag::Point;
                        state.place.x = i;
                        state.place.y = j;
                        return;
                    }
                }
            }
            //检测是否在线附近
            for (int i = 0; i < terrain.size(); ++i) {
                for (int j = 0; j < terrain[i].outline.size(); ++j) {
                    if (distPointToVec(pos, terrain[i].outline[j].pos1, terrain[i].outline[j].pos2) < min_interval) {
                        state.cf = ControlFlag::Line;
                        state.place.x = i;
                        state.place.y = j;
                        return;
                    }
                }
            }
            state.cf = ControlFlag::Null;
        }
        else if (penflag == 2) {
            for (int i = 0; i < terrain.size(); ++i) {
                for (int j = 0; j < terrain[i].hinders.size(); ++j) {
                    for (int k = 0; k < terrain[i].hinders[j].size(); ++k) {
                        //点只检测pos1即可
                        if (InPoint(pos, terrain[i].hinders[j][k].pos1)) {
                            state.cf = ControlFlag::Point;
                            state.place.x = i;
                            state.place.y = j;
                            state.place.z = k;
                            return;
                        }
                    }
                }
            }
            //检测是否在线附近
            for (int i = 0; i < terrain.size(); ++i) {
                for (int j = 0; j < terrain[i].hinders.size(); ++j) {
                    for (int k = 0; k < terrain[i].hinders[j].size(); ++k) {
                        if (distPointToVec(pos, terrain[i].hinders[j][k].pos1, terrain[i].hinders[j][k].pos2) < min_interval) {
                            state.cf = ControlFlag::Line;
                            state.place.x = i;
                            state.place.y = j;
                            state.place.z = k;
                            return;
                        }
                    }
                }
            }
            for (int i = 0; i < terrain.size(); ++i) {
                std::vector<glm::vec2>poss = {};
                for (int j = 0; j < terrain[i].outline.size(); ++j)poss.emplace_back(terrain[i].outline[j].pos1);
                if (InPoly(poss, pos)) {
                    state.cf = ControlFlag::Null;
                    state.place.x = i;
                    return;
                }
            }
        }
        return;
    }
    void flashLands(int penflag) {
        glm::vec2 p1 = pens[penflag].sav.vSav_down;
        glm::vec2 p2 = pens[penflag].sav.vSav_up;
        switch (state.cf) {
        case ControlFlag::Point: {
            bool get = false;
            if (penflag == 1) {
                glm::vec3 place = state.place;
                if (place.x >= 0 && place.y >= 0)get = true;
                if (get) {
                    terrain[place.x].outline[place.y].pos1 = p2;
                    if (place.y == 0)place.y = terrain[place.x].outline.size() - 1;
                    else place.y--;
                    terrain[place.x].outline[place.y].pos2 = p2;
                }
            }
            else if (penflag == 2) {
                state.print(2);
                glm::vec3 place = state.place;
                if (place.x >= 0 && place.y >= 0 && place.z >= 0)get = true;
                if (get) {
                    state.print(2);
                    terrain[place.x].hinders[place.y][place.z].pos1 = p2;
                    if (place.z == 0)place.z = terrain[place.x].hinders[place.y].size() - 1;
                    else place.z--;
                    terrain[place.x].hinders[place.y][place.z].pos2 = p2;
                }
            }
            break;
        }
        case ControlFlag::Line: {
            bool get = false;
            if (penflag == 1) {
                glm::vec3 place = state.place;
                if (place.x >= 0 && place.y >= 0)get = true;
                if (get) {
                    Line line = terrain[place.x].outline[place.y];
                    terrain[place.x].outline.insert(terrain[place.x].outline.begin() + place.y, line);
                    terrain[place.x].outline[place.y].pos2 = p2;
                    terrain[place.x].outline[place.y + 1].pos1 = p2;;
                }
            }
            else if (penflag == 2) {
                state.print(2);
                glm::vec3 place = state.place;
                if (place.x >= 0 && place.y >= 0 && place.z >= 0)get = true;
                if (get) {
                    state.print(2);
                    Line line = terrain[place.x].hinders[place.y][place.z];
                    terrain[place.x].hinders[place.y].insert(terrain[place.x].hinders[place.y].begin() + place.z, line);
                    terrain[place.x].hinders[place.y][place.z].pos2 = p2;
                    terrain[place.x].hinders[place.y][place.z + 1].pos1 = p2;
                }
            }
            break;
        }
        case ControlFlag::Null: {
            if (InPointRound(p1, p2))break;
            else {
                if (penflag == 1) {
                    Terrain tr = {};
                    tr.outline = getRectLines(p1, p2);
                    terrain.emplace_back(tr);
                }
                else if (penflag == 2) {
                    int mask = state.place.x;
                    if (mask >= 0) { terrain[mask].hinders.emplace_back(getRectLines(p1, p2)); }
                }
            }
            break;
        }
        default: {}
        }
        state = {};
        ClearUpTerrain();
        setPolys();
    }

    int GetNodePos(int id) {
        for (int i = 0; i < polys.size(); ++i) {
            if (polys[i].id == id)return i;
        }
        return -1;
    }
    //改坐标映射
    std::vector<Vertex> getVerts_Triangle(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "poly") {
                    glm::vec4 pside = {};
                    for (int i = 0; i < polys.size(); ++i) {
                        std::vector<glm::vec3>poss = {};
                        MAPRLOCK();
                        for (int n = 0; n < polys[i].poss.size(); ++n) {
                            poss.push_back(getVec3byCS({ moddle.x + polys[i].poss[n].x * moddle.z,moddle.y + polys[i].poss[n].y * moddle.z}, CoordinateSys));
                        }
                        MAPRUNLOCK();
                        poss.pop_back();
                        pside = getSide(poss, CoordinateSys);
                        if (pside[0] > side[2] || pside[2] < side[0] || pside[1] >  side[3] || pside[3] < side[1])continue;
                        pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid));
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vertex> getVerts_Line(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vertex>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Pos && flag == "poly_net") {
                    glm::vec2 pos = {};
                    glm::vec2 epos = {};
                    for (int i = 0; i < polys.size(); ++i) {
                        MAPRLOCK();
                        for (int j = 0; j < polys[i].poss.size() - 1; ++j) {
                            if (0)continue;//这里是超出世界边界的线段跳过部分，还没想好怎么做
                            float pos[2] = {moddle.x + polys[i].poss[j].x * moddle.z,moddle.y + polys[i].poss[j].y * moddle.z};
                            epos = { moddle.x + polys[i].poss[j + 1].x * moddle.z,moddle.y + polys[i].poss[j + 1].y * moddle.z };
                            pushLine(vertices, 
                                getVec3byCS({ moddle.x + polys[i].poss[j].x * moddle.z,moddle.y + polys[i].poss[j].y * moddle.z }, CoordinateSys),
                                getVec3byCS({ moddle.x + polys[i].poss[j + 1].x * moddle.z,moddle.y + polys[i].poss[j + 1].y * moddle.z }, CoordinateSys),
                                getDrawColor(GridTheme::Grid_net));
                        }
                    }
                    {
                        pushLines(vertices, {
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y + (dside[1] - dside[3]) - 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x - dside[2] + 0.1f,              moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            getVec3byCS({ moddle.x + (dside[0] - dside[2]) - 0.1f , moddle.y - dside[3] + 0.1f }, CoordinateSys),
                            }, getDrawColor(GridTheme::Backbound));
                    }
                }
            }
        }
        return vertices;
    }
    std::vector<Vert_Point> getVerts_Point(std::string flag, glm::vec3 moddle, glm::vec4 side, glm::vec4 dside, glm::ivec3 CoordinateSys)override {
        std::vector<Vert_Point>vertices = {};
        for (DrawFlag& df : drawflag) {
            if (df.flag == flag) {
                if (df.typeflag == PosTypeFlag::Point && flag == "point") {
                    MAPRLOCK();
                    std::vector<glm::vec3>poss = {};
                    if(!IsSameFloat(begin.z,-1)){
                        glm::vec2 pos = begin;
                        float vec[6] = { moddle.x + (pos.x - radius) * moddle.z,       moddle.y + (pos.y - radius) * moddle.z ,//左上
                                         moddle.x + (pos.x + radius) * moddle.z, moddle.y + (pos.y + radius) * moddle.z,//右下
                                         moddle.x + pos.x * moddle.z,moddle.y + pos.y * moddle.z };
                        if (!(vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])) {
                            //起点
                            poss = { getVec3byCS({ vec[0],vec[1] }, CoordinateSys), getVec3byCS({ vec[2],vec[1] }, CoordinateSys),
                                getVec3byCS({ vec[0],vec[3] }, CoordinateSys), getVec3byCS({ vec[2],vec[3] }, CoordinateSys) };
                            pushPoints(vertices,poss, getVec3byCS({ vec[4],vec[5] }, CoordinateSys), getDrawColor(GridTheme::Begin));
                            poss.clear();
                        }
                    }
                    if (!IsSameFloat(end.z, -1)) {
                        glm::vec2 pos = end;
                        float vecs[6] = { moddle.x + (pos.x - radius) * moddle.z,       moddle.y + (pos.y - radius) * moddle.z ,//左上
                                         moddle.x + (pos.x + radius) * moddle.z, moddle.y + (pos.y + radius) * moddle.z,//右下
                                         moddle.x + pos.x * moddle.z,moddle.y + pos.y * moddle.z };
                        if (!(vecs[0] > side[2] || vecs[2] < side[0] || vecs[1] >  side[3] || vecs[3] < side[1])) {
                            //终点
                            poss = { getVec3byCS({ vecs[0],vecs[1] }, CoordinateSys), getVec3byCS({ vecs[2],vecs[1] }, CoordinateSys),
                                getVec3byCS({ vecs[0],vecs[3] }, CoordinateSys), getVec3byCS({ vecs[2],vecs[3] }, CoordinateSys) };
                            pushPoints(vertices, poss, getVec3byCS({ vecs[4],vecs[5] }, CoordinateSys), getDrawColor(GridTheme::End));
                            poss.clear();
                        }
                    }
                }
            }
        }
        return vertices;
    }

    int WorldToMap(glm::vec4 pos)const override { return GetRealPos({ pos.x / pos.w,pos.y / pos.w }); }
    glm::vec2 MapToWorld(const glm::vec2& pos)const override { return { pos.x,pos.y }; }

    bool SaveMap(const std::string path)const override {
        std::string filepath = path + name + ".sav";
        std::ofstream ofs(UTG(filepath), std::ios::binary);
        if (ofs.is_open()) {
            int size = name.size();
            ofs.write((const char*)&size, sizeof(size));
            ofs.write(name.data(), size);
            ofs.write((const char*)&mapmask, sizeof(mapmask));

            ofs.write((const char*)&mapmask, sizeof(mapmask));
            ofs.write((const char*)&nodeSum, sizeof(nodeSum));
            size = polys.size();
            ofs.write((const char*)&size, sizeof(size));
            for (int i = 0; i < size; ++i)polys[i].Save(ofs);
            ofs.close();
            return true;
        }
        else return false;
    }
    bool LoadMap(std::ifstream& ifs) override {
        ifs.read((char*)&mapmask, sizeof(mapmask));
        ifs.read((char*)&nodeSum, sizeof(nodeSum));
        int size = 0;
        ifs.read((char*)&size, sizeof(size));
        for (int i = 0; i < size; ++i) {
            NavPoly gn = {};
            gn.Load(ifs);
            polys.emplace_back(gn);
        }
        return true;
    }
private:
    struct Line {
        glm::vec2 pos1 = {};
        glm::vec2 pos2 = {};
    };
    struct Terrain {
        std::vector<Line> outline = {};
        std::vector<std::vector<Line>>hinders = {};//空洞/障碍
        ~Terrain() {
            outline.clear();
            hinders.clear();
        }
    };
    std::vector<Terrain>terrain = {};//外环地形

    struct EditStatus {
        ControlFlag cf = {};
        glm::vec3 place = { -1,-1,-1 };
        void print(int i) {
            std::cout << "place" << i << ":" << (int)place.x << " " << (int)place.y << " " << (int)place.z << std::endl;
        }
    }state;

    bool InPoint(const glm::vec2& pos, const glm::vec2& ppos)const {
        float dis = glm::distance(ppos, pos);
        if (dis < min_interval)return true;
        return false;
    }

    glm::vec4 getSide(const std::vector<glm::vec3>& poss, glm::ivec3 CoordinateSys) {
        glm::vec4 side = {0,0,0,0};
        int wf = CoordinateSys.x ? 1 : CoordinateSys.y ? 2 : 0;
        int hf = CoordinateSys.y ? 2 : CoordinateSys.z ? 3 : 0;
        for (int i = 0; i < poss.size(); ++i) {
            if (wf == 1) {
                if (side[0] > poss[i].x)side[0] = poss[i].x;
                if (side[2] < poss[i].x)side[2] = poss[i].x;
            }
            else if (wf == 2) {
                if (side[1] > poss[i].y)side[1] = poss[i].y;
                if (side[3] < poss[i].y)side[3] = poss[i].y;
            }
            if (hf == 2) {
                if (side[0] > poss[i].y)side[0] = poss[i].y;
                if (side[2] < poss[i].y)side[2] = poss[i].y;
            }
            else if (hf == 3) {
                if (side[1] > poss[i].z)side[1] = poss[i].z;
                if (side[3] < poss[i].z)side[3] = poss[i].z;
            }
        }
        return side;
    }

    std::vector<Line> getRectLines(const glm::vec2& p1, const glm::vec2& p2) {
        std::vector<glm::vec2>poss = {};
        float x1 = p1.x <= p2.x ? p1.x : p2.x;
        float x2 = p1.x <= p2.x ? p2.x : p1.x;
        float y1 = p1.y <= p2.y ? p1.y : p2.y;
        float y2 = p1.y <= p2.y ? p2.y : p1.y;
        poss.push_back({ x1,y1 });
        poss.push_back({ x2,y1 });
        poss.push_back({ x2,y2 });
        poss.push_back({ x1,y2 });
        return { {poss[0],poss[1]},{poss[1],poss[2]},{poss[2],poss[3]},{poss[3],poss[0]} };
    }
    //ai写的，记得学习学习
    void takeOutOfTree(const Clipper2Lib::PolyPath64* node, std::vector<Terrain>& out) {
        Terrain t;
        t.outline = PosToLine(ClipperPathToglm(node->Polygon()));
        for (size_t c = 0; c < node->Count(); ++c)
            t.hinders.push_back(PosToLine(ClipperPathToglm(node->Child(c)->Polygon())));
        out.push_back(std::move(t));

        for (size_t c = 0; c < node->Count(); ++c)
            for (size_t g = 0; g < node->Child(c)->Count(); ++g)
                takeOutOfTree(node->Child(c)->Child(g), out);
        outt("takeOutOfTree");
    }
    static Clipper2Lib::Path64 normRing(const Clipper2Lib::Path64& in) {//计算点集方向并统一方向
        Clipper2Lib::Path64 r = in;
        double a = 0;
        for (size_t i = 0; i < r.size(); ++i) {
            const auto& u = r[i]; 
            const auto& v = r[(i + 1) % r.size()];
            a += (double)u.x * v.y - (double)v.x * u.y;
        }
        if (a < 0) std::reverse(r.begin(), r.end());       // 统一成正面积
        return r;
    }
    static Clipper2Lib::Paths64 UU(const Clipper2Lib::Paths64& a) {
        Clipper2Lib::Paths64 o;
        if (!a.empty()) {
            Clipper2Lib::Clipper64 c; 
            c.AddSubject(a);
            c.Execute(Clipper2Lib::ClipType::Union, Clipper2Lib::FillRule::NonZero, o);
        }
        return o;
    }
    static Clipper2Lib::Paths64 DD(const Clipper2Lib::Paths64& a, const Clipper2Lib::Paths64& b) {
        if (a.empty()) return {};
        Clipper2Lib::Paths64 o;
        Clipper2Lib::Clipper64 c; 
        c.AddSubject(a); 
        c.AddClip(b);
        c.Execute(Clipper2Lib::ClipType::Difference, Clipper2Lib::FillRule::NonZero, o);
        return o;
    }
    void ClearUpTerrain() {
        // 收集地形环和洞环（都统一成正面积）
        Clipper2Lib::Paths64 terrs, holes;
        for (auto& t : terrain) {
            std::vector<glm::vec2> r; 
            for (auto& l : t.outline) r.push_back(l.pos1);
            if (r.size() >= 3) terrs.push_back(normRing(glmPathToClipper(r)));
        }
        for (auto& t : terrain) 
            for (auto& h : t.hinders) {
                std::vector<glm::vec2> r; 
                for (auto& l : h) r.push_back(l.pos1);
                if (r.size() >= 3) holes.push_back(normRing(glmPathToClipper(r)));
            }
        if (terrs.empty()) { terrain.clear(); return; }

        Clipper2Lib::Paths64 terrainsU = UU(terrs);// 地形并起来（重叠的合成一块）
        Clipper2Lib::Paths64 holesU = UU(holes);//洞并起来
        Clipper2Lib::Paths64 carved = DD(terrainsU, holesU);//挖洞

        // 岛：整块地形"完全被洞包住"的，补回来（并挖掉它内部的洞）
        for (auto& t : terrs) {
            Clipper2Lib::Paths64 one = { t };
            if (!DD(one, holesU).empty()) continue;                  // 还露在地形里 -> 不是岛
            Clipper2Lib::Paths64 sub = one;
            for (auto& h : holes) {
                Clipper2Lib::Paths64 hp = { h };
                if (DD(hp, one).empty() && !DD(one, hp).empty())      // 洞完全在岛内部
                    sub = DD(sub, hp);
            }
            Clipper2Lib::Paths64 merged = carved;
            for (auto& s : sub) merged.push_back(s);
            carved = UU(merged);
        }

        // 成树 -> 回填 terrain（孔里的岛会被 takeOutOfTree 收成新的一块）
        Clipper2Lib::PolyTree64 tree;
        {
            Clipper2Lib::Clipper64 c;
            c.AddSubject(carved);
            c.Execute(Clipper2Lib::ClipType::Union, Clipper2Lib::FillRule::NonZero, tree);
        }
        terrain.clear();
        for (size_t i = 0; i < tree.Count(); ++i) takeOutOfTree(tree[i], terrain);
    }

    std::vector<Line>PosToLine(std::vector<glm::vec2>poss) {//开环
        std::vector<Line>lines = {};
        for (int i = 0; i < poss.size(); ++i) {
            if (IsSameVec2(poss[i], poss[(i + 1) % poss.size()])) continue;   // 跳过零长度段
            Line l = { poss[i],poss[(i + 1) % poss.size()] };
            lines.emplace_back(l);
        }
        return lines;
    }
    std::vector<glm::vec2>LineToPos(std::vector<Line>& lines) {
        std::vector<glm::vec2>poss = {};
        for (Line& line : lines)poss.emplace_back(line.pos1);
        return poss;
    }

    void setPolys() {
        polys.clear();
        nodeSum = 1;

        for (int i = 0; i < terrain.size(); ++i) {
            std::vector<glm::vec2> outer = LineToPos(terrain[i].outline);
            if (outer.size() < 3) continue;
            // 外环 + 它的孔，一起交给 Triangulate（孔当独立内环，不需要拼接）
            Clipper2Lib::Paths64 in;
            in.push_back(glmPathToClipper(outer));
            for (auto& h : terrain[i].hinders) {
                std::vector<glm::vec2> hr = LineToPos(h);
                if (hr.size() >= 3) in.push_back(glmPathToClipper(hr));
            }
            Clipper2Lib::Paths64 sol;
            if (Clipper2Lib::Triangulate(in, sol, true) != Clipper2Lib::TriangulateResult::success) {
                std::cout << UTG("三角化失败，跳过这块地形") << std::endl;
                continue;
            }
            // 每个三角形 -> 一个 NavPoly
            for (auto& t : sol) {
                if (t.size() < 3) continue;
                std::vector<glm::vec2> ring = ClipperPathToglm(t);
                if (ring.size() < 3) continue;
                if (Clipper2Lib::Area(t) < 0) std::reverse(ring.begin(), ring.end());  // 统一逆时针

                NavPoly np = {};
                np.poss = ring;
                np.poss.emplace_back(ring[0]);              // 闭环
                std::vector<glm::vec2> closed = np.poss;    // getPolygonCenter 要真闭环
                np.center = getPolygonCenter(closed);
                np.id = nodeSum++;
                polys.emplace_back(np);
            }
        }

        // 邻接：共享边在两边方向相反，所以要按 (a==d && b==c) 找
        for (int j = 0; j < polys.size(); ++j) {
            int n = polys[j].poss.size() - 1;          // 不数重复末点
            for (int i = 0; i < n; ++i) {
                bool found = false;
                for (int k = 0; k < polys.size() && !found; ++k) {
                    if (k == j) continue;
                    int m = polys[k].poss.size() - 1;
                    for (int l = 0; l < m; ++l) {
                        if (polys[j].poss[i] == polys[k].poss[(l + 1) % m] &&
                            polys[j].poss[i + 1] == polys[k].poss[l]) {
                            polys[j].nexts.push_back({ polys[k].id, l, (l + 1) % m });
                            found = true;
                            break;
                        }
                    }
                }
            }
        }
    }
};


class MapUser {
public:
    std::vector<std::unique_ptr<IMAP>> mapList = {};
    int draw = -1;
    std::vector<std::unique_ptr<IARI>> searchList = {};

    bool canvas_changed = true;

    struct NetSizeControl {
        bool MouseRightDown = false;
        bool CtrlDown = false;
        glm::vec2 pos = {};
        bool empty_pos = true;
        float base = 0.5f;
        float zoom = 1.0f;
        float lw = 0.0f, lh = 0.0f;
        float w = 0.0f, h = 0.0f;
    }nsc;
    struct SearchControl {
        glm::vec2 mouse = {};
        bool searched = false;
    }sc;

    template<typename T>
    void AddMap() {
        mapList.push_back(std::make_unique<T>());
        draw = mapList.size() - 1;
        canvas_changed = true;
    }
    void AddMapInstance(std::unique_ptr<IMAP> instance) {
        mapList.push_back(std::move(instance));
        searchList.push_back({});
        draw = mapList.size() - 1;
        GetMap()->setDrawConfig();
        for (DrawFlag& df : GetMap()->GetDrawflags()) { posvecs.pushVerts(df.flag, df.typeflag); }
        canvas_changed = true;
    }
    void DelMap(int mask) {
        MAPWLOCK();
        mapList.erase(mapList.begin() + mask);
        searchList.erase(searchList.begin() + mask);
        draw = -1;
    }
    void ClearMap() {
        MAPWLOCK();
        ARIWLOCK();
        mapList.clear();
        draw = -1;
        searchList.clear();
    }
    bool Empty() {
        if (mapList.empty())return true;
        return false;
    }

    IMAP* GetMap() {
        if (!CanDraw())return nullptr;
        return mapList[draw].get();
    }
    std::vector<std::string>GetMapsList() {
        std::vector<std::string>list = {};
        for (int i = 0; i < mapList.size(); ++i) {
            MAPRLOCK();
            list.emplace_back(mapList[i]->name);
        }
        return list;
    }
    int getMapMask() { return (GetMap() != nullptr) ? GetMap()->mapmask : 0; }
    void setMapMask(int mask) { if (GetMap() != nullptr)GetMap()->mapmask = mask; }
    void flashMapMasks(int mask) {
        for (int i = mapList.size() - 1; i >= 0; --i) {
            if (mapList[i]->mapmask == mask) {
                mapList.erase(mapList.begin() + i);
                searchList.erase(searchList.begin() + i);
            }
            else if (mapList[i]->mapmask > mask)mapList[i]->mapmask--;
        }
        if (!mapList.empty())draw = 0;
        else draw = -1;
    }
    void flashAriMasks(int mask) {
        for (int i = 0; i < searchList.size(); ++i) {
            if (!searchList[i]) continue;
            if (searchList[i]->arimask == mask) searchList[i].reset();
            else if (searchList[i]->arimask > mask)searchList[i]->arimask--;
        }
    }

    bool CanDraw() {
        if (draw == -1 || mapList.empty() || (size_t)draw >= mapList.size())return false;
        return true;
    }

    void ResetMap() {
        MAPWLOCK();
        GetMap()->Clear();
        nsc = {};
        sc = {};
        canvas_changed = true;
    }

    void SetAri(std::unique_ptr<IARI> instance) {
        if (searchList.empty() || draw < 0)return;
        if (draw + 1 <= searchList.size()) {
            searchList[draw] = std::move(instance);
            if (GetAri() != nullptr) {
                std::any map = mapList[draw].get();
                std::any start = mapList[draw]->GetStartAny();
                std::any end = mapList[draw]->GetEndAny();
                if (!GetAri()->SetAriAny(map, start, end)) {
                    if (logs)logs->AddRemind("算法实例刷新数据失败");
                }
            }
            else {
                if (logs)logs->AddRemind("实例为空指针");
            }
        }
    }
    bool CanGetAri() {
        if (!CanDraw())return false;
        if (searchList.empty() || draw < 0 || draw >= searchList.size())return false;
        if (!searchList[draw])return false;
        return true;
    }
    IARI* GetAri() {
        ARIRLOCK();
        if (!CanGetAri())return nullptr;
        return searchList[draw].get();
    }
    bool IsAriOK() {
        ARIRLOCK();
        if (!CanGetAri())return {};
        return searchList[draw]->IsOK();
    }
    std::vector<VectoAlg> GetAriAlgs() {
        ARIRLOCK();
        if (!CanGetAri())return {};
        return searchList[draw]->GetAlgs();
    }
    int getAriMask() { return (GetAri() != nullptr) ? GetAri()->arimask : 0; }
    void setAriMask(int mask) { if (GetAri() != nullptr)GetAri()->arimask = mask; }


    void EditMap(int mod, PathSim_MouseEvents eventflag) {
        MAPWLOCK();
        glm::vec4 pos = { sc.mouse.x - nsc.pos.x,sc.mouse.y - nsc.pos.y,0,nsc.base };
        GetMap()->EditMap(pos, mod, eventflag);
        MAPWUNLOCK();
        canvas_changed = true;

        if (GetAri() != nullptr) {
            MAPRLOCK();
            std::any map = mapList[draw].get();
            std::any start = mapList[draw]->GetStartAny();
            std::any end = mapList[draw]->GetEndAny();
            MAPRUNLOCK();
            GetAri()->SetAriAny(map, start, end);
        }
    }


    void setVertices(float x, float y, float w, float h) {
        {
            if (nsc.empty_pos) {
                nsc.pos = { x + w / 2,y + h / 2 };
                nsc.empty_pos = false;
            }
            nsc.base = 0.5f * nsc.zoom;
            nsc.lw = nsc.pos.x - x;
            nsc.lh = nsc.pos.y - y;
            nsc.w = w;
            nsc.h = h;
        }
        if (!CanDraw())return;
        for (DrawFlag& df : GetMap()->GetDrawflags()) {
            if (df.shaderflag == ShaderKindFlag::Triangle) {
                if (df.whereget == 1 && GetMap() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetMap()->getVerts_Triangle(df.flag,
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, { nsc.w,nsc.h,nsc.lw,nsc.lh }, cameras.getCoorSys("cam")));
                }
                else if (df.whereget == 2 && GetAri() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetAri()->getVerts_Triangle(
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, cameras.getCoorSys("cam")));
                }
            }
            else if(df.shaderflag == ShaderKindFlag::Point) {
                if (df.whereget == 1 && GetMap() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetMap()->getVerts_Point(df.flag,
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, { nsc.w,nsc.h,nsc.lw,nsc.lh }, cameras.getCoorSys("cam")));
                }
                else if (df.whereget == 2 && GetAri() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetAri()->getVerts_Point(
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, cameras.getCoorSys("cam")));
                }
            }
            else if (df.shaderflag == ShaderKindFlag::Line) {
                if (df.whereget == 1 && GetMap() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetMap()->getVerts_Line(df.flag,
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, { nsc.w,nsc.h,nsc.lw,nsc.lh }, cameras.getCoorSys("cam")));
                }
                else if (df.whereget == 2 && GetAri() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetAri()->getVerts_Line(
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, cameras.getCoorSys("cam")));
                }
            }
            else if (df.shaderflag == ShaderKindFlag::Text) {
                if (df.whereget == 1 && GetMap() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetMap()->getVerts_Text(df.flag,
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, { nsc.w,nsc.h,nsc.lw,nsc.lh }, cameras.getCoorSys("cam")));
                }
                else if (df.whereget == 2 && GetAri() != nullptr) {
                    posvecs.setVerts(df.flag, df.typeflag, GetAri()->getVerts_Text(
                        { nsc.pos.x,nsc.pos.y,nsc.base }, { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }, cameras.getCoorSys("cam")));
                }
            }
        }
        canvas_changed = false;
    }
    void Render() {
        if (!CanDraw())return;
        for (DrawFlag& df : GetMap()->GetDrawflags()) {
            switch (df.shaderflag) {
            case ShaderKindFlag::Triangle: {
                Shader* shader = shaders.getShader("triangle");
                GL_ABE* abe = shaders.getABE(GetMap()->GetabeFlag());
                std::unique_lock<std::mutex> lock_th(shaders.getMutex());
                if (shader && abe) {
                    shader->use();
                    shader->setM4fv("view", cameras.getView("cam"));
                    shader->setM4fv("projection", cameras.getProj("cam"));
                    shader->setFvec4("side", GetDrawside());
                    for (int i = 0; i < abe->draws.size(); ++i) {
                        if (abe->draws[i].mask == df.flag) {
                            abe->draws[i].vao.use();
                            auto vertices = posvecs.getVerts<Vertex>(df.flag);
                            if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size());
                            abe->draws[i].vao.unuse();
                        }
                    }
                }
                break;
            }
            case ShaderKindFlag::Point: {
                Shader* shader = shaders.getShader("point");
                GL_ABE* abe = shaders.getABE(GetMap()->GetabeFlag());
                std::unique_lock<std::mutex> lock_th(shaders.getMutex());
                if (shader && abe) {
                    shader->use();
                    shader->setM4fv("view", cameras.getView("cam"));
                    shader->setM4fv("projection", cameras.getProj("cam"));
                    shader->setFvec4("side", GetDrawside());
                    shader->setFloat("radius", 0.25 * nsc.base);
                    for (int i = 0; i < abe->draws.size(); ++i) {
                        if (abe->draws[i].mask == df.flag) {
                            abe->draws[i].vao.use();
                            auto vertices = posvecs.getVerts<Vert_Point>(df.flag);
                            if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size());
                            abe->draws[i].vao.unuse();
                        }
                    }
                }
                break;
            }
            case ShaderKindFlag::Line: {
                Shader* shader = shaders.getShader("line");
                GL_ABE* abe = shaders.getABE(GetMap()->GetabeFlag());
                std::unique_lock<std::mutex> lock_th(shaders.getMutex());
                if (shader && abe) {
                    shader->use();
                    shader->setM4fv("view", cameras.getView("cam"));
                    shader->setM4fv("projection", cameras.getProj("cam"));
                    shader->setFvec4("side", GetDrawside());
                    shader->setFloat("lineWidth", getDrawLineSize() * nsc.zoom / cameras.getCamera<Camera_2D>("cam")->zoom);
                    GLint vp[4];
                    glGetIntegerv(GL_VIEWPORT, vp);
                    shader->setFvec2("screenSize", { vp[2],vp[3] });
                    for (int i = 0; i < abe->draws.size(); ++i) {
                        if (abe->draws[i].mask == df.flag) {
                            abe->draws[i].vao.use();
                            auto vertices = posvecs.getVerts<Vertex>(df.flag);
                            if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_LINES, 0, vertices.size());
                            abe->draws[i].vao.unuse();
                        }
                    }
                }
                break;
            }
            case ShaderKindFlag::Text: {
                Shader* shader = shaders.getShader("char");
                GL_ABE* abe = shaders.getABE(GetMap()->GetabeFlag());
                std::unique_lock<std::mutex> lock_th(shaders.getMutex());
                if (shader && abe) {
                    shader->use();
                    shader->setM4fv("view", cameras.getView("cam"));
                    shader->setM4fv("projection", cameras.getProj("cam"));
                    shader->setFvec4("side", GetDrawside());

                    //绑定图集纹理到 0 号纹理单元
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, CharRenderer.getFontAtlas());
                    shader->setInt("fontAtlas", 0);

                    for (int i = 0; i < abe->draws.size(); ++i) {
                        if (abe->draws[i].mask == df.flag) {
                            abe->draws[i].vao.use();
                            auto vertices = posvecs.getVerts<Vert_Text>(df.flag);
                            if (!vertices.empty())abe->draws[i].vbo.draw_more(vertices, GL_TRIANGLES, 0, vertices.size());
                            abe->draws[i].vao.unuse();
                        }
                    }
                }
                break;
            }
            }
        }
    }

    glm::vec3 getModdle() { return { nsc.pos.x,nsc.pos.y,nsc.base }; }
    glm::vec4 GetDrawside() { return { -nsc.w / 2,-nsc.h / 2,nsc.w / 2,nsc.h / 2 }; }
    void setMousePos(glm::vec2 pos) { sc.mouse = cameras.getCamera<Camera_2D>("cam")->screenToWorld(pos.x, pos.y); }

    void FlashState() {
        canvas_changed = true;
        for (int i = 0; i < searchList.size(); ++i)if (searchList[i] != nullptr)searchList[i]->clear();
        nsc = {};
        sc = {};
    }
    void Reset() { ClearMap(); FlashState(); }
};
