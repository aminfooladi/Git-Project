#ifndef FILE_MANAGER_SERVICE_H
#define FILE_MANAGER_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class FileManagerService
{
private:
    Repository& repository;
    StorageInterface& storage;
    string currentDirectory;

    string resolvePath(const string& path) const;
    bool isInsideRoot(const string& fullPath) const;

public:
    FileManagerService(Repository& repo, StorageInterface& store);

    string getCurrentDirectory() const;

    void touch(const string& path);
    void write(const string& path, const string& text, bool append);
    string cat(const string& path);
    void makeDirectory(const string& path);
    void changeDirectory(const string& path);
    string list(const string& path);
    void remove(const string& path, bool recursive);
    string tree(const string& path);
};

#endif