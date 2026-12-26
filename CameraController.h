#pragma once
#include"include.h"
#include <type_traits>

enum class CameraFlags {
	_NULL = 0,
	D3_FPS,
	D2_XZ,
};

struct CameraMsg {
	std::string name = {};
	CameraFlags cf = {};
};

class CameraController {
private:
	struct CameraUnit {
		std::unique_ptr<Camera>camera = nullptr;
		bool use = true;
		int place = 0;//创建位置  1主线程 2lua线程
		CameraFlags cf = {};
		std::string flag = {};
	};
	std::vector<CameraUnit>cameras = {};

	std::mutex camera_mutex;
public:
	bool CreateACamera(CameraFlags cf, std::string flag, int place = 1) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				if (logs)logs->AddRemind("已存在相同标识的相机，当前相机创建失败");
				return false;
			}
		}
		CameraUnit cu = {};
		cu.cf = cf;
		cu.flag = flag;
		if (cf == CameraFlags::D3_FPS) { cu.camera = std::make_unique<Camera_FPS>(); }
		else if (cf == CameraFlags::D2_XZ) { cu.camera = std::make_unique<Camera_2D>(); }
		else { if (logs)logs->AddRemind("错误相机类型标识"); return false; }
		cameras.emplace_back(std::move(cu));
		return true;
	}

	void CameraOn(std::string flag) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		bool found = false;
		for (int i = 0; i < cameras.size(); ++i) {
			cameras[i].use = false;
			if (cameras[i].flag == flag) {
				cameras[i].use = true;
				found = true;
				break;
			}
		}
		if (logs && !found) logs->AddRemind("未找到对应标识的相机:" + flag);
	}

	bool flashCamera(std::string flag, glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f)) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				if (cameras[i].cf == CameraFlags::D3_FPS) {
					auto cam = dynamic_cast<Camera_FPS*>(cameras[i].camera.get());
					if (cam) {
						cam->flashCamera(position, front, up);
						return true;
					}
					else {
						if (logs)logs->AddRemind("相机类型不符，转换失败");
						return false;
					}
				}
				else if (cameras[i].cf == CameraFlags::D2_XZ) {
					auto cam = dynamic_cast<Camera_2D*>(cameras[i].camera.get());
					if (cam) {
						cam->flashCamera(position, up);
						return true;
					}
					else {
						if (logs)logs->AddRemind("相机类型不符，转换失败");
						return false;
					}
				}
				break;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
		return false;
	}

	void flashSize(std::string flag, float halfsize, int winw, int winh) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				if (cameras[i].cf != CameraFlags::D2_XZ) {
					if (logs)logs->AddRemind("相机类型错误:不是CameraFlags::D2_XZ");
					return;
				}
				auto cam = dynamic_cast<Camera_2D*>(cameras[i].camera.get());
				if (cam) {
					cam->flashSize(halfsize, winw, winh);
					return;
				}
				break;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
	}
	void flashZoomRange(std::string flag, glm::vec2 range) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				if (cameras[i].cf != CameraFlags::D2_XZ) {
					if (logs)logs->AddRemind("相机类型错误:不是CameraFlags::D2_XZ");
					return;
				}
				auto cam = dynamic_cast<Camera_2D*>(cameras[i].camera.get());
				if (cam) {
					cam->flashZoomRange(range);
					return;
				}
				break;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
	}
	void flashMotionRange(std::string flag, glm::vec4 range) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				if (cameras[i].cf != CameraFlags::D2_XZ) {
					if (logs)logs->AddRemind("相机类型错误:不是CameraFlags::D2_XZ");
					return;
				}
				auto cam = dynamic_cast<Camera_2D*>(cameras[i].camera.get());
				if (cam) {
					cam->flashMotionRange(range);
					return;
				}
				break;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
	}

	void chargeMouse(std::string flag, SDL_Event& event, float deltaTime, float screenp = 0.0f) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				if (cameras[i].cf == CameraFlags::D3_FPS) {
					auto cam = dynamic_cast<Camera_FPS*>(cameras[i].camera.get());
					if (cam) {
						cam->chargeKeyAndMouse(event,deltaTime);
						return;
					}
					else {
						if (logs)logs->AddRemind("相机类型不符，转换失败");
					}
				}
				else if (cameras[i].cf == CameraFlags::D2_XZ) {
					auto cam = dynamic_cast<Camera_2D*>(cameras[i].camera.get());
					if (cam) {
						cam->chargeKeyAndMouse(event,deltaTime,screenp);
						return;
					}
					else {
						if (logs)logs->AddRemind("相机类型不符，转换失败");
					}
				}
				break;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
	}
	void chargeKeyDown(std::string flag, float deltaTime) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				cameras[i].camera->chargeKeyDown(deltaTime);
				return;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
	}

	glm::vec3 getCoorSys(std::string flag) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				return cameras[i].camera->GetCoorSys();
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
		return {};
	}
	glm::mat4 getView(std::string flag) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				return cameras[i].camera->view;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
		return {};
	}
	glm::mat4 getProj(std::string flag) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				return cameras[i].camera->projection;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
		return {};
	}
	bool getState(std::string flag) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				return cameras[i].use;
			}
		}
		if (logs && !flag.empty())logs->AddRemind("未找到对应标识的相机:" + flag);
		return false;
	}
	std::string getOnCamera() {
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].use)return cameras[i].flag;
		}
		return {};
	}
	CameraFlags getFlag(std::string flag) {
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag)return cameras[i].cf;
		}
		return CameraFlags::_NULL;
	}
	template<typename CamT>
	CamT* getCamera(std::string flag) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				auto cam = dynamic_cast<CamT*>(cameras[i].camera.get());
				if (!cam) {
					if (logs)logs->AddRemind("相机类型不符，转换失败");
					return nullptr;
				}
				else return cam;
			}
		}
		if (logs)logs->AddRemind("未找到对应标识的相机:" + flag);
		return {};
	}

	void flashCameraMats(std::string flag) {
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				if (cameras[i].cf == CameraFlags::D2_XZ) {
					getCamera<Camera_2D>(flag)->SetView();
					getCamera<Camera_2D>(flag)->SetProj_ortho(wins.DRAW.w, wins.DRAW.h);
				}
				else if (cameras[i].cf == CameraFlags::D3_FPS) {
					getCamera<Camera_FPS>(flag)->SetView();
					getCamera<Camera_FPS>(flag)->SetProj_pers(wins.DRAW.w, wins.DRAW.h);
				}
			}
		}
	}
	void deleteACamera(std::string flag) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		bool ok = false;
		for (int i = 0; i < cameras.size(); ++i) {
			if (cameras[i].flag == flag) {
				ok = true;
				cameras.erase(cameras.begin() + i);
				break;
			}
		}
		if (logs && !ok) logs->AddRemind("未找到对应标识的相机:" + flag);
	}
	void clear(int mod = 0) {
		std::unique_lock<std::mutex> lock_th(camera_mutex);
		if (mod == 0) { cameras.clear(); }
		else if (mod == 1) {
			for (int i = cameras.size() - 1; i >= 0; --i) {
				if (cameras[i].place == 2) {
					cameras.erase(cameras.begin() + i);
				}
			}
			lock_th.unlock();
			CameraOn("cam");
		}
	}
};