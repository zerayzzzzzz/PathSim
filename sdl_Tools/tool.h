#pragma once
#include<iostream>
//SDL
#include<SDL3/SDL.h>
//数据结构
#include<vector>
#include<stack>
#include<queue>
#include<string>
//多字符编码转换
#include"UniConv/UniConv.h"
//数学
#include<cmath>
#include<conio.h>
//C++文件读写
#include<sstream>
#include<fstream>
//系统文件操作
#include<filesystem>
#include <chrono>
//线程
#include<thread>
//字符处理
#include <cstdint>

#define GTU GBKtoU8
#define UTG U8toGBK
#define LTU WCHARStoU8
#define UTL U8toWCHARS
#define GTL GBKtoWCHARS
#define LTG WCHARStoGBK

//字符编码转换
std::string GBKtoU8(std::string str);
std::string U8toGBK(std::string str);
std::wstring GBKtoWCHARS(std::string str);
std::string WCHARStoGBK(std::wstring str);
std::wstring U8toWCHARS(std::string str);
std::string WCHARStoU8(std::wstring str);
//坐标
struct RBP {
	int x = 0;
	int y = 0;
	int num = 0;
	//string target = "";
	RBP() {
		x = 0;
		y = 0;
		num = -1;
	}
	RBP(int xt, int yt, int numt) {
		x = xt;
		y = yt;
		num = numt;
	}
	RBP(int xt, int yt) {
		x = xt;
		y = yt;
	}
	bool empty() {
		if (num == -1)return true;
		else return false;
	}
	bool charge(RBP rbp) {
		if (x == rbp.x && y == rbp.y)return true;
		return false;
	}
	void get(RBP rbp) {
		x = rbp.x;
		y = rbp.y;
		num = rbp.num;
	}
	void Save(std::ofstream& ofs) const {
		ofs.write((const char*)&x, sizeof(x));
		ofs.write((const char*)&y, sizeof(y));
		ofs.write((const char*)&num, sizeof(num));
	}
	void Load(std::ifstream& ifs) {
		ifs.read((char*)&x, sizeof(x));
		ifs.read((char*)&y, sizeof(y));
		ifs.read((char*)&num, sizeof(num));
	}

};
struct FRBP {
	float x = 0;
	float y = 0;
	int num = 0;
	//string target = "";
	FRBP() {
		x = 0;
		y = 0;
		num = -1;
	}
	FRBP(float xt, float yt, int numt) {
		x = xt;
		y = yt;
		num = numt;
	}
	FRBP(float xt, float yt) {
		x = xt;
		y = yt;
	}
	bool empty() {
		if (num == -1)return true;
		else return false;
	}
	void Save(std::ofstream& ofs) const {
		ofs.write((const char*)&x, sizeof(x));
		ofs.write((const char*)&y, sizeof(y));
		ofs.write((const char*)&num, sizeof(num));
	}
	void Load(std::ifstream& ifs) {
		ifs.read((char*)&x, sizeof(x));
		ifs.read((char*)&y, sizeof(y));
		ifs.read((char*)&num, sizeof(num));
	}

};

//渲染工具
//SDL绘制png图片
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect, int alpha);
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect);
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect, SDL_FRect rectt);
void Drawpng(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect rect, SDL_FRect rectt, int alpha);
//easyx颜色枚举转换SDL_Color
SDL_Color easyxTosdl(COLORREF color);
//绘制矩形
void Drawrect(SDL_Renderer* rend, RBP start, RBP end, SDL_Color sc, bool unfill);
void Drawrect(SDL_Renderer* rend, SDL_FRect rect, SDL_Color sc, bool unfill);
//绘制可控粗细线条
void Drawline(SDL_Renderer* rend, int size, RBP start, RBP end, SDL_Color color);
//绘制可控粗细矩形方框
void Drawrect_change(SDL_Renderer* rend, int size, int x, int y, int w, int h, SDL_Color color);
//绘制y轴范围内显示的文本
void Draw_portion_y(SDL_Renderer* rend, SDL_Texture* tex, SDL_FRect texrect, SDL_FRect drawrect);
//获得两坐标点间的距离
int getDistance(RBP source_rbp, RBP target_rbp);
//判断两点间距是否在一个自定义区间内
bool chargeDistance(RBP source_rbp, RBP target_rbp, int length_d, int length_s);
//判断两坐标是否相同
bool equalRBP(RBP source_rbp, RBP target_rbp);
//判断一个坐标是否在规定区间内
bool Test_Interval(RBP rbp, RBP LTrbp, int w, int h);
//检测该坐标是否与目标坐标相邻
bool TestNeighbor(RBP rbp, RBP mask);
//检测两坐标单维间距是否大于一个数值
bool TestDistance_Large(RBP r1, RBP r2, int largevalue);

bool equalRBPs(RBP rbp, SDL_FRect rect);

