#ifndef STORAGE_INTERFACE_H
#define STORAGE_INTERFACE_H

#include <string>
#include "../Core/Repository.h"
#include "../Core/PullRequest.h"
#include "../DataStructures/MyArrayList.h"
using namespace std;

class StorageInterface
{
public:
    virtual ~StorageInterface() = default;

    virtual string getMetadataPath() const = 0;
    virtual void setRepositoryPath(const string& repositoryPath) = 0;

    virtual bool initialize() = 0;
    virtual bool isInitialized() const = 0;
    virtual bool saveRepository(const Repository& repository) = 0;
    virtual bool loadRepository(Repository& repository) = 0;

    virtual bool savePullRequests(const MyArrayList<PullRequest>& requests) = 0;
    virtual bool loadPullRequests(MyArrayList<PullRequest>& requests) = 0;

    virtual bool saveFileContent(const string& commitId,
        const string& path,
        const string& content) = 0;
    virtual bool loadFileContent(const string& commitId,
        const string& path,
        string& content) const = 0;

    virtual bool saveUndoStack(const MyArrayList<string>& stack) = 0;
    virtual bool loadUndoStack(MyArrayList<string>& stack) = 0;
};

#endif