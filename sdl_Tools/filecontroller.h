#pragma once
#include"tool.h"

//文件名获取工具
class GET_FILE_NAMES {
private:
	std::vector<std::string>filenames = {};
	bool haveTail = false;
	std::string diretory = "";
	std::string cachename = "";
	struct FileItem {
		std::string filename = {};
		std::filesystem::file_time_type createTime = {};
	};
	std::vector<FileItem>fileItemList;//带时间的文件数据
	//获取文件/文件夹创建时间
	static std::filesystem::file_time_type GetFileCreateTime(const std::filesystem::path& filePath);

	//定义在功能函数cpp
	void getFileNames_andtail(std::string diretory);
	void getFileNames_notail(std::string diretory);
	void getFileNames_testandtail(std::string diretory, std::string tail);
	void getFileNames_testnotail(std::string diretory, std::string tail);

	void getFileNames_andtail_andtime(std::string diretory, bool up = true);
	void getFileNames_notail_andtime(std::string diretory, bool up = true);
	void getFileNames_testandtail_andtime(std::string diretory, std::string tail, bool up = true);
	void getFileNames_testnotail_andtime(std::string diretory, std::string tail, bool up = true);

	void getDirectory(std::string dir);
	void getDirectory_andtime(std::string dir, bool up = true);
	void testDirFormat(std::string& dir);
	void testCacheFormat(std::string& cache);
public:
	GET_FILE_NAMES() {};
	GET_FILE_NAMES(std::string dir, std::string tail, bool get_tail);

	void setFilemsg(std::string dir, std::string tail, bool get_tail, int sort = 0);
	void setDirmsg(std::string dir, int sort = 0);

	std::vector<std::string> getFileNames();
	std::vector<std::string> getFilesPath();
	std::string getAnyoneFilename();
	std::string getNowFilename();
	std::filesystem::file_time_type getFileTimetype(int mask);

	void delaFilename(int mask);

	void Clear();

	static std::string getFilename(std::string path);
	static std::string getFiletail(std::string path);
	static std::string getFilepath(std::string path);
	static bool testSameFilename(std::string path, std::string name, std::string tail);
	static bool testSameDirname(std::string path, std::string name);

};
//文件增删改工具类
class FILE_CONTROLLER {
private:
	static void TestFilePath_tail(std::string& path, bool y = true);
public:
	//创建文件夹
	static bool Create_Directory(std::string filePath, std::string fileName = {});
	//递归创建文件夹
	static bool Create_Directory_R(std::string filePath, std::string fileName);
	static bool CreateDirectoryRecursive(const std::string& fullPath);
	//删除文件夹
	static void Delete_Directory(std::string filePath);
	//创建文件
	static void Create_File(std::string path);
	//删除文件
	static void Delete_File(std::string filePath);
	//复制文件
	static void Copy_File(std::string old, std::string _new);
	//检测文件夹是否存在
	static bool TestDir_exist(std::string path);
	//检测文件是否存在
	static bool TestFile_exist(std::string path);
	//检测同名文件并顺位
	static void Test_SamenameFile(std::string& name);
	//文件改名
	static void ReName(std::string old, std::string _new);
};
