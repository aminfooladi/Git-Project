#include "ResetService.h"
#include "ServiceUtils.h"
#include "WorkspaceService.h"
#include "../Core/Commit.h"
#include "../Storage/FileManager.h"
#include <filesystem>

ResetService::ResetService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store)
{
}

void ResetService::clearStaging()
{
    repository.getStagingArea().clear();
    FileManager::removeDirectory(storage.getMetadataPath() + "/staging/files");
    FileManager::createDirectories(storage.getMetadataPath() + "/staging/files");
}

void ResetService::restoreWorkingArea(const string& currentCommitId, const string& targetCommitId)
{
    filesystem::path root = filesystem::u8path(repository.getRootPath());
    const Commit* current = currentCommitId.empty() ? nullptr : repository.findCommit(currentCommitId);
    const Commit* target = repository.findCommit(targetCommitId);

    if (!target)
    {
        throw RepositoryException("Commit not found: " + targetCommitId);
    }

    if (current)
    {
        MyArrayList<string> currentPaths = current->getFiles().getKeysInOrder();

        for (size_t i = 0; i < currentPaths.size(); ++i)
        {
            if (!target->hasFile(currentPaths[i]))
            {
                FileManager::removeFile(
                    (root / filesystem::u8path(currentPaths[i])).u8string());
            }
        }
    }

    MyArrayList<string> targetPaths = target->getFiles().getKeysInOrder();

    for (size_t i = 0; i < targetPaths.size(); ++i)
    {
        const TrackedFile* file = target->findFile(targetPaths[i]);
        ServiceUtils::writeWorking(
            (root / filesystem::u8path(targetPaths[i])).u8string(),
            ServiceUtils::readTracked(storage, targetCommitId, *file));
    }
}

void ResetService::reset(const string& commitId, const string& mode)
{
    if (!storage.isInitialized())
    {
        throw RepositoryException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw RepositoryException("Cannot reset in detached HEAD.");
    }

    if (repository.getMergeState().isActive())
    {
        throw RepositoryException("Cannot reset during a merge.");
    }

    const Commit* target = repository.findCommit(commitId);

    if (!target)
    {
        throw RepositoryException("Commit not found: " + commitId);
    }

    string branch = repository.getHeadBranch();

    if (!repository.getBranches().find(branch))
    {
        throw RepositoryException("Current branch not found.");
    }

    if (mode != "soft" && mode != "mixed" && mode != "hard")
    {
        throw RepositoryException("Reset mode must be soft, mixed, or hard.");
    }

    string previousCommitId = repository.getHeadCommitId();
    const Commit* previous = repository.findCommit(previousCommitId);

    ServiceUtils::recordUndo(repository, storage);

    if (mode == "soft")
    {
        if (previous)
        {
            MyArrayList<string> previousPaths = previous->getFiles().getKeysInOrder();

            for (size_t i = 0; i < previousPaths.size(); ++i)
            {
                const TrackedFile* oldFile = previous->findFile(previousPaths[i]);
                const TrackedFile* newFile = target->findFile(previousPaths[i]);

                if (!newFile)
                {
                    repository.getStagingArea().add(
                        StagingEntry(previousPaths[i], "DELETED", ""));
                }
                else if (oldFile->getHash() != newFile->getHash())
                {
                    repository.getStagingArea().add(
                        StagingEntry(previousPaths[i], "MODIFIED", newFile->getHash()));

                    string content = ServiceUtils::readTracked(storage, commitId, *newFile);
                    string stagedPath = storage.getMetadataPath() + "/staging/files/" + previousPaths[i];

                    if (!FileManager::writeFile(stagedPath, content))
                    {
                        throw RepositoryException("Could not stage reset file.");
                    }
                }
            }
        }

        repository.getReferences().set(branch, commitId);
        repository.getBranches().updateHead(branch, commitId);
    }
    else if (mode == "mixed")
    {
        repository.getReferences().set(branch, commitId);
        repository.getBranches().updateHead(branch, commitId);
        clearStaging();
    }
    else
    {
        repository.getReferences().set(branch, commitId);
        repository.getBranches().updateHead(branch, commitId);
        clearStaging();
        restoreWorkingArea(previousCommitId, commitId);
    }

    ServiceUtils::save(repository, storage);
}

void ResetService::undo()
{
    if (!storage.isInitialized())
    {
        throw RepositoryException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw RepositoryException("Cannot undo in detached HEAD.");
    }

    if (repository.getMergeState().isActive())
    {
        throw RepositoryException("Cannot undo during a merge.");
    }

    if (repository.getUndoStack().isEmpty())
    {
        throw RepositoryException("Undo stack is empty.");
    }

    string entry = repository.getUndoStack().top();
    repository.getUndoStack().pop();

    size_t spacePos = entry.find(' ');

    if (spacePos == string::npos)
    {
        throw RepositoryException("Invalid undo stack entry.");
    }

    string branch = entry.substr(0, spacePos);
    string commitId = entry.substr(spacePos + 1);

    if (branch != repository.getHeadBranch())
    {
        throw RepositoryException("Undo entry is for a different branch.");
    }

    const Commit* target = repository.findCommit(commitId);

    if (!target)
    {
        throw RepositoryException("Commit not found: " + commitId);
    }

    string previousCommitId = repository.getHeadCommitId();

    repository.getReferences().set(branch, commitId);
    repository.getBranches().updateHead(branch, commitId);
    clearStaging();
    restoreWorkingArea(previousCommitId, commitId);

    MyArrayList<string> stack;
    MyStack<string> temp = repository.getUndoStack();

    while (!temp.isEmpty())
    {
        stack.pushBack(temp.pop());
    }

    for (size_t i = 0; i < stack.size(); ++i)
    {
        repository.getUndoStack().push(stack[i]);
    }

    storage.saveUndoStack(stack);
    ServiceUtils::save(repository, storage);
}