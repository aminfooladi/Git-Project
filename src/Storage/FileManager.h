#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
using namespace std;

class FileManager
{
public:
    static bool exists(const string& path);
    static bool isFile(const string& path);
    static bool isDirectory(const string& path);
    static bool createDirectories(const string& path);
    static bool readFile(const string& path, string& content);
    static bool writeFile(const string& path, const string& content);
    static bool copyFile(const string& source, const string& destination);
    static bool removeFile(const string& path);
    static bool removeDirectory(const string& path);
};

#endif
