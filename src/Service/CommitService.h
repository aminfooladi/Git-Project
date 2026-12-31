#ifndef COMMIT_SERVICE_H
#define COMMIT_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class AiService;

class CommitService
{
private:
    Repository& repository;
    StorageInterface& storage;

public:
    CommitService(Repository& repo, StorageInterface& store);

    string commit(const string& message);
    string commitWithSecondParent(const string& message, const string& secondParentHash);
    string commitAuto(AiService& ai);
    string commitVoice();
    string revert(const string& commitId);
};

#endif