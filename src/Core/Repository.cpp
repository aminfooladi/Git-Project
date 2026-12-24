#include "Repository.h"

Repository::Repository()
    : rootPath(""), headBranch(""), detachedHeadCommitId(""), detachedHead(false)
{
}

Repository::Repository(const string& path)
    : rootPath(path), headBranch(""), detachedHeadCommitId(""), detachedHead(false)
{
}

string Repository::getRootPath() const
{
    return rootPath;
}

string Repository::getHeadBranch() const
{
    return headBranch;
}

string Repository::getDetachedHeadCommitId() const
{
    return detachedHeadCommitId;
}

string Repository::getHeadCommitId() const
{
    if (detachedHead)
    {
        return detachedHeadCommitId;
    }

    const string* commitId = references.get(headBranch);

    if (commitId == nullptr)
    {
        return "";
    }

    return *commitId;
}

bool Repository::isDetachedHead() const
{
    return detachedHead;
}

void Repository::setRootPath(const string& path)
{
    rootPath = path;
}

bool Repository::setHeadBranch(const string& branchName)
{
    if (branchName.empty())
    {
        return false;
    }

    headBranch = branchName;
    detachedHeadCommitId = "";
    detachedHead = false;
    return true;
}

bool Repository::setDetachedHead(const string& commitId)
{
    if (commitId.empty())
    {
        return false;
    }

    detachedHeadCommitId = commitId;
    headBranch = "";
    detachedHead = true;
    return true;
}

bool Repository::addCommit(const Commit& commit)
{
    if (!commit.isValid() || commits.contains(commit.getHash()))
    {
        return false;
    }

    return commits.insert(commit.getHash(), commit);
}

Commit* Repository::findCommit(const string& commitId)
{
    return commits.find(commitId);
}

const Commit* Repository::findCommit(const string& commitId) const
{
    return commits.find(commitId);
}

bool Repository::hasCommit(const string& commitId) const
{
    return commits.contains(commitId);
}

bool Repository::removeCommit(const string& commitId)
{
    return commits.remove(commitId);
}

int Repository::getCommitCount() const
{
    return static_cast<int>(commits.size());
}

BST<string, Commit>& Repository::getCommits()
{
    return commits;
}

const BST<string, Commit>& Repository::getCommits() const
{
    return commits;
}

BranchTree& Repository::getBranches()
{
    return branches;
}

const BranchTree& Repository::getBranches() const
{
    return branches;
}

RefTable& Repository::getReferences()
{
    return references;
}

const RefTable& Repository::getReferences() const
{
    return references;
}

StagingArea& Repository::getStagingArea()
{
    return stagingArea;
}

const StagingArea& Repository::getStagingArea() const
{
    return stagingArea;
}

Config& Repository::getConfig()
{
    return config;
}

const Config& Repository::getConfig() const
{
    return config;
}

MergeState& Repository::getMergeState()
{
    return mergeState;
}

const MergeState& Repository::getMergeState() const
{
    return mergeState;
}

bool Repository::isInitialized() const
{
    return !rootPath.empty();
}

bool Repository::hasCommits() const
{
    return !commits.isEmpty();
}

MyStack<string>& Repository::getUndoStack()
{
    return undoStack;
}

const MyStack<string>& Repository::getUndoStack() const
{
    return undoStack;
}