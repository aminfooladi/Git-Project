#ifndef WORKSPACE_SERVICE_H
#define WORKSPACE_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class WorkspaceService
{
private:
    Repository& repository;
    StorageInterface& storage;

    string absolutePath(const string& relative) const;
    void ensureReady() const;

public:
    WorkspaceService(Repository& repo, StorageInterface& store);

    void add(const string& path);
    void remove(const string& path);
    string status() const;
    string listFiles() const;
    void restore(const string& path, bool stagedOnly = false);
    bool isClean() const;
    string blocks(const string& path) const;
};

#endif