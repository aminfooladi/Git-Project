#ifndef BRANCH_SERVICE_H
#define BRANCH_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class BranchService
{
private:
    Repository& repository;
    StorageInterface& storage;

    void writeWorkingTree(const string& commitId);

public:
    BranchService(Repository& repo, StorageInterface& store);

    void create(const string& name);
    void checkout(const string& nameOrCommit);
    string list() const;
    string tree() const;
    bool isBranch(const string& name) const;
};

#endif