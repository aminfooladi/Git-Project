#ifndef AI_SERVICE_H
#define AI_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class AiService
{
private:
    Repository& repository;
    StorageInterface& storage;
    string apiKey;
    string apiBase;
    string model;

    string buildCommitPrompt();
    string callGapGpt(const string& prompt);

public:
    AiService(Repository& repo, StorageInterface& store);

    string generateCommitMessage();
    string explainLastError(const string& lastError);
};

#endif