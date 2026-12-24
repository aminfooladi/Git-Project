#ifndef REPOSITORY_STORAGE_H
#define REPOSITORY_STORAGE_H

#include <string>
#include "StorageInterface.h"
#include "../Core/Repository.h"
#include "../Core/PullRequest.h"
#include "../DataStructures/MyArrayList.h"
using namespace std;

class RepositoryStorage : public StorageInterface
{
private:
    string workingPath;
    string metadataPath;

    string commitDirectory(const string& commitId) const;

public:
    explicit RepositoryStorage(const string& repositoryPath);

    string getMetadataPath() const override;
    void setRepositoryPath(const string& repositoryPath) override;

    bool initialize() override;
    bool isInitialized() const override;
    bool saveRepository(const Repository& repository) override;
    bool loadRepository(Repository& repository) override;

    bool savePullRequests(const MyArrayList<PullRequest>& requests) override;
    bool loadPullRequests(MyArrayList<PullRequest>& requests) override;

    bool saveFileContent(const string& commitId,
        const string& path,
        const string& content) override;
    bool loadFileContent(const string& commitId,
        const string& path,
        string& content) const override;

    bool saveUndoStack(const MyArrayList<string>& stack) override;
    bool loadUndoStack(MyArrayList<string>& stack) override;
};

#endif