#ifndef HISTORY_SERVICE_H
#define HISTORY_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class HistoryService
{
private:
    const Repository& repository;
    const StorageInterface& storage;

public:
    HistoryService(const Repository& repo, const StorageInterface& store);

    string log() const;
    string show(const string& commitId) const;
    string search(const string& keyword) const;
    string searchPrefix(const string& prefix) const;
    string diff(const string& path = "", bool stagedOnly = false) const;
};

#endif