#ifndef REMOTE_SERVICE_H
#define REMOTE_SERVICE_H

#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
#include "../DataStructures/MyArrayList.h"
using namespace std;

class RemoteService
{
private:
    Repository& repository;
    StorageInterface& storage;

    void requireRemote() const;

public:
    RemoteService(Repository& repo, StorageInterface& store);

    void setRemote(const string& path);
    void push(const string& branchName);
    void pull(const string& branchName);
    void clone(const string& remotePath, const string& localPath);

    int createPullRequest(const string& source,
        const string& target,
        const string& title);
    string listPullRequests() const;
    void rejectPullRequest(int id);
    void acceptPullRequest(int id);
};

#endif