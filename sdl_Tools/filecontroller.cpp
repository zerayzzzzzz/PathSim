#pragma once
#include"filecontroller.h"
//文件名获取器函数实现
std::filesystem::file_time_type GET_FILE_NAMES::GetFileCreateTime(const std::filesystem::path& filePath) {
    HANDLE hFile = CreateFileW(
        filePath.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    std::filesystem::file_time_type ret{};
    if (hFile != INVALID_HANDLE_VALUE)
    {
        FILETIME createFt, accessFt, writeFt;
        GetFileTime(hFile, &createFt, &accessFt, &writeFt);
        CloseHandle(hFile);

        ULARGE_INTEGER uli;
        uli.LowPart = createFt.dwLowDateTime;
        uli.HighPart = createFt.dwHighDateTime;

        // 标准100纳秒周期，严格匹配FILETIME定义
        using FileTick = std::chrono::duration<uint64_t, std::ratio<1, 10000000>>;
        // 直接用数值构造file_time_type，绕开file_clock报错
        ret = std::filesystem::file_time_type(FileTick(uli.QuadPart));
    }
    return ret;
}

void GET_FILE_NAMES::testDirFormat(std::string& dir) {
    bool just = false;
    bool against = false;
    for (char c : dir) {
        if (c == '/') {
            just = true;
            break;
        }
        else if (c == '\\') {
            against = true;
            break;
        }
    }
    if (dir[dir.size() - 1] != '/' && dir[dir.size() - 1] != '\\') {
        if (just) {
            dir = dir + '/';
        }
        else if (against) {
            dir = dir + '\\';
        }
    }
}
void GET_FILE_NAMES::testCacheFormat(std::string& cache) {
    for (int i = cache.size() - 1; i >= 0; --i) {
        if (cache[i] == '.') {
            cache.pop_back();
            break;
        }
        cache.pop_back();
    }
}

void GET_FILE_NAMES::getDirectory(std::string dir) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (entry.is_directory()/*//是否是文件夹*/ && FILE_CONTROLLER::TestDir_exist(GTU(dir + '/' + entry.path().filename().string()))) {
            std::string path = dir + '/' + GTU(entry.path().filename().string());
            if (FILE_CONTROLLER::TestDir_exist(path)) filenames.emplace_back(entry.path().filename().string());
        }
    }
}
void GET_FILE_NAMES::getDirectory_andtime(std::string dir, bool up) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (entry.is_directory()/*//是否是文件夹*/ && FILE_CONTROLLER::TestDir_exist(GTU(dir + '/' + entry.path().filename().string()))) {
            std::string path = dir + '/' + GTU(entry.path().filename().string());
            if (FILE_CONTROLLER::TestDir_exist(path)) {
                std::string folderName = entry.path().filename().string();
                // 存入名称+创建时间
                FileItem info;
                info.filename = folderName;
                info.createTime = GetFileCreateTime(entry.path());
                fileItemList.push_back(info);
            }
        }
    }
    if (up) std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime < b.createTime; });
    else std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime > b.createTime; });

    for (const auto& item : fileItemList) { filenames.emplace_back(item.filename); }
}

void GET_FILE_NAMES::getFileNames_andtail(std::string diretory) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file()/*是否是文件*/ && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            filenames.emplace_back(entry.path().filename().string());//含后缀
        }
    }
}
void GET_FILE_NAMES::getFileNames_notail(std::string diretory) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file() && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            filenames.emplace_back(entry.path().stem().string());//不含后缀
        }
    }
}
void GET_FILE_NAMES::getFileNames_testandtail(std::string diretory, std::string tail) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file() && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            auto ext = entry.path().extension().string();//仅后缀
            if (ext == tail) filenames.emplace_back(entry.path().filename().string());
        }
    }
}
void GET_FILE_NAMES::getFileNames_testnotail(std::string diretory, std::string tail) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file() && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            auto ext = entry.path().extension().string();//仅后缀
            if (ext == tail) filenames.emplace_back(entry.path().stem().string());
        }
    }
}

void GET_FILE_NAMES::getFileNames_andtail_andtime(std::string diretory, bool up) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file()/*是否是文件*/ && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            std::string name = entry.path().filename().string();//含后缀
            FileItem info;
            info.filename = name;
            //info.createTime = std::filesystem::last_write_time(entry);
            info.createTime = GetFileCreateTime(entry.path());
            fileItemList.push_back(info);
        }
    }
    //升序：旧文件在前（最先创建 → 最后创建）
    if (up) std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime < b.createTime; });
    //降序：新文件在前
    else std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime > b.createTime; });

    //把排序完毕的文件名回填进filenames
    for (const auto& item : fileItemList) { filenames.emplace_back(item.filename); }
}
void GET_FILE_NAMES::getFileNames_notail_andtime(std::string diretory, bool up) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file() && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            std::string name = entry.path().stem().string();//含后缀
            FileItem info;
            info.filename = name;
            info.createTime = GetFileCreateTime(entry.path());
            fileItemList.push_back(info);
        }
    }
    if (up) std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime < b.createTime; });
    else std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime > b.createTime; });

    for (const auto& item : fileItemList) { filenames.emplace_back(item.filename); }
}
void GET_FILE_NAMES::getFileNames_testandtail_andtime(std::string diretory, std::string tail, bool up) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file() && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            auto ext = entry.path().extension().string();//仅后缀
            if (ext == tail) {
                std::string name = entry.path().filename().string();//含后缀
                FileItem info;
                info.filename = name;
                info.createTime = GetFileCreateTime(entry.path());
                fileItemList.push_back(info);
            }
        }
    }
    if (up) std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime < b.createTime; });
    else std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime > b.createTime; });

    for (const auto& item : fileItemList) { filenames.emplace_back(item.filename); }
}
void GET_FILE_NAMES::getFileNames_testnotail_andtime(std::string diretory, std::string tail, bool up) {
    for (const auto& entry : std::filesystem::directory_iterator(diretory)) {
        if (entry.is_regular_file() && FILE_CONTROLLER::TestFile_exist(GTU(diretory + '/' + entry.path().filename().string()))) {
            auto ext = entry.path().extension().string();//仅后缀
            if (ext == tail) {
                std::string name = entry.path().stem().string();//含后缀
                FileItem info;
                info.filename = name;
                info.createTime = GetFileCreateTime(entry.path());
                fileItemList.push_back(info);
            }
        }
    }
    if (up) std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime < b.createTime; });
    else std::sort(fileItemList.begin(), fileItemList.end(), [](const FileItem& a, const FileItem& b) { return a.createTime > b.createTime; });

    for (const auto& item : fileItemList) { filenames.emplace_back(item.filename); }
}

GET_FILE_NAMES::GET_FILE_NAMES(std::string dir, std::string tail, bool get_tail) {
    filenames = {};
    dir = UTG(dir);
    if (get_tail) {
        if (tail.empty())getFileNames_andtail(dir);
        else getFileNames_testandtail(dir, tail);
    }
    else {
        if (tail.empty())getFileNames_notail(dir);
        else getFileNames_testnotail(dir, tail);
    }
    haveTail = get_tail;
    diretory = dir;
    testDirFormat(diretory);
    cachename = "";
}
void GET_FILE_NAMES::setFilemsg(std::string dir, std::string tail, bool get_tail, int sort) {
    filenames.clear();
    dir = UTG(dir);
    if (get_tail) {
        if (sort) {
            if (sort == 1) {
                if (tail.empty())getFileNames_andtail_andtime(dir, true);
                else getFileNames_testandtail_andtime(dir, tail, true);
            }
            else if (sort == 2) {
                if (tail.empty())getFileNames_andtail_andtime(dir, false);
                else getFileNames_testandtail_andtime(dir, tail, false);
            }
            else {
                if (tail.empty())getFileNames_andtail(dir);
                else getFileNames_testandtail(dir, tail);
            }
        }
        else {
            if (tail.empty())getFileNames_andtail(dir);
            else getFileNames_testandtail(dir, tail);
        }
    }
    else {
        if (sort) {
            if (sort == 1) {
                if (tail.empty())getFileNames_notail_andtime(dir, true);
                else getFileNames_testnotail_andtime(dir, tail, true);
            }
            else if (sort == 2) {
                if (tail.empty())getFileNames_notail_andtime(dir, false);
                else getFileNames_testnotail_andtime(dir, tail, false);
            }
            else {
                if (tail.empty())getFileNames_notail(dir);
                else getFileNames_testnotail(dir, tail);
            }
        }
        else {
            if (tail.empty())getFileNames_notail(dir);
            else getFileNames_testnotail(dir, tail);
        }
    }
    haveTail = get_tail;
    diretory = dir;
    testDirFormat(diretory);
    cachename = "";
}
void GET_FILE_NAMES::setDirmsg(std::string dir, int sort) {
    dir = UTG(dir);
    filenames = {};
    if (sort) {
        if (sort == 1) getDirectory_andtime(dir, true);
        else if (sort == 2) getDirectory_andtime(dir, false);
        else getDirectory(dir);
    }
    else getDirectory(dir);
    diretory = dir;
    testDirFormat(diretory);
    cachename = "";
}

std::vector<std::string> GET_FILE_NAMES::getFileNames() { return filenames; }
std::vector<std::string> GET_FILE_NAMES::getFilesPath() {
    std::vector<std::string>filepaths = {};
    for (std::string str : filenames) {
        std::string strt = diretory + str;
        filepaths.emplace_back((strt));
    }
    return filepaths;
}
std::string GET_FILE_NAMES::getAnyoneFilename() {
    if (filenames.empty())return {};
    srand((unsigned int)time(NULL));
    cachename = (filenames[rand() % filenames.size()]);
    std::string str = (diretory + cachename);
    if (haveTail)testCacheFormat(cachename);
    return (str);
}
std::string GET_FILE_NAMES::getNowFilename() { return (cachename); }
std::filesystem::file_time_type GET_FILE_NAMES::getFileTimetype(int mask) {
    return fileItemList[mask].createTime;
}

void GET_FILE_NAMES::Clear() {
    filenames = {};
    fileItemList = {};
    diretory = {};
    cachename = {};
    haveTail = false;
}

void GET_FILE_NAMES::delaFilename(int mask) {
    filenames.erase(filenames.begin() + mask);
    if (!fileItemList.empty()) fileItemList.erase(fileItemList.begin() + mask);
}

std::string GET_FILE_NAMES::getFilename(std::string path) {
    std::string name = path;
    bool del = true;
    for (int i = name.size() - 1; i >= 0; --i) {
        if (name[i] == '.') {
            name.erase(name.begin() + i);
            del = false;
            continue;
        }
        if (name[i] == '/' || name[i] == '\\')del = true;
        if (del)name.erase(name.begin() + i);
    }
    return name;
}
std::string GET_FILE_NAMES::getFiletail(std::string path) {
    std::string tail = path;
    bool del = false;
    for (int i = tail.size() - 1; i >= 0; --i) {
        if (tail[i] == '.')del = true;
        if (del)tail.erase(tail.begin() + i);
    }
    return tail;
}
std::string GET_FILE_NAMES::getFilepath(std::string path) {
    std::string tail = path;
    for (int i = tail.size() - 1; i >= 0; --i) {
        if (tail[i] == '/' || tail[i] == '\\')break;
        tail.erase(tail.begin() + i);
    }
    return tail;
}
bool GET_FILE_NAMES::testSameFilename(std::string path, std::string name, std::string tail) {
    std::vector<std::string>names = {};
    for (const auto& entry : std::filesystem::directory_iterator(path)) {
        if (entry.is_regular_file() && FILE_CONTROLLER::TestFile_exist(GTU(path + entry.path().filename().string()))) {
            auto ext = entry.path().extension().string();//仅后缀
            if (ext == tail) names.emplace_back(entry.path().filename().string());
        }
    }
    for (std::string& fname : names) {
        if (fname == name)return true;
    }
    return false;
}
bool GET_FILE_NAMES::testSameDirname(std::string path, std::string name) {
    std::vector<std::string>names = {};
    for (const auto& entry : std::filesystem::directory_iterator(path)) {
        if (entry.is_directory()/*//是否是文件夹*/ && FILE_CONTROLLER::TestDir_exist(GTU(path + entry.path().filename().string()))) {
            std::string path = path + GTU(entry.path().filename().string());
            if (FILE_CONTROLLER::TestDir_exist(path)) names.emplace_back(entry.path().filename().string());
        }
    }
    for (std::string& fname : names) {
        if (fname == name)return true;
    }
    return false;
}



//文件操作器函数实例
void FILE_CONTROLLER::TestFilePath_tail(std::string& path, bool y) {
    if (!y) {
        if (path.back() == '\\' || path.back() == '/') {
            path.pop_back();
        }
    }
    else {
        if (path.back() != '\\' && path.back() != '/') {
            path = path + '/';
        }
    }
}
//创建文件夹
bool FILE_CONTROLLER::Create_Directory(std::string filePath, std::string fileName) {
    if (!fileName.empty()) {
        if (TestDir_exist(filePath + fileName))return false;
        TestFilePath_tail(filePath);
        CreateDirectoryA(UTG(filePath + fileName).c_str(), NULL);
        return true;
    }
    else {
        if (TestDir_exist(filePath))return false;
        TestFilePath_tail(filePath, false);
        CreateDirectoryA(UTG(filePath).c_str(), NULL);
        return true;
    }
}
//递归创建文件夹到目标文件夹
bool FILE_CONTROLLER::Create_Directory_R(std::string filePath, std::string fileName) {
    std::string fullPath;
    if (!fileName.empty()) {
        TestFilePath_tail(filePath);
        fullPath = filePath + fileName;
        if (TestDir_exist(fullPath)) return false;
        bool ok = CreateDirectoryRecursive(UTG(fullPath));
        return ok;
    }
    else {
        TestFilePath_tail(filePath, false);
        fullPath = filePath;
        if (TestDir_exist(fullPath)) return false;
        bool ok = CreateDirectoryRecursive(UTG(fullPath));
        return ok;
    }
}

bool FILE_CONTROLLER::CreateDirectoryRecursive(const std::string& fullPath) {
    if (TestDir_exist(fullPath)) return true;

    size_t pos = fullPath.find_last_of("\\/");
    // 防止根目录死递归：找不到分隔符，直接停止
    if (pos == std::string::npos) return false;

    std::string parent = fullPath.substr(0, pos);
    // 递归创建父目录
    CreateDirectoryRecursive(parent);
    // 创建当前目录
    return CreateDirectoryA(fullPath.c_str(), NULL) != 0;
}
//删除文件夹
void FILE_CONTROLLER::Delete_Directory(std::string filePath) {
    if (!TestDir_exist(filePath))return;
    filePath = UTG(filePath);
    TestFilePath_tail(filePath, false);
    if (std::filesystem::is_directory(filePath)) {
        std::filesystem::remove_all(filePath);
    }
}
//创建文件
void FILE_CONTROLLER::Create_File(std::string path) {
    if (TestFile_exist(path))return;
    std::ofstream out(UTG(path));
    if (!out.is_open())return;
    out.flush();
    out.close();
}
//删除文件
void FILE_CONTROLLER::Delete_File(std::string filePath) {
    if (TestFile_exist(filePath)) {
        filePath = UTG(filePath);
        TestFilePath_tail(filePath, false);
        std::filesystem::remove(filePath);
    }
}
//复制文件
void FILE_CONTROLLER::Copy_File(std::string old, std::string _new) {
    old = UTG(old);
    _new = UTG(_new);
    std::filesystem::copy(old, _new, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
}
//检测文件夹是否存在
bool FILE_CONTROLLER::TestDir_exist(std::string path) {
    path = UTG(path);
    return std::filesystem::exists(path) && std::filesystem::is_directory(path);
}
//检测文件是否存在
bool FILE_CONTROLLER::TestFile_exist(std::string path) {
    path = UTG(path);
    return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
}
//检测同名文件并顺位
void FILE_CONTROLLER::Test_SamenameFile(std::string& name) {
    int size = name.size();
    int num = 1;
    while (TestFile_exist(name)) {
        if (name.size() == size)name += std::to_string(num);
        else {
            while (name.size() > size)
                name.pop_back();
            name += std::to_string(num);
        }
        num++;
    }
}
//文件改名
void FILE_CONTROLLER::ReName(std::string old, std::string _new) {
    if (TestDir_exist(old) || TestFile_exist(old)) {
        if (!TestDir_exist(_new) && !TestFile_exist(_new)) std::filesystem::rename(UTG(old), UTG(_new));
    }
}
