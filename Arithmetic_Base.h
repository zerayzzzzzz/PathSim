#pragma once
#include"include.h"
// NodeT：节点类型占位符
template<typename PResT>
struct PathResult {
	bool finded = false;
    std::vector<PResT> points;
    bool success = false;
	std::vector<VectoAlg>algmsg = {};

	SteadyTimePoint start = {};//开始时间

	void SetTime() { start = std::chrono::steady_clock::now(); }
	void GetTime(double& time) {
		auto delta = std::chrono::steady_clock::now() - start;
		time = std::chrono::duration<double, std::milli>(delta).count();
	}
};

template<typename MapT, typename NodeT, typename PosT, typename NeighborT, typename StrT, typename PriT, typename PResT, typename expNT>
class ARI_BASE :public IARI {
public:
    virtual ~ARI_BASE() = default;

	virtual bool SetAri(
		const MAP_BASE<MapT, NodeT, PosT, NeighborT, StrT, PriT>& map,
		const PosT& start,
		const PosT& goal
	) = 0;

	virtual bool Step() = 0;

    // 核心接口：执行寻路
    virtual void FindPath() = 0;

    virtual PathResult<PResT> GetPres() const = 0;
    // 可选：获取寻路探查过的节点，给UI可视化（你编辑器里要画已访问格子）
    virtual std::vector<expNT> GetExploredNodes() const = 0;

    // 可选：清除上一次寻路缓存
	virtual void Clear() = 0;
    virtual void Reset() = 0;


	bool SetAriAny(std::any& map, std::any& start, std::any& goal)override {
		ARIWLOCK();
		//第一步：从any取出 IMAP*
		MAPRLOCK();
		auto imap_ptr = std::any_cast<IMAP*>(&map);
		if (!imap_ptr) return false;
		MAPRUNLOCK();
		//第二步：基类指针向下dynamic_cast，转成MAP_BASE<...>*
		using MyMapBase = MAP_BASE<MapT, NodeT, PosT, NeighborT, StrT, PriT>;
		MyMapBase* mapT = dynamic_cast<MyMapBase*>(*imap_ptr);
		if (!mapT) return false;
		auto startT = std::any_cast<PosT>(&start);
		auto goalT = std::any_cast<PosT>(&goal);
		if (!startT || !goalT)return false;
		if(SetAri(*mapT, *startT, *goalT)) return true;
		return false;
	}
	bool StepAny()override { return Step(); }
	void FindPathAny()override { FindPath(); }
	std::any GetPresAny()override { return GetPres(); }
	std::any GetExploredNodesAny()override { return GetExploredNodes(); }
	void clear()override { Clear(); }
	void reset()override { Reset(); }
};
class ARI_SCRIPT :public IARI {
	virtual bool SetAriAny(std::any& map, std::any& start, std::any& goal) { return bool(); }
	virtual bool StepAny() { return bool(); }
	virtual void FindPathAny() {}
	virtual std::any GetPresAny() { return std::any(); }
	virtual std::any GetExploredNodesAny() { return std::any(); }
	virtual bool IsOK() { return bool(); }
	virtual bool IsTP() { return bool(); }
	virtual std::vector<VectoAlg>GetAlgs() { return {}; }
	virtual void clear() {}
	virtual void reset() {}
};

// A* 算法节点（包含父节点索引，用于回溯路径）
template<typename PosT>
struct AStarNode {
	PosT pos;            // 坐标
	float g = 0;             // 起点到当前节点的代价
	float h = 0;             // 预估代价（曼哈顿距离优化，适应8方向）
	std::vector<PosT>parent; // 父节点坐标
	// 优先队列排序规则：f = g + h 越小越优先
	bool operator<(const AStarNode& other) const { return (g + h) > (other.g + other.h); }
	AStarNode(PosT p, PosT pos) {
		this->pos = p;
		parent.push_back(pos);
	}
	AStarNode(PosT p, float ng, PosT pos) {
		this->pos = p;
		g = ng;
		parent.push_back(pos);
	}
	AStarNode(PosT p, float ng, float nh, PosT pos) {
		this->pos = p;
		g = ng;
		h = nh;
		parent.push_back(pos);
	}
};
//广度优先搜索
class BFSSearch_Array :public ARI_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2> {
private:
	PathResult<glm::ivec2>pres = {};
	std::vector<glm::ivec2> exploredNodes;

	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	std::vector<bool> visited = {};
	std::queue<AStarNode<glm::ivec2>> pq = {};
public:
	BFSSearch_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "步数:",0.0,false,0 });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });

		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false });
		pres.algmsg.push_back({ "障碍物数:",0.0,false });
	}

	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		MAPRLOCK();
		Reset();
		H = map.GetMapSize().y;
		W = map.GetMapSize().x;
		if (start.x < 0 || start.x >= W || start.y < 0 || start.y >= H) return false;
		if (end.x < 0 || end.x >= W || end.y < 0 || end.y >= H) return false;
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		pres.algmsg[8].value = start.x;
		pres.algmsg[9].value = start.y;
		pres.algmsg[10].value = end.x;
		pres.algmsg[11].value = end.y;
		pres.algmsg[12].value = W;
		pres.algmsg[13].value = H;
		pres.algmsg[14].value = W * H;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if ((*this->map)[map.GetRealPos({ j,i })].hinder)pres.algmsg[15].value++;
			}
		}
		visited.resize(H * W, false);
		pq = {};
		AStarNode<glm::ivec2> asn = { start, {-1,-1} };
		pq.push(asn);
		pres.algmsg[2].value++;
		pres.algmsg[5].value++;
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr)return false;
		if (start.x == -1 || end.x == -1)return false;
		if (pq.empty())return false;
		AStarNode curr = pq.front();
		pq.pop();
		pres.algmsg[3].value++;
		pres.algmsg[4].value++;
		if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
			for (int i = 0; i < curr.parent.size(); ++i) {
				if (curr.parent[i].x == -1)continue;
				pres.points.emplace_back(curr.parent[i]);
				pres.algmsg[1].value += 1;
			}
			pres.points.emplace_back(curr.pos);
			pres.finded = true;
			pres.success = true;
			pres.algmsg[0].value = (double)pres.points.size();
			pres.algmsg[4].value = (double)pq.size();
			pres.algmsg[6].value = pres.algmsg[3].value / (double)(W * H) * 100;
			return false;
		}
		exploredNodes.push_back(curr.pos);
		for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
			int nx = dir.x;
			int ny = dir.y;
			if (nx < 0 || nx >= W || ny < 0 || ny >= H) continue;
			MAPRLOCK();
			if (visited[mapclass->GetRealPos({ nx,ny })]) continue;
			if ((*map)[mapclass->GetRealPos({ nx,ny })].hinder) continue;
			AStarNode ans = curr;
			ans.pos = { nx,ny };
			ans.parent.push_back(curr.pos);
			pq.push(ans);
			pres.algmsg[2].value++;
			pres.algmsg[5].value++;
			visited[mapclass->GetRealPos(ans.pos)] = true;
		}
		return true;
	}

	void FindPath() override {
		if (mapclass == nullptr)return;
		if (start.x == -1 || end.x == -1)return;
		pres.SetTime();
		AStarNode<glm::ivec2> asn = { start, {-1,-1} };
		pq.push(asn);
		while (!pq.empty()) {
			AStarNode curr = pq.front();
			pq.pop();
			if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
				for (int i = 0; i < curr.parent.size(); ++i) {
					if (curr.parent[i].x == -1)continue;
					pres.points.emplace_back(curr.parent[i]);
				}
				pres.points.emplace_back(curr.pos);
				pres.finded = true;
				pres.success = true;
				pres.GetTime(pres.algmsg[7].value);
				return;
			}
			for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
				int nx = dir.x;
				int ny = dir.y;
				if (nx < 0 || nx >= W || ny < 0 || ny >= H) continue;
				MAPRLOCK();
				if (visited[mapclass->GetRealPos({ nx,ny })]) continue;
				if ((*map)[mapclass->GetRealPos({ nx,ny })].hinder) continue;
				AStarNode ans = curr;
				ans.pos = { nx,ny };
				ans.parent.push_back(curr.pos);
				pq.push(ans);
				visited[mapclass->GetRealPos(ans.pos)] = true;
			}
		}
		pres.finded = true;
		pres.success = false;
		pres.GetTime(pres.algmsg[7].value);
		return;
	}

	PathResult<glm::ivec2> GetPres()const override { return pres; }

	std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		std::vector<Vertex>vertices = {};

		int mask = mapclass->mapmask;
		if (mask == 1) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = { exploredNodes[i].x,exploredNodes[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = { pres.points[i].x,pres.points[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 2) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 3) {
			moddle.z = moddle.z * mapclass->getScale();
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 4) {
			moddle.z = moddle.z * mapclass->getScale();
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}

		return vertices;
	}

	void Clear() override {
		visited.clear();
		visited.resize(H * W, false);
		pq = {};
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
	}
	void Reset() override {
		visited.clear();
		visited.resize(H * W, false);
		pq = {};
		if (pres.algmsg.empty())pres = {};
		else {
			pres.finded = false;
			pres.success = false;
			pres.points.clear();
			pres.start = {};
			for (int i = 0; i < pres.algmsg.size(); ++i) {
				pres.algmsg[i].value = 0.0;
			}
		}
		exploredNodes.clear();
		if (map) {
			pres.algmsg[8].value = start.x;
			pres.algmsg[9].value = start.y;
			pres.algmsg[10].value = end.x;
			pres.algmsg[11].value = end.y;
			pres.algmsg[12].value = W;
			pres.algmsg[13].value = H;
			pres.algmsg[14].value = W * H;
			pres.algmsg[15].value = 0;
			MAPRLOCK();
			for (int i = 0; i < H; ++i) {
				for (int j = 0; j < W; ++j) {
					if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[15].value++;
				}
			}
			AStarNode<glm::ivec2> asn = { start, {-1,-1} };
			pq.push(asn);
			pres.algmsg[2].value++;
			pres.algmsg[5].value++;
		}
	}
};
//迪杰斯特拉
class DijkstraSearch_Array :public ARI_BASE< std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2 > {
private:
	PathResult<glm::ivec2>pres = {};
	std::vector<glm::ivec2> exploredNodes;

	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	std::vector<bool> visited = {};
	std::vector<float> gCost = {};
	std::priority_queue<AStarNode<glm::ivec2>> pq = {};
public:
	DijkstraSearch_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,0 });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });

		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false });
		pres.algmsg.push_back({ "障碍物数:",0.0,false });

	}

	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		MAPRLOCK();
		Reset();
		H = map.GetMapSize().y;
		W = map.GetMapSize().x;
		if (start.x < 0 || start.x >= W || start.y < 0 || start.y >= H) return false;
		if (end.x < 0 || end.x >= W || end.y < 0 || end.y >= H) return false;
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		pres.algmsg[8].value = start.x;
		pres.algmsg[9].value = start.y;
		pres.algmsg[10].value = end.x;
		pres.algmsg[11].value = end.y;
		pres.algmsg[12].value = W;
		pres.algmsg[13].value = H;
		pres.algmsg[14].value = W * H;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if ((*this->map)[map.GetRealPos({ j,i })].hinder)pres.algmsg[15].value++;
			}
		}
		visited.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		gCost[map.GetRealPos({ start.x,start.y })] = 0;
		pq = {};
		AStarNode<glm::ivec2> asn = { start, 0, {-1,-1} };
		pq.push(asn);
		pres.algmsg[2].value++;
		pres.algmsg[5].value++;
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr)return false;
		if (start.x == -1 || end.x == -1)return false;
		if (pq.empty())return false;
		AStarNode curr = pq.top();
		pq.pop();
		pres.algmsg[3].value++;
		pres.algmsg[5].value++;
		if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
			for (int i = 0; i < curr.parent.size(); ++i) {
				if (curr.parent[i].x == -1)continue;
				pres.points.emplace_back(curr.parent[i]);
				if (i < curr.parent.size() - 1) {
					MAPRLOCK();
					float price = mapclass->GetMovePrice(curr.parent[i], curr.parent[i + 1]);
					pres.algmsg[1].value += price ? price : 1;
				}
			}
			pres.points.emplace_back(curr.pos);
			MAPRLOCK();
			float price = mapclass->GetMovePrice(curr.parent[curr.parent.size() - 1], curr.pos);
			pres.algmsg[1].value += price ? price : 1;
			pres.finded = true;
			pres.success = true;
			pres.algmsg[0].value = (double)pres.points.size();
			pres.algmsg[4].value = (double)pq.size();
			pres.algmsg[6].value = pres.algmsg[3].value / (double)(W * H) * 100;
			return false;
		}
		MAPRLOCK();
		if (visited[mapclass->GetRealPos(curr.pos)]) return true;
		visited[mapclass->GetRealPos(curr.pos)] = true;
		MAPRUNLOCK();
		exploredNodes.push_back(curr.pos);
		for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
			int nx = dir.x;
			int ny = dir.y;
			if (nx < 0 || nx >= W || ny < 0 || ny >= H) continue;
			MAPRLOCK();
			if (visited[mapclass->GetRealPos({ nx,ny })]) continue;
			if ((*map)[mapclass->GetRealPos({ nx,ny })].hinder) continue;
			float moveCost = mapclass->GetMovePrice(curr.pos, { nx,ny });
			float newG = curr.g + moveCost;
			if (newG < gCost[mapclass->GetRealPos({ nx,ny })]) {
				gCost[mapclass->GetRealPos({ nx,ny })] = newG;
				AStarNode ans = curr;
				ans.pos = { nx,ny };
				ans.g = newG;
				ans.parent.push_back(curr.pos);
				pq.push(ans);
				pres.algmsg[2].value++;
				pres.algmsg[5].value++;
			}
		}
		return true;
	}

	void FindPath() override {
		if (mapclass == nullptr)return;
		if (start.x == -1 || end.x == -1)return;
		pres.SetTime();
		AStarNode<glm::ivec2> asn = { start, 0, {-1,-1} };
		pq.push(asn);
		while (!pq.empty()) {
			AStarNode curr = pq.top();
			pq.pop();
			if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
				for (int i = 0; i < curr.parent.size(); ++i) {
					if (curr.parent[i].x == -1)continue;
					pres.points.emplace_back(curr.parent[i]);
				}
				pres.points.emplace_back(curr.pos);
				pres.finded = true;
				pres.success = true;
				pres.GetTime(pres.algmsg[7].value);
				return;
			}
			MAPRLOCK();
			if (visited[mapclass->GetRealPos(curr.pos)]) continue;
			visited[mapclass->GetRealPos(curr.pos)] = true;
			MAPRUNLOCK();
			for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
				int nx = dir.x;
				int ny = dir.y;
				if (nx < 0 || nx >= W || ny < 0 || ny >= H) continue;
				MAPRLOCK();
				if (visited[mapclass->GetRealPos({ nx,ny })]) continue;
				if ((*map)[mapclass->GetRealPos({ nx,ny })].hinder) continue;
				float moveCost = mapclass->GetMovePrice(curr.pos, { nx,ny });
				float newG = curr.g + moveCost;
				if (newG < gCost[mapclass->GetRealPos({ nx,ny })]) {
					gCost[mapclass->GetRealPos({ nx,ny })] = newG;
					AStarNode ans = curr;
					ans.pos = { nx,ny };
					ans.g = newG;
					ans.parent.push_back(curr.pos);
					pq.push(ans);
				}
			}
		}
		pres.finded = true;
		pres.success = false;
		pres.GetTime(pres.algmsg[7].value);
		return;
	}

	PathResult<glm::ivec2> GetPres()const override { return pres; }

	std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		std::vector<Vertex>vertices = {};

		int mask = mapclass->mapmask;
		if (mask == 1) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = { exploredNodes[i].x,exploredNodes[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = { pres.points[i].x,pres.points[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 2) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 3) {
			moddle.z = moddle.z * mapclass->getScale();
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 4) {
			moddle.z = moddle.z * mapclass->getScale();
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		return vertices;
	}

	void Clear() override {
		visited.clear();
		gCost.clear();
		visited.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		pq = {};
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
	}
	void Reset() override {
		visited.clear();
		gCost.clear();
		visited.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		pq = {};
		if (pres.algmsg.empty())pres = {};
		else {
			pres.finded = false;
			pres.success = false;
			pres.points.clear();
			pres.start = {};
			for (int i = 0; i < pres.algmsg.size(); ++i) {
				pres.algmsg[i].value = 0.0;
			}
		}
		exploredNodes.clear();
		if (map) {
			pres.algmsg[8].value = start.x;
			pres.algmsg[9].value = start.y;
			pres.algmsg[10].value = end.x;
			pres.algmsg[11].value = end.y;
			pres.algmsg[12].value = W;
			pres.algmsg[13].value = H;
			pres.algmsg[14].value = W * H;
			pres.algmsg[15].value = 0;
			MAPRLOCK();
			for (int i = 0; i < H; ++i) {
				for (int j = 0; j < W; ++j) {
					if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[15].value++;
				}
			}
			AStarNode<glm::ivec2> asn = { start, 0, {-1,-1} };
			pq.push(asn);
			pres.algmsg[2].value++;
			pres.algmsg[5].value++;
		}
	}

};
//A*
class AStarSearch_Array :public ARI_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2> {
private:
    PathResult<glm::ivec2>pres = {};
    std::vector<glm::ivec2> exploredNodes;

	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	std::vector<bool> visited = {};
	std::vector<float> gCost = {};
	// 优先队列（大顶堆转小顶堆）
	std::priority_queue<AStarNode<glm::ivec2>> pq = {};
public:
	AStarSearch_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,0 });
		pres.algmsg.push_back({ "起点启发估值:",0.0,false });
		/*h < 真实代价：可采纳启发，A* 保证最优；
		h = 真实代价：完美启发，几乎不扩展多余节点；
		h > 真实代价：不可采纳，跑得快，但路径不一定最短。*/
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		//看堆的冗余程度，反映重复入堆多不多。
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		//从优先队列 pop 出来、拿出来遍历邻居的节点数量。
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		//侧面看算法提前终止时，堆里积压的候选量。
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		//每一次往优先队列 push、每一次 pop，都计数 + 1。
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });

		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false });
		pres.algmsg.push_back({ "障碍物数:",0.0,false }); 
	}

	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		MAPRLOCK(); 
		Reset();
		H = map.GetMapSize().y;
		W = map.GetMapSize().x;
		if (start.x < 0 || start.x >= W || start.y < 0 || start.y >= H) return false;
		if (end.x < 0 || end.x >= W || end.y < 0 || end.y >= H) return false;
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		pres.algmsg[9].value = start.x;
		pres.algmsg[10].value = start.y;
		pres.algmsg[11].value = end.x;
		pres.algmsg[12].value = end.y;
		pres.algmsg[13].value = W;
		pres.algmsg[14].value = H;
		pres.algmsg[15].value = W * H;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if ((*this->map)[map.GetRealPos({ j,i })].hinder)pres.algmsg[16].value++;
			}
		}
		visited.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		// 初始化起点
		gCost[map.GetRealPos({ start.x,start.y })] = 0;
		pq = {};
		AStarNode<glm::ivec2> asn = { start, 0, heuristic(start.x, start.y, end.x, end.y, map), {-1,-1} };
		pq.push(asn);
		pres.algmsg[2].value = heuristic(start.x, start.y, end.x, end.y, map);
		pres.algmsg[3].value++;
		pres.algmsg[6].value++;
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr)return false;
		if (start.x == -1 || end.x == -1)return false;
		if (pq.empty())return false;
		// 取出当前代价最小的节点
		AStarNode curr = pq.top();
		pq.pop();
		pres.algmsg[4].value++;
		pres.algmsg[6].value++;
		// 到达终点，回溯路径
		if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
			for (int i = 0; i < curr.parent.size(); ++i) {
				if (curr.parent[i].x == -1)continue;
				pres.points.emplace_back(curr.parent[i]);
				if (i < curr.parent.size() - 1) {
					MAPRLOCK();
					float price = mapclass->GetMovePrice(curr.parent[i], curr.parent[i + 1]);
					pres.algmsg[1].value += price ? price : 1;
				}
			}
			pres.points.emplace_back(curr.pos);
			MAPRLOCK();
			float price = mapclass->GetMovePrice(curr.parent[curr.parent.size() - 1], curr.pos);
			pres.algmsg[1].value += price ? price : 1;
			pres.finded = true;
			pres.success = true;
			pres.algmsg[0].value = (double)pres.points.size();
			pres.algmsg[5].value = (double)pq.size();
			pres.algmsg[7].value = pres.algmsg[4].value / (double)(W * H) * 100;
			return false;
		}			
		MAPRLOCK();
		if (visited[mapclass->GetRealPos(curr.pos)]) return true;
		visited[mapclass->GetRealPos(curr.pos)] = true;
		MAPRUNLOCK();
		exploredNodes.push_back(curr.pos);
		// 遍历8个方向
		for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
			int nx = dir.x;
			int ny = dir.y;
			// 边界检查+是否可通过+是否已访问
			if (nx < 0 || nx >= W || ny < 0 || ny >= H) continue;
			MAPRLOCK();
			if (visited[mapclass->GetRealPos({ nx,ny })]) continue;
			if ((*map)[mapclass->GetRealPos({ nx,ny })].hinder) continue;
			// 计算新的g值（当前g + 移动代价：斜向=√2×当前区块代价，直向=1×当前区块代价）
			float moveCost = mapclass->GetMovePrice(curr.pos, { nx,ny });
			float newG = curr.g + moveCost;
			// 新路径更优，更新并加入队列
			if (newG < gCost[mapclass->GetRealPos({ nx,ny })]) {
				gCost[mapclass->GetRealPos({ nx,ny })] = newG;
				AStarNode ans = curr;
				ans.pos = { nx,ny };
				ans.g = newG;
				ans.h = heuristic(nx, ny, end.x, end.y, *mapclass);
				ans.parent.push_back(curr.pos);
				pq.push(ans);
				pres.algmsg[3].value++;
				pres.algmsg[6].value++;
			}
		}
		return true;
	}

    void FindPath() override{
		if (mapclass == nullptr)return;
		if (start.x == -1 || end.x == -1)return;
		pres.SetTime();
		AStarNode<glm::ivec2> asn = { start, 0, heuristic(start.x, start.y, end.x, end.y, *mapclass), {-1,-1} };
		pq.push(asn);
		while (!pq.empty()) {
			AStarNode curr = pq.top();
			pq.pop();
			if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
				for (int i = 0; i < curr.parent.size(); ++i) {
					if (curr.parent[i].x == -1)continue;
					pres.points.emplace_back(curr.parent[i]);
				}
				pres.points.emplace_back(curr.pos);
				pres.finded = true;
				pres.success = true;
				pres.GetTime(pres.algmsg[8].value);
				return;
			}
			MAPRLOCK();
			if (visited[mapclass->GetRealPos(curr.pos)]) continue;
			visited[mapclass->GetRealPos(curr.pos)] = true;
			MAPRUNLOCK();
			for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
				int nx = dir.x;
				int ny = dir.y;
				if (nx < 0 || nx >= W || ny < 0 || ny >= H) continue;
				MAPRLOCK();
				if (visited[mapclass->GetRealPos({ nx,ny })]) continue;
				if ((*map)[mapclass->GetRealPos({ nx,ny })].hinder) continue;
				float moveCost = mapclass->GetMovePrice(curr.pos, { nx,ny });
				float newG = curr.g + moveCost;
				if (newG < gCost[mapclass->GetRealPos({ nx,ny })]) {
					gCost[mapclass->GetRealPos({ nx,ny })] = newG;
					AStarNode ans = curr;
					ans.pos = { nx,ny };
					ans.g = newG;
					ans.h = heuristic(nx, ny, end.x, end.y, *mapclass);
					ans.parent.push_back(curr.pos);
					pq.push(ans);
				}
			}
		}
		pres.finded = true;
		pres.success = false;
		pres.GetTime(pres.algmsg[8].value);
		return ;
    }

	float calculateH(int x1, int y1, int x2, int y2) {
		float dx = abs(x1 - x2);
		float dy = abs(y1 - y2);
		return std::fmin(dx, dy) * 14 + abs(dx - dy) * 10; // 14=√2×10，10=1×10，适配代价权重
	}	
	//八向 Octile 启发，固定权重 10/14，整数运算，无地图信息

	float SameH(int x1, int y1, int x2, int y2) {
		float dx = abs(x1 - x2);
		float dy = abs(y1 - y2);
		return sqrt(dx * dx + dy * dy);
	}
	//欧几里得距离（直线距离），但是错误地返回 int，适合任意方向移动，不适合网格八向
	
	float heuristic(int x1, int y1, int x2, int y2, const MyMapBaseT & map) {
		// 八向启发式（octile），用 minPrice 缩放到与实际代价相同量纲
		float dx = abs(x1 - x2);
		float dy = abs(y1 - y2);
		float mn = std::fmin(dx, dy);
		float md = abs(dx - dy);
		double h = (mn * 1.41421356237 + md) * static_cast<double>(map.GetMinPrice());
		// 截断确保不高估（admissible）
		return (float)(h);
	}
	//自适应 Octile 启发，读取地图最小移动代价minPrice，把启发值缩放到和地图实际代价同一个量纲

    PathResult<glm::ivec2> GetPres()const override { return pres; }

    std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		std::vector<Vertex>vertices = {};

		int mask = mapclass->mapmask;
		if (mask == 1) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = { exploredNodes[i].x,exploredNodes[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = { pres.points[i].x,pres.points[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 2) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 3) {
			moddle.z = moddle.z * mapclass->getScale();
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}
		else if (mask == 4) {
			moddle.z = moddle.z * mapclass->getScale();
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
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
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
		}

		return vertices;
	}

	void Clear() override {
		visited.clear();
		gCost.clear();
		visited.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		pq = {};
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
	}
    void Reset() override {
		visited.clear();
		gCost.clear();
		visited.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		pq = {};
        if(pres.algmsg.empty())pres = {};
		else {
			pres.finded = false;
			pres.success = false;
			pres.points.clear();
			pres.start = {};
			for (int i = 0; i < pres.algmsg.size(); ++i) {
				pres.algmsg[i].value = 0.0;
			}
		}
        exploredNodes.clear(); 
		if (map) {
			pres.algmsg[9].value = start.x;
			pres.algmsg[10].value = start.y;
			pres.algmsg[11].value = end.x;
			pres.algmsg[12].value = end.y;
			pres.algmsg[13].value = W;
			pres.algmsg[14].value = H;
			pres.algmsg[15].value = W * H;
			pres.algmsg[16].value = 0;
			MAPRLOCK();
			for (int i = 0; i < H; ++i) {
				for (int j = 0; j < W; ++j) {
					if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[16].value++;
				}
			}
			AStarNode<glm::ivec2> asn = { start, 0, heuristic(start.x, start.y, end.x, end.y, *mapclass), {-1,-1} };
			pq.push(asn);
			pres.algmsg[2].value = heuristic(start.x, start.y, end.x, end.y, *mapclass);
			pres.algmsg[3].value++;
			pres.algmsg[6].value++;
		}
    }
};
//JPS跳点搜索
class JumpPointSearch_Array :public ARI_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2> {
private:
	PathResult<glm::ivec2>pres = {};
	std::vector<glm::ivec2> exploredNodes = {};
	std::vector<glm::ivec2> jumpoints = {};;

	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	std::vector<bool> visited = {};
	std::vector<bool> scannode = {};//这个数组用于可视化绘制，实际使用是不需要的
	std::vector<bool> jumped = {};//这个数组也用于可视化绘制，实际使用是不需要的
	std::vector<float> gCost = {};
	// 优先队列（大顶堆转小顶堆）
	std::priority_queue<AStarNode<glm::ivec2>> pq = {};
	//方向
	glm::ivec2 dirs[8] = { {-1,1},{0,1},{1,1},{1,0},{1,-1},{0,-1},{-1,-1},{-1,0} };
public:
	JumpPointSearch_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,0 });
		pres.algmsg.push_back({ "起点启发估值:",0.0,false });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });

		pres.algmsg.push_back({ "路径跳点数量:",0.0,false,0 });
		pres.algmsg.push_back({ "总跳点数量:",0.0,false,0 });
		pres.algmsg.push_back({ "跳过节点数:",0.0,false,0 });

		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false });
		pres.algmsg.push_back({ "障碍物数:",0.0,false });
	}

	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		MAPRLOCK();
		this->map = nullptr;
		Reset();
		H = map.GetMapSize().y;
		W = map.GetMapSize().x;
		if (start.x < 0 || start.x >= W || start.y < 0 || start.y >= H) return false;
		if (end.x < 0 || end.x >= W || end.y < 0 || end.y >= H) return false;
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		pres.algmsg[12].value = start.x;
		pres.algmsg[13].value = start.y;
		pres.algmsg[14].value = end.x;
		pres.algmsg[15].value = end.y;
		pres.algmsg[16].value = W;
		pres.algmsg[17].value = H;
		pres.algmsg[18].value = W * H;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if ((*this->map)[map.GetRealPos({ j,i })].hinder)pres.algmsg[19].value++;
			}
		}
		visited.resize(H * W, false);
		scannode.resize(H * W, false);
		jumped.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		gCost[map.GetRealPos({ start.x,start.y })] = 0;
		pq = {};
		AStarNode<glm::ivec2> asn = { start, 0, heuristic(start.x, start.y, end.x, end.y, map), {-1,-1} };
		pq.push(asn);
		pres.algmsg[2].value = heuristic(start.x, start.y, end.x, end.y, map);
		pres.algmsg[3].value++;
		pres.algmsg[6].value++;
		pres.algmsg[10].value++;//起点也算跳点，终点也是
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr)return false;
		if (start.x == -1 || end.x == -1)return false;
		if (pq.empty())return false;
		AStarNode curr = pq.top();
		pq.pop();
		pres.algmsg[4].value++;
		pres.algmsg[6].value++;
		if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
			if (!(start.x == end.x && start.y == end.y)) {
				for (int i = 0; i < curr.parent.size() - 1; ++i) {
					if (curr.parent[i].x == -1)continue;
					pres.points.emplace_back(curr.parent[i]);
					lerp(curr.parent[i], curr.parent[i + 1], pres.points);
					pres.algmsg[1].value += getPrice(curr.parent[i], curr.parent[i + 1]);
					pres.algmsg[9].value++;
				}
				pres.points.emplace_back(curr.parent[curr.parent.size() - 1]);
				lerp(curr.parent[curr.parent.size() - 1], end, pres.points);
				pres.algmsg[1].value += getPrice(curr.parent[curr.parent.size() - 1], end);
				pres.algmsg[9].value++;
				pres.points.emplace_back(end);
			}
			else pres.points.emplace_back(curr.pos);
			pres.finded = true;
			pres.success = true;
			pres.algmsg[0].value = (double)pres.points.size();
			pres.algmsg[5].value = (double)pq.size();
			pres.algmsg[7].value = pres.algmsg[11].value / (double)(W * H) * 100;
			return false;
		}
		MAPRLOCK();
		if (visited[mapclass->GetRealPos(curr.pos)]) return true;
		visited[mapclass->GetRealPos(curr.pos)] = true;
		MAPRUNLOCK();
		if (!scannode[mapclass->GetRealPos(curr.pos)]) {
			scannode[mapclass->GetRealPos(curr.pos)] = true;
			exploredNodes.push_back(curr.pos);
			pres.algmsg[11].value++;
		}

		for (int i = 0; i < 8; ++i) {
			glm::ivec2 pos = {};
			bool get = false;
			if (i % 2 == 1) {
				glm::ivec2 test = curr.pos + dirs[i];
				while (1) {
					if (!mapclass->InMap(test))break;
					if ((*map)[mapclass->GetRealPos(test)].hinder)break;
					if (test == end || testRoundHavFN(test, dirs[i])) {
						pos = test;
						get = true;
						break;
					}
					if (!scannode[mapclass->GetRealPos(test)]) {
						scannode[mapclass->GetRealPos(test)] = true;
						exploredNodes.push_back(test);
						pres.algmsg[11].value++;
					}
					test += dirs[i];
				}
			}
			else { 
				glm::ivec2 test = curr.pos + dirs[i];
				while (1) {
					if (!mapclass->InMap(test))break;
					if ((*map)[mapclass->GetRealPos(test)].hinder)break;
					if (test == end || testRoundHavFN(test, dirs[i])) {
						pos = test;
						get = true;
						break;
					}
					bool hav = false;
					for (int k = 0; k < 2; ++k) {
						glm::ivec2 side = (k == 0) ? glm::ivec2{ dirs[i].x, 0 } : glm::ivec2{ 0, dirs[i].y };
						glm::ivec2 other = test + side;
						while (1) {
							if (!mapclass->InMap(other))break;
							if ((*map)[mapclass->GetRealPos(other)].hinder)break;
							if (other == end || testRoundHavFN(other, side)) {
								hav = true;
								break;
							}
							if (!scannode[mapclass->GetRealPos(other)]) {
								scannode[mapclass->GetRealPos(other)] = true;
								exploredNodes.push_back(other);
								pres.algmsg[11].value++;
							}
							other += side;
						}
					}
					if (hav) {
						pos = test;
						get = true;
						break;
					}
					if (!scannode[mapclass->GetRealPos(test)]) {
						scannode[mapclass->GetRealPos(test)] = true;
						exploredNodes.push_back(test);
						pres.algmsg[11].value++;
					}
					test += dirs[i];
				}
			}
			if (get) {
				float moveCost = getPrice(curr.pos, pos);
				float newG = curr.g + moveCost;
				if (newG < gCost[mapclass->GetRealPos(pos)]) {
					gCost[mapclass->GetRealPos(pos)] = newG;
					AStarNode ans = curr;
					ans.pos = pos;
					ans.g = newG;
					ans.h = heuristic(pos.x, pos.y, end.x, end.y, *mapclass);
					ans.parent.push_back(curr.pos);
					pq.push(ans);
					pres.algmsg[3].value++;
					pres.algmsg[6].value++;
					if (!jumped[mapclass->GetRealPos(pos)]) {
						jumped[mapclass->GetRealPos(pos)] = true;
						jumpoints.push_back(pos);
						pres.algmsg[10].value++;
					}
				}
			}
		}

		return true;
	}

	void FindPath() override {
		if (mapclass == nullptr)return;
		if (start.x == -1 || end.x == -1)return;
		pres.SetTime();
		AStarNode<glm::ivec2> asn = { start, 0, heuristic(start.x, start.y, end.x, end.y, *mapclass), {-1,-1} };
		pq.push(asn);
		while (!pq.empty()) {
			AStarNode curr = pq.top();
			pq.pop();
			if (curr.pos.x == end.x && curr.pos.y == end.y && !(*map)[mapclass->GetRealPos(curr.pos)].hinder) {
				if (!(start.x == end.x && start.y == end.y)) {
					for (int i = 0; i < curr.parent.size() - 1; ++i) {
						if (curr.parent[i].x == -1)continue;
						pres.points.emplace_back(curr.parent[i]);
						lerp(curr.parent[i], curr.parent[i + 1], pres.points);
					}
					pres.points.emplace_back(curr.parent[curr.parent.size() - 1]);
					lerp(curr.parent[curr.parent.size() - 1], end, pres.points);
					pres.points.emplace_back(end);
				}
				else pres.points.emplace_back(curr.pos);
				pres.finded = true;
				pres.success = true;
				pres.GetTime(pres.algmsg[8].value);
				return;
			}
			MAPRLOCK();
			if (visited[mapclass->GetRealPos(curr.pos)]) continue;
			visited[mapclass->GetRealPos(curr.pos)] = true;
			MAPRUNLOCK();
			for (int i = 0; i < 8; ++i) {
				glm::ivec2 pos = {};
				bool get = false;
				if (i % 2 == 1) {
					glm::ivec2 test = curr.pos + dirs[i];
					while (1) {
						if (!mapclass->InMap(test))break;
						if ((*map)[mapclass->GetRealPos(test)].hinder)break;
						if (test == end || testRoundHavFN(test, dirs[i])) {
							pos = test;
							get = true;
							break;
						}
						test += dirs[i];
					}
				}
				else {
					glm::ivec2 test = curr.pos + dirs[i];
					while (1) {
						if (!mapclass->InMap(test))break;
						if ((*map)[mapclass->GetRealPos(test)].hinder)break;
						if (test == end || testRoundHavFN(test, dirs[i])) {
							pos = test;
							get = true;
							break;
						}
						bool hav = false;
						for (int k = 0; k < 2; ++k) {
							glm::ivec2 side = (k == 0) ? glm::ivec2{ dirs[i].x, 0 } : glm::ivec2{ 0, dirs[i].y };
							glm::ivec2 other = test + side;
							while (1) {
								if (!mapclass->InMap(other))break;
								if ((*map)[mapclass->GetRealPos(other)].hinder)break;
								if (other == end || testRoundHavFN(other, side)) {
									hav = true;
									break;
								}
								other += side;
							}
						}
						if (hav) {
							pos = test;
							get = true;
							break;
						}
						test += dirs[i];
					}
				}
				if (get) {
					float moveCost = getPrice(curr.pos, pos);
					float newG = curr.g + moveCost;
					if (newG < gCost[mapclass->GetRealPos(pos)]) {
						gCost[mapclass->GetRealPos(pos)] = newG;
						AStarNode ans = curr;
						ans.pos = pos;
						ans.g = newG;
						ans.h = heuristic(pos.x, pos.y, end.x, end.y, *mapclass);
						ans.parent.push_back(curr.pos);
						pq.push(ans);
					}
				}
			}
		}
		pres.finded = true;
		pres.success = false;
		pres.GetTime(pres.algmsg[8].value);
		return;
	}

	// 从 dir 方向走进 pos 这一格时，pos 是否出现强制邻居（出现了就要当跳点）
	// 先把 pos 周围 3x3 的墙/通读成一张小表，越界=墙，后面就只剩加偏移
	bool testRoundHavFN(const glm::ivec2& pos, const glm::ivec2& dir) {
		// w[a][b]：a、b 是"相对 pos 的偏移 + 1"
		//          a: 0=左(-1) 1=中(0) 2=右(+1)   b: 0=上(-1) 1=中(0) 2=下(+1)
		bool w[3][3] = {};
		for (int a = 0; a < 3; ++a) {
			for (int b = 0; b < 3; ++b) {
				const glm::ivec2 p = { pos.x + a - 1, pos.y + b - 1 };
				if (p.x < 0 || p.x >= W || p.y < 0 || p.y >= H) { w[a][b] = true; continue; }  // 越界=墙
				w[a][b] = (*map)[mapclass->GetRealPos(p)].hinder;
			}
		}
		const int dx = dir.x, dy = dir.y;
		if (dx != 0 && dy != 0) {                                  // 对角：两条桩
			if (w[1 - dx][1] && !w[1 - dx][1 + dy])return true;     // (x-dx,y)墙 + (x-dx,y+dy)通
			if (w[1][1 - dy] && !w[1 + dx][1 - dy])return true;     // (x,y-dy)墙 + (x+dx,y-dy)通
			return false;
		}
		if (dx != 0) {                                             // 横着走：上下两侧
			if (w[1][0] && !w[1 + dx][0])return true;               // (x,y-1)墙 + (x+dx,y-1)通
			if (w[1][2] && !w[1 + dx][2])return true;               // (x,y+1)墙 + (x+dx,y+1)通
			return false;
		}
		if (dy != 0) {                                             // 竖着走：左右两侧
			if (w[0][1] && !w[0][1 + dy])return true;               // (x-1,y)墙 + (x-1,y+dy)通
			if (w[2][1] && !w[2][1 + dy])return true;               // (x+1,y)墙 + (x+1,y+dy)通
			return false;
		}
		return false;
	}

	float getPrice(const glm::ivec2& from, const glm::ivec2& to) { return vecLen(from - to); }

	void lerp(const glm::ivec2& begin, const glm::ivec2& end, std::vector<glm::ivec2>& poss) {
		glm::ivec2 pos = begin;
		glm::ivec2 dir = end - begin;
		dir.x < 0 ? dir.x = -1 : dir.x > 0 ? dir.x = 1 : dir.x = 0;
		dir.y < 0 ? dir.y = -1 : dir.y > 0 ? dir.y = 1 : dir.y = 0;
		pos += dir;
		while (pos != end) {
			poss.emplace_back(pos);
			pos += dir;
		}
	}

	float heuristic(int x1, int y1, int x2, int y2, const MyMapBaseT& map) {
		float dx = abs(x1 - x2);
		float dy = abs(y1 - y2);
		float mn = std::fmin(dx, dy);
		float md = abs(dx - dy);
		double h = mn * 1.41421356237 + md;
		return  (float)(h);
	}

	PathResult<glm::ivec2> GetPres()const override { return pres; }

	std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		std::vector<Vertex>vertices = {};

		int mask = mapclass->mapmask;
		if (mask == 1) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = { exploredNodes[i].x,exploredNodes[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = { pres.points[i].x,pres.points[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
			if (!jumpoints.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < jumpoints.size(); ++i) {
					pos = { jumpoints[i].x,jumpoints[i].y };
					float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
					pushTriangle(vertices, poss, { 1.0f,0.7f,0.2f,0.5f });
				}
			}
		}
		else if (mask == 2) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					pos = mapclass->MapToWorld({ exploredNodes[i].x,exploredNodes[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < pres.points.size(); ++i) {
					pos = mapclass->MapToWorld({ pres.points[i].x,pres.points[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_path));
				}
			}
			if (!jumpoints.empty()) {
				glm::vec2 pos = {};
				for (int i = 0; i < jumpoints.size(); ++i) {
					pos = mapclass->MapToWorld({ jumpoints[i].x,jumpoints[i].y });
					float vec[4] = { moddle.x + (pos.x - 1) * moddle.z,       moddle.y + (pos.y - 0.5) * moddle.z ,//左上
									 moddle.x + (pos.x + 1) * moddle.z,       moddle.y + (pos.y + 0.5) * moddle.z };//右下
					if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])continue;
					std::vector<glm::vec3>poss = {};
					poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
					poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
					poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
					pushTriangle(vertices, poss, { 1.0f,0.7f,0.2f,0.5f });
				}
			}
		}

		return vertices;
	}

	void Clear() override {
		visited.clear();
		scannode.clear();
		jumped.clear();
		gCost.clear();
		visited.resize(H * W, false);
		scannode.resize(H * W, false);
		jumped.resize(H * W, false);
		gCost.resize(H * W, INT_MAX);
		pq = {};
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
	}
	void Reset() override {
		visited.clear();
		scannode.clear();
		jumped.clear();
		gCost.clear();
		pq = {};
		if (pres.algmsg.empty())pres = {};
		else {
			pres.finded = false;
			pres.success = false;
			pres.points.clear();
			pres.start = {};
			for (int i = 0; i < pres.algmsg.size(); ++i) {
				pres.algmsg[i].value = 0.0;
			}
		}
		exploredNodes.clear();
		jumpoints.clear();
		if (map) {
			visited.resize(H * W, false);
			scannode.resize(H * W, false);
			jumped.resize(H * W, false);
			gCost.resize(H * W, INT_MAX);
			pres.algmsg[12].value = start.x;
			pres.algmsg[13].value = start.y;
			pres.algmsg[14].value = end.x;
			pres.algmsg[15].value = end.y;
			pres.algmsg[16].value = W;
			pres.algmsg[17].value = H;
			pres.algmsg[18].value = W * H;
			pres.algmsg[19].value = 0;
			MAPRLOCK();
			for (int i = 0; i < H; ++i) {
				for (int j = 0; j < W; ++j) {
					if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[19].value++;
				}
			}
			AStarNode<glm::ivec2> asn = { start, 0, heuristic(start.x, start.y, end.x, end.y, *mapclass), {-1,-1} };
			pq.push(asn);
			pres.algmsg[2].value = heuristic(start.x, start.y, end.x, end.y, *mapclass);
			pres.algmsg[3].value++;
			pres.algmsg[6].value++;
			pres.algmsg[10].value++;
		}
	}
};
//分层A*
class HPAStarSearch_Array :public ARI_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2> {
private:
	//==============================================================================
	// 分层 A*（HPA*，Hierarchical Pathfinding A*）
	//
	// 思路：
	// 1. 把整张网格地图按 clusterSize×clusterSize 切成若干簇；
	// 2. 相邻簇交界处、两侧都可通行的格子记作入口（portal）；
	//    同一个簇内两两入口之间用低层 A* 求真实代价并连边，跨簇的相邻入口直接连
	//    一条一步移动代价的边，这些边合起来就是抽象图；
	// 3. 把起点、终点也接到各自簇的入口上，在抽象图上跑高层 A*（Step 每帧扩展
	//    一个高层节点，动画看到的就是这一段）；
	// 4. 高层搜索到终点后，按抽象边分段，用低层 A* 把每段补成逐格路径，拼成
	//    最终路径（这一步在一步内完成，不做逐帧动画）。
	//
	// 备注：低层搜索只用于预计算和路径细化，统计里单列为“低层扩展”，不占用
	//       高层堆的入堆/扩展指标；这也是 HPA* 和普通 A* 指标不能直接比的原因。
	//==============================================================================
	PathResult<glm::ivec2>pres = {};
	std::vector<glm::ivec2> exploredNodes = {};

	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	int mapMask = 1;                           // 当前地图类型（1~4），六边形要换一种距离
	//--------------------------------------------------------------------------
	// 分层结构
	//--------------------------------------------------------------------------
	const int clusterSize = 16;                // 每簇边长（格）
	int cw = 0;                                // 横向簇数量
	int ch = 0;                                // 纵向簇数量
	std::vector<int> clusterCell = {};         // 每格所属簇编号，-1=不可通行
	std::vector<bool> isPortal = {};           // 每格是不是入口
	std::vector<glm::ivec2> portals = {};      // 全部入口坐标（给绘制用）
	std::vector<std::vector<glm::ivec2>> clusterPortals = {};//每个簇里的入口
	struct HPAEdge {
		glm::ivec2 to = {};
		float cost = 0.0f;
	};
	// 抽象图邻接表：key 是格子的一维下标，value 是它作为抽象节点时的边
	std::unordered_map<int, std::vector<HPAEdge>> hadj = {};
	//--------------------------------------------------------------------------
	// 高层搜索状态
	//--------------------------------------------------------------------------
	std::vector<float> gCost = {};
	std::vector<bool> visited = {};
	std::priority_queue<AStarNode<glm::ivec2>> pq = {};
	bool prepared = false;
	//--------------------------------------------------------------------------
	// 低层搜索缓存：用“时间戳”标记这一轮搜索访问过的格子，
	// 避免每次低层搜索都把 W*H 的数组清一遍
	//--------------------------------------------------------------------------
	std::vector<float> llG = {};
	std::vector<int> llParent = {};
	std::vector<int> llSeen = {};
	std::vector<int> llClosed = {};
	int llToken = 0;
	int lowLevelExpanded = 0;                  // 低层搜索扩展过的格子数（统计用）
	float pathCost = 0.0f;                     // 最终路径总代价
	bool counting = true;                      // FindPath 重跑时用它关掉重复计数
public:
	HPAStarSearch_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,2 });
		pres.algmsg.push_back({ "起点启发估值:",0.0,false });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });
		pres.algmsg.push_back({ "簇数量:",0.0,false,0 });
		pres.algmsg.push_back({ "入口数量:",0.0,false,0 });
		pres.algmsg.push_back({ "低层扩展:",0.0,false,0 });
		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false,0 });
		pres.algmsg.push_back({ "障碍物数:",0.0,false,0 });
	}
	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		int nw = map.GetMapSize().x;
		int nh = map.GetMapSize().y;
		if (nw <= 0 || nh <= 0)return false;
		if (start.x < 0 || start.x >= nw || start.y < 0 || start.y >= nh)return false;
		if (end.x < 0 || end.x >= nw || end.y < 0 || end.y >= nh)return false;
		//先丢掉旧地图的引用，ResetCore 只按新尺寸准备容器，不读旧地图
		mapclass = nullptr;
		this->map = nullptr;
		W = nw;
		H = nh;
		ResetCore();
		MAPRLOCK();
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		mapMask = mapclass->mapmask;
		FillMapMsg();
		pres.algmsg[9].value = (double)(cw * ch);
		pres.algmsg[10].value = (double)portals.size();
		bool ok = Prepare();
		pres.algmsg[9].value = (double)(cw * ch);
		pres.algmsg[10].value = (double)portals.size();
		MAPRUNLOCK();
		return ok;
	}
	bool Step()override {
		if (mapclass == nullptr || map == nullptr)return false;
		MAPRLOCK();
		bool go = StepInternal();
		MAPRUNLOCK();
		return go;
	}

	void FindPath() override {
		if (mapclass == nullptr || map == nullptr)return;
		pres.SetTime();
		MAPRLOCK();
		bool oldcount = counting;
		counting = false;
		bool done = false;
		if (Prepare()) {
			while (!pq.empty()) {
				AStarNode<glm::ivec2> curr = pq.top();
				pq.pop();
				if (curr.pos == end) {
					std::vector<glm::ivec2> abstractPath = curr.parent;
					if (!abstractPath.empty() && abstractPath.front().x == -1)abstractPath.erase(abstractPath.begin());
					abstractPath.push_back(curr.pos);
					Refine(abstractPath);
					Finish(true);
					done = true;
					break;
				}
				int ci = mapclass->GetRealPos(curr.pos);
				if (ci < 0 || visited[ci]) continue;
				visited[ci] = true;
				exploredNodes.push_back(curr.pos);
				auto it = hadj.find(ci);
				if (it == hadj.end()) continue;
				for (size_t k = 0; k < it->second.size(); ++k) {
					const HPAEdge& e = it->second[k];
					int ni = mapclass->GetRealPos(e.to);
					if (ni < 0 || visited[ni]) continue;
					float ng = curr.g + e.cost;
					if (ng < gCost[ni]) {
						gCost[ni] = ng;
						AStarNode<glm::ivec2> next = curr;
						next.pos = e.to;
						next.g = ng;
						next.h = heuristic(e.to, end);
						next.parent.push_back(curr.pos);
						pq.push(next);
					}
				}
			}
			if (!done) Finish(false);
		}
		else Finish(false);
		counting = oldcount;
		MAPRUNLOCK();
		pres.GetTime(pres.algmsg[8].value);
	}

	//--------------------------------------------------------------------------
	// 高层搜索的一步
	//--------------------------------------------------------------------------
	bool StepInternal() {
		if (!Prepare()) {
			Finish(false);
			return false;
		}
		if (pq.empty()) {
			Finish(false);
			return false;
		}
		AStarNode<glm::ivec2> curr = pq.top();
		pq.pop();
		pres.algmsg[4].value++;
		pres.algmsg[6].value++;
		//到达终点：把高层路径细化成逐格路径
		if (curr.pos == end) {
			std::vector<glm::ivec2> abstractPath = curr.parent;
			if (!abstractPath.empty() && abstractPath.front().x == -1)abstractPath.erase(abstractPath.begin());
			abstractPath.push_back(curr.pos);
			Refine(abstractPath);
			Finish(true);
			return false;
		}
		int ci = mapclass->GetRealPos(curr.pos);
		if (ci < 0 || visited[ci]) return true;
		visited[ci] = true;
		exploredNodes.push_back(curr.pos);
		auto it = hadj.find(ci);
		if (it != hadj.end()) {
			for (size_t k = 0; k < it->second.size(); ++k) {
				const HPAEdge& e = it->second[k];
				int ni = mapclass->GetRealPos(e.to);
				if (ni < 0 || visited[ni]) continue;
				float ng = curr.g + e.cost;
				if (ng < gCost[ni]) {
					gCost[ni] = ng;
					AStarNode<glm::ivec2> next = curr;
					next.pos = e.to;
					next.g = ng;
					next.h = heuristic(e.to, end);
					next.parent.push_back(curr.pos);
					pq.push(next);
					pres.algmsg[3].value++;
					pres.algmsg[6].value++;
				}
			}
		}
		pres.algmsg[5].value = (double)pq.size();
		if (W * H > 0)pres.algmsg[7].value = (double)exploredNodes.size() / (double)(W * H) * 100.0;
		pres.algmsg[11].value = (double)lowLevelExpanded;
		return true;
	}
	//--------------------------------------------------------------------------
	// 预处理：建抽象图 + 把起终点接进抽象图 + 初始化高层队列
	//--------------------------------------------------------------------------
	bool Prepare() {
		if (mapclass == nullptr || map == nullptr)return false;
		if (prepared)return true;
		bool oldcount = counting;
		counting = false;
		BuildGraph();
		ConnectEndpoints();
		counting = oldcount;
		InitQueue();
		prepared = true;
		return true;
	}
	void BuildGraph() {
		hadj.clear();
		portals.clear();
		clusterPortals.clear();
		cw = (W + clusterSize - 1) / clusterSize;
		ch = (H + clusterSize - 1) / clusterSize;
		int cn = cw * ch;
		clusterPortals.assign(cn, {});
		isPortal.assign(W * H, false);
		clusterCell.assign(W * H, -1);
		// 1.给每个可通行格子标上所属簇
		for (int y = 0; y < H; ++y) {
			for (int x = 0; x < W; ++x) {
				int idx = mapclass->GetRealPos({ x,y });
				if (idx < 0 || idx >= (int)map->size())continue;
				if ((*map)[idx].hinder)continue;
				clusterCell[idx] = (y / clusterSize) * cw + (x / clusterSize);
			}
		}
		// 2.找入口：自己和相邻格子不在同一个簇，就是簇边界上的入口
		for (int y = 0; y < H; ++y) {
			for (int x = 0; x < W; ++x) {
				glm::ivec2 cell = { x,y };
				int idx = mapclass->GetRealPos(cell);
				if (idx < 0 || idx >= (int)clusterCell.size())continue;
				if (clusterCell[idx] < 0)continue;
				for (const glm::ivec2& n : mapclass->GetNeighbors(cell)) {
					if (!mapclass->InMap(n))continue;
					int ni = mapclass->GetRealPos(n);
					if (ni < 0 || ni >= (int)clusterCell.size())continue;
					if (clusterCell[ni] < 0)continue;
					if (clusterCell[ni] == clusterCell[idx])continue;
					AddPortal(cell);
					AddPortal(n);
					if (idx < ni) {//跨簇的相邻入口直接连边，只加一次，两个方向都建
						AddEdge(cell, n, movePrice(cell, n));
						AddEdge(n, cell, movePrice(n, cell));
					}
				}
			}
		}
		// 3.簇内入口两两之间用低层 Dijkstra 求真实代价，连成抽象边
		for (int c = 0; c < cn; ++c) {
			const std::vector<glm::ivec2>& ps = clusterPortals[c];
			if (ps.size() < 2)continue;
			for (size_t i = 0; i < ps.size(); ++i) {
				LowLevelDijkstra(ps[i], c);
				for (size_t j = 0; j < ps.size(); ++j) {
					if (i == j)continue;
					int qi = mapclass->GetRealPos(ps[j]);
					if (qi < 0 || qi >= (int)llClosed.size())continue;
					if (llClosed[qi] != llToken)continue;
					if (llG[qi] >= FLT_MAX * 0.5f)continue;
					AddEdge(ps[i], ps[j], llG[qi]);
				}
			}
		}
		pres.algmsg[9].value = (double)cn;
		pres.algmsg[10].value = (double)portals.size();
	}
	void AddPortal(const glm::ivec2& p) {
		int idx = mapclass->GetRealPos(p);
		if (idx < 0 || idx >= (int)isPortal.size())return;
		if (isPortal[idx])return;
		isPortal[idx] = true;
		portals.push_back(p);
		int c = clusterCell[idx];
		if (c >= 0 && c < (int)clusterPortals.size())clusterPortals[c].push_back(p);
	}
	void AddEdge(const glm::ivec2& a, const glm::ivec2& b, float cost) {
		int idx = mapclass->GetRealPos(a);
		if (idx < 0)return;
		HPAEdge e = {};
		e.to = b;
		e.cost = cost;
		hadj[idx].push_back(e);
	}
	//把起点、终点分别接到各自簇的入口上；同簇时再加一条起终点直连边
	void ConnectEndpoints() {
		if (start == end)return;
		int cs = ClusterOf(start);
		int ce = ClusterOf(end);
		std::vector<glm::ivec2> seg = {};
		float cost = 0.0f;
		if (cs >= 0 && cs < (int)clusterPortals.size()) {
			for (size_t i = 0; i < clusterPortals[cs].size(); ++i) {
				const glm::ivec2& p = clusterPortals[cs][i];
				if (p == start)continue;
				if (LowLevelPath(start, p, cs, seg, cost)) {
					AddEdge(start, p, cost);
					AddEdge(p, start, cost);
				}
			}
		}
		if (ce >= 0 && ce < (int)clusterPortals.size()) {
			for (size_t i = 0; i < clusterPortals[ce].size(); ++i) {
				const glm::ivec2& p = clusterPortals[ce][i];
				if (p == end)continue;
				if (LowLevelPath(p, end, ce, seg, cost)) {
					AddEdge(p, end, cost);
					AddEdge(end, p, cost);
				}
			}
		}
		if (cs >= 0 && cs == ce) {
			if (LowLevelPath(start, end, cs, seg, cost)) {
				AddEdge(start, end, cost);
				AddEdge(end, start, cost);
			}
		}
	}
	void InitQueue() {
		gCost.assign(W * H, FLT_MAX);
		visited.assign(W * H, false);
		pq = {};
		pres.algmsg[2].value = heuristic(start, end);
		if (!mapclass->InMap(start))return;
		int si = mapclass->GetRealPos(start);
		if (si < 0)return;
		gCost[si] = 0.0f;
		AStarNode<glm::ivec2> asn = { start, 0.0f, heuristic(start, end), {-1,-1} };
		pq.push(asn);
		if (counting) {
			pres.algmsg[3].value += 1.0;
			pres.algmsg[6].value += 1.0;
		}
	}
	//--------------------------------------------------------------------------
	// 高层路径细化：每两个相邻抽象节点之间补出逐格路径
	//--------------------------------------------------------------------------
	void Refine(const std::vector<glm::ivec2>& abstractPath) {
		pres.points.clear();
		pathCost = 0.0f;
		if (abstractPath.empty())return;
		AddPathPoint(abstractPath[0]);
		for (size_t i = 1; i < abstractPath.size(); ++i) {
			const glm::ivec2& a = abstractPath[i - 1];
			const glm::ivec2& b = abstractPath[i];
			int ca = ClusterOf(a);
			int cb = ClusterOf(b);
			if (ca >= 0 && ca == cb) {
				std::vector<glm::ivec2> seg = {};
				float cost = 0.0f;
				if (LowLevelPath(a, b, ca, seg, cost)) {
					for (size_t k = 1; k < seg.size(); ++k)AddPathPoint(seg[k]);
					continue;
				}
			}
			//跨簇的入口是相邻格，直接走一步
			AddPathPoint(b);
		}
		ComputePathCost();
	}
	void AddPathPoint(const glm::ivec2& p) {
		if (!pres.points.empty() && pres.points.back() == p)return;
		pres.points.push_back(p);
	}
	void ComputePathCost() {
		pathCost = 0.0f;
		for (size_t i = 1; i < pres.points.size(); ++i) {
			if (!mapclass->InMap(pres.points[i - 1]) || !mapclass->InMap(pres.points[i]))continue;
			if (!walkable(pres.points[i - 1]) || !walkable(pres.points[i]))continue;
			pathCost += movePrice(pres.points[i - 1], pres.points[i]);
		}
	}
	void Finish(bool ok) {
		if (ok && pres.points.empty() && start == end)AddPathPoint(start);
		pres.finded = true;
		pres.success = ok && !pres.points.empty();
		pres.algmsg[0].value = (double)pres.points.size();
		pres.algmsg[1].value = (double)pathCost;
		pres.algmsg[5].value = (double)pq.size();
		if (W * H > 0)pres.algmsg[7].value = (double)exploredNodes.size() / (double)(W * H) * 100.0;
		pres.algmsg[11].value = (double)lowLevelExpanded;
	}
	//--------------------------------------------------------------------------
	// 低层 A*：从 from 到 to 求逐格路径；cluster>=0 时只允许在本簇内走
	//--------------------------------------------------------------------------
	bool LowLevelPath(const glm::ivec2& from, const glm::ivec2& to, int cluster, std::vector<glm::ivec2>& outPath, float& outCost) {
		outPath.clear();
		outCost = 0.0f;
		if (mapclass == nullptr || map == nullptr)return false;
		if (!mapclass->InMap(from) || !mapclass->InMap(to))return false;
		int fi = mapclass->GetRealPos(from);
		int ti = mapclass->GetRealPos(to);
		if (fi < 0 || ti < 0)return false;
		if ((*map)[fi].hinder || (*map)[ti].hinder)return false;
		if (from == to) {
			outPath.push_back(from);
			return true;
		}
		NewLLToken();
		llG[fi] = 0.0f;
		llParent[fi] = -1;
		llSeen[fi] = llToken;
		llClosed[fi] = 0;
		std::priority_queue<AStarNode<glm::ivec2>> open = {};
		AStarNode<glm::ivec2> asn = { from, 0.0f, heuristic(from, to), {-1,-1} };
		open.push(asn);
		bool found = false;
		while (!open.empty()) {
			AStarNode<glm::ivec2> cur = open.top();
			open.pop();
			int ci = mapclass->GetRealPos(cur.pos);
			if (ci < 0)continue;
			if (llClosed[ci] == llToken)continue;
			llClosed[ci] = llToken;
			if (counting)lowLevelExpanded++;
			if (cur.pos == to) {
				found = true;
				break;
			}
			for (const glm::ivec2& n : mapclass->GetNeighbors(cur.pos)) {
				if (!mapclass->InMap(n))continue;
				int ni = mapclass->GetRealPos(n);
				if (ni < 0)continue;
				if ((*map)[ni].hinder)continue;
				if (cluster >= 0 && (ni >= (int)clusterCell.size() || clusterCell[ni] != cluster))continue;
				float nc = llG[ci] + movePrice(cur.pos, n);
				if (llSeen[ni] != llToken || nc < llG[ni]) {
					llSeen[ni] = llToken;
					llG[ni] = nc;
					llParent[ni] = ci;
					AStarNode<glm::ivec2> next = { n, nc, heuristic(n, to), {-1,-1} };
					open.push(next);
				}
			}
		}
		if (!found)return false;
		outCost = llG[ti];
		int cur = ti;
		while (cur != -1) {
			outPath.push_back({ cur % W, cur / W });
			cur = llParent[cur];
		}
		std::reverse(outPath.begin(), outPath.end());
		return true;
	}
	//低层 Dijkstra：只用于簇内入口之间的距离预计算，结果留在 llG/llClosed 里
	void LowLevelDijkstra(const glm::ivec2& from, int cluster) {
		NewLLToken();
		int fi = mapclass->GetRealPos(from);
		if (fi < 0)return;
		llG[fi] = 0.0f;
		llParent[fi] = -1;
		llSeen[fi] = llToken;
		std::priority_queue<AStarNode<glm::ivec2>> open = {};
		AStarNode<glm::ivec2> asn = { from, 0.0f, 0.0f, {-1,-1} };
		open.push(asn);
		while (!open.empty()) {
			AStarNode<glm::ivec2> cur = open.top();
			open.pop();
			int ci = mapclass->GetRealPos(cur.pos);
			if (ci < 0)continue;
			if (llClosed[ci] == llToken)continue;
			llClosed[ci] = llToken;
			if (counting)lowLevelExpanded++;
			for (const glm::ivec2& n : mapclass->GetNeighbors(cur.pos)) {
				if (!mapclass->InMap(n))continue;
				int ni = mapclass->GetRealPos(n);
				if (ni < 0)continue;
				if ((*map)[ni].hinder)continue;
				if (ni >= (int)clusterCell.size() || clusterCell[ni] != cluster)continue;
				float nc = llG[ci] + movePrice(cur.pos, n);
				if (llSeen[ni] != llToken || nc < llG[ni]) {
					llSeen[ni] = llToken;
					llG[ni] = nc;
					llParent[ni] = ci;
					AStarNode<glm::ivec2> next = { n, nc, 0.0f, {-1,-1} };
					open.push(next);
				}
			}
		}
	}
	void NewLLToken() {
		++llToken;
		if (llToken <= 0 || llToken == INT_MAX) {
			std::fill(llSeen.begin(), llSeen.end(), 0);
			std::fill(llClosed.begin(), llClosed.end(), 0);
			llToken = 1;
		}
	}
	//--------------------------------------------------------------------------
	// 小工具
	//--------------------------------------------------------------------------
	bool walkable(const glm::ivec2& p) const {
		if (mapclass == nullptr || map == nullptr)return false;
		if (!mapclass->InMap(p))return false;
		int idx = mapclass->GetRealPos(p);
		return idx >= 0 && idx < (int)map->size() && !(*map)[idx].hinder;
	}
	int ClusterOf(const glm::ivec2& p) const {
		if (mapclass == nullptr || map == nullptr)return -1;
		if (!mapclass->InMap(p))return -1;
		int idx = mapclass->GetRealPos(p);
		if (idx < 0 || idx >= (int)clusterCell.size())return -1;
		return clusterCell[idx];
	}
	float movePrice(const glm::ivec2& from, const glm::ivec2& to) {
		float p = mapclass->GetMovePrice(from, to);
		return (p > 0.0f) ? p : 1.0f;
	}

	//六边形步数：mask==3 平顶看列奇偶，mask==4 尖顶看行奇偶
	float hexSteps(const glm::ivec2& a, const glm::ivec2& b) {
		int dq = 0, dr = 0;
		if (mapMask == 4) {
			int q1 = a.x - (a.y - (a.y & 1)) / 2;
			int q2 = b.x - (b.y - (b.y & 1)) / 2;
			dq = q2 - q1;
			dr = b.y - a.y;
		}
		else {
			int q1 = a.x, q2 = b.x;
			int r1 = a.y - (a.x - (a.x & 1)) / 2;
			int r2 = b.y - (b.x - (b.x & 1)) / 2;
			dq = q2 - q1;
			dr = r2 - r1;
		}
		int s = (std::abs(dq) + std::abs(dr) + std::abs(dq + dr)) / 2;
		return (float)s;
	}

	//四边形/等轴测用八方向 octile，六边形用六边形步数；都乘全图最小代价保证可采纳
	float heuristic(const glm::ivec2& a, const glm::ivec2& b) {
		float mp = (mapclass != nullptr) ? mapclass->GetMinPrice() : 1.0f;
		if (mapMask == 3 || mapMask == 4)return hexSteps(a, b) * mp;
		float dx = std::fabs((float)(a.x - b.x));
		float dy = std::fabs((float)(a.y - b.y));
		float mn = (dx < dy) ? dx : dy;
		float md = (dx < dy) ? (dy - dx) : (dx - dy);
		return (mn * 1.41421356f + md) * mp;
	}

	void FillMapMsg() {
		pres.algmsg[12].value = (double)start.x;
		pres.algmsg[13].value = (double)start.y;
		pres.algmsg[14].value = (double)end.x;
		pres.algmsg[15].value = (double)end.y;
		pres.algmsg[16].value = (double)W;
		pres.algmsg[17].value = (double)H;
		pres.algmsg[18].value = (double)(W * H);
		pres.algmsg[19].value = 0.0;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[19].value++;
			}
		}
	}

	PathResult<glm::ivec2> GetPres()const override { return pres; }
	std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	//--------------------------------------------------------------------------
	// 绘制：和 A*/JPS 一样，格子用两个三角形拼；入口用橙色另外标出来
	//--------------------------------------------------------------------------
	void pushCell(std::vector<Vertex>& vertices, int m, const glm::ivec2& cell, glm::vec3 moddle, glm::vec4 side, glm::vec4 color, glm::ivec3 CoordinateSys) {
		if (m == 1) {
			glm::vec2 pos = { (float)cell.x,(float)cell.y };
			float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 2) {
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 1.0f) * moddle.z,       moddle.y + (pos.y - 0.5f) * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z,       moddle.y + (pos.y + 0.5f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 3 || m == 4) {
			moddle.z = moddle.z * mapclass->getScale();
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 0.5f) * moddle.z,       moddle.y + (pos.y - 0.4330127f) * moddle.z ,
							 moddle.x + (pos.x + 0.5f) * moddle.z,       moddle.y + (pos.y + 0.4330127f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
	}
	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		MAPRLOCK();
		std::vector<Vertex>vertices = {};
		int m = mapclass->mapmask;
		for (size_t i = 0; i < exploredNodes.size(); ++i)pushCell(vertices, m, exploredNodes[i], moddle, side, getDrawColor(GridTheme::Grid_closed), CoordinateSys);
		for (size_t i = 0; i < portals.size(); ++i)pushCell(vertices, m, portals[i], moddle, side, { 1.0f,0.7f,0.2f,0.5f }, CoordinateSys);
		for (size_t i = 0; i < pres.points.size(); ++i)pushCell(vertices, m, pres.points[i], moddle, side, getDrawColor(GridTheme::Grid_path), CoordinateSys);
		MAPRUNLOCK();
		return vertices;
	}

	//--------------------------------------------------------------------------
	// 清空：Clear 只清结果和搜索状态，保留统计；Reset 全部归零
	//--------------------------------------------------------------------------
	void Clear() override {
		prepared = false;
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		exploredNodes.clear();
		pq = {};
		hadj.clear();
		portals.clear();
		clusterPortals.clear();
		int n = W * H;
		if (n > 0) {
			isPortal.assign(n, false);
			clusterCell.assign(n, -1);
			gCost.assign(n, FLT_MAX);
			visited.assign(n, false);
		}
	}
	void Reset() override {
		if (mapclass != nullptr && map != nullptr) {
			MAPRLOCK();
			ResetCore();
			FillMapMsg();
			mapMask = mapclass->mapmask;
			MAPRUNLOCK();
		}
		else ResetCore();
	}
	void ResetCore() {
		prepared = false;
		lowLevelExpanded = 0;
		pathCost = 0.0f;
		llToken = 0;
		cw = 0;
		ch = 0;
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		if (pres.algmsg.empty())pres = {};
		else {
			for (int i = 0; i < (int)pres.algmsg.size(); ++i)pres.algmsg[i].value = 0.0;
		}
		exploredNodes.clear();
		portals.clear();
		clusterPortals.clear();
		hadj.clear();
		clusterCell.clear();
		isPortal.clear();
		gCost.clear();
		visited.clear();
		pq = {};
		llG.clear();
		llParent.clear();
		llSeen.clear();
		llClosed.clear();
		int n = W * H;
		if (n > 0) {
			clusterCell.assign(n, -1);
			isPortal.assign(n, false);
			gCost.assign(n, FLT_MAX);
			visited.assign(n, false);
			llG.assign(n, FLT_MAX);
			llParent.assign(n, -1);
			llSeen.assign(n, 0);
			llClosed.assign(n, 0);
		}
	}
};
//Lazy Theta*优化视线检测任意角度寻路
class LazyThetaStarSearch_Array :public ARI_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2> {
private:
	//==============================================================================
	// Lazy Theta*（惰性 Theta 星）
	//
	// Theta* 和 A* 的区别在“父节点怎么选”：
	// A* 只能从相邻格扩展，路径必然贴着格子中心走；Theta* 允许某个节点的父节点
	// 直接跳到祖父节点——只要祖父到它“能直视”（中间没有障碍），就把这一整段当成
	// 一条直线走，于是路径可以是任意角度。
	//
	// Lazy（惰性）的含义：扩展邻居时先不做视线检测（省检测），等这个节点从优先
	// 队列里被真正取出来时，才检查一次“祖父 → 自己”是否通视，通视就把父亲改成
	// 祖父、把 g 改成“祖父的 g + 这段直线的代价”。
	//
	// 本项目要同时适配四边形/等轴测/六边形网格，所以“直线”不按固定的
	// Bresenham 走，而是沿地图真实的 GetNeighbors 邻居，一步一步朝目标最近的
	// 方向走（RayWalk）；这样八方向网格得到 Bresenham 的效果，六边形网格得到
	// 沿六个方向的直线效果，路径每一段都对应真实可走的相邻格。
	//
	// 代价口径：直线段的代价 = 沿 RayWalk 逐格累加 GetMovePrice，与 A* 同量纲，
	// 因此启发用“直线距离 × 全图最小代价”，保证不高估。
	//==============================================================================
	PathResult<glm::ivec2>pres = {};
	std::vector<glm::ivec2> exploredNodes = {};

	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	int mapMask = 1;                                   // 当前地图类型（1~4），决定启发和绘制
	std::vector<float> gCost = {};
	std::vector<glm::ivec2> parentCell = {};           // 每个格子的父节点
	std::vector<bool> closed = {};
	std::priority_queue<AStarNode<glm::ivec2>> pq = {};
	bool ready = false;
	int losChecks = 0;                                 // 视线检测次数
	int shortcuts = 0;                                 // 成功把父亲改成祖父的次数
	int turns = 0;                                     // 最终路径的拐点数（父链节点数）
	float pathCost = 0.0f;
	bool counting = true;
public:
	LazyThetaStarSearch_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,2 });
		pres.algmsg.push_back({ "起点启发估值:",0.0,false });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });
		pres.algmsg.push_back({ "视线检测:",0.0,false,0 });
		pres.algmsg.push_back({ "路径拐点:",0.0,false,0 });
		pres.algmsg.push_back({ "视线捷径:",0.0,false,0 });
		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false,0 });
		pres.algmsg.push_back({ "障碍物数:",0.0,false,0 });
	}
	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		int nw = map.GetMapSize().x;
		int nh = map.GetMapSize().y;
		if (nw <= 0 || nh <= 0)return false;
		if (start.x < 0 || start.x >= nw || start.y < 0 || start.y >= nh)return false;
		if (end.x < 0 || end.x >= nw || end.y < 0 || end.y >= nh)return false;
		mapclass = nullptr;
		this->map = nullptr;
		W = nw;
		H = nh;
		ResetCore();
		MAPRLOCK();
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		mapMask = mapclass->mapmask;
		FillMapMsg();
		InitSearch();
		MAPRUNLOCK();
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr || map == nullptr)return false;
		MAPRLOCK();
		bool go = StepInternal();
		MAPRUNLOCK();
		return go;
	}

	void FindPath() override {
		if (mapclass == nullptr || map == nullptr)return;
		pres.SetTime();
		MAPRLOCK();
		bool oldcount = counting;
		counting = false;
		if (!ready)InitSearch();
		bool done = false;
		while (!pq.empty()) {
			AStarNode<glm::ivec2> curr = pq.top();
			pq.pop();
			int ci = mapclass->GetRealPos(curr.pos);
			if (ci < 0)continue;
			if (closed[ci])continue;
			if (curr.pos == end) {
				LazyCheck(curr.pos);
				BuildPath();
				Finish(true);
				done = true;
				break;
			}
			LazyCheck(curr.pos);
			closed[ci] = true;
			exploredNodes.push_back(curr.pos);
			for (const glm::ivec2& n : mapclass->GetNeighbors(curr.pos)) {
				if (!mapclass->InMap(n))continue;
				int ni = mapclass->GetRealPos(n);
				if (ni < 0 || (*map)[ni].hinder)continue;
				if (closed[ni])continue;
				float ng = gCost[ci] + movePrice(curr.pos, n);
				if (ng < gCost[ni]) {
					gCost[ni] = ng;
					parentCell[ni] = curr.pos;
					AStarNode<glm::ivec2> next = { n, ng, heuristic(n, end), {-1,-1} };
					pq.push(next);
				}
			}
		}
		if (!done)Finish(false);
		counting = oldcount;
		MAPRUNLOCK();
		pres.GetTime(pres.algmsg[8].value);
	}

	//--------------------------------------------------------------------------
	// 一步：弹堆 -> 惰性视线检查 -> 标记关闭 -> 扩展邻居
	//--------------------------------------------------------------------------
	bool StepInternal() {
		if (!ready)InitSearch();
		if (pq.empty()) {
			Finish(false);
			return false;
		}
		AStarNode<glm::ivec2> curr = pq.top();
		pq.pop();
		pres.algmsg[4].value++;
		pres.algmsg[6].value++;
		int ci = mapclass->GetRealPos(curr.pos);
		if (ci < 0)return true;
		if (closed[ci])return true;
		if (curr.pos == end) {
			LazyCheck(curr.pos);
			BuildPath();
			Finish(true);
			return false;
		}
		LazyCheck(curr.pos);
		closed[ci] = true;
		exploredNodes.push_back(curr.pos);
		for (const glm::ivec2& n : mapclass->GetNeighbors(curr.pos)) {
			if (!mapclass->InMap(n))continue;
			int ni = mapclass->GetRealPos(n);
			if (ni < 0 || (*map)[ni].hinder)continue;
			if (closed[ni])continue;
			float ng = gCost[ci] + movePrice(curr.pos, n);
			if (ng < gCost[ni]) {
				gCost[ni] = ng;
				parentCell[ni] = curr.pos;
				AStarNode<glm::ivec2> next = { n, ng, heuristic(n, end), {-1,-1} };
				pq.push(next);
				pres.algmsg[3].value++;
				pres.algmsg[6].value++;
			}
		}
		pres.algmsg[5].value = (double)pq.size();
		if (W * H > 0)pres.algmsg[7].value = (double)exploredNodes.size() / (double)(W * H) * 100.0;
		pres.algmsg[9].value = (double)losChecks;
		pres.algmsg[11].value = (double)shortcuts;
		return true;
	}
	//--------------------------------------------------------------------------
	// 惰性视线检查：父亲 p 的父节点 pp 如果能直视 s，就让 pp 直接当 s 的父亲
	//--------------------------------------------------------------------------
	void LazyCheck(const glm::ivec2& s) {
		if (s == start)return;
		int si = mapclass->GetRealPos(s);
		if (si < 0)return;
		glm::ivec2 p = parentCell[si];
		if (p == s)return;
		int pi = mapclass->GetRealPos(p);
		if (pi < 0)return;
		glm::ivec2 pp = parentCell[pi];
		if (pp == p)return;
		std::vector<glm::ivec2> ray = {};
		if (counting)losChecks++;
		if (!RayWalk(pp, s, ray, true))return;
		float ng = gCost[pi] + SegmentCost(ray);
		if (ng + 1e-4f < gCost[si]) {
			gCost[si] = ng;
			parentCell[si] = pp;
			if (counting)shortcuts++;
		}
	}
	//--------------------------------------------------------------------------
	// 沿地图真实邻居朝目标方向走直线，得到一段“直视”的格子序列
	// needWalkable=true 时顺带检查这段路上没有障碍（视线检测）
	//--------------------------------------------------------------------------
	bool RayWalk(const glm::ivec2& from, const glm::ivec2& to, std::vector<glm::ivec2>& cells, bool needWalkable) {
		cells.clear();
		cells.push_back(from);
		if (from == to)return true;
		if (mapclass == nullptr || map == nullptr)return false;
		glm::ivec2 cur = from;
		int guard = 0;
		int limit = (W + H) * 4 + 16;
		while (cur != to) {
			if (++guard > limit)return false;
			float dcur = gridDist(cur, to);
			glm::ivec2 best = {};
			float bestd = FLT_MAX;
			bool got = false;
			for (const glm::ivec2& n : mapclass->GetNeighbors(cur)) {
				if (!mapclass->InMap(n))continue;
				if (needWalkable) {
					int ni = mapclass->GetRealPos(n);
					if (ni < 0 || (*map)[ni].hinder)continue;
				}
				float dn = gridDist(n, to);
				if (dn >= dcur - 1e-5f)continue;//必须更靠近目标，避免原地打转
				if (dn < bestd) {
					bestd = dn;
					best = n;
					got = true;
				}
			}
			if (!got)return false;
			cells.push_back(best);
			cur = best;
		}
		return true;
	}
	float SegmentCost(const std::vector<glm::ivec2>& cells) {
		float cost = 0.0f;
		for (size_t i = 1; i < cells.size(); ++i)cost += movePrice(cells[i - 1], cells[i]);
		return cost;
	}
	//--------------------------------------------------------------------------
	// 顺着父链回溯，再把每条“祖父/父亲 -> 自己”的直线段展开成逐格路径
	//--------------------------------------------------------------------------
	void BuildPath() {
		pres.points.clear();
		if (!mapclass->InMap(start) || !mapclass->InMap(end))return;
		std::vector<glm::ivec2> chain = {};
		glm::ivec2 c = end;
		int guard = 0;
		chain.push_back(c);
		while (c != start) {
			if (++guard > W * H + 4)break;
			int ci = mapclass->GetRealPos(c);
			if (ci < 0)break;
			glm::ivec2 p = parentCell[ci];
			if (p == c)break;
			chain.push_back(p);
			c = p;
		}
		if (c != start)return;
		std::reverse(chain.begin(), chain.end());
		AddPathPoint(chain[0]);
		for (size_t i = 1; i < chain.size(); ++i) {
			std::vector<glm::ivec2> seg = {};
			if (RayWalk(chain[i - 1], chain[i], seg, false)) {
				for (size_t k = 1; k < seg.size(); ++k)AddPathPoint(seg[k]);
			}
			else AddPathPoint(chain[i]);
		}
		turns = (int)chain.size();
		ComputePathCost();
	}
	void AddPathPoint(const glm::ivec2& p) {
		if (!pres.points.empty() && pres.points.back() == p)return;
		pres.points.push_back(p);
	}
	void ComputePathCost() {
		pathCost = 0.0f;
		for (size_t i = 1; i < pres.points.size(); ++i) {
			if (!mapclass->InMap(pres.points[i - 1]) || !mapclass->InMap(pres.points[i]))continue;
			if (!walkable(pres.points[i - 1]) || !walkable(pres.points[i]))continue;
			pathCost += movePrice(pres.points[i - 1], pres.points[i]);
		}
	}
	void Finish(bool ok) {
		if (ok && pres.points.empty() && start == end)AddPathPoint(start);
		pres.finded = true;
		pres.success = ok && !pres.points.empty();
		pres.algmsg[0].value = (double)pres.points.size();
		pres.algmsg[1].value = (double)pathCost;
		pres.algmsg[5].value = (double)pq.size();
		if (W * H > 0)pres.algmsg[7].value = (double)exploredNodes.size() / (double)(W * H) * 100.0;
		pres.algmsg[9].value = (double)losChecks;
		pres.algmsg[10].value = (double)turns;
		pres.algmsg[11].value = (double)shortcuts;
	}
	void InitSearch() {
		int n = W * H;
		if (n <= 0)return;
		gCost.assign(n, FLT_MAX);
		parentCell.assign(n, { -1,-1 });
		closed.assign(n, false);
		pq = {};
		pres.algmsg[2].value = heuristic(start, end);
		if (!mapclass->InMap(start))return;
		int si = mapclass->GetRealPos(start);
		if (si < 0)return;
		gCost[si] = 0.0f;
		parentCell[si] = start;
		AStarNode<glm::ivec2> asn = { start, 0.0f, heuristic(start, end), {-1,-1} };
		pq.push(asn);
		if (counting) {
			pres.algmsg[3].value += 1.0;
			pres.algmsg[6].value += 1.0;
		}
		ready = true;
	}
	//--------------------------------------------------------------------------
	// 小工具
	//--------------------------------------------------------------------------
	bool walkable(const glm::ivec2& p) const {
		if (mapclass == nullptr || map == nullptr)return false;
		if (!mapclass->InMap(p))return false;
		int idx = mapclass->GetRealPos(p);
		return idx >= 0 && idx < (int)map->size() && !(*map)[idx].hinder;
	}
	float movePrice(const glm::ivec2& from, const glm::ivec2& to) {
		float p = mapclass->GetMovePrice(from, to);
		return (p > 0.0f) ? p : 1.0f;
	}

	//六边形网格里两格之间的最少步数
	//mask==3 是平顶奇列偏移（看列的奇偶），mask==4 是尖顶奇行偏移（看行的奇偶）
	float hexSteps(const glm::ivec2& a, const glm::ivec2& b) {
		int dq = 0, dr = 0;
		if (mapMask == 4) {
			int q1 = a.x - (a.y - (a.y & 1)) / 2;
			int q2 = b.x - (b.y - (b.y & 1)) / 2;
			dq = q2 - q1;
			dr = b.y - a.y;
		}
		else {
			int q1 = a.x, q2 = b.x;
			int r1 = a.y - (a.x - (a.x & 1)) / 2;
			int r2 = b.y - (b.x - (b.x & 1)) / 2;
			dq = q2 - q1;
			dr = r2 - r1;
		}
		int s = (std::abs(dq) + std::abs(dr) + std::abs(dq + dr)) / 2;
		return (float)s;
	}

	//格坐标下的“直线距离”：四边形/等轴测用欧氏距离，六边形用六边形步数
	float gridDist(const glm::ivec2& a, const glm::ivec2& b) {
		if (mapMask == 3 || mapMask == 4)return hexSteps(a, b);
		float dx = std::fabs((float)(a.x - b.x));
		float dy = std::fabs((float)(a.y - b.y));
		return std::sqrt(dx * dx + dy * dy);
	}
	float heuristic(const glm::ivec2& a, const glm::ivec2& b) {
		float mp = (mapclass != nullptr) ? mapclass->GetMinPrice() : 1.0f;
		return gridDist(a, b) * mp;
	}
	void FillMapMsg() {
		pres.algmsg[12].value = (double)start.x;
		pres.algmsg[13].value = (double)start.y;
		pres.algmsg[14].value = (double)end.x;
		pres.algmsg[15].value = (double)end.y;
		pres.algmsg[16].value = (double)W;
		pres.algmsg[17].value = (double)H;
		pres.algmsg[18].value = (double)(W * H);
		pres.algmsg[19].value = 0.0;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[19].value++;
			}
		}
	}

	PathResult<glm::ivec2> GetPres()const override { return pres; }
	std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	void pushCell(std::vector<Vertex>& vertices, int m, const glm::ivec2& cell, glm::vec3 moddle, glm::vec4 side, glm::vec4 color, glm::ivec3 CoordinateSys) {
		if (m == 1) {
			glm::vec2 pos = { (float)cell.x,(float)cell.y };
			float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 2) {
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 1.0f) * moddle.z,       moddle.y + (pos.y - 0.5f) * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z,       moddle.y + (pos.y + 0.5f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 3 || m == 4) {
			moddle.z = moddle.z * mapclass->getScale();
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 0.5f) * moddle.z,       moddle.y + (pos.y - 0.4330127f) * moddle.z ,
							 moddle.x + (pos.x + 0.5f) * moddle.z,       moddle.y + (pos.y + 0.4330127f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
	}
	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		MAPRLOCK();
		std::vector<Vertex>vertices = {};
		int m = mapclass->mapmask;
		for (size_t i = 0; i < exploredNodes.size(); ++i)pushCell(vertices, m, exploredNodes[i], moddle, side, getDrawColor(GridTheme::Grid_closed), CoordinateSys);
		for (size_t i = 0; i < pres.points.size(); ++i)pushCell(vertices, m, pres.points[i], moddle, side, getDrawColor(GridTheme::Grid_path), CoordinateSys);
		MAPRUNLOCK();
		return vertices;
	}
	//--------------------------------------------------------------------------
	// 清空
	//--------------------------------------------------------------------------
	void Clear() override {
		ready = false;
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		exploredNodes.clear();
		pq = {};
		gCost.clear();
		parentCell.clear();
		closed.clear();
	}
	void Reset() override {
		if (mapclass != nullptr && map != nullptr) {
			MAPRLOCK();
			ResetCore();
			FillMapMsg();
			mapMask = mapclass->mapmask;
			InitSearch();
			MAPRUNLOCK();
		}
		else ResetCore();
	}
	void ResetCore() {
		ready = false;
		losChecks = 0;
		shortcuts = 0;
		turns = 0;
		pathCost = 0.0f;
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		if (pres.algmsg.empty())pres = {};
		else {
			for (int i = 0; i < (int)pres.algmsg.size(); ++i)pres.algmsg[i].value = 0.0;
		}
		exploredNodes.clear();
		gCost.clear();
		parentCell.clear();
		closed.clear();
		pq = {};
	}
};
//D* Lite增量寻路
class DStarLiteSearch_Array :public ARI_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2> {
private:
	//==============================================================================
	// D* Lite（增量式寻路）
	//
	// 和 A* 最大的不同：D* Lite 是“从终点往起点”搜的，而且会保留上一次搜索的
	// g / rhs 值。当地图被改动时，只把改过的格子标脏、把变化沿着边往回传播，
	// 不用整张图重算——这就是“增量”的含义，也是动态地图里反复寻路比每次重跑
	// A* 快的原因。
	//
	// 记号：
	//   g(s)   ：目前已知的 s 到终点的代价
	//   rhs(s) ：一步前瞻值 = min over 邻居 s' of (c(s,s') + g(s'))
	//   一致   ：g(s) == rhs(s)；不一致的格子才需要进优先队列
	//   键     ：k1 = min(g,rhs) + h(s,start) + k_m，k2 = min(g,rhs)
	//            k_m 用于起点移动时修正所有键；本项目起点一变就整体重初始化，
	//            所以 k_m 恒为 0，保留它是为了以后扩展“起点沿路径移动”的版本
	//
	// 与 UI 的配合：
	//   MapUser::EditMap 每次编辑完都会重新调用 SetAri。本类在“同一张地图 + 同一
	//   组起终点”时不清 g/rhs，也不清 exploredNodes / pres.points / changedCells，
	//   只做变化检测 + UpdateVertex，实现真正的增量重规划；地图实例、起点或终点
	//   变了才整体重初始化。
	//==============================================================================
	PathResult<glm::ivec2>pres = {};
	std::vector<glm::ivec2> exploredNodes = {};
	std::vector<glm::ivec2> changedCells = {};         // 本次增量更新动过的格子（绘制用）
	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	int mapMask = 1;
	const float inf = FLT_MAX * 0.5f;
	struct DLNode {
		float k1 = 0.0f;
		float k2 = 0.0f;
		glm::ivec2 pos = {};
		//优先队列默认是大顶堆，这里把比较反过来，让键小的先出
		bool operator<(const DLNode& o) const {
			if (k1 != o.k1)return k1 > o.k1;
			return k2 > o.k2;
		}
	};
	std::vector<float> gCost = {};
	std::vector<float> rhsCost = {};
	float km = 0.0f;
	std::priority_queue<DLNode> dq = {};
	bool initialized = false;
	bool counting = true;
	//地图快照：用来在 SetAri 时检测哪些格子被改过
	std::vector<unsigned char> snapHinder = {};
	std::vector<float> snapPrice = {};
	//去重标记：同一个格子只记一次，避免 exploredNodes / changedCells 重复 push
	std::vector<unsigned char> exploredMark = {};
	std::vector<unsigned char> changedMark = {};
	//统计
	int replanCount = 0;                               // 触发过多少次增量重规划
	int updateCount = 0;                               // UpdateVertex 调用次数
	int changedCount = 0;                              // 累计变化格子数
	float pathCost = 0.0f;
public:
	//编辑地图后要不要立刻把增量重规划算完并刷新路径。
	//true  ：编辑完马上看到新的探索格/路径（默认，适合“改一下地图看效果”）；
	//false ：只标脏，等“运行/单步运行”让 Step() 一步步推进（适合看增量过程）。
	bool autoReplan = true;
	//UI 在 Step 结束后会调用 clear()+FindPath()。true 表示 clear() 不清核心状态和
	//探索结果，FindPath 只把路径重新取出来（不会再整图重算，耗时接近 0）；
	//想要“跑完清空、FindPath 完整重算统计耗时”的旧行为，把它设为 false。
	bool keepStateOnClear = true;
	DStarLiteSearch_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,2 });
		pres.algmsg.push_back({ "起点启发估值:",0.0,false });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });
		pres.algmsg.push_back({ "重规划次数:",0.0,false,0 });
		pres.algmsg.push_back({ "更新节点数:",0.0,false,0 });
		pres.algmsg.push_back({ "变更格子数:",0.0,false,0 });
		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false,0 });
		pres.algmsg.push_back({ "障碍物数:",0.0,false,0 });
	}
	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		int nw = map.GetMapSize().x;
		int nh = map.GetMapSize().y;
		if (nw <= 0 || nh <= 0)return false;
		if (start.x < 0 || start.x >= nw || start.y < 0 || start.y >= nh)return false;
		if (end.x < 0 || end.x >= nw || end.y < 0 || end.y >= nh)return false;
		//判断是不是“同一张地图 + 同一组起终点”：是的话走增量，否则整体重来
		bool sameMap = initialized && mapclass == &map && this->map == map.GetMapcptr() && W == nw && H == nh;
		bool sameEnds = sameMap && this->start == start && this->end == end;
		if (!sameMap) {
			mapclass = nullptr;
			this->map = nullptr;
			W = nw;
			H = nh;
			ResetCore();
			MAPRLOCK();
			mapclass = &map;
			this->map = map.GetMapcptr();
			this->start = start;
			this->end = end;
			mapMask = mapclass->mapmask;
			FillMapMsg();
			Initialize();
			MAPRUNLOCK();
			return true;
		}
		MAPRLOCK();
		mapclass = &map;
		this->map = map.GetMapcptr();
		if (!sameEnds) {
			//换了起点/终点：算一次全新的搜索，结果和增量统计都归零
			this->start = start;
			this->end = end;
			replanCount = 0;
			updateCount = 0;
			changedCount = 0;
			ClearResult();
			Initialize();
		}
		else {
			//真正的增量：只把改过的格子标脏，再把变化传播给邻居。
			//注意这里不能调用 ClearResult()：它会把正在显示的 exploredNodes、旧路径和
			//changedCells 一起清空，而编辑一次鼠标通常会连续触发多次 SetAri，后一次
			//“没有新变化”的调用就会让界面停在空白状态。
			//另外，DetectChanges 只更新 rhs/队列，并不推进搜索；如果上一轮搜索已经
			//算完（wasConsistent），这里顺手把增量重规划跑完并重建路径，否则界面会
			//出现“统计在变、探索格和路径不动”的现象。
			bool wasConsistent = !NeedCompute();
			this->start = start;
			this->end = end;
			bool changed = DetectChanges();
			if (changed && wasConsistent && autoReplan) {
				pres.algmsg[2].value = heuristic(start, end);
				int guard = 0;
				int limit = W * H * 8 + 64;
				while (NeedCompute() && !dq.empty() && ++guard <= limit)ExpandOne();
				BuildPath();
				if (!pres.success) {
					//增量结果如果不可达，可能是真的没路，也可能是增量链条在终点附近
					//被改地形打断；完整重算一次兜底，避免出现“路径只剩起点附近几格”
					Initialize();
					guard = 0;
					while (NeedCompute() && !dq.empty() && ++guard <= limit)ExpandOne();
					BuildPath();
				}
				Finish();
				pres.algmsg[5].value = (double)dq.size();
			}
		}
		FillMapMsg();
		pres.algmsg[9].value = (double)replanCount;
		pres.algmsg[10].value = (double)updateCount;
		pres.algmsg[11].value = (double)changedCount;
		MAPRUNLOCK();
		return true;
	}
	bool Step()override {
		if (mapclass == nullptr || map == nullptr)return false;
		MAPRLOCK();
		bool go = StepInternal();
		MAPRUNLOCK();
		return go;
	}
	void FindPath() override {
		if (mapclass == nullptr || map == nullptr)return;
		pres.SetTime();
		MAPRLOCK();
		bool oldcount = counting;
		counting = false;
		if (!initialized)Initialize();
		FillMapMsg();
		int guard = 0;
		int limit = W * H * 8 + 64;
		while (NeedCompute() && !dq.empty() && ++guard <= limit)ExpandOne();
		BuildPath();
		Finish();
		pres.algmsg[5].value = (double)dq.size();
		counting = oldcount;
		MAPRUNLOCK();
		pres.GetTime(pres.algmsg[8].value);
	}
	//--------------------------------------------------------------------------
	// 一步：算一步 ComputeShortestPath，算完就回溯路径
	//--------------------------------------------------------------------------
	bool StepInternal() {
		if (!initialized)Initialize();
		pres.algmsg[2].value = heuristic(start, end);
		if (!NeedCompute()) {
			BuildPath();
			Finish();
			return false;
		}
		if (dq.empty()) {
			BuildPath();
			Finish();
			return false;
		}
		ExpandOne();
		pres.algmsg[5].value = (double)dq.size();
		if (!NeedCompute()) {
			BuildPath();
			Finish();
			return false;
		}
		return true;
	}
	//--------------------------------------------------------------------------
	// 键与优先队列
	//--------------------------------------------------------------------------
	std::pair<float, float> CalcKey(const glm::ivec2& p) {
		int i = mapclass->GetRealPos(p);
		float m = inf;
		if (i >= 0 && i < (int)gCost.size()) {
			float gv = gCost[i];
			float rv = rhsCost[i];
			m = (gv < rv) ? gv : rv;
			if (m >= inf)m = inf;
		}
		float h = heuristic(p, start);
		return { m + h + km, m };
	}
	//键是浮点数求和，长路径上会有一点点累计误差：这里用相对容差把“几乎相等”的
	//第一个键当成相等，再比较第二个键（否则一条笔直路径上会出现 key1 差 0.0002
	//就误判成“不需要继续算”的情况）
	static bool KeyNear(float a, float b) {
		float tol = 1e-4f * (1.0f + std::fabs(b));
		return std::fabs(a - b) <= tol;
	}
	bool KeyLess(const DLNode& a, const std::pair<float, float>& b) {
		float tol1 = 1e-4f * (1.0f + std::fabs(b.first));
		if (a.k1 < b.first - tol1)return true;
		if (a.k1 <= b.first + tol1) {
			float tol2 = 1e-4f * (1.0f + std::fabs(b.second));
			if (a.k2 < b.second - tol2)return true;
		}
		return false;
	}
	bool KeyEqual(const DLNode& a, const std::pair<float, float>& b) {
		return KeyNear(a.k1, b.first) && KeyNear(a.k2, b.second);
	}
	void Insert(const glm::ivec2& p) {
		DLNode node = {};
		std::pair<float, float> k = CalcKey(p);
		node.k1 = k.first;
		node.k2 = k.second;
		node.pos = p;
		dq.push(node);
		if (counting) {
			pres.algmsg[3].value++;
			pres.algmsg[6].value++;
		}
	}
	//exploredNodes 去重：D* Lite 用惰性删除，同一个格子可能先以旧键出队一次、
	//被改状态后再出队一次（g<rhs 时置 inf、之后 g>rhs 时又恢复），如果每次
	//ExpandOne 都 push，绘制和搜索覆盖率都会重复计数
	void PushExplored(const glm::ivec2& p) {
		int i = mapclass->GetRealPos(p);
		if (i < 0)return;
		if ((int)exploredMark.size() != W * H)exploredMark.assign((size_t)W * H, 0);
		if (exploredMark[i])return;
		exploredMark[i] = 1;
		exploredNodes.push_back(p);
	}
	//changedCells 去重：一次编辑会连续触发多个鼠标事件，同一格只记一次
	//返回 true 表示这一格是第一次记录（用来统计“本次新增变化格子数”）
	bool PushChanged(const glm::ivec2& p) {
		int i = mapclass->GetRealPos(p);
		if (i < 0)return false;
		if ((int)changedMark.size() != W * H)changedMark.assign((size_t)W * H, 0);
		if (changedMark[i])return false;
		changedMark[i] = 1;
		changedCells.push_back(p);
		return true;
	}
	//返回 true 表示最短路径还没算完
	bool NeedCompute() {
		int si = mapclass->GetRealPos(start);
		if (si < 0)return false;
		//起点不一致：必须继续算
		if (std::fabs(rhsCost[si] - gCost[si]) > 1e-4f)return true;
		//把已经失效的旧键弹掉（惰性删除），否则会误判终止条件
		while (!dq.empty()) {
			DLNode t = dq.top();
			std::pair<float, float> k = CalcKey(t.pos);
			if (KeyEqual(t, k))break;
			dq.pop();
			//旧键过期不代表这个格子已经一致：如果它仍然 g != rhs，就按新键重新排队，
			//不能直接丢掉，否则在终点附近改地形时可能把还没处理完的前沿节点清掉，
			//增量链条断掉后起点会变成不可达（路径只剩起点附近一两格）
			int ti = mapclass->GetRealPos(t.pos);
			if (ti >= 0 && std::fabs(gCost[ti] - rhsCost[ti]) > 1e-6f)Insert(t.pos);
		}
		if (dq.empty())return false;
		DLNode t = dq.top();
		return KeyLess(t, CalcKey(start));
	}
	void ExpandOne() {
		DLNode cur = dq.top();
		dq.pop();
		if (counting) {
			pres.algmsg[4].value++;
			pres.algmsg[6].value++;
		}
		int ui = mapclass->GetRealPos(cur.pos);
		if (ui < 0)return;
		std::pair<float, float> knew = CalcKey(cur.pos);
		if (KeyLess(cur, knew)) {//旧键比当前键小，说明状态变过，按新键重新排队
			Insert(cur.pos);
			return;
		}
		//惰性删除：队列里可能残留同一个格子的旧条目，它此时已经一致了，直接跳过，
		//否则会反复出队、反复入队造成死循环
		if (std::fabs(gCost[ui] - rhsCost[ui]) <= 1e-6f)return;
		if (gCost[ui] > rhsCost[ui]) {
			gCost[ui] = rhsCost[ui];
			for (const glm::ivec2& n : mapclass->GetNeighbors(cur.pos))UpdateVertex(n);
		}
		else {
			gCost[ui] = inf;
			UpdateVertex(cur.pos);
			for (const glm::ivec2& n : mapclass->GetNeighbors(cur.pos))UpdateVertex(n);
		}
		PushExplored(cur.pos);
		pres.algmsg[5].value = (double)dq.size();
		if (W * H > 0)pres.algmsg[7].value = (double)exploredNodes.size() / (double)(W * H) * 100.0;
		pres.algmsg[9].value = (double)replanCount;
		pres.algmsg[10].value = (double)updateCount;
		pres.algmsg[11].value = (double)changedCount;
	}
	void UpdateVertex(const glm::ivec2& p) {
		int pi = mapclass->GetRealPos(p);
		if (pi < 0)return;
		if (counting)updateCount++;
		if (p != end) {
			bool walk = !(*map)[pi].hinder;
			if (!walk)rhsCost[pi] = inf;
			else {
				float best = inf;
				for (const glm::ivec2& n : mapclass->GetNeighbors(p)) {
					int ni = mapclass->GetRealPos(n);
					if (ni < 0 || (*map)[ni].hinder)continue;
					float gv = gCost[ni];
					if (gv >= inf)continue;
					float c = movePrice(p, n) + gv;
					if (c < best)best = c;
				}
				rhsCost[pi] = best;
			}
		}
		else rhsCost[pi] = 0.0f;
		if (gCost[pi] != rhsCost[pi])Insert(p);
	}
	//--------------------------------------------------------------------------
	// 初始化：rhs(终点)=0，把终点压进队列，从终点往起点算
	//--------------------------------------------------------------------------
	void Initialize() {
		int n = W * H;
		if (n <= 0)return;
		gCost.assign(n, inf);
		rhsCost.assign(n, inf);
		//标记数组只保证长度，不清零：增量编辑时 exploredNodes 是保留的
		if ((int)exploredMark.size() != n)exploredMark.assign((size_t)n, 0);
		if ((int)changedMark.size() != n)changedMark.assign((size_t)n, 0);
		dq = {};
		km = 0.0f;
		initialized = true;
		pres.algmsg[2].value = heuristic(start, end);
		int ei = mapclass->GetRealPos(end);
		if (ei < 0)return;
		if (!(*map)[ei].hinder) {
			rhsCost[ei] = 0.0f;
			Insert(end);
		}
		Snapshot();
	}
	void Snapshot() {
		int n = W * H;
		snapHinder.resize(n);
		snapPrice.resize(n);
		for (int i = 0; i < n; ++i) {
			snapHinder[i] = (*map)[i].hinder ? 1 : 0;
			snapPrice[i] = (*map)[i].fprice;
		}
	}
	//--------------------------------------------------------------------------
	// 增量核心：检测地图变化 -> 标脏 -> 只更新受影响的边
	//--------------------------------------------------------------------------
	bool DetectChanges() {
		int n = W * H;
		if ((int)snapHinder.size() != n)Snapshot();
		if ((int)changedMark.size() != n)changedMark.assign((size_t)n, 0);
		int batchChanged = 0;      // 本次调用真正改了多少格（同一格被改第二次也算）
		int newMarked = 0;         // 新加进 changedCells 的格子数（只用于绘制去重）
		for (int i = 0; i < n; ++i) {
			bool hinder = (*map)[i].hinder;
			float price = (*map)[i].fprice;
			if (snapHinder[i] == (hinder ? 1 : 0) && IsSameFloat(snapPrice[i], price))continue;
			snapHinder[i] = hinder ? 1 : 0;
			snapPrice[i] = price;
			batchChanged++;
			glm::ivec2 cell = { i % W,i / W };
			//changedCells 用累加 + 去重：编辑一次会连续触发多个鼠标事件，
			//不能每来一次就把前面的标记清掉；但“是否要重规划”要看 batchChanged，
			//不能看新标记数，否则同一片格子先画上再擦掉时会被当成“没变化”
			if (PushChanged(cell))newMarked++;
			std::vector<glm::ivec2> nbs = mapclass->GetNeighbors(cell);
			InvalidateCell(cell);
			//边的代价变了，相邻格子的 rhs 也要一起更新
			for (const glm::ivec2& nb : nbs)UpdateVertex(nb);
		}
		if (batchChanged > 0) {
			replanCount++;
			changedCount += batchChanged;
		}
		return batchChanged > 0;
	}
	void InvalidateCell(const glm::ivec2& p) {
		int pi = mapclass->GetRealPos(p);
		if (pi < 0)return;
		gCost[pi] = inf;
		rhsCost[pi] = inf;
		UpdateVertex(p);
	}
	//--------------------------------------------------------------------------
	// 从起点开始，每一步选 c(s,s') + g(s') 最小的邻居，一直走到终点
	//--------------------------------------------------------------------------
	void BuildPath() {
		pres.points.clear();
		pres.success = false;
		pathCost = 0.0f;
		if (!mapclass->InMap(start) || !mapclass->InMap(end))return;
		int si = mapclass->GetRealPos(start);
		int ei = mapclass->GetRealPos(end);
		if (si < 0 || ei < 0)return;
		AddPathPoint(start);
		if (si == ei) {
			pres.success = true;
			return;
		}
		if (gCost[si] >= inf) {
			//不可达：路径留空，不要留“起点+半截”
			pres.points.clear();
			return;
		}
		glm::ivec2 c = start;
		int guard = 0;
		while (c != end) {
			if (++guard > W * H + 4)break;
			float best = inf;
			glm::ivec2 next = {};
			bool got = false;
			for (const glm::ivec2& n : mapclass->GetNeighbors(c)) {
				int ni = mapclass->GetRealPos(n);
				if (ni < 0)continue;
				if ((*map)[ni].hinder)continue;
				float gv = gCost[ni];
				if (gv >= inf)continue;
				float v = movePrice(c, n) + gv;
				if (v < best) {
					best = v;
					next = n;
					got = true;
				}
			}
			if (!got)break;
			c = next;
			AddPathPoint(c);
		}
		pres.success = (c == end);
		if (!pres.success) {
			//走到一半卡住（搜索没算完）也不要显示半截路径
			pres.points.clear();
			return;
		}
		ComputePathCost();
	}
	void AddPathPoint(const glm::ivec2& p) {
		if (!pres.points.empty() && pres.points.back() == p)return;
		pres.points.push_back(p);
	}
	void ComputePathCost() {
		pathCost = 0.0f;
		for (size_t i = 1; i < pres.points.size(); ++i) {
			if (!mapclass->InMap(pres.points[i - 1]) || !mapclass->InMap(pres.points[i]))continue;
			if (!walkable(pres.points[i - 1]) || !walkable(pres.points[i]))continue;
			pathCost += movePrice(pres.points[i - 1], pres.points[i]);
		}
	}
	void Finish() {
		pres.finded = true;
		pres.algmsg[0].value = (double)pres.points.size();
		pres.algmsg[1].value = (double)pathCost;
		pres.algmsg[5].value = (double)dq.size();
		if (W * H > 0)pres.algmsg[7].value = (double)exploredNodes.size() / (double)(W * H) * 100.0;
		pres.algmsg[9].value = (double)replanCount;
		pres.algmsg[10].value = (double)updateCount;
		pres.algmsg[11].value = (double)changedCount;
	}
	//--------------------------------------------------------------------------
	// 小工具
	//--------------------------------------------------------------------------
	bool walkable(const glm::ivec2& p) const {
		if (mapclass == nullptr || map == nullptr)return false;
		if (!mapclass->InMap(p))return false;
		int idx = mapclass->GetRealPos(p);
		return idx >= 0 && idx < (int)map->size() && !(*map)[idx].hinder;
	}
	float movePrice(const glm::ivec2& from, const glm::ivec2& to) {
		float p = mapclass->GetMovePrice(from, to);
		return (p > 0.0f) ? p : 1.0f;
	}
	//六边形步数：mask==3 平顶看列奇偶，mask==4 尖顶看行奇偶
	float hexSteps(const glm::ivec2& a, const glm::ivec2& b) {
		int dq = 0, dr = 0;
		if (mapMask == 4) {
			int q1 = a.x - (a.y - (a.y & 1)) / 2;
			int q2 = b.x - (b.y - (b.y & 1)) / 2;
			dq = q2 - q1;
			dr = b.y - a.y;
		}
		else {
			int q1 = a.x, q2 = b.x;
			int r1 = a.y - (a.x - (a.x & 1)) / 2;
			int r2 = b.y - (b.x - (b.x & 1)) / 2;
			dq = q2 - q1;
			dr = r2 - r1;
		}
		int s = (std::abs(dq) + std::abs(dr) + std::abs(dq + dr)) / 2;
		return (float)s;
	}
	float heuristic(const glm::ivec2& a, const glm::ivec2& b) {
		float mp = (mapclass != nullptr) ? mapclass->GetMinPrice() : 1.0f;
		if (mapMask == 3 || mapMask == 4)return hexSteps(a, b) * mp;
		float dx = std::fabs((float)(a.x - b.x));
		float dy = std::fabs((float)(a.y - b.y));
		float mn = (dx < dy) ? dx : dy;
		float md = (dx < dy) ? (dy - dx) : (dx - dy);
		return (mn * 1.41421356f + md) * mp;
	}
	void FillMapMsg() {
		pres.algmsg[12].value = (double)start.x;
		pres.algmsg[13].value = (double)start.y;
		pres.algmsg[14].value = (double)end.x;
		pres.algmsg[15].value = (double)end.y;
		pres.algmsg[16].value = (double)W;
		pres.algmsg[17].value = (double)H;
		pres.algmsg[18].value = (double)(W * H);
		pres.algmsg[19].value = 0.0;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[19].value++;
			}
		}
	}
	PathResult<glm::ivec2> GetPres()const override { return pres; }
	std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }
	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }
	void pushCell(std::vector<Vertex>& vertices, int m, const glm::ivec2& cell, glm::vec3 moddle, glm::vec4 side, glm::vec4 color, glm::ivec3 CoordinateSys) {
		if (m == 1) {
			glm::vec2 pos = { (float)cell.x,(float)cell.y };
			float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 2) {
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 1.0f) * moddle.z,       moddle.y + (pos.y - 0.5f) * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z,       moddle.y + (pos.y + 0.5f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 3 || m == 4) {
			moddle.z = moddle.z * mapclass->getScale();
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 0.5f) * moddle.z,       moddle.y + (pos.y - 0.4330127f) * moddle.z ,
							 moddle.x + (pos.x + 0.5f) * moddle.z,       moddle.y + (pos.y + 0.4330127f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
	}
	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		MAPRLOCK();
		std::vector<Vertex>vertices = {};
		int m = mapclass->mapmask;
		for (size_t i = 0; i < exploredNodes.size(); ++i)pushCell(vertices, m, exploredNodes[i], moddle, side, getDrawColor(GridTheme::Grid_closed), CoordinateSys);
		for (size_t i = 0; i < changedCells.size(); ++i)pushCell(vertices, m, changedCells[i], moddle, side, { 1.0f,0.7f,0.2f,0.5f }, CoordinateSys);
		for (size_t i = 0; i < pres.points.size(); ++i)pushCell(vertices, m, pres.points[i], moddle, side, getDrawColor(GridTheme::Grid_path), CoordinateSys);
		MAPRUNLOCK();
		return vertices;
	}
	//--------------------------------------------------------------------------
	// 清空：Clear 只清结果 + 搜索状态（FindPath 会从头完整跑一遍统计耗时），
	//       Reset 连增量统计一起归零
	//--------------------------------------------------------------------------
	void ClearResult() {
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		if (pres.algmsg.empty())pres = {};
		else {
			for (int i = 0; i < (int)pres.algmsg.size(); ++i)pres.algmsg[i].value = 0.0;
		}
		exploredNodes.clear();
		changedCells.clear();
		exploredMark.clear();
		changedMark.clear();
		pathCost = 0.0f;
	}
	void Clear() override {
		if (keepStateOnClear) {
			//保留 g/rhs/队列/地图快照和探索结果：UI 在 Step 阶段结束后会调用
			//clear()+FindPath()，这样 FindPath 只重新取一次路径，不会把现场清掉，
			//跑完之后的编辑也能从上一轮结果继续做增量。
			//真正的归零交给 Reset()（“重置”按钮走的是 reset()）。
			return;
		}
		ClearResult();
		initialized = false;
		gCost.clear();
		rhsCost.clear();
		dq = {};
		km = 0.0f;
		snapHinder.clear();
		snapPrice.clear();
	}
	void Reset() override {
		if (mapclass != nullptr && map != nullptr) {
			MAPRLOCK();
			ResetCore();
			FillMapMsg();
			mapMask = mapclass->mapmask;
			Initialize();
			MAPRUNLOCK();
		}
		else ResetCore();
	}
	void ResetCore() {
		initialized = false;
		replanCount = 0;
		updateCount = 0;
		changedCount = 0;
		pathCost = 0.0f;
		km = 0.0f;
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		if (pres.algmsg.empty())pres = {};
		else {
			for (int i = 0; i < (int)pres.algmsg.size(); ++i)pres.algmsg[i].value = 0.0;
		}
		exploredNodes.clear();
		changedCells.clear();
		exploredMark.clear();
		changedMark.clear();
		gCost.clear();
		rhsCost.clear();
		dq = {};
		snapHinder.clear();
		snapPrice.clear();
	}
};
//FlowField流场寻路
class FlowField_Array :public ARI_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float, glm::ivec2, glm::ivec2> {
private:
	//==============================================================================
	// Flow Field（流场寻路）
	//
	// 思路：
	// 1. 从终点开始做一次“代价积分”（类似 Dijkstra）：每个格子记录自己走到终点
	//    的最小代价，整张图铺满以后就是一张代价场（cost field）；
	// 2. 再给每个格子算一个“流向”（flow direction）：在它的邻居里挑
	//    cost(邻居) + 走一步的代价 最小的那个，箭头永远指向代价更低的方向；
	// 3. 角色寻路时从自己的位置顺着箭头一路往下走，就能走到终点。
	//
	// 和 A* 的定位区别：A* 一次算一个单位，流场一次算全图、之后所有单位都能复用，
	// 适合大量单位追同一个目标（RTS/塔防），地图变了才需要重算。
	//
	// 本项目里 Step 每帧只做一步代价积分（动画看到的是积分扩散的过程），
	// 积分铺满后再一次性算方向和取路径。
	//==============================================================================
	PathResult<glm::ivec2>pres = {};
	std::vector<glm::ivec2> exploredNodes = {};

	using MyMapBaseT = MAP_BASE<std::vector<Grid_2D4S>, Grid_2D4S, glm::ivec2, glm::ivec2, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Grid_2D4S>* map = nullptr;
	glm::ivec2 start = {};
	glm::ivec2 end = {};
	int H = 0;
	int W = 0;
	const float inf = FLT_MAX * 0.5f;
	std::vector<float> costField = {};                 // 每个格子到终点的代价
	std::vector<glm::ivec2> flowDir = {};              // 每个格子的流向（相邻格偏移）
	std::vector<bool> closed = {};
	std::priority_queue<AStarNode<glm::ivec2>> pq = {};
	bool ready = false;
	bool counted = true;
	int fieldCells = 0;                                // 代价场覆盖的格子数
	int turns = 0;                                     // 路径方向变化次数
	float maxCost = 0.0f;                              // 场里最远的代价
	float pathCost = 0.0f;
public:
	FlowField_Array() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,2 });
		pres.algmsg.push_back({ "起点启发估值:",0.0,false });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });
		pres.algmsg.push_back({ "流场格子数:",0.0,false,0 });
		pres.algmsg.push_back({ "路径拐点:",0.0,false,0 });
		pres.algmsg.push_back({ "最远场代价:",0.0,false,2 });
		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图尺寸:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "瓦片总数:",0.0,false,0 });
		pres.algmsg.push_back({ "障碍物数:",0.0,false,0 });
	}
	bool SetAri(
		const MyMapBaseT& map,
		const glm::ivec2& start,
		const glm::ivec2& end
	)override {
		int nw = map.GetMapSize().x;
		int nh = map.GetMapSize().y;
		if (nw <= 0 || nh <= 0)return false;
		if (start.x < 0 || start.x >= nw || start.y < 0 || start.y >= nh)return false;
		if (end.x < 0 || end.x >= nw || end.y < 0 || end.y >= nh)return false;
		mapclass = nullptr;
		this->map = nullptr;
		W = nw;
		H = nh;
		ResetCore();
		MAPRLOCK();
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		FillMapMsg();
		InitField();
		MAPRUNLOCK();
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr || map == nullptr)return false;
		MAPRLOCK();
		bool go = StepInternal();
		MAPRUNLOCK();
		return go;
	}

	void FindPath() override {
		if (mapclass == nullptr || map == nullptr)return;
		pres.SetTime();
		MAPRLOCK();
		bool oldcount = counted;
		counted = false;
		if (!ready)InitField();
		if (pres.algmsg[2].value <= 0.0)pres.algmsg[2].value = 0.0;
		while (!pq.empty())IntegrateOne();
		Finalize();
		counted = oldcount;
		MAPRUNLOCK();
		pres.GetTime(pres.algmsg[8].value);
	}
	//--------------------------------------------------------------------------
	// 一步积分：从堆里取代价最小的格子，向四周"扩散"
	//--------------------------------------------------------------------------
	bool StepInternal() {
		if (!ready)InitField();
		if (pq.empty()) {
			Finalize();
			return false;
		}
		IntegrateOne();
		pres.algmsg[5].value = (double)pq.size();
		if (pq.empty()) {
			Finalize();
			return false;
		}
		return true;
	}
	void IntegrateOne() {
		AStarNode<glm::ivec2> cur = pq.top();
		pq.pop();
		int ci = mapclass->GetRealPos(cur.pos);
		if (ci < 0)return;
		if (counted) {
			pres.algmsg[4].value++;
			pres.algmsg[6].value++;
		}
		if (closed[ci])return;
		closed[ci] = true;
		exploredNodes.push_back(cur.pos);
		float cg = costField[ci];
		for (const glm::ivec2& n : mapclass->GetNeighbors(cur.pos)) {
			if (!mapclass->InMap(n))continue;
			int ni = mapclass->GetRealPos(n);
			if (ni < 0 || (*map)[ni].hinder)continue;
			if (closed[ni])continue;
			//从 n 走进 cur 的代价：本项目的 GetMovePrice 用的是“目标格”的代价
			float nc = cg + movePrice(n, cur.pos);
			if (nc < costField[ni]) {
				costField[ni] = nc;
				AStarNode<glm::ivec2> next = { n, nc, 0.0f, {-1,-1} };
				pq.push(next);
				if (counted) {
					pres.algmsg[3].value++;
					pres.algmsg[6].value++;
				}
			}
		}
		if (W * H > 0)pres.algmsg[7].value = (double)exploredNodes.size() / (double)(W * H) * 100.0;
	}
	//--------------------------------------------------------------------------
	// 积分完成：给每个格子算流向，再顺着流向取起点到终点的路径
	//--------------------------------------------------------------------------
	void Finalize() {
		flowDir.assign(W * H, { 0,0 });
		fieldCells = 0;
		maxCost = 0.0f;
		for (int y = 0; y < H; ++y) {
			for (int x = 0; x < W; ++x) {
				int idx = mapclass->GetRealPos({ x,y });
				if (idx < 0 || (*map)[idx].hinder)continue;
				if (costField[idx] >= inf)continue;
				fieldCells++;
				if (costField[idx] > maxCost)maxCost = costField[idx];
				glm::ivec2 cell = { x,y };
				float best = inf;
				glm::ivec2 bestDir = { 0,0 };
				for (const glm::ivec2& n : mapclass->GetNeighbors(cell)) {
					if (!mapclass->InMap(n))continue;
					int ni = mapclass->GetRealPos(n);
					if (ni < 0 || (*map)[ni].hinder)continue;
					float v = costField[ni] + movePrice(cell, n);
					if (v < best) {
						best = v;
						bestDir = n - cell;
					}
				}
				flowDir[idx] = bestDir;
			}
		}
		BuildPath();
		pres.finded = true;
		pres.algmsg[0].value = (double)pres.points.size();
		pres.algmsg[1].value = (double)pathCost;
		pres.algmsg[5].value = (double)pq.size();
		pres.algmsg[9].value = (double)fieldCells;
		pres.algmsg[10].value = (double)turns;
		pres.algmsg[11].value = (double)maxCost;
	}
	void BuildPath() {
		pres.points.clear();
		pres.success = false;
		pathCost = 0.0f;
		turns = 0;
		if (!mapclass->InMap(start) || !mapclass->InMap(end))return;
		int si = mapclass->GetRealPos(start);
		int ei = mapclass->GetRealPos(end);
		if (si < 0 || ei < 0)return;
		AddPathPoint(start);
		if (si == ei) {
			pres.success = true;
			return;
		}
		if (costField[si] >= inf)return;
		glm::ivec2 c = start;
		glm::ivec2 lastDir = { 0,0 };
		int guard = 0;
		while (c != end) {
			if (++guard > W * H + 4)break;
			int ci = mapclass->GetRealPos(c);
			if (ci < 0)break;
			glm::ivec2 d = flowDir[ci];
			if (d.x == 0 && d.y == 0)break;
			if (!(d.x == lastDir.x && d.y == lastDir.y)) {
				lastDir = d;
				turns++;
			}
			c += d;
			if (!mapclass->InMap(c))break;
			AddPathPoint(c);
		}
		pres.success = (c == end);
		ComputePathCost();
	}
	void AddPathPoint(const glm::ivec2& p) {
		if (!pres.points.empty() && pres.points.back() == p)return;
		pres.points.push_back(p);
	}
	void ComputePathCost() {
		pathCost = 0.0f;
		for (size_t i = 1; i < pres.points.size(); ++i) {
			if (!mapclass->InMap(pres.points[i - 1]) || !mapclass->InMap(pres.points[i]))continue;
			if (!walkable(pres.points[i - 1]) || !walkable(pres.points[i]))continue;
			pathCost += movePrice(pres.points[i - 1], pres.points[i]);
		}
	}
	void InitField() {
		int n = W * H;
		if (n <= 0)return;
		costField.assign(n, inf);
		flowDir.assign(n, { 0,0 });
		closed.assign(n, false);
		pq = {};
		fieldCells = 0;
		turns = 0;
		maxCost = 0.0f;
		pathCost = 0.0f;
		ready = true;
		if (!mapclass->InMap(end))return;
		int ei = mapclass->GetRealPos(end);
		if (ei < 0)return;
		if ((*map)[ei].hinder)return;
		costField[ei] = 0.0f;
		AStarNode<glm::ivec2> asn = { end, 0.0f, 0.0f, {-1,-1} };
		pq.push(asn);
		if (counted) {
			pres.algmsg[3].value += 1.0;
			pres.algmsg[6].value += 1.0;
		}
	}
	//--------------------------------------------------------------------------
	// 小工具
	//--------------------------------------------------------------------------
	bool walkable(const glm::ivec2& p) const {
		if (mapclass == nullptr || map == nullptr)return false;
		if (!mapclass->InMap(p))return false;
		int idx = mapclass->GetRealPos(p);
		return idx >= 0 && idx < (int)map->size() && !(*map)[idx].hinder;
	}
	float movePrice(const glm::ivec2& from, const glm::ivec2& to) {
		float p = mapclass->GetMovePrice(from, to);
		return (p > 0.0f) ? p : 1.0f;
	}
	void FillMapMsg() {
		pres.algmsg[12].value = (double)start.x;
		pres.algmsg[13].value = (double)start.y;
		pres.algmsg[14].value = (double)end.x;
		pres.algmsg[15].value = (double)end.y;
		pres.algmsg[16].value = (double)W;
		pres.algmsg[17].value = (double)H;
		pres.algmsg[18].value = (double)(W * H);
		pres.algmsg[19].value = 0.0;
		for (int i = 0; i < H; ++i) {
			for (int j = 0; j < W; ++j) {
				if (mapclass->InMap({ j,i }) && (*map)[mapclass->GetRealPos({ j,i })].hinder)pres.algmsg[19].value++;
			}
		}
	}

	PathResult<glm::ivec2> GetPres()const override { return pres; }
	std::vector<glm::ivec2> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	void pushCell(std::vector<Vertex>& vertices, int m, const glm::ivec2& cell, glm::vec3 moddle, glm::vec4 side, glm::vec4 color, glm::ivec3 CoordinateSys) {
		if (m == 1) {
			glm::vec2 pos = { (float)cell.x,(float)cell.y };
			float vec[4] = { moddle.x + pos.x * moddle.z,       moddle.y + pos.y * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z, moddle.y + (pos.y + 1) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[0], vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], vec[3] }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 2) {
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 1.0f) * moddle.z,       moddle.y + (pos.y - 0.5f) * moddle.z ,
							 moddle.x + (pos.x + 1.0f) * moddle.z,       moddle.y + (pos.y + 0.5f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0], moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + pos.x * moddle.z, vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2], moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
		else if (m == 3 || m == 4) {
			moddle.z = moddle.z * mapclass->getScale();
			glm::vec2 pos = mapclass->MapToWorld(cell);
			float vec[4] = { moddle.x + (pos.x - 0.5f) * moddle.z,       moddle.y + (pos.y - 0.4330127f) * moddle.z ,
							 moddle.x + (pos.x + 0.5f) * moddle.z,       moddle.y + (pos.y + 0.4330127f) * moddle.z };
			if (vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1])return;
			std::vector<glm::vec3>poss = {};
			poss.push_back(getVec3byCS({ vec[0],moddle.y + pos.y * moddle.z }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x - 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[1] }, CoordinateSys));
			poss.push_back(getVec3byCS({ moddle.x + (pos.x + 0.25f) * moddle.z,vec[3] }, CoordinateSys));
			poss.push_back(getVec3byCS({ vec[2],moddle.y + pos.y * moddle.z }, CoordinateSys));
			pushTriangle(vertices, poss, color);
		}
	}
	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		MAPRLOCK();
		std::vector<Vertex>vertices = {};
		int m = mapclass->mapmask;
		for (size_t i = 0; i < exploredNodes.size(); ++i)pushCell(vertices, m, exploredNodes[i], moddle, side, getDrawColor(GridTheme::Grid_closed), CoordinateSys);
		for (size_t i = 0; i < pres.points.size(); ++i)pushCell(vertices, m, pres.points[i], moddle, side, getDrawColor(GridTheme::Grid_path), CoordinateSys);
		MAPRUNLOCK();
		return vertices;
	}
	//--------------------------------------------------------------------------
	// 清空
	//--------------------------------------------------------------------------
	void Clear() override {
		ready = false;
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		exploredNodes.clear();
		pq = {};
		costField.clear();
		flowDir.clear();
		closed.clear();
	}
	void Reset() override {
		if (mapclass != nullptr && map != nullptr) {
			MAPRLOCK();
			ResetCore();
			FillMapMsg();
			InitField();
			MAPRUNLOCK();
		}
		else ResetCore();
	}
	void ResetCore() {
		ready = false;
		fieldCells = 0;
		turns = 0;
		maxCost = 0.0f;
		pathCost = 0.0f;
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
		if (pres.algmsg.empty())pres = {};
		else {
			for (int i = 0; i < (int)pres.algmsg.size(); ++i)pres.algmsg[i].value = 0.0;
		}
		exploredNodes.clear();
		costField.clear();
		flowDir.clear();
		closed.clear();
		pq = {};
	}
};

struct NTN {//node to node
	int place1 = 0;
	int place2 = 0;
};
class AStarSearch_Graph :public ARI_BASE<std::vector<Graph_Node>, Graph_Node, glm::vec2, int, int, float, int, NTN> {
private:
	PathResult<int>pres = {};
	std::vector<NTN> exploredNodes;//ivec2存储起点终点节点id，用于绘制路径

	using MyMapBaseT = MAP_BASE<std::vector<Graph_Node>, Graph_Node, glm::vec2, int, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<Graph_Node>* map = nullptr;
	glm::vec2 start = {};
	glm::vec2 end = {};
	int size = 0;
	std::vector<bool> visited = {};
	std::vector<float> gCost = {};
	std::priority_queue<AStarNode<int>> pq = {};
public:
	AStarSearch_Graph() {
		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "总代价:",0.0,false,0 });
		pres.algmsg.push_back({ "起点启发估值::",0.0,false });
		pres.algmsg.push_back({ "入堆节点:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展节点:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余节点:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });

		pres.algmsg.push_back({ "起点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "终点:",0.0,true,0 });
		pres.algmsg.push_back({ ",",0.0,false,0 });
		pres.algmsg.push_back({ "地图节点数:",0.0,false,0 });
		pres.algmsg.push_back({ "障碍节点数:",0.0,false });
	}

	bool SetAri(
		const MyMapBaseT& map,
		const glm::vec2& start,
		const glm::vec2& end
	)override {
		std::cout << UTG("初始化检测") << std::endl;
		MAPRLOCK();
		Reset();
		if (!map.InMap(start) || !map.InMap(end))return false;
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		pres.algmsg[9].value = start.x;
		pres.algmsg[10].value = start.y;
		pres.algmsg[11].value = end.x;
		pres.algmsg[12].value = end.y;
		pres.algmsg[13].value = size = map.GetMapSize(1);
		for (int i = 0; i < size; ++i) { if ((*this->map)[i].hinder)pres.algmsg[14].value++; }
		visited.resize(size, false);
		gCost.resize(size, INT_MAX);
		gCost[map.GetRealPos({ start.x,start.y })] = 0;
		pq = {};
		AStarNode<int> asn = { map.GetRealPos({ start.x,start.y }), 0, heuristic(start, end, map), -1 };
		pq.push(asn);
		pres.algmsg[2].value = heuristic(start, end, map);
		pres.algmsg[3].value++;
		pres.algmsg[6].value++;
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr)return false;
		if (!mapclass->InMap(start) || !mapclass->InMap(end))return false;
		if (pq.empty())return false;
		AStarNode curr = pq.top();
		pq.pop();
		pres.algmsg[4].value++;
		pres.algmsg[6].value++;
		if (curr.pos == mapclass->GetRealPos(end) && !(*map)[curr.pos].hinder) {
			for (int i = 0; i < curr.parent.size(); ++i) {
				if (curr.parent[i] == -1)continue;
				pres.points.emplace_back(curr.parent[i]);
				if (i < curr.parent.size() - 1) {
					MAPRLOCK();
					float price = mapclass->GetMovePrice((*map)[curr.parent[i]].pos, (*map)[curr.parent[i + 1]].pos);
					pres.algmsg[1].value += price ? price : 1;
				}
			}
			pres.points.emplace_back(curr.pos);
			MAPRLOCK();
			float price = mapclass->GetMovePrice((*map)[curr.parent[curr.parent.size() - 1]].pos, (*map)[curr.pos].pos);
			pres.algmsg[1].value += price ? price : 1;
			pres.finded = true;
			pres.success = true;
			pres.algmsg[0].value = (double)pres.points.size();
			pres.algmsg[5].value = (double)pq.size();
			pres.algmsg[7].value = pres.algmsg[4].value / (double)(size) * 100;
			return false;
		}
		MAPRLOCK();
		if (visited[curr.pos]) return true;
		visited[curr.pos] = true;
		MAPRUNLOCK();
		for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
			int place = dir;
			if (place < 0 || place >= size) continue;
			MAPRLOCK();
			if (visited[place]) continue;
			if ((*map)[place].hinder) continue;
			float moveCost = mapclass->GetMovePrice((*map)[curr.pos].pos, (*map)[place].pos);
			float newG = curr.g + moveCost;
			if (newG < gCost[place]) {
				gCost[place] = newG;
				AStarNode ans = curr;
				exploredNodes.push_back({ ans.pos,place });
				ans.pos = place;
				ans.g = newG;
				ans.h = heuristic((*map)[place].pos, end, *mapclass);
				ans.parent.push_back(curr.pos);
				pq.push(ans);
				pres.algmsg[3].value++;
				pres.algmsg[6].value++;
			}
		}
		return true;
	}

	void FindPath() override {
		if (mapclass == nullptr)return;
		if (!mapclass->InMap(start) || !mapclass->InMap(end))return;
		pres.SetTime();
		AStarNode<int> asn = { mapclass->GetRealPos({ start.x,start.y }), 0, heuristic(start, end, *mapclass), -1 };
		pq.push(asn);
		while (!pq.empty()) {
			AStarNode curr = pq.top();
			pq.pop();
			if (curr.pos == mapclass->GetRealPos(end) && !(*map)[curr.pos].hinder) {
				for (int i = 0; i < curr.parent.size(); ++i) {
					if (curr.parent[i] == -1)continue;
					pres.points.emplace_back(curr.parent[i]);
				}
				pres.points.emplace_back(curr.pos);
				pres.finded = true;
				pres.success = true;
				pres.GetTime(pres.algmsg[8].value);
				return;
			}
			MAPRLOCK();
			if (visited[curr.pos]) continue;
			visited[curr.pos] = true;
			MAPRUNLOCK();
			for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
				int place = dir;
				if (place < 0 || place>=size) continue;
				MAPRLOCK();
				if (visited[place]) continue;
				if ((*map)[place].hinder) continue;
				float moveCost = mapclass->GetMovePrice((*map)[curr.pos].pos, (*map)[place].pos);
				float newG = curr.g + moveCost;
				if (newG < gCost[place]) {
					gCost[place] = newG;
					AStarNode ans = curr;
					ans.pos = place;
					ans.g = newG;
					ans.h = heuristic((*map)[place].pos, end, *mapclass);
					ans.parent.push_back(curr.pos);
					pq.push(ans);
				}
			}
		}
		pres.finded = true;
		pres.success = false;
		pres.GetTime(pres.algmsg[8].value);
		return;
	}

	float heuristic(glm::vec2 pos1, glm::vec2 pos2, const MyMapBaseT& map) {
		float dx = fabs(pos1.x - pos2.x);
		float dy = fabs(pos1.y - pos2.y);
		return sqrt(dx * dx + dy * dy);
	}

	PathResult<int> GetPres()const override { return pres; }

	std::vector<NTN> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	std::vector<Vertex> getVerts_Line(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		std::vector<Vertex>vertices = {};

		int mask = mapclass->mapmask;
		if (mask == 5) {
			if (!exploredNodes.empty()) {
				glm::vec2 pos = {};
				glm::vec2 epos = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					if (exploredNodes[i].place1 == -1)continue;
					MAPRLOCK();
					pos = (*map)[exploredNodes[i].place1].pos;
					epos= (*map)[exploredNodes[i].place2].pos;
					MAPRUNLOCK();
					float vec[6] = { moddle.x + (pos.x - radius) * moddle.z,        moddle.y + (pos.y - radius) * moddle.z ,//左上
									 moddle.x + (pos.x + radius) * moddle.z,        moddle.y + (pos.y + radius) * moddle.z,//右下
									 moddle.x + pos.x * moddle.z,                   moddle.y + pos.y * moddle.z };
					float evec[6] = { moddle.x + (epos.x - radius) * moddle.z,          moddle.y + (epos.y - radius) * moddle.z ,
									moddle.x + (epos.x + radius) * moddle.z,          moddle.y + (epos.y + radius) * moddle.z ,
									moddle.x + epos.x * moddle.z,                      moddle.y + epos.y * moddle.z };
					if ((vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1]) &&
						(evec[0] > side[2] || evec[2] < side[0] || evec[1] >  side[3] || evec[3] < side[1]))continue;
					pushLine(vertices,
						getVec3byCS({ vec[4] , vec[5] }, CoordinateSys),
						getVec3byCS({ evec[4],evec[5] }, CoordinateSys),
						getDrawColor(GridTheme::Edge_closed));
				}
			}
			if (!pres.points.empty()) {
				glm::vec2 pos = {};
				glm::vec2 epos = {};
				for (int i = 0; i < pres.points.size() - 1; ++i) {
					MAPRLOCK();
					pos = (*map)[pres.points[i]].pos;
					epos = (*map)[pres.points[i + 1]].pos;
					MAPRUNLOCK();
					float vec[6] = { moddle.x + (pos.x - radius) * moddle.z,        moddle.y + (pos.y - radius) * moddle.z ,//左上
									moddle.x + (pos.x + radius) * moddle.z,        moddle.y + (pos.y + radius) * moddle.z,//右下
									moddle.x + pos.x * moddle.z,                   moddle.y + pos.y * moddle.z };
					float evec[6] = { moddle.x + (epos.x - radius) * moddle.z,          moddle.y + (epos.y - radius) * moddle.z ,
									moddle.x + (epos.x + radius) * moddle.z,          moddle.y + (epos.y + radius) * moddle.z ,
									moddle.x + epos.x * moddle.z,                      moddle.y + epos.y * moddle.z };
					if ((vec[0] > side[2] || vec[2] < side[0] || vec[1] >  side[3] || vec[3] < side[1]) &&
						(evec[0] > side[2] || evec[2] < side[0] || evec[1] >  side[3] || evec[3] < side[1]))continue;
					pushLine(vertices,
						getVec3byCS({ vec[4] , vec[5] }, CoordinateSys),
						getVec3byCS({ evec[4],evec[5] }, CoordinateSys),
						getDrawColor(GridTheme::Edge_path));
				}
			}
		}

		return vertices;
	}

	void Clear() override {
		visited.clear();
		gCost.clear();
		if (mapclass)size = mapclass->GetMapSize(1);
		visited.resize(size, false);
		gCost.resize(size, INT_MAX);
		pq = {};
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
	}
	void Reset() override {
		visited.clear();
		gCost.clear();
		if (mapclass) size = mapclass->GetMapSize(1);
		visited.resize(size, false);
		gCost.resize(size, INT_MAX);
		pq = {};
		if (pres.algmsg.empty())pres = {};
		else {
			pres.finded = false;
			pres.success = false;
			pres.points.clear();
			pres.start = {};
			for (int i = 0; i < pres.algmsg.size(); ++i) {
				pres.algmsg[i].value = 0.0;
			}
		}
		exploredNodes.clear();
		if (map && mapclass) {
			pres.algmsg[9].value = start.x;
			pres.algmsg[10].value = start.y;
			pres.algmsg[11].value = end.x;
			pres.algmsg[12].value = end.y;
			pres.algmsg[13].value = size;
			pres.algmsg[14].value = 0;
			MAPRLOCK();
			for (int i = 0; i < size; ++i) { if((*map)[i].hinder)pres.algmsg[14].value++; }
			AStarNode<int> asn = { mapclass->GetRealPos({ start.x,start.y }), 0, heuristic(start, end, *mapclass), -1 };
			pq.push(asn);
			pres.algmsg[2].value = heuristic(start, end, *mapclass);
			pres.algmsg[3].value++;
			pres.algmsg[6].value++;
		}
	}
};

class AStarAndFunnelSearch_Navmesh :public ARI_BASE<std::vector<NavPoly>, NavPoly, glm::vec2, int, int, float, int, int> {
private:
	PathResult<int>pres = {};
	std::vector<int> exploredNodes;//ivec2存储起点终点节点id，用于绘制路径
	std::vector<glm::vec2>funnelpath = {};

	using MyMapBaseT = MAP_BASE<std::vector<NavPoly>, NavPoly, glm::vec2, int, int, float>;
	const MyMapBaseT* mapclass = nullptr;
	const std::vector<NavPoly>* map = nullptr;
	glm::vec2 start = {};
	glm::vec2 end = {};
	int size = 0;
	std::vector<bool> visited = {};
	std::vector<float> gCost = {};
	std::priority_queue<AStarNode<int>> pq = {};
public:
	AStarAndFunnelSearch_Navmesh() {
		pres.algmsg.push_back({ "A*节点:",0.0,false,0 });
		pres.algmsg.push_back({ "A*总代价:",0.0,false });
		pres.algmsg.push_back({ "起点启发估值:",0.0,false });
		pres.algmsg.push_back({ "入堆面片:",0.0,false,0 });
		pres.algmsg.push_back({ "扩展面片:",0.0,false,0 });
		pres.algmsg.push_back({ "剩余面片:",0.0,false,0 });
		pres.algmsg.push_back({ "堆操作数:",0.0,false,0 });
		pres.algmsg.push_back({ "搜索覆盖率:",0.0,false });
		pres.algmsg.push_back({ "耗时(ms):",0.0,false });

		pres.algmsg.push_back({ "路径节点:",0.0,false,0 });
		pres.algmsg.push_back({ "路径总代价:",0.0,false });

		pres.algmsg.push_back({ "起点:",0.0,true });
		pres.algmsg.push_back({ ",",0.0,false });
		pres.algmsg.push_back({ "终点:",0.0,true });
		pres.algmsg.push_back({ ",",0.0,false });
		pres.algmsg.push_back({ "地图面片数:",0.0,false,0 });
	}

	bool SetAri(
		const MyMapBaseT& map,
		const glm::vec2& start,
		const glm::vec2& end
	)override {
		MAPRLOCK();
		Reset();
		if (!map.InMap(start) || !map.InMap(end))return false;
		mapclass = &map;
		this->map = map.GetMapcptr();
		this->start = start;
		this->end = end;
		pres.algmsg[11].value = start.x;
		pres.algmsg[12].value = start.y;
		pres.algmsg[13].value = end.x;
		pres.algmsg[14].value = end.y;
		pres.algmsg[15].value = size = map.GetMapSize(1);
		visited.resize(size, false);
		gCost.resize(size, INT_MAX);
		gCost[map.GetRealPos({ start.x,start.y })] = 0;
		pq = {};
		AStarNode<int> asn = { map.GetRealPos({ start.x,start.y }), 0, heuristic(start, end, map), -1 };
		pq.push(asn);
		pres.algmsg[2].value = heuristic(start, end, map);
		pres.algmsg[3].value++;
		pres.algmsg[6].value++;
		return true;
	}

	bool Step()override {
		if (mapclass == nullptr)return false;
		if (!mapclass->InMap(start) || !mapclass->InMap(end))return false;
		if (pq.empty())return false;
		AStarNode curr = pq.top();
		pq.pop();
		pres.algmsg[4].value++;
		pres.algmsg[6].value++;
		if (curr.pos == mapclass->GetRealPos(end)) {
			for (int i = 0; i < curr.parent.size(); ++i) {
				if (curr.parent[i] == -1)continue;
				pres.points.emplace_back(curr.parent[i]);
				if (i < curr.parent.size() - 1) {
					MAPRLOCK();
					float price = mapclass->GetMovePrice((*map)[curr.parent[i]].center, (*map)[curr.parent[i + 1]].center);
					pres.algmsg[1].value += price;
				}
			}
			pres.points.emplace_back(curr.pos);
			MAPRLOCK();
			float price = mapclass->GetMovePrice((*map)[curr.parent[curr.parent.size() - 1]].center, (*map)[curr.pos].center);
			pres.algmsg[1].value += price;
			pres.finded = true;
			pres.success = true;
			pres.algmsg[0].value = (double)pres.points.size();
			pres.algmsg[5].value = (double)pq.size();
			pres.algmsg[7].value = pres.algmsg[4].value / (double)(size) * 100;
			Funnel();
			pres.algmsg[9].value = (double)funnelpath.size();
			for (int i = 0; i + 1 < funnelpath.size(); ++i) {
				double price = vecLen(funnelpath[i] - funnelpath[i + 1]);
				pres.algmsg[10].value += price;
			}
			return false;
		}
		MAPRLOCK();
		if (visited[curr.pos]) return true;
		visited[curr.pos] = true;
		MAPRUNLOCK();
		for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
			int place = dir;
			if (place < 0 || place >= size) continue;
			MAPRLOCK();
			if (visited[place]) continue;
			float moveCost = mapclass->GetMovePrice((*map)[curr.pos].center, (*map)[place].center);
			float newG = curr.g + moveCost;
			if (newG < gCost[place]) {
				gCost[place] = newG;
				AStarNode ans = curr;
				exploredNodes.push_back(ans.pos);
				ans.pos = place;
				ans.g = newG;
				ans.h = heuristic((*map)[place].center, end, *mapclass);
				ans.parent.push_back(curr.pos);
				pq.push(ans);
				pres.algmsg[3].value++;
				pres.algmsg[6].value++;
			}
		}
		return true;
	}

	void FindPath() override {
		if (mapclass == nullptr)return;
		if (!mapclass->InMap(start) || !mapclass->InMap(end))return;
		pres.SetTime();
		AStarNode<int> asn = { mapclass->GetRealPos({ start.x,start.y }), 0, heuristic(start, end, *mapclass), -1 };
		pq.push(asn);
		while (!pq.empty()) {
			AStarNode curr = pq.top();
			pq.pop();
			if (curr.pos == mapclass->GetRealPos(end)) {
				for (int i = 0; i < curr.parent.size(); ++i) {
					if (curr.parent[i] == -1)continue;
					pres.points.emplace_back(curr.parent[i]);
				}
				pres.points.emplace_back(curr.pos);
				pres.finded = true;
				pres.success = true;
				Funnel();
				pres.GetTime(pres.algmsg[8].value);
				return;
			}
			MAPRLOCK();
			if (visited[curr.pos]) continue;
			visited[curr.pos] = true;
			MAPRUNLOCK();
			for (auto& dir : mapclass->GetNeighbors(curr.pos)) {
				int place = dir;
				if (place < 0 || place >= size) continue;
				MAPRLOCK();
				if (visited[place]) continue;
				float moveCost = mapclass->GetMovePrice((*map)[curr.pos].center, (*map)[place].center);
				float newG = curr.g + moveCost;
				if (newG < gCost[place]) {
					gCost[place] = newG;
					AStarNode ans = curr;
					ans.pos = place;
					ans.g = newG;
					ans.h = heuristic((*map)[place].center, end, *mapclass);
					ans.parent.push_back(curr.pos);
					pq.push(ans);
				}
			}
		}
		pres.finded = true;
		pres.success = false;
		pres.GetTime(pres.algmsg[8].value);
		return;
	}

	// 这个Funnel是ds写的，记得学习一下，会了改成自己的
	// 我不得劲，ai为什么这么方便，我自己写的还有什么价值
	// 线段相交。allowEnds=true：端点接触也算相交（"必须穿过"时用）
	// allowEnds=false：只有严格穿过内部才算（"不能穿过"时用）
	// ============================================================================
	//  工具函数：判断两条线段 a-b 和 c-d 是否相交
	//  allowEnds = true ：端点碰到就算相交（"必须穿过这道门户"时用）
	//  allowEnds = false：只有严格从内部穿过才算（"不能穿到别的门户"时用）
	// ============================================================================
	static bool FunnelSegCross(glm::vec2 a, glm::vec2 b, glm::vec2 c, glm::vec2 d, bool allowEnds) {
		glm::vec2 r = b - a;                                    // 线段 ab 的方向向量
		glm::vec2 s = d - c;                                    // 线段 cd 的方向向量
		float den = vecCross(r, s);                             // 两方向的叉积（也就是二维行列式）
		if (fabs(den) < 1e-9f) return false;                    // 叉积≈0 说明平行或退化，永远不算相交
		float t = vecCross(c - a, s) / den;                     // 交点在 ab 上的参数：0=在 a，1=在 b
		float u = vecCross(c - a, r) / den;                     // 交点在 cd 上的参数：0=在 c，1=在 d
		const float e = 1e-5f;                                  // 浮点容差，防止贴边/共享顶点被误判
		if (allowEnds)                                          // 情况一：要求"必须穿过"
			return (t >= -e && t <= 1.0f + e &&                   //   交点在 ab 上（允许落在端点）
				u >= -e && u <= 1.0f + e);                   //   且交点在 cd 上（允许落在端点）
		return (t > e && t < 1.0f - e &&                         // 情况二：要求"不能穿"——必须严格在 ab 内部
			u > e && u < 1.0f - e);                          //   并且严格在 cd 内部，才算穿过去了
	}
	// ============================================================================
	//  漏斗：在"门户端点"里做最短路径搜索，拐点只可能落在走廊顶点上
	//  前提：pres.points 已经是 start -> goal（你的 A* 里已经 reverse 过了）
	// ============================================================================
	void Funnel() {
		funnelpath.clear();                                     // 先清空上一次的结果
		if (pres.points.size() < 2) {                            // 走廊里只有一个多边形
			funnelpath = { start, end };                         //   没有门户，直接一条直线
			return;                                              //   结束
		}

		int n = (int)pres.points.size();                         // 走廊里经过的多边形个数
		std::vector<glm::vec2> pa(n - 1), pb(n - 1);             // pa[i]/pb[i] = 第 i 道门户的两个端点
		MAPRLOCK();                                              // 加读锁，防止别的线程改地图
		for (int i = 0; i + 1 < n; ++i) {                        // 逐个相邻多边形取共享边（门户）
			glm::vec2 e = (*map)[pres.points[i]].getMaskNextEdge((*map)[pres.points[i + 1]].id);  // 查这条共享边的顶点下标
			pa[i] = (*map)[pres.points[i + 1]].poss[(int)e.x];   // 门户的第一个端点
			pb[i] = (*map)[pres.points[i + 1]].poss[(int)e.y];   // 门户的第二个端点
		}
		MAPRUNLOCK();                                            // 解锁

		int P = n - 1;                                           // 门户总数
		int N = 2 * P + 2;                                       // 候选点总数：起点 + 每道门户 2 个端点 + 终点

		// 把候选点编号映射成坐标：0=起点；2j+1、2j+2 = 第 j 道门户的两端；N-1=终点
		auto nodePos = [&](int id) -> glm::vec2 {
			if (id == 0) return start;                            // 编号 0 就是起点
			if (id == N - 1) return end;                          // 最后一个编号是终点
			int j = (id - 1) / 2;                                 // 反算它属于第几道门户
			return ((id - 1) % 2 == 0) ? pa[j] : pb[j];            // 偶数取 pa，奇数取 pb
			};
		// 把候选点编号映射成"它属于第几道门户"：起点=-1，终点=P，其余按公式
		auto nodePortal = [&](int id) -> int {
			if (id == 0) return -1;                               // 起点在"门户 -1"上（虚构的门户）
			if (id == N - 1) return P;                            // 终点在"门户 P"上（虚构的门户）
			return (id - 1) / 2;                                  // 其余：它真正所属的门户
			};
		// 判断线段 a-b 是否穿过第 k 道门户（ends 决定端点接触算不算）
		auto segX = [&](glm::vec2 a, glm::vec2 b, int k, bool ends) {
			return FunnelSegCross(a, b, pa[k], pb[k], ends);      // 直接调用上面的工具函数
			};

		// 判断"从候选点 ui 直接连到候选点 vi"这条线段可不可用
		auto valid = [&](int ui, int vi) -> bool {
			int pu = nodePortal(ui);                              // ui 在第几道门户
			int pv = nodePortal(vi);                              // vi 在第几道门户
			if (pv <= pu) return false;                           // 只能往前走，不能原地或倒退
			glm::vec2 a = nodePos(ui);                            // 线段起点
			glm::vec2 b = nodePos(vi);                            // 线段终点
			for (int t = pu + 1; t < pv; ++t)                     // 中间每一道门户……
				if (!segX(a, b, t, true)) return false;           //   必须真的穿过去，否则这段会绕开走廊
			for (int t = pv + 1; t < P; ++t)                       // vi 之后的门户……
				if (segX(a, b, t, false)) return false;           //   不能穿（穿过去说明跑出走廊再接回来）
			for (int t = 0; t < pu; ++t)                           // ui 之前的门户……
				if (segX(a, b, t, false)) return false;           //   同样不能穿
			return true;                                          // 以上都满足才算这条连线可用
			};

		std::vector<double> best(N, 1e18);                        // best[i] = 从起点到候选点 i 的最短距离
		std::vector<int> prev(N, -1);                             // prev[i] = 最短路上 i 的前一个候选点
		best[0] = 0.0;                                            // 起点到自己距离是 0
		for (int v = 1; v < N; ++v)                               // 按编号顺序（天然是从前到后）算每个点
			for (int u = 0; u < v; ++u) {                         //   枚举所有可能的前驱
				if (best[u] >= 1e17) continue;                    //   u 还没被走到，跳过
				if (!valid(u, v)) continue;                       //   这条连线不可用，跳过
				double d = best[u] + vecLen(nodePos(v) - nodePos(u));  // 经 u 走到 v 的总长度
				if (d < best[v]) {                                 //   比已知的更短就更新
					best[v] = d;                                   //     记录新的最短长度
					prev[v] = u;                                   //     记录前驱，便于回溯
				}
			}

		if (best[N - 1] >= 1e17) {                                // 终点走不到（门户关系有缺失）
			funnelpath.push_back(start);                          //   兜底方案：把每道门户的中点串起来
			for (int j = 0; j < P; ++j) funnelpath.push_back((pa[j] + pb[j]) * 0.5f);  // 门户中点一定在走廊内
			funnelpath.push_back(end);                            //   最后接上终点
			return;                                               //   结束
		}
		for (int v = N - 1; v != -1; v = prev[v])                  // 从终点沿 prev 往回走
			funnelpath.push_back(nodePos(v));                      //   把每个点的坐标收进来（此时是倒序）
		std::reverse(funnelpath.begin(), funnelpath.end());        // 反过来，变成 start -> goal

		std::vector<glm::vec2> out;                                // 用来去掉重复点
		for (auto& p : funnelpath)                                 // 遍历倒序修正后的点
			if (out.empty() || p != out.back()) out.push_back(p);  //   只保留和上一个不同的点
		funnelpath.swap(out);                                      // 把清理后的结果写回成员变量
	}

	float heuristic(glm::vec2 pos1, glm::vec2 pos2, const MyMapBaseT& map) {
		float dx = fabs(pos1.x - pos2.x);
		float dy = fabs(pos1.y - pos2.y);
		return sqrt(dx * dx + dy * dy);
	}

	PathResult<int> GetPres()const override { return pres; }

	std::vector<int> GetExploredNodes()const override { return exploredNodes; }

	bool IsOK()override { return pres.finded; }
	bool IsTP()override { return pres.success; }
	std::vector<VectoAlg>GetAlgs()override { return pres.algmsg; }

	std::vector<Vertex> getVerts_Triangle(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		std::vector<Vertex>vertices = {};

		int mask = mapclass->mapmask;
		if (mask == 6) {
			if (!exploredNodes.empty()) {
				glm::vec4 pside = {};
				std::vector<glm::vec3>poss = {};
				for (int i = 0; i < exploredNodes.size(); ++i) {
					MAPRLOCK();
					for (int n = 0; n < (*map)[exploredNodes[i]].poss.size(); ++n) {
						poss.push_back(getVec3byCS({ moddle.x + (*map)[exploredNodes[i]].poss[n].x * moddle.z,moddle.y + (*map)[exploredNodes[i]].poss[n].y * moddle.z }, CoordinateSys));
					}
					MAPRUNLOCK();
					poss.pop_back();
					pside = getSide(poss, CoordinateSys);
					if (pside[0] > side[2] || pside[2] < side[0] || pside[1] >  side[3] || pside[3] < side[1])continue;
					pushTriangle(vertices, poss, getDrawColor(GridTheme::Grid_closed));
					for (int n = 0; n <= poss.size() - 3; ++n) {
						vertices.push_back({ poss[0],           getDrawColor(GridTheme::Grid_closed) });
						vertices.push_back({ poss[n + 1],       getDrawColor(GridTheme::Grid_closed) });
						vertices.push_back({ poss[n + 2],       getDrawColor(GridTheme::Grid_closed) });
					}
					poss.clear();
				}
			}
		}

		return vertices;
	}
	std::vector<Vertex> getVerts_Line(glm::vec3 moddle, glm::vec4 side, glm::ivec3 CoordinateSys)override {
		if (mapclass == nullptr)return {};
		std::vector<Vertex>vertices = {};

		int mask = mapclass->mapmask;
		if (mask == 6 && !funnelpath.empty()) {
			for (int i = 0; i + 1 < funnelpath.size(); ++i) {
				pushLine(vertices,
					getVec3byCS({ moddle.x + funnelpath[i].x * moddle.z,moddle.y + funnelpath[i].y * moddle.z }, CoordinateSys),
					getVec3byCS({ moddle.x + funnelpath[i + 1].x * moddle.z,moddle.y + funnelpath[i + 1].y * moddle.z }, CoordinateSys),
					getDrawColor(GridTheme::Edge_path));
			}
		}

		return vertices;
	}

	glm::vec4 getSide(const std::vector<glm::vec3>& poss, glm::ivec3 CoordinateSys) {
		glm::vec4 side = { 0,0,0,0 };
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

	void Clear() override {
		visited.clear();
		gCost.clear();
		funnelpath.clear();
		if (mapclass)size = mapclass->GetMapSize(1);
		visited.resize(size, false);
		gCost.resize(size, INT_MAX);
		pq = {};
		pres.finded = false;
		pres.success = false;
		pres.points.clear();
		pres.start = {};
	}
	void Reset() override {
		visited.clear();
		gCost.clear();
		funnelpath.clear();
		if (mapclass) size = mapclass->GetMapSize(1);
		visited.resize(size, false);
		gCost.resize(size, INT_MAX);
		pq = {};
		if (pres.algmsg.empty())pres = {};
		else {
			pres.finded = false;
			pres.success = false;
			pres.points.clear();
			pres.start = {};
			for (int i = 0; i < pres.algmsg.size(); ++i) {
				pres.algmsg[i].value = 0.0;
			}
		}
		exploredNodes.clear();
		if (map && mapclass) {
			pres.algmsg[11].value = start.x;
			pres.algmsg[12].value = start.y;
			pres.algmsg[13].value = end.x;
			pres.algmsg[14].value = end.y;
			pres.algmsg[15].value = size;
			MAPRLOCK();
			AStarNode<int> asn = { mapclass->GetRealPos({ start.x,start.y }), 0, heuristic(start, end, *mapclass), -1 };
			pq.push(asn);
			pres.algmsg[2].value = heuristic(start, end, *mapclass);
			pres.algmsg[3].value++;
			pres.algmsg[6].value++;
		}
	}
};