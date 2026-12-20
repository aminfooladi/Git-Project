#ifndef MERGE_SERVICE_H
#define MERGE_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class MergeService
{
private:
    Repository& repository;
    StorageInterface& storage;

    string findLca(const string& first, const string& second) const;

public:
    MergeService(Repository& repo, StorageInterface& store);

    void merge(const string& sourceBranch);
    void resolve(const string& path, const string& choice);
    void abort();
    string getConflicts() const;
};

#endif