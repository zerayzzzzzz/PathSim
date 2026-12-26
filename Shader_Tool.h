#pragma once
#include"include.h"

enum class ShaderKindFlag {
	Triangle = 1,
	Point,
	Line,
	Text
};

class ShadersController {
private:
	struct ShaderUnit {
		std::string flag = {};
		int place = 0;
		std::unique_ptr<Shader>shader = nullptr;
	};
	struct ABEUnit {
		std::string flag = {};
		int place = 0;
		std::unique_ptr<GL_ABE> abe = nullptr;
	};
	std::vector<ShaderUnit>shader_units = {};
	std::vector<ABEUnit>abe_units = {};

	struct qmsg {
		int kind = 0;
		int place = 0;
		std::string unitflag = {};

		std::string mask = {};
		std::vector<GL_ABE::VaoSetter> vs = {};
		int possize = 0;
		int typesize = 0;
		unsigned int* es = nullptr;
		int count = 0;

		std::string v = {};
		std::string f = {};
		std::string g = {};
		bool ispath = false;
	};
	std::queue<qmsg>ctlqueue = {};

	std::mutex shader_mutex;
	std::mutex queue_mutex;
public:
	ShadersController() {};
	bool pushShader(std::string unitflag, const char* vertex, const char* fragment, bool path = true, int place = 1) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = 0; i < shader_units.size(); ++i) { if (unitflag == shader_units[i].flag)return false; }
		ShaderUnit su = {};
		if(path) su.shader = std::make_unique<Shader>(vertex, fragment, path);
		else su.shader = std::make_unique<Shader>(vertex, fragment);
		su.flag = unitflag;
		su.place = place;
		shader_units.emplace_back(std::move(su));
		return true;
	}
	bool pushShader(std::string unitflag, const char* vertex, const char* geometric, const char* fragment, bool path = true, int place = 1) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = 0; i < shader_units.size(); ++i) { if (unitflag == shader_units[i].flag)return false; }
		ShaderUnit su = {};
		if (path) su.shader = std::make_unique<Shader>(vertex, geometric, fragment, path);
		else su.shader = std::make_unique<Shader>(vertex, geometric, fragment);
		su.flag = unitflag;
		su.place = place;
		shader_units.emplace_back(std::move(su));
		return true;
	}
	bool pushABE(std::string unitflag, int place = 1) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = 0; i < abe_units.size(); ++i) { if (unitflag == abe_units[i].flag)return false; }
		ABEUnit abeu = {};
		abeu.flag = unitflag;
		abeu.place = place;
		abeu.abe = std::make_unique<GL_ABE>();
		abe_units.emplace_back(std::move(abeu));
		return true;
	}
	bool pushVertcomb(std::string unitflag, std::string mask, std::vector<GL_ABE::VaoSetter> vs, int possize, int typesize, unsigned int* es = nullptr, int count = 0) {
		std::unique_lock<std::mutex> lock_th(shader_mutex); 
		for (int i = 0; i < abe_units.size(); ++i) {
			if (unitflag == abe_units[i].flag) {
				abe_units[i].abe->push(mask, vs, possize, typesize, es, count);
				glBindBuffer(GL_ARRAY_BUFFER, 0);
				return true;
			}
		}
		return false;
	}
	
	void pushOpeToQueue(int ope, int place, std::string unitflag, std::string mask = {}, std::vector<GL_ABE::VaoSetter> vs = {}, int possize = 0, int typesize = 0, unsigned int* es = nullptr, int count = 0,
		std::string v = {}, std::string f = {}, std::string g = {}, bool ispath = true) {
		qmsg qm = {};
		qm.kind = ope;
		qm.place = place;
		qm.unitflag = unitflag;
		qm.mask = mask;
		qm.vs = vs;
		qm.possize = possize;
		qm.typesize = typesize;
		qm.es = es;
		qm.count = count;
		qm.v = v;
		qm.f = f;
		qm.g = g;
		qm.ispath = ispath;
		std::unique_lock<std::mutex> lock_th(queue_mutex);
		ctlqueue.push(qm);
	}
	void OpeQueue() {
		std::unique_lock<std::mutex> lock_th(queue_mutex);
		while (!ctlqueue.empty()) {
			qmsg qm = ctlqueue.front();
			ctlqueue.pop();
			bool letsgo = true;
			if (qm.kind == 1) {
				for (int i = 0; i < abe_units.size(); ++i) { 
					if (qm.unitflag == abe_units[i].flag && abe_units[i].place != 2) { if (logs)logs->AddRemind("无法操作非lua线程创建的abe"); letsgo = false; break; }
				}
				if (!letsgo)continue;
				deleteAABE(qm.unitflag);
				pushABE(qm.unitflag, qm.place);
			}
			else if (qm.kind == 2) pushVertcomb(qm.unitflag, qm.mask, qm.vs, qm.possize, qm.typesize, qm.es, qm.count);
			else if (qm.kind == 3) {
				for (int i = 0; i < abe_units.size(); ++i) {
					if (qm.unitflag == abe_units[i].flag && abe_units[i].place != 2) { if (logs)logs->AddRemind("无法操作非lua线程创建的abe"); letsgo = false; continue; }
				}
				if (!letsgo)continue;
				deleteAABE(qm.unitflag);
			}
			else if (qm.kind == 4) {
				if (qm.g.empty()) {
					if (pushShader(qm.unitflag, qm.v.c_str(), qm.f.c_str(), qm.ispath, 2)) { if (logs)logs->AddRemind("着色器创建成功"); }
					else { if (logs)logs->AddRemind("着色器创建失败"); }
				}
				else {
					if (pushShader(qm.unitflag, qm.v.c_str(), qm.g.c_str(), qm.f.c_str(), qm.ispath, 2)) { if (logs)logs->AddRemind("着色器创建成功"); }
					else { if (logs)logs->AddRemind("着色器创建失败"); }
				}
			}
			else if (qm.kind == 5) {
				for (int i = 0; i < shader_units.size(); ++i) {
					if (qm.unitflag == shader_units[i].flag && shader_units[i].place != 2) { if (logs)logs->AddRemind("无法操作非lua线程创建的shader"); letsgo = false; continue; }
				}
				if (!letsgo)continue;
				deleteAShader(qm.unitflag);
			}
		}
	}

	Shader* getShader(std::string flag) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = 0; i < shader_units.size(); ++i) {
			if (flag == shader_units[i].flag) {
				return shader_units[i].shader.get();
			}
		}
		return nullptr;
	}
	GL_ABE* getABE(std::string flag) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = 0; i < abe_units.size(); ++i) {
			if (flag == abe_units[i].flag) {
				return abe_units[i].abe.get();
			}
		}
		return nullptr;
	}
	std::mutex& getMutex() { return shader_mutex; }

	void getBytes_VBO() {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		std::cout << UTG("vbos bytes:") << std::endl;
		for (int i = 0; i < abe_units.size(); ++i) {
			if (abe_units[i].abe) {
				for (int n = 0; n < abe_units[i].abe->draws.size(); ++n) {
					std::cout << abe_units[i].abe->draws[n].vbo.getBytes() << " ";
				}
			}
		}
		std::cout << std::endl;
	}

	void deleteAABE(std::string flag) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = 0; i < abe_units.size(); ++i) {
			if (abe_units[i].flag == flag) {
				abe_units.erase(abe_units.begin() + i);
				break;
			}
		}
	}
	void deleteAShader(std::string flag) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = 0; i < shader_units.size(); ++i) {
			if (shader_units[i].flag == flag) {
				shader_units.erase(shader_units.begin() + i);
				break;
			}
		}
	}
	void clear(int mod = 0) {
		std::unique_lock<std::mutex> lock_th(shader_mutex);
		for (int i = shader_units.size() - 1; i >= 0; --i) {
			if (shader_units[i].place == 2) {
				shader_units.erase(shader_units.begin() + i);
			}
		}
		if (mod == 0) { abe_units.clear(); }
		else if (mod == 1) {
			for (int i = abe_units.size() - 1; i >= 0; --i) {
				if (abe_units[i].place == 2) {
					abe_units.erase(abe_units.begin() + i);
				}
			}
		}
	}
};

struct DrawFlag {
	std::string flag = {};
	PosTypeFlag typeflag = {};
	ShaderKindFlag shaderflag = {};
	int whereget = 0;
};

struct Uniform {
	std::string uniformFlag = {};
	std::string typeFlag = {};

	virtual ~Uniform() = default;
};
template<typename Type>
struct Infor :public Uniform { Type data = {}; };

struct customDrawFlag {
	std::string flag = {};
	int vertexElems = 0;
	PosTypeFlag ptypeflag = {};
	std::string shaderflag = {};
	ShaderKindFlag stypeflag = {};
	std::vector<std::unique_ptr<Uniform>>ufs = {};

	template<typename Type>
	bool push(std::string flag, std::string tflag, Type data) {
		for (int i = 0; i < ufs.size(); ++i) {
			if (ufs[i]->uniformFlag == flag)return false;
		}
		auto infor = std::make_unique<Infor<Type>>();
		infor->uniformFlag = flag;
		infor->typeFlag = tflag;
		infor->data = data;
		ufs.push_back(std::move(infor));
		return true;
	}

	template<typename Type>
	Type get(std::string flag) {
		for (int i = 0; i < ufs.size(); ++i) {
			if (ufs[i]->uniformFlag == flag) {
				Infor<Type>* infor = dynamic_cast<Infor<Type>*>(ufs[i].get());
				if (infor)return infor->data;
			}
		}
		return Type{};
	}

	void del(std::string flag) {
		for (int i = 0; i < ufs.size(); ++i) {
			if (ufs[i]->uniformFlag == flag) {
				ufs.erase(ufs.begin() + i);
				break;
			}
		}
	}
};