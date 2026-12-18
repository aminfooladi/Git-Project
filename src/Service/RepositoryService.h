#ifndef REPOSITORY_SERVICE_H
#define REPOSITORY_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class RepositoryService
{
private:
    Repository& repository;
    StorageInterface& storage;

public:
    RepositoryService(Repository& repo, StorageInterface& store);

    void init();
    void registerUser(const string& name, const string& email);
    void reload();
    bool isInitialized() const;
};

#endif