#include"include.h"

void CodeEditor::add(std::string kind, std::string name) {
	EditorTab et;
	et.lang = kind;
	et.name = name;
	et.path = editmsgs.projectSavPath;
	et.mod = 2;
	if (kind == "cpp") {
		et.editor.SetColorizerEnable(true);
		et.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
		et.editor.SetText(R"(
#include <iostream>
using namespace std;
int main(){
	cout << "hello!world." << endl;
	return 0;
})");
	}
	else if (kind == "hpp"|| kind == "h") {
		et.editor.SetColorizerEnable(true);
		et.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
		et.editor.SetText(R"(#pragma once)");
	}
	else if (kind == "lua") {
		et.editor.SetColorizerEnable(true);
		et.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::Lua());
		et.isLua = true;
	}
	else if (kind == "vert") {
		et.editor.SetColorizerEnable(false);
		et.editor.SetText(R"(
#version 330 core
layout (location = 0) in vec3 pos;
layout (location = 1) in vec4 color;
out vec4 drawcolor;
uniform mat4 view;
uniform mat4 projection;
void main(){
	gl_Position = projection * view * vec4(pos.x,pos.y,pos.z,1.0f);
	drawcolor = color;
})");
	}
	else if (kind == "geom") {
		et.editor.SetColorizerEnable(false);
		et.editor.SetText(R"(
#version 330 core
void main(){

})");
	}
	else if (kind == "frag") {
		et.editor.SetColorizerEnable(false);
		et.editor.SetText(R"(
#version 330 core
out vec4 fragcolor;
in vec4 drawcolor;
void main (){
	fragcolor = drawcolor;
})");
	}
	else {
		et.editor.SetColorizerEnable(false); // 纯文本，关闭高亮
	}
	// 开启键盘输入
	et.editor.SetHandleKeyboardInputs(true);
	// 开启鼠标输入
	et.editor.SetHandleMouseInputs(true);
	//关闭只读
	et.editor.SetReadOnly(false);
	et.editor.SetTabSize(4);
	tabs.push_back(et);
	actTab = tabs.size() - 1;
	if (logs)logs->AddRemind(editmsgs.Createkind + "文件创建成功");
}
void CodeEditor::load(std::string path) {
	bool ret = false;
	for (int i = 0; i < tabs.size(); ++i) {
		std::string pathwtab = tabs[i].path + tabs[i].name + '.' + tabs[i].lang;
		if (path == pathwtab) {
			ret = true;
			break;
		}
	}
	if (ret) {
		if (logs)logs->AddRemind("该文件已导入，请勿重复导入！");
		return;
	}
	std::string context = "";
	std::ifstream ifs(UTG(path));

	EditorTab et;
	std::string tail = GET_FILE_NAMES::getFiletail(path);
	et.name = GET_FILE_NAMES::getFilename(path);
	et.path = GET_FILE_NAMES::getFilepath(path);

	if (ifs.is_open()) {
		context.assign(std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>());
		ifs.close();

		et.editor.SetText(context);
		et.mod = 1;
		if (tail == "cpp") {
			et.editor.SetColorizerEnable(true);
			et.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
			et.lang = tail;
		}
		else if (tail == "hpp" ) {
			et.editor.SetColorizerEnable(true);
			et.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
			et.lang = "hpp";
		}
		else if(tail == "h") {
			et.editor.SetColorizerEnable(true);
			et.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
			et.lang = "h";
		}
		else if (tail == "lua") {
			et.editor.SetColorizerEnable(true);
			et.editor.SetLanguageDefinition(TextEditor::LanguageDefinition::Lua());
			et.lang = tail;
			et.isLua = true;
		}
		else {
			et.editor.SetColorizerEnable(false); // 纯文本，关闭高亮
			et.lang = tail;
		}
		// 开启键盘输入
		et.editor.SetHandleKeyboardInputs(true);
		// 开启鼠标输入
		et.editor.SetHandleMouseInputs(true);
		//关闭只读
		et.editor.SetReadOnly(false);
		et.editor.SetTabSize(4);

		tabs.push_back(et);
		actTab = tabs.size() - 1;
		if (logs)logs->AddRemind("文件" + et.name + '.' + tail + "已导入");
	}
	else {
		if (logs)logs->AddRemind("文件" + et.name + '.' + tail + "导入失败");
	}
}

void CodeEditor::save() {
	if (tabs.empty() || actTab < 0)return;
	std::string context = tabs[actTab].editor.GetText();
	std::string savpath = UTG(tabs[actTab].path + tabs[actTab].name + '.' + tabs[actTab].lang);
	std::ofstream ofs(savpath);
	if (ofs.is_open()) {
		ofs << context;
		ofs.close();
		if (logs)logs->AddRemind(tabs[actTab].name + '.' + tabs[actTab].lang + "已保存到" + tabs[actTab].path);
		tabs[actTab].isModified = editmsgs.save = false;

		std::string p = editmsgs.projectSavPath;
		p.pop_back();
		std::filesystem::last_write_time(p, std::filesystem::file_time_type::clock::now());
	}
	else {
		if (logs)logs->AddRemind("文件" + tabs[actTab].name + '.' + tabs[actTab].lang + "保存失败：" + savpath);
	}
}
void CodeEditor::saveall() {
	bool saved = true;
	bool asave = false;
	for (int i = 0; i < tabs.size(); ++i) {
		std::string context = tabs[i].editor.GetText();
		std::string savpath = UTG(tabs[i].path + tabs[i].name + '.' + tabs[i].lang);
		std::ofstream ofs(savpath);
		if (ofs.is_open()) {
			ofs << context;
			ofs.close();
			if (logs)logs->AddRemind(tabs[i].name + '.' + tabs[i].lang + "已保存到" + tabs[i].path);
			asave = true;
		}
		else {
			if (logs)logs->AddRemind("文件" + tabs[i].name + '.' + tabs[i].lang + "保存失败：" + savpath);
			saved = false;
		}
	}
	if (saved) {
		if (logs)logs->AddRemind("当前所有文件已保存");
	}
	if (asave) {
		std::string p = editmsgs.projectSavPath;
		p.pop_back();
		std::filesystem::last_write_time(p, std::filesystem::file_time_type::clock::now());
	}
}

std::string CodeEditor::erase() {
	if (tabs.empty() || actTab < 0)return "null";
	std::string name = tabs[actTab].name + '.' + tabs[actTab].lang;
	tabs.erase(tabs.begin() + actTab);
	if (tabs.empty())actTab = -1;
	else actTab = 0;
	return name;
}

void CodeEditor::setEditor(json& j) {
	tabs.clear();
	for (int i = 0; i < j["tabs"].size(); ++i) {
		EditorTab obj;
		obj.name = j["tabs"][i]["name"].get<std::string>();
		obj.path = j["tabs"][i]["path"].get<std::string>();
		obj.lang = j["tabs"][i]["lang"].get<std::string>();
		std::string context = "";
		std::ifstream ifs(UTG(obj.path + obj.name + '.' + obj.lang));
		if (ifs.is_open()) {
			context.assign(std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>());
			ifs.close();
			obj.editor.SetText(context);
		}
		else obj.editor.SetText(R"(--文本载入失败)");
		obj.mod = j["tabs"][i]["mod"].get<int>();
		obj.isModified = j["tabs"][i]["isModified"].get<bool>();
		obj.isLua = j["tabs"][i]["isLua"].get<bool>();
		tabs.push_back(obj);
	}
}
void CodeEditor::getEditor(json& j) {
	json arr_tabs = json::array();
	for (auto& item : tabs) {
		if (item.path == editmsgs.projectSavPath)
			arr_tabs.push_back({ {"name", item.name}, {"path", item.path}, {"mod", item.mod}, {"lang", item.lang}, {"isModified", item.isModified}, {"isLua", item.isLua} });
	}
	j["tabs"] = arr_tabs;
}
void CodeEditor::clear() {
	tabs.clear();
	actTab = -1;
	editmsgs = {};
	inputname = "";
}

void CodeEditor::setFilepath(std::string path) { editmsgs.projectSavPath = path; }

std::string CodeEditor::getTabpath() { return UTG(tabs[actTab].path + tabs[actTab].name + '.' + tabs[actTab].lang); }

void CodeEditor::draw() {
	if (actTab >= 0 && !tabs.empty()) {
		tabs[actTab].editor.Render((tabs[actTab].name + '.' + tabs[actTab].lang).c_str());
		if (tabs[actTab].editor.IsTextChanged())tabs[actTab].isModified = true;
	}
}
