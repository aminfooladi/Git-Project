#include "BranchService.h"
#include "ServiceUtils.h"
#include "WorkspaceService.h"
#include <filesystem>
#include <sstream>

BranchService::BranchService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store)
{
}

void BranchService::create(const string& name)
{
    if (!storage.isInitialized())
    {
        throw BranchException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw BranchException("Cannot create a branch in detached HEAD.");
    }

    bool validName = !name.empty();

    for (size_t i = 0; i < name.size(); ++i)
    {
        char c = name[i];

        if (!((c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_'))
        {
            validName = false;
        }
    }

    if (!validName)
    {
        throw BranchException(
            "Branch names may contain only letters, digits, hyphens and underscores.");
    }

    if (repository.getHeadCommitId().empty())
    {
        throw BranchException("Cannot create a branch before the first commit.");
    }

    if (!repository.getBranches().createBranch(
        name, repository.getHeadBranch(), repository.getHeadCommitId()))
    {
        throw BranchException("Branch already exists or parent branch is missing.");
    }

    repository.getReferences().set(name, repository.getHeadCommitId());
    ServiceUtils::save(repository, storage);
}

void BranchService::writeWorkingTree(const string& commitId)
{
    filesystem::path root = filesystem::u8path(repository.getRootPath());
    const Commit* current = ServiceUtils::headCommit(repository);

    if (current)
    {
        MyArrayList<string> oldFiles = current->getFiles().getKeysInOrder();

        for (size_t i = 0; i < oldFiles.size(); ++i)
        {
            FileManager::removeFile((root / filesystem::u8path(oldFiles[i])).u8string());
        }
    }

    const Commit* target = repository.findCommit(commitId);

    if (!target)
    {
        throw BranchException("Commit does not exist.");
    }

    MyArrayList<string> paths = target->getFiles().getKeysInOrder();

    for (size_t i = 0; i < paths.size(); ++i)
    {
        const TrackedFile* file = target->findFile(paths[i]);
        string content = ServiceUtils::readTracked(storage, commitId, *file);
        ServiceUtils::writeWorking(
            (root / filesystem::u8path(paths[i])).u8string(), content);
    }
}

void BranchService::checkout(const string& nameOrCommit)
{
    if (!storage.isInitialized())
    {
        throw BranchException("Not a mygit repository.");
    }

    if (repository.getMergeState().isActive())
    {
        throw BranchException("Cannot checkout while a merge is in progress.");
    }

    WorkspaceService workspace(repository, storage);

    if (!workspace.isClean())
    {
        throw BranchException("Cannot checkout with uncommitted changes.");
    }

    if (repository.getBranches().find(nameOrCommit))
    {
        const string* target = repository.getReferences().get(nameOrCommit);

        if (target == nullptr || target->empty())
        {
            throw BranchException("Branch has no commits yet.");
        }

        writeWorkingTree(*target);

        if (!repository.setHeadBranch(nameOrCommit))
        {
            throw BranchException("Could not switch branch.");
        }
    }
    else if (repository.hasCommit(nameOrCommit))
    {
        writeWorkingTree(nameOrCommit);

        if (!repository.setDetachedHead(nameOrCommit))
        {
            throw BranchException("Could not detach HEAD.");
        }
    }
    else
    {
        throw BranchException("Branch or commit was not found.");
    }

    ServiceUtils::save(repository, storage);
}

string BranchService::list() const
{
    MyArrayList<string> names = repository.getBranches().getBranchNames();
    ostringstream out;

    for (size_t i = 0; i < names.size(); ++i)
    {
        bool isCurrent = (names[i] == repository.getHeadBranch()) &&
            !repository.isDetachedHead();

        if (isCurrent)
        {
            out << "* " << names[i] << '\n';
        }
        else
        {
            out << "  " << names[i] << '\n';
        }
    }

    return out.str();
}

bool BranchService::isBranch(const string& name) const
{
    return repository.getBranches().find(name) != nullptr;
}