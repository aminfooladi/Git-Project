#ifndef RESET_SERVICE_H
#define RESET_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class ResetService
{
private:
    Repository& repository;
    StorageInterface& storage;

    void restoreWorkingArea(const string& currentCommitId, const string& targetCommitId);
    void clearStaging();

public:
    ResetService(Repository& repo, StorageInterface& store);

    void reset(const string& commitId, const string& mode);
    void undo();
};

#endif