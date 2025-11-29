#include "FileFiller.h"
#include <iostream>
#include <string>
#include <limits>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#endif

void initConsole() {
#ifdef _WIN32
    // Windows 控制台支持 UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void printSeparator() {
    std::cout << std::string(50, '-') << std::endl;
}

void showHistory(const FileFiller& filler) {
    printSeparator();
    const auto& history = filler.getHistory();
    
    if (history.empty()) {
        std::cout << "暂无操作历史。" << std::endl;
        return;
    }
    
    std::cout << "操作历史:" << std::endl;
    for (const auto& item : history) {
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(
            item.timestamp.time_since_epoch());
        std::time_t tt = std::chrono::system_clock::to_time_t(item.timestamp);
        
        std::cout << "ID: " << item.id 
                  << " | 时间: " << std::put_time(std::localtime(&tt), "%Y-%m-%d %H:%M:%S")
                  << " | 目录: " << item.directory 
                  << " | 文件数: " << item.fileCount 
                  << " | 总大小: " << (item.fileSize * item.fileCount) << " 字节" << std::endl;
    }
}

void showFullLog(const FileFiller& filler) {
    printSeparator();
    const auto& logs = filler.getAllLogs();
    
    if (logs.empty()) {
        std::cout << "暂无日志记录。" << std::endl;
        return;
    }
    
    std::cout << "完整日志:" << std::endl;
    for (const auto& log : logs) {
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(
            log.timestamp.time_since_epoch());
        std::time_t tt = std::chrono::system_clock::to_time_t(log.timestamp);
        
        std::cout << "[" << std::put_time(std::localtime(&tt), "%Y-%m-%d %H:%M:%S") 
                  << "] [" << log.level << "] " << log.message << std::endl;
    }
}

void createFillFiles(FileFiller& filler) {
    try {
        printSeparator();
        std::cout << "请输入目标目录路径: ";
        std::string directory;
        std::getline(std::cin, directory);
        
        if (directory.empty()) {
            std::cout << "目录路径不能为空。" << std::endl;
            return;
        }

        std::cout << "请输入文件扩展名 (例如: .txt): ";
        std::string extension;
        std::getline(std::cin, extension);
        
        if (extension.empty()) {
            std::cout << "扩展名不能为空。" << std::endl;
            return;
        }

        std::cout << "请输入每个文件的大小 (字节): ";
        std::string fileSizeStr;
        std::getline(std::cin, fileSizeStr);
        
        long long fileSize;
        try {
            fileSize = std::stoll(fileSizeStr);
        } catch (...) {
            std::cout << "无效的文件大小。" << std::endl;
            return;
        }

        std::cout << "请输入要创建的文件数量: ";
        std::string fileCountStr;
        std::getline(std::cin, fileCountStr);
        
        int fileCount;
        try {
            fileCount = std::stoi(fileCountStr);
        } catch (...) {
            std::cout << "无效的文件数量。" << std::endl;
            return;
        }

        std::cout << "请输入文件名前缀: ";
        std::string fileNamePrefix;
        std::getline(std::cin, fileNamePrefix);
        
        if (fileNamePrefix.empty()) {
            std::cout << "文件名前缀不能为空。" << std::endl;
            return;
        }

        std::cout << "正在创建文件..." << std::endl;
        std::string operationId = filler.createFiles(directory, extension, fileSize, fileCount, fileNamePrefix);
        std::cout << "文件创建完成。操作ID: " << operationId << std::endl;
    }
    catch (const std::exception& ex) {
        std::cout << "创建文件时出错: " << ex.what() << std::endl;
    }
}

void createFillFilesByTotalSize(FileFiller& filler) {
    try {
        printSeparator();
        std::cout << "请输入目标目录路径: ";
        std::string directory;
        std::getline(std::cin, directory);
        
        if (directory.empty()) {
            std::cout << "目录路径不能为空。" << std::endl;
            return;
        }

        std::cout << "请输入文件扩展名 (例如: .txt): ";
        std::string extension;
        std::getline(std::cin, extension);
        
        if (extension.empty()) {
            std::cout << "扩展名不能为空。" << std::endl;
            return;
        }

        std::cout << "请输入要填充的总大小 (例如: 1GB, 500MB, 100KB): ";
        std::string totalSizeInput;
        std::getline(std::cin, totalSizeInput);
        
        if (totalSizeInput.empty()) {
            std::cout << "总大小不能为空。" << std::endl;
            return;
        }

        std::cout << "请输入文件名前缀: ";
        std::string fileNamePrefix;
        std::getline(std::cin, fileNamePrefix);
        
        if (fileNamePrefix.empty()) {
            std::cout << "文件名前缀不能为空。" << std::endl;
            return;
        }

        std::cout << "正在创建文件..." << std::endl;
        std::string operationId = filler.createFilesByTotalSize(directory, extension, totalSizeInput, fileNamePrefix);
        std::cout << "文件创建完成。操作ID: " << operationId << std::endl;
    }
    catch (const std::exception& ex) {
        std::cout << "创建文件时出错: " << ex.what() << std::endl;
    }
}

void createAutoFillFiles(FileFiller& filler) {
    try {
        printSeparator();
        std::cout << "全自动填充模式 - 将持续创建文件直到磁盘空间满或按F3/Ctrl+C停止" << std::endl;
        std::cout << "请输入目标目录路径: ";
        std::string directory;
        std::getline(std::cin, directory);
        
        if (directory.empty()) {
            std::cout << "目录路径不能为空。" << std::endl;
            return;
        }

        std::cout << "请输入文件扩展名 (例如: .txt): ";
        std::string extension;
        std::getline(std::cin, extension);
        
        if (extension.empty()) {
            std::cout << "扩展名不能为空。" << std::endl;
            return;
        }

        std::cout << "请输入每个文件的大小 (字节): ";
        std::string fileSizeStr;
        std::getline(std::cin, fileSizeStr);
        
        long long fileSize;
        try {
            fileSize = std::stoll(fileSizeStr);
        } catch (...) {
            std::cout << "无效的文件大小。" << std::endl;
            return;
        }

        std::cout << "请输入文件名前缀: ";
        std::string fileNamePrefix;
        std::getline(std::cin, fileNamePrefix);
        
        if (fileNamePrefix.empty()) {
            std::cout << "文件名前缀不能为空。" << std::endl;
            return;
        }

        std::cout << "即将开始全自动填充文件!" << std::endl;
        std::cout << "按任意键开始，开始后按 F3 或 Ctrl+C 停止..." << std::endl;
        std::cin.get();

        std::cout << "开始全自动填充文件..." << std::endl;
        std::string operationId = filler.createAutoFillFiles(directory, extension, fileSize, fileNamePrefix);
        std::cout << "全自动填充完成。操作ID: " << operationId << std::endl;
    }
    catch (const std::exception& ex) {
        std::cout << "全自动填充文件时出错: " << ex.what() << std::endl;
    }
}

void undoOperation(FileFiller& filler) {
    try {
        printSeparator();
        std::cout << "请输入要撤销的操作ID: ";
        std::string idInput;
        std::getline(std::cin, idInput);
        
        if (idInput.empty()) {
            std::cout << "操作ID不能为空。" << std::endl;
            return;
        }
        
        if (filler.undoOperation(idInput)) {
            std::cout << "操作已撤销。" << std::endl;
        } else {
            std::cout << "撤销操作失败。" << std::endl;
        }
    }
    catch (const std::exception& ex) {
        std::cout << "撤销操作失败: " << ex.what() << std::endl;
    }
}

int main() {
    initConsole();  // 初始化控制台编码
    std::cout << "欢迎使用磁盘空间填充工具！Made By MVP(C++版本)" << std::endl;
    
    FileFiller filler;
    
    while (true) {
        printSeparator();
        std::cout << "请选择操作:" << std::endl;
        std::cout << "1. 创建填充文件" << std::endl;
        std::cout << "2. 指定总大小创建文件（使用100KB单文件大小）" << std::endl;
        std::cout << "3. 全自动填充（持续创建文件直到磁盘满或手动停止）" << std::endl;
        std::cout << "4. 查看操作历史" << std::endl;
        std::cout << "5. 撤销操作" << std::endl;
        std::cout << "6. 显示完整日志" << std::endl;
        std::cout << "7. 退出" << std::endl;
        
        std::string choiceStr;
        std::getline(std::cin, choiceStr);
        
        int choice = 0;
        try {
            choice = std::stoi(choiceStr);
        } catch (...) {
            choice = -1;
        }
        
        switch (choice) {
            case 1:
                createFillFiles(filler);
                showFullLog(filler);
                break;
            case 2:
                createFillFilesByTotalSize(filler);
                showFullLog(filler);
                break;
            case 3:
                createAutoFillFiles(filler);
                showFullLog(filler);
                break;
            case 4:
                showHistory(filler);
                break;
            case 5:
                undoOperation(filler);
                showFullLog(filler);
                break;
            case 6:
                showFullLog(filler);
                break;
            case 7:
                return 0;
            default:
                std::cout << "无效选项，请重新选择。" << std::endl;
                break;
        }
    }
    
    return 0;
}