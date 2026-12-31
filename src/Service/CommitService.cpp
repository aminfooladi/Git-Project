#include "CommitService.h"
#include "ServiceUtils.h"
#include "WorkspaceService.h"
#include "AiService.h"
#include <filesystem>
#include <chrono>
#include <cstdlib>
#include <fstream>

CommitService::CommitService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store)
{
}

string CommitService::commit(const string& message)
{
    if (!storage.isInitialized())
    {
        throw CommitException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw CommitException("Cannot commit in detached HEAD.");
    }

    if (repository.getMergeState().isActive())
    {
        throw CommitException("A merge is in progress; finish or abort it first.");
    }

    if (message.empty())
    {
        throw CommitException("Commit message cannot be empty.");
    }

    if (!repository.getConfig().hasUser() || !repository.getConfig().isValidEmail())
    {
        throw CommitException("Run git register before committing.");
    }

    if (repository.getStagingArea().isEmpty())
    {
        throw CommitException("Nothing to commit; staging area is empty.");
    }
    ServiceUtils::recordUndo(repository, storage);
    string parentId = repository.getHeadCommitId();
    const Commit* parent = parentId.empty() ? nullptr : repository.findCommit(parentId);
    long long timestamp = chrono::system_clock::to_time_t(chrono::system_clock::now());

    Commit next(
        "pending",
        parentId,
        repository.getConfig().getUserName() + " <" + repository.getConfig().getUserEmail() + ">",
        timestamp,
        message
    );

    if (parent)
    {
        MyArrayList<string> paths = parent->getFiles().getKeysInOrder();

        for (size_t i = 0; i < paths.size(); ++i)
        {
            const TrackedFile* old = parent->findFile(paths[i]);
            const StagingEntry* staged = repository.getStagingArea().find(paths[i]);

            if (staged && staged->getChangeType() == "DELETED")
            {
                continue;
            }

            if (staged && staged->getChangeType() != "DELETED")
            {
                continue;
            }

            if (old->hasCopy())
            {
                next.addFile(TrackedFile(old->getPath(), old->getHash(), parentId, false));
            }
            else
            {
                next.addFile(*old);
            }
        }
    }

    MyArrayList<string> stagedPaths = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < stagedPaths.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(stagedPaths[i]);

        if (entry->getChangeType() == "DELETED")
        {
            next.removeFile(stagedPaths[i]);
            continue;
        }

        next.addFile(TrackedFile(entry->getPath(), entry->getHash(), "", true));
    }

    next.setHash(Hasher::hashCommit(next));

    if (!repository.addCommit(next))
    {
        throw CommitException("Could not register new commit.");
    }

    if (!repository.getBranches().addCommit(repository.getHeadBranch(), next.getHash()))
    {
        throw CommitException("Could not update branch history.");
    }

    repository.getReferences().set(repository.getHeadBranch(), next.getHash());

    MyArrayList<string> toWrite = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < toWrite.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(toWrite[i]);

        if (entry->getChangeType() == "DELETED")
        {
            continue;
        }

        string content;
        string stagedPath = storage.getMetadataPath() + "/staging/files/" + entry->getPath();

        if (!FileManager::readFile(stagedPath, content) ||
            !storage.saveFileContent(next.getHash(), entry->getPath(), content))
        {
            throw CommitException("Could not store committed file: " + entry->getPath());
        }
    }

    repository.getStagingArea().clear();
    FileManager::removeDirectory(storage.getMetadataPath() + "/staging/files");
    FileManager::createDirectories(storage.getMetadataPath() + "/staging/files");

    if (!storage.saveRepository(repository))
    {
        throw CommitException("Commit was created but repository metadata could not be saved.");
    }

    return next.getHash();
}

string CommitService::commitWithSecondParent(const string& message, const string& secondParentHash)
{
    if (!storage.isInitialized())
    {
        throw CommitException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw CommitException("Cannot commit in detached HEAD.");
    }

    if (message.empty())
    {
        throw CommitException("Commit message cannot be empty.");
    }

    if (!repository.getConfig().hasUser() || !repository.getConfig().isValidEmail())
    {
        throw CommitException("Run git register before committing.");
    }

    if (repository.getStagingArea().isEmpty())
    {
        throw CommitException("Nothing to commit; staging area is empty.");
    }
    ServiceUtils::recordUndo(repository, storage);
    string parentId = repository.getHeadCommitId();
    const Commit* parent = parentId.empty() ? nullptr : repository.findCommit(parentId);
    long long timestamp = chrono::system_clock::to_time_t(chrono::system_clock::now());

    Commit next(
        "pending",
        parentId,
        secondParentHash,
        repository.getConfig().getUserName() + " <" + repository.getConfig().getUserEmail() + ">",
        timestamp,
        message
    );

    if (parent)
    {
        MyArrayList<string> paths = parent->getFiles().getKeysInOrder();

        for (size_t i = 0; i < paths.size(); ++i)
        {
            const TrackedFile* old = parent->findFile(paths[i]);
            const StagingEntry* staged = repository.getStagingArea().find(paths[i]);

            if (staged && staged->getChangeType() == "DELETED")
            {
                continue;
            }

            if (staged && staged->getChangeType() != "DELETED")
            {
                continue;
            }

            if (old->hasCopy())
            {
                next.addFile(TrackedFile(old->getPath(), old->getHash(), parentId, false));
            }
            else
            {
                next.addFile(*old);
            }
        }
    }

    MyArrayList<string> stagedPaths = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < stagedPaths.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(stagedPaths[i]);

        if (entry->getChangeType() == "DELETED")
        {
            next.removeFile(stagedPaths[i]);
            continue;
        }

        next.addFile(TrackedFile(entry->getPath(), entry->getHash(), "", true));
    }

    next.setHash(Hasher::hashCommit(next));

    if (!repository.addCommit(next))
    {
        throw CommitException("Could not register new commit.");
    }

    if (!repository.getBranches().addCommit(repository.getHeadBranch(), next.getHash()))
    {
        throw CommitException("Could not update branch history.");
    }

    repository.getReferences().set(repository.getHeadBranch(), next.getHash());

    MyArrayList<string> toWrite = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < toWrite.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(toWrite[i]);

        if (entry->getChangeType() == "DELETED")
        {
            continue;
        }

        string content;
        string stagedPath = storage.getMetadataPath() + "/staging/files/" + entry->getPath();

        if (!FileManager::readFile(stagedPath, content) ||
            !storage.saveFileContent(next.getHash(), entry->getPath(), content))
        {
            throw CommitException("Could not store committed file: " + entry->getPath());
        }
    }

    repository.getStagingArea().clear();
    FileManager::removeDirectory(storage.getMetadataPath() + "/staging/files");
    FileManager::createDirectories(storage.getMetadataPath() + "/staging/files");

    if (!storage.saveRepository(repository))
    {
        throw CommitException("Commit was created but repository metadata could not be saved.");
    }

    return next.getHash();
}

string CommitService::revert(const string& commitId)
{
    if (repository.isDetachedHead())
    {
        throw CommitException("Cannot revert in detached HEAD.");
    }

    if (repository.getMergeState().isActive())
    {
        throw CommitException("Cannot revert during a merge.");
    }

    WorkspaceService workspace(repository, storage);

    if (!workspace.isClean())
    {
        throw CommitException("Revert requires a completely clean working area and staging area.");
    }

    string headId = repository.getHeadCommitId();

    if (headId.empty())
    {
        throw CommitException("Repository has no commits.");
    }

    const Commit* target = repository.findCommit(commitId);

    if (!target)
    {
        throw CommitException("Commit not found.");
    }

    bool ancestor = false;
    string cursor = headId;

    while (!cursor.empty())
    {
        if (cursor == commitId)
        {
            ancestor = true;
            break;
        }

        const Commit* current = repository.findCommit(cursor);

        if (!current)
        {
            break;
        }

        cursor = current->getParentHash();
    }

    if (!ancestor)
    {
        throw CommitException("Commit is not in the current branch history.");
    }

    const Commit* parent = target->getParentHash().empty()
        ? nullptr
        : repository.findCommit(target->getParentHash());

    MyArrayList<string> paths = target->getFiles().getKeysInOrder();

    if (parent)
    {
        MyArrayList<string> parentPaths = parent->getFiles().getKeysInOrder();

        for (size_t i = 0; i < parentPaths.size(); ++i)
        {
            bool found = false;

            for (size_t j = 0; j < paths.size(); ++j)
            {
                if (paths[j] == parentPaths[i])
                {
                    found = true;
                }
            }

            if (!found)
            {
                paths.pushBack(parentPaths[i]);
            }
        }
    }

    filesystem::path root = filesystem::u8path(repository.getRootPath());

    for (size_t i = 0; i < paths.size(); ++i)
    {
        const TrackedFile* before = parent ? parent->findFile(paths[i]) : nullptr;
        const TrackedFile* changed = target->findFile(paths[i]);
        bool different = (!before != !changed) ||
            (before && changed && before->getHash() != changed->getHash());

        if (!different)
        {
            continue;
        }

        const TrackedFile* current = ServiceUtils::headCommit(repository)->findFile(paths[i]);

        if ((!current) != (!changed) ||
            (current && changed && current->getHash() != changed->getHash()))
        {
            throw CommitException(
                "Cannot safely revert; file changed after the target commit: " + paths[i]);
        }

        string full = (root / filesystem::u8path(paths[i])).u8string();

        if (before)
        {
            string content = ServiceUtils::readTracked(
                storage, target->getParentHash(), *before);
            string type = current ? "MODIFIED" : "ADDED";
            repository.getStagingArea().add(
                StagingEntry(paths[i], type, before->getHash()));

            string stagedPath = storage.getMetadataPath() + "/staging/files/" + paths[i];

            if (!FileManager::writeFile(stagedPath, content))
            {
                throw CommitException("Could not stage revert content.");
            }

            ServiceUtils::writeWorking(full, content);
        }
        else
        {
            repository.getStagingArea().add(StagingEntry(paths[i], "DELETED", ""));
            FileManager::removeFile(full);
        }
    }

    if (!storage.saveRepository(repository))
    {
        throw CommitException("Could not save revert staging state.");
    }

    return commit("Revert \"" + target->getMessage() + "\"");
}

string CommitService::commitAuto(AiService& ai)
{
    if (!storage.isInitialized())
    {
        throw CommitException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw CommitException("Cannot commit in detached HEAD.");
    }

    if (repository.getMergeState().isActive())
    {
        throw CommitException("A merge is in progress; finish or abort it first.");
    }

    if (!repository.getConfig().hasUser() || !repository.getConfig().isValidEmail())
    {
        throw CommitException("Run git register before committing.");
    }

    if (repository.getStagingArea().isEmpty())
    {
        throw CommitException("Nothing to commit; staging area is empty.");
    }

    string message = ai.generateCommitMessage();
    return commit(message);
}

string CommitService::commitVoice()
{
    if (!storage.isInitialized())
    {
        throw CommitException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw CommitException("Cannot commit in detached HEAD.");
    }

    if (repository.getMergeState().isActive())
    {
        throw CommitException("A merge is in progress; finish or abort it first.");
    }

    if (!repository.getConfig().hasUser() || !repository.getConfig().isValidEmail())
    {
        throw CommitException("Run git register before committing.");
    }

    if (repository.getStagingArea().isEmpty())
    {
        throw CommitException("Nothing to commit; staging area is empty.");
    }

    string voicePath = getenv("MYGIT_VOICE") ? getenv("MYGIT_VOICE") : "";

    if (voicePath.empty())
    {
        throw CommitException("MYGIT_VOICE environment variable is not set.");
    }

    string requestPath = storage.getMetadataPath() + "/VOICE_REQUEST.txt";
    ofstream out(requestPath, ios::binary | ios::trunc);

    if (!out)
    {
        throw CommitException("Could not create VOICE_REQUEST.txt.");
    }

    MyArrayList<string> stagedPaths = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < stagedPaths.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(stagedPaths[i]);
        out << entry->getChangeType() << " " << entry->getPath() << "\n";

        if (entry->getChangeType() != "DELETED")
        {
            string content;
            string stagedPath = storage.getMetadataPath() + "/staging/files/" + entry->getPath();

            if (FileManager::readFile(stagedPath, content))
            {
                out << "--- new content ---\n";
                out << content << "\n";
            }
        }
    }

    out.close();

    string command = "python \"" + voicePath + "\" \"" + requestPath + "\"";
    FILE* pipe = _popen(command.c_str(), "r");

    if (!pipe)
    {
        throw CommitException("Could not execute mygit-voice.");
    }

    char buffer[256];
    string message;

    while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
    {
        message += buffer;
    }

    int exitCode = _pclose(pipe) >> 8;

    if (exitCode == 0)
    {
        FileManager::removeFile(requestPath);
        return commit(message);
    }
    else if (exitCode == 1)
    {
        FileManager::removeFile(requestPath);
        throw CommitException("Voice commit cancelled.");
    }
    else
    {
        FileManager::removeFile(requestPath);
        throw CommitException("Voice commit failed.");
    }
}