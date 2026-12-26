#include"include.h"

void LOGS::AddLog(const std::string& msg) {
	std::unique_lock<std::mutex> lock_th(logs_mutex);
	auto now = std::chrono::system_clock::now();
	int64_t ts = TimePointToMs(now);
	std::string str = {};
	int cnt = 0;
	for (int i = 0; i < msg.size(); ++i) {
		if (msg[i] != '\n')str.push_back(msg[i]);
		else {
			if (cnt == 0)Log.push_back({ str, ts });
			else Log.push_back({ str });
			cnt++;
			str.clear();
		}
	}
	Log.push_back({ str, ts });
	addnew_log = true;
	nclicked_log = true;
	// 限制最大条数，防止爆内存
	while (Log.size() > sfmsg.settings.LOGmaxsize) Log.erase(Log.begin());
}
void LOGS::AddRemind(const std::string& msg) {
	std::unique_lock<std::mutex> lock_th(logs_mutex);
	auto now = std::chrono::system_clock::now();
	int64_t ts = TimePointToMs(now);
	std::string str = {};
	int cnt = 0;
	for (int i = 0; i < msg.size(); ++i) {
		if (msg[i] != '\n')str.push_back(msg[i]);
		else {
			if(cnt==0)Remind.push_back({ str, ts });
			else Remind.push_back({ str });
			cnt++;
			str.clear();
		}
	}
	Remind.push_back({ str, ts });
	addnew_rem = true;
	nclicked_rem = true;
	// 限制最大条数，防止爆内存
	while (Remind.size() > sfmsg.settings.LOGmaxsize) Remind.erase(Remind.begin());
}
void ProjectContext::saveProj(std::string path) {
	json j1;
	mapmod.get(j1);
	std::ofstream outToFile1(path + "mapmod.json");
	if (outToFile1.is_open()) {
		outToFile1 << j1.dump(4);
		outToFile1.close();
	}

	json j2;
	almod.get(j2);
	std::ofstream outToFile2(path + "almod.json");
	if (outToFile2.is_open()) {
		outToFile2 << j2.dump(4);
		outToFile2.close();
	}

	json j3;
	editor.getEditor(j3);
	std::ofstream outToFile3(path + "editor.json");
	if (outToFile3.is_open()) {
		outToFile3 << j3.dump(4);
		outToFile3.close();
	}
	editor.saveall();

	if (sfmsg.settings.LOGvolsave) {
		//logs.SaveLog(editor.editmsgs.projectSavPath);
		logs.SaveRemind(editor.editmsgs.projectSavPath);
	}

	std::string p = path;
	p.pop_back();
	std::filesystem::last_write_time(p, std::filesystem::file_time_type::clock::now());
}
