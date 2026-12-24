#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "../DataStructures/BST.h"
#include "../DataStructures/BranchTree.h"
#include "../DataStructures/MyStack.h"
#include "Commit.h"
#include "RefTable.h"
#include "StagingArea.h"
#include "Config.h"
#include "MergeState.h"
using namespace std;

class Repository
{
private:
    string rootPath;
    string headBranch;
    string detachedHeadCommitId;
    bool detachedHead;
    BST<string, Commit> commits;
    BranchTree branches;
    RefTable references;
    StagingArea stagingArea;
    Config config;
    MergeState mergeState;

    MyStack<string> undoStack;

public:
    Repository();
    explicit Repository(const string& path);

    string getRootPath() const;
    string getHeadBranch() const;
    string getDetachedHeadCommitId() const;
    string getHeadCommitId() const;
    bool isDetachedHead() const;

    void setRootPath(const string& path);
    bool setHeadBranch(const string& branchName);
    bool setDetachedHead(const string& commitId);

    bool addCommit(const Commit& commit);
    Commit* findCommit(const string& commitId);
    const Commit* findCommit(const string& commitId) const;
    bool hasCommit(const string& commitId) const;
    bool removeCommit(const string& commitId);
    int getCommitCount() const;

    BST<string, Commit>& getCommits();
    const BST<string, Commit>& getCommits() const;
    BranchTree& getBranches();
    const BranchTree& getBranches() const;
    RefTable& getReferences();
    const RefTable& getReferences() const;
    StagingArea& getStagingArea();
    const StagingArea& getStagingArea() const;
    Config& getConfig();
    const Config& getConfig() const;
    MergeState& getMergeState();
    const MergeState& getMergeState() const;

    bool isInitialized() const;
    bool hasCommits() const;

    MyStack<string>& getUndoStack();
    const MyStack<string>& getUndoStack() const;
};

#endif
