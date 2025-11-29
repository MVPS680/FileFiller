#ifndef FILE_FILLER_H
#define FILE_FILLER_H

#include <string>
#include <vector>
#include <filesystem>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace fs = std::filesystem;

class FileOperation {
public:
    std::string id;
    std::chrono::system_clock::time_point timestamp;
    std::string directory;
    std::string extension;
    long long fileSize;
    int fileCount;
    std::string fileNamePrefix;
    std::vector<std::string> createdFiles;
};

class LogEntry {
public:
    std::chrono::system_clock::time_point timestamp;
    std::string level;
    std::string message;
};

class FileFiller {
private:
    std::vector<FileOperation> history;
    std::vector<LogEntry> logs;
    std::string historyFilePath;

    void addLog(const std::string& level, const std::string& message);
    void saveHistory();
    void loadHistory();
    std::string generateGuid();
    std::string getCurrentDateTimeString();
    std::string formatFileSize(long long size);

public:
    FileFiller();
    ~FileFiller();

    std::string createFiles(const std::string& directory, const std::string& extension, 
                           long long fileSize, int fileCount, const std::string& fileNamePrefix);
    
    bool undoOperation(const std::string& operationId);
    
    const std::vector<FileOperation>& getHistory() const;
    const std::vector<LogEntry>& getAllLogs() const;
    
    // 按总大小创建文件
    std::string createFilesByTotalSize(const std::string& directory, const std::string& extension,
                                      const std::string& totalSizeInput, const std::string& fileNamePrefix);
    
    // 解析大小字符串
    bool parseSizeString(const std::string& sizeString, long long& sizeInBytes);
    
    // 全自动填充文件，直到磁盘满或用户停止
    std::string createAutoFillFiles(const std::string& directory, const std::string& extension,
                                   long long fileSize, const std::string& fileNamePrefix);
};

// 工具函数
std::vector<std::string> split(const std::string& str, char delimiter);
bool stringEndsWith(const std::string& str, const std::string& suffix);
std::string toUpperCase(const std::string& str);

#endif // FILE_FILLER_H