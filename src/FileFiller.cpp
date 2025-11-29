#include "FileFiller.h"
#include <random>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <chrono>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <conio.h>  // 添加这个头文件以支持 _kbhit 和 _getch
#endif

namespace fs = std::filesystem;

FileFiller::FileFiller() {
    // 初始化历史文件路径
    historyFilePath = "filefiller_history.txt";
    loadHistory();
    addLog("INFO", "FileFiller 初始化完成");
}

FileFiller::~FileFiller() {
    saveHistory();
}

std::string FileFiller::createFiles(const std::string& directory, const std::string& extension,
                                   long long fileSize, int fileCount, const std::string& fileNamePrefix) {
    std::string operationId = generateGuid();
    std::vector<std::string> createdFiles;
    
    try {
        // 确保目录存在
        if (!fs::exists(directory)) {
            fs::create_directories(directory);
            addLog("INFO", "创建目录: " + directory);
        }
        
        for (int i = 1; i <= fileCount; i++) {
            std::string fileName = fileNamePrefix + "_" + std::to_string(i) + extension;
            std::string fullPath = directory + "/" + fileName;
            
            // 创建文件
            std::ofstream file(fullPath, std::ios::binary);
            if (file.is_open()) {
                if (fileSize > 0) {
                    // 写入数据以确保文件被实际创建
                    std::vector<char> buffer(std::min(fileSize, 4096LL), 0);
                    long long remaining = fileSize;
                    
                    while (remaining > 0) {
                        long long toWrite = std::min(remaining, 4096LL);
                        file.write(buffer.data(), toWrite);
                        remaining -= toWrite;
                    }
                }
                file.close();
                
                // 设置文件大小
                std::filesystem::resize_file(fullPath, fileSize);
                
                createdFiles.push_back(fullPath);
                addLog("INFO", "创建文件: " + fullPath + " 大小: " + std::to_string(fileSize) + " 字节");
            } else {
                throw std::runtime_error("无法创建文件: " + fullPath);
            }
        }
        
        // 记录操作到历史
        FileOperation operation;
        operation.id = operationId;
        operation.timestamp = std::chrono::system_clock::now();
        operation.directory = directory;
        operation.extension = extension;
        operation.fileSize = fileSize;
        operation.fileCount = fileCount;
        operation.fileNamePrefix = fileNamePrefix;
        operation.createdFiles = createdFiles;
        
        history.push_back(operation);
        saveHistory();
        
        addLog("INFO", "操作 " + operationId + " 完成，共创建 " + std::to_string(fileCount) + " 个文件");
        
        return operationId;
    }
    catch (const std::exception& ex) {
        // 如果在创建过程中出现错误，尝试删除已创建的文件
        for (const auto& file : createdFiles) {
            try {
                if (fs::exists(file)) {
                    fs::remove(file);
                    addLog("WARN", "清理文件: " + file);
                }
            }
            catch (const std::exception& cleanupEx) {
                addLog("ERROR", "清理文件失败 " + file + ": " + cleanupEx.what());
            }
        }
        
        addLog("ERROR", "创建文件失败: " + std::string(ex.what()));
        throw;
    }
}

std::string FileFiller::createAutoFillFiles(const std::string& directory, const std::string& extension,
                                          long long fileSize, const std::string& fileNamePrefix) {
    std::string operationId = generateGuid();
    std::vector<std::string> createdFiles;
    
    try {
        // 确保目录存在
        if (!fs::exists(directory)) {
            fs::create_directories(directory);
            addLog("INFO", "创建目录: " + directory);
        }
        
        int fileCount = 0;
        bool running = true;
        
        // 检查用户是否想要停止
        auto checkStopRequested = []() -> bool {
#ifdef _WIN32
            // 检查控制台输入缓冲区是否有按键
            if (_kbhit()) {
                int key = _getch();
                // F3键或Ctrl+C
                if (key == 0x72 || key == 0x03) {  // F3 = 0x72, Ctrl+C = 0x03
                    return true;
                }
            }
#endif
            return false;
        };
        
        while (running) {
            fileCount++;
            
            // 检查是否需要停止
            if (checkStopRequested()) {
                addLog("INFO", "用户请求停止全自动填充");
                break;
            }
            
            std::string fileName = fileNamePrefix + "_" + std::to_string(fileCount) + extension;
            std::string fullPath = directory + "/" + fileName;
            
            try {
                // 创建文件
                std::ofstream file(fullPath, std::ios::binary);
                if (file.is_open()) {
                    if (fileSize > 0) {
                        // 写入数据以确保文件被实际创建
                        std::vector<char> buffer(std::min(fileSize, 4096LL), 0);
                        long long remaining = fileSize;
                        
                        while (remaining > 0) {
                            long long toWrite = std::min(remaining, 4096LL);
                            file.write(buffer.data(), toWrite);
                            // 检查写入是否成功
                            if (file.fail()) {
                                throw std::runtime_error("写入文件失败");
                            }
                            remaining -= toWrite;
                        }
                    }
                    file.close();
                    
                    // 设置文件大小
                    std::filesystem::resize_file(fullPath, fileSize);
                    
                    createdFiles.push_back(fullPath);
                    
                    // 每创建10个文件记录一次日志
                    if (fileCount % 10 == 0) {
                        addLog("INFO", "已创建 " + std::to_string(fileCount) + " 个文件");
                    }
                } else {
                    throw std::runtime_error("无法创建文件: " + fullPath);
                }
            }
            catch (const std::exception& ex) {
                addLog("ERROR", "创建文件失败: " + std::string(ex.what()));
                // 磁盘空间不足或其他错误，跳出循环
                break;
            }
        }
        
        // 记录操作到历史
        FileOperation operation;
        operation.id = operationId;
        operation.timestamp = std::chrono::system_clock::now();
        operation.directory = directory;
        operation.extension = extension;
        operation.fileSize = fileSize;
        operation.fileCount = fileCount;
        operation.fileNamePrefix = fileNamePrefix;
        operation.createdFiles = createdFiles;
        
        history.push_back(operation);
        saveHistory();
        
        addLog("INFO", "全自动填充操作 " + operationId + " 完成，共创建 " + std::to_string(fileCount) + " 个文件");
        
        return operationId;
    }
    catch (const std::exception& ex) {
        // 如果在创建过程中出现错误，尝试删除已创建的文件
        for (const auto& file : createdFiles) {
            try {
                if (fs::exists(file)) {
                    fs::remove(file);
                    addLog("WARN", "清理文件: " + file);
                }
            }
            catch (const std::exception& cleanupEx) {
                addLog("ERROR", "清理文件失败 " + file + ": " + cleanupEx.what());
            }
        }
        
        addLog("ERROR", "全自动填充失败: " + std::string(ex.what()));
        throw;
    }
}

bool FileFiller::undoOperation(const std::string& operationId) {
    auto it = std::find_if(history.begin(), history.end(),
        [&operationId](const FileOperation& op) { return op.id == operationId; });
    
    if (it == history.end()) {
        addLog("ERROR", "未找到操作 " + operationId);
        return false;
    }
    
    // 删除创建的文件
    int deletedCount = 0;
    for (const auto& filePath : it->createdFiles) {
        try {
            if (fs::exists(filePath)) {
                fs::remove(filePath);
                deletedCount++;
                addLog("INFO", "删除文件: " + filePath);
            }
        }
        catch (const std::exception& ex) {
            addLog("ERROR", "删除文件失败 " + filePath + ": " + ex.what());
            throw std::runtime_error("无法删除文件 " + filePath + ": " + ex.what());
        }
    }
    
    // 从历史中移除操作
    history.erase(it);
    saveHistory();
    
    addLog("INFO", "操作 " + operationId + " 已撤销，共删除 " + std::to_string(deletedCount) + " 个文件");
    return true;
}

const std::vector<FileOperation>& FileFiller::getHistory() const {
    return history;
}

const std::vector<LogEntry>& FileFiller::getAllLogs() const {
    return logs;
}

std::string FileFiller::createFilesByTotalSize(const std::string& directory, const std::string& extension,
                                              const std::string& totalSizeInput, const std::string& fileNamePrefix) {
    long long totalSizeInBytes;
    if (!parseSizeString(totalSizeInput, totalSizeInBytes)) {
        throw std::runtime_error("无效的大小格式。请使用类似 1GB, 500MB, 100KB 的格式。");
    }
    
    const long long DEFAULT_FILE_SIZE = 100 * 1024; // 100KB
    long long fileCount = totalSizeInBytes / DEFAULT_FILE_SIZE;
    long long remainingBytes = totalSizeInBytes % DEFAULT_FILE_SIZE;
    
    // 如果有余数，需要额外创建一个文件
    if (remainingBytes > 0) {
        fileCount++;
    }
    
    return createFiles(directory, extension, DEFAULT_FILE_SIZE, static_cast<int>(fileCount), fileNamePrefix);
}

bool FileFiller::parseSizeString(const std::string& sizeString, long long& sizeInBytes) {
    sizeInBytes = 0;
    std::string upperSizeString = toUpperCase(sizeString);
    
    try {
        if (stringEndsWith(upperSizeString, "GB")) {
            double value = std::stod(upperSizeString.substr(0, upperSizeString.length() - 2));
            sizeInBytes = static_cast<long long>(value * 1024 * 1024 * 1024);
        }
        else if (stringEndsWith(upperSizeString, "MB")) {
            double value = std::stod(upperSizeString.substr(0, upperSizeString.length() - 2));
            sizeInBytes = static_cast<long long>(value * 1024 * 1024);
        }
        else if (stringEndsWith(upperSizeString, "KB")) {
            double value = std::stod(upperSizeString.substr(0, upperSizeString.length() - 2));
            sizeInBytes = static_cast<long long>(value * 1024);
        }
        else if (stringEndsWith(upperSizeString, "B")) {
            double value = std::stod(upperSizeString.substr(0, upperSizeString.length() - 1));
            sizeInBytes = static_cast<long long>(value);
        }
        else {
            // 默认认为是字节
            sizeInBytes = std::stoll(upperSizeString);
        }
        
        return true;
    }
    catch (...) {
        return false;
    }
}

void FileFiller::addLog(const std::string& level, const std::string& message) {
#ifdef _WIN32
    // 在Windows上设置控制台支持UTF-8
    static bool initialized = false;
    if (!initialized) {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        initialized = true;
    }
#endif
    
    LogEntry logEntry;
    logEntry.timestamp = std::chrono::system_clock::now();
    logEntry.level = level;
    logEntry.message = message;
    
    logs.push_back(logEntry);
}

void FileFiller::saveHistory() {
    try {
#ifdef _WIN32
        // 在Windows上以UTF-8模式打开文件
        FILE* fp;
        if (fopen_s(&fp, historyFilePath.c_str(), "w, ccs=UTF-8") != 0) {
            fp = nullptr;
        }
        if (fp) {
            for (const auto& op : history) {
                // 写入操作信息
                fwprintf(fp, L"ID:%s\n", op.id.c_str());
                fwprintf(fp, L"TIMESTAMP:%lld\n", std::chrono::duration_cast<std::chrono::milliseconds>(
                    op.timestamp.time_since_epoch()).count());
                fwprintf(fp, L"DIRECTORY:%s\n", op.directory.c_str());
                fwprintf(fp, L"EXTENSION:%s\n", op.extension.c_str());
                fwprintf(fp, L"FILESIZE:%lld\n", op.fileSize);
                fwprintf(fp, L"FILECOUNT:%d\n", op.fileCount);
                fwprintf(fp, L"PREFIX:%s\n", op.fileNamePrefix.c_str());
                fwprintf(fp, L"FILECOUNT:%zu\n", op.createdFiles.size());
                
                // 写入文件列表
                for (const auto& filePath : op.createdFiles) {
                    fwprintf(fp, L"FILE:%s\n", filePath.c_str());
                }
                
                fwprintf(fp, L"END_OPERATION\n");
            }
            fclose(fp);
            return;
        }
#endif
        
        // 原始方法（非Windows或Windows下fopen_s失败时）
        std::ofstream file(historyFilePath);
        if (file.is_open()) {
            for (const auto& op : history) {
                // 写入操作信息
                file << "ID:" << op.id << "\n";
                file << "TIMESTAMP:" << std::chrono::duration_cast<std::chrono::milliseconds>(
                    op.timestamp.time_since_epoch()).count() << "\n";
                file << "DIRECTORY:" << op.directory << "\n";
                file << "EXTENSION:" << op.extension << "\n";
                file << "FILESIZE:" << op.fileSize << "\n";
                file << "FILECOUNT:" << op.fileCount << "\n";
                file << "PREFIX:" << op.fileNamePrefix << "\n";
                file << "FILECOUNT:" << op.createdFiles.size() << "\n";
                
                // 写入文件列表
                for (const auto& filePath : op.createdFiles) {
                    file << "FILE:" << filePath << "\n";
                }
                
                file << "END_OPERATION\n";
            }
            file.close();
        }
    }
    catch (const std::exception& ex) {
        addLog("ERROR", "保存历史记录失败: " + std::string(ex.what()));
    }
}

void FileFiller::loadHistory() {
    try {
        if (fs::exists(historyFilePath)) {
#ifdef _WIN32
            // 在Windows上以UTF-8模式读取文件
            FILE* fp;
            if (fopen_s(&fp, historyFilePath.c_str(), "r, ccs=UTF-8") != 0) {
                fp = nullptr;
            }
            if (fp) {
                history.clear();
                wchar_t line_buf[1024];
                
                while (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                    // 移除换行符
                    wchar_t* newline = wcschr(line_buf, L'\n');
                    if (newline) *newline = L'\0';
                    
                    std::wstring line(line_buf);
                    if (line == L"END_OPERATION") {
                        continue;
                    }
                    
                    if (line.substr(0, 3) == L"ID:") {
                        FileOperation op;
                        op.id = std::string(line.begin()+3, line.end());
                        
                        // 读取其他字段
                        if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                            wchar_t* newline = wcschr(line_buf, L'\n');
                            if (newline) *newline = L'\0';
                            std::wstring ts_line(line_buf);
                            
                            if (ts_line.substr(0, 10) == L"TIMESTAMP:") {
                                auto timestamp = std::stoll(std::wstring(ts_line.begin()+10, ts_line.end()));
                                op.timestamp = std::chrono::system_clock::time_point(
                                    std::chrono::milliseconds(timestamp));
                            }
                        }
                        
                        if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                            wchar_t* newline = wcschr(line_buf, L'\n');
                            if (newline) *newline = L'\0';
                            std::wstring dir_line(line_buf);
                            
                            if (dir_line.substr(0, 10) == L"DIRECTORY:") {
                                op.directory = std::string(dir_line.begin()+10, dir_line.end());
                            }
                        }
                        
                        if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                            wchar_t* newline = wcschr(line_buf, L'\n');
                            if (newline) *newline = L'\0';
                            std::wstring ext_line(line_buf);
                            
                            if (ext_line.substr(0, 10) == L"EXTENSION:") {
                                op.extension = std::string(ext_line.begin()+10, ext_line.end());
                            }
                        }
                        
                        if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                            wchar_t* newline = wcschr(line_buf, L'\n');
                            if (newline) *newline = L'\0';
                            std::wstring fs_line(line_buf);
                            
                            if (fs_line.substr(0, 9) == L"FILESIZE:") {
                                op.fileSize = std::stoll(std::wstring(fs_line.begin()+9, fs_line.end()));
                            }
                        }
                        
                        if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                            wchar_t* newline = wcschr(line_buf, L'\n');
                            if (newline) *newline = L'\0';
                            std::wstring fc_line(line_buf);
                            
                            if (fc_line.substr(0, 10) == L"FILECOUNT:") {
                                op.fileCount = std::stoi(std::wstring(fc_line.begin()+10, fc_line.end()));
                            }
                        }
                        
                        if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                            wchar_t* newline = wcschr(line_buf, L'\n');
                            if (newline) *newline = L'\0';
                            std::wstring prefix_line(line_buf);
                            
                            if (prefix_line.substr(0, 7) == L"PREFIX:") {
                                op.fileNamePrefix = std::string(prefix_line.begin()+7, prefix_line.end());
                            }
                        }
                        
                        // 读取文件数量
                        int fileCount = 0;
                        if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                            wchar_t* newline = wcschr(line_buf, L'\n');
                            if (newline) *newline = L'\0';
                            std::wstring fc_line(line_buf);
                            
                            if (fc_line.substr(0, 10) == L"FILECOUNT:") {
                                fileCount = std::stoi(std::wstring(fc_line.begin()+10, fc_line.end()));
                            }
                        }
                        
                        // 读取文件列表
                        for (int i = 0; i < fileCount; i++) {
                            if (fgetws(line_buf, sizeof(line_buf)/sizeof(wchar_t), fp)) {
                                wchar_t* newline = wcschr(line_buf, L'\n');
                                if (newline) *newline = L'\0';
                                std::wstring file_line(line_buf);
                                
                                if (file_line.substr(0, 5) == L"FILE:") {
                                    op.createdFiles.push_back(std::string(file_line.begin()+5, file_line.end()));
                                }
                            }
                        }
                        
                        history.push_back(op);
                    }
                }
                
                fclose(fp);
                addLog("INFO", "加载了 " + std::to_string(history.size()) + " 条历史记录");
                return;
            }
#endif
            
            // 原始方法（非Windows或Windows下fopen_s失败时）
            std::ifstream file(historyFilePath);
            if (file.is_open()) {
                history.clear();
                std::string line;
                
                while (std::getline(file, line)) {
                    if (line == "END_OPERATION") {
                        continue;
                    }
                    
                    if (line.substr(0, 3) == "ID:") {
                        FileOperation op;
                        op.id = line.substr(3);
                        
                        // 读取其他字段
                        if (std::getline(file, line) && line.substr(0, 10) == "TIMESTAMP:") {
                            auto timestamp = std::stoll(line.substr(10));
                            op.timestamp = std::chrono::system_clock::time_point(
                                std::chrono::milliseconds(timestamp));
                        }
                        
                        if (std::getline(file, line) && line.substr(0, 10) == "DIRECTORY:") {
                            op.directory = line.substr(10);
                        }
                        
                        if (std::getline(file, line) && line.substr(0, 10) == "EXTENSION:") {
                            op.extension = line.substr(10);
                        }
                        
                        if (std::getline(file, line) && line.substr(0, 9) == "FILESIZE:") {
                            op.fileSize = std::stoll(line.substr(9));
                        }
                        
                        if (std::getline(file, line) && line.substr(0, 10) == "FILECOUNT:") {
                            op.fileCount = std::stoi(line.substr(10));
                        }
                        
                        if (std::getline(file, line) && line.substr(0, 7) == "PREFIX:") {
                            op.fileNamePrefix = line.substr(7);
                        }
                        
                        // 读取文件数量
                        int fileCount = 0;
                        if (std::getline(file, line) && line.substr(0, 10) == "FILECOUNT:") {
                            fileCount = std::stoi(line.substr(10));
                        }
                        
                        // 读取文件列表
                        for (int i = 0; i < fileCount; i++) {
                            if (std::getline(file, line) && line.substr(0, 5) == "FILE:") {
                                op.createdFiles.push_back(line.substr(5));
                            }
                        }
                        
                        history.push_back(op);
                    }
                }
                
                file.close();
                addLog("INFO", "加载了 " + std::to_string(history.size()) + " 条历史记录");
            }
        }
    }
    catch (const std::exception& ex) {
        addLog("ERROR", "加载历史记录失败: " + std::string(ex.what()));
    }
}

std::string FileFiller::generateGuid() {
    // 简单的GUID生成器
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    
    std::stringstream ss;
    ss << std::hex;
    
    for (int i = 0; i < 8; i++) ss << dis(gen);
    ss << "-";
    for (int i = 0; i < 4; i++) ss << dis(gen);
    ss << "-4"; // UUID version 4
    for (int i = 0; i < 3; i++) ss << dis(gen);
    ss << "-" << ((dis(gen) & 0x3) | 0x8); // UUID variant
    for (int i = 0; i < 3; i++) ss << dis(gen);
    ss << "-";
    for (int i = 0; i < 12; i++) ss << dis(gen);
    
    return ss.str();
}

std::string FileFiller::getCurrentDateTimeString() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string FileFiller::formatFileSize(long long size) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unitIndex = 0;
    double fileSize = static_cast<double>(size);
    
    while (fileSize >= 1024 && unitIndex < 4) {
        fileSize /= 1024;
        unitIndex++;
    }
    
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << fileSize << " " << units[unitIndex];
    return ss.str();
}

// 工具函数实现
std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    
    return tokens;
}

bool stringEndsWith(const std::string& str, const std::string& suffix) {
    if (suffix.length() > str.length()) {
        return false;
    }
    return str.substr(str.length() - suffix.length()) == suffix;
}

std::string toUpperCase(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}