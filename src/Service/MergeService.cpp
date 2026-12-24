#include "MergeService.h"
#include "CommitService.h"
#include "WorkspaceService.h"
#include "ServiceUtils.h"
#include "../Algorithms/DiffEngine.h"
#include "../DataStructures/MyHashMap.h"
#include "../DataStructures/MyPriorityQueue.h"
#include <filesystem>

namespace
{
    struct LcaQueueEntry
    {
        long long time;
        string id;

        bool operator<(const LcaQueueEntry& other) const
        {
            return time < other.time;
        }
    };
}

namespace
{
    bool getContent(const Repository& repository,
        const StorageInterface& storage,
        const string& commitId,
        const string& path,
        string& content,
        string& hash)
    {
        const Commit* commit = commitId.empty() ? nullptr : repository.findCommit(commitId);

        if (!commit)
        {
            return false;
        }

        const TrackedFile* file = commit->findFile(path);

        if (!file)
        {
            return false;
        }

        hash = file->getHash();
        content = ServiceUtils::readTracked(storage, commitId, *file);
        return true;
    }
}

MergeService::MergeService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store)
{
}

string MergeService::findLca(const string& first, const string& second) const
{
    MyHashMap<string, bool> ancestors;
    MyPriorityQueue<LcaQueueEntry> queue;

    queue.push({ 0, first });

    while (!queue.isEmpty())
    {
        LcaQueueEntry entry = queue.pop();

        if (ancestors.contains(entry.id))
        {
            continue;
        }

        ancestors.insert(entry.id, true);

        const Commit* commit = repository.findCommit(entry.id);

        if (!commit)
        {
            continue;
        }

        if (!commit->getParentHash().empty())
        {
            queue.push({ 0, commit->getParentHash() });
        }

        if (!commit->getSecondParentHash().empty())
        {
            queue.push({ 0, commit->getSecondParentHash() });
        }
    }

    queue.push({ 0, second });

    while (!queue.isEmpty())
    {
        LcaQueueEntry entry = queue.pop();

        if (ancestors.contains(entry.id))
        {
            return entry.id;
        }

        const Commit* commit = repository.findCommit(entry.id);

        if (!commit)
        {
            continue;
        }

        if (!commit->getParentHash().empty())
        {
            queue.push({ 0, commit->getParentHash() });
        }

        if (!commit->getSecondParentHash().empty())
        {
            queue.push({ 0, commit->getSecondParentHash() });
        }
    }

    return "";
}

void MergeService::merge(const string& sourceBranch)
{
    if (!storage.isInitialized())
    {
        throw MergeException("Not a mygit repository.");
    }

    if (repository.isDetachedHead())
    {
        throw MergeException("Cannot merge in detached HEAD.");
    }

    if (repository.getMergeState().isActive())
    {
        throw MergeException("Another merge is already in progress.");
    }

    WorkspaceService workspace(repository, storage);

    if (!workspace.isClean())
    {
        throw MergeException("Working area and staging must be clean before merge.");
    }

    BranchTree::BranchNode* source = repository.getBranches().find(sourceBranch);

    if (!source)
    {
        throw MergeException("Source branch not found.");
    }

    if (sourceBranch == repository.getHeadBranch())
    {
        throw MergeException("Cannot merge a branch into itself.");
    }

    string oursId = repository.getHeadCommitId();
    string theirsId = source->headCommitId;

    if (oursId.empty() || theirsId.empty())
    {
        throw MergeException("Both branches must contain at least one commit.");
    }

    string baseId = findLca(oursId, theirsId);

    if (baseId.empty())
    {
        throw MergeException("Branches do not share a common ancestor.");
    }

    if (baseId == theirsId)
    {
        return;
    }

    const Commit* base = repository.findCommit(baseId);
    const Commit* ours = repository.findCommit(oursId);
    const Commit* theirs = repository.findCommit(theirsId);

    MyArrayList<string> paths;

    auto addPaths = [&](const Commit* commit)
        {
            MyArrayList<string> commitPaths = commit->getFiles().getKeysInOrder();

            for (size_t i = 0; i < commitPaths.size(); ++i)
            {
                bool seen = false;

                for (size_t j = 0; j < paths.size(); ++j)
                {
                    if (paths[j] == commitPaths[i])
                    {
                        seen = true;
                    }
                }

                if (!seen)
                {
                    paths.pushBack(commitPaths[i]);
                }
            }
        };

    addPaths(base);
    addPaths(ours);
    addPaths(theirs);

    repository.getMergeState().start(sourceBranch, baseId, theirsId);
    filesystem::path root = filesystem::u8path(repository.getRootPath());

    for (size_t i = 0; i < paths.size(); ++i)
    {
        string path = paths[i];
        string baseContent, baseHash;
        string oursContent, oursHash;
        string theirsContent, theirsHash;

        bool basePresent = getContent(repository, storage, baseId, path, baseContent, baseHash);
        bool oursPresent = getContent(repository, storage, oursId, path, oursContent, oursHash);
        bool theirsPresent = getContent(repository, storage, theirsId, path, theirsContent, theirsHash);

        bool oursChanged = (basePresent != oursPresent) ||
            (basePresent && oursPresent && baseHash != oursHash);
        bool theirsChanged = (basePresent != theirsPresent) ||
            (basePresent && theirsPresent && baseHash != theirsHash);

        if (!theirsChanged)
        {
            continue;
        }

        if (!oursChanged || (oursPresent == theirsPresent && (!oursPresent || oursHash == theirsHash)))
        {
            if (theirsPresent)
            {
                repository.getStagingArea().add(
                    StagingEntry(path, oursPresent ? "MODIFIED" : "ADDED", theirsHash));
                ServiceUtils::writeWorking(
                    (root / filesystem::u8path(path)).u8string(), theirsContent);

                string stagedPath = storage.getMetadataPath() + "/staging/files/" + path;

                if (!FileManager::writeFile(stagedPath, theirsContent))
                {
                    throw MergeException("Could not stage merged file.");
                }
            }
            else
            {
                repository.getStagingArea().add(StagingEntry(path, "DELETED", ""));
                FileManager::removeFile((root / filesystem::u8path(path)).u8string());
            }
        }
        else
        {
            string type = (!oursPresent || !theirsPresent) ? "DELETE_MODIFY" : "MODIFY_MODIFY";
            Conflict conflict(path,
                basePresent ? baseHash : "",
                oursPresent ? oursHash : "",
                theirsPresent ? theirsHash : "",
                type);
            repository.getMergeState().addConflict(conflict);

            string marker = DiffEngine::createConflict(
                oursPresent ? oursContent : "",
                theirsPresent ? theirsContent : "");
            ServiceUtils::writeWorking((root / filesystem::u8path(path)).u8string(), marker);
        }
    }

    if (!repository.getMergeState().hasConflicts())
    {
        repository.getMergeState().finish();
        storage.saveRepository(repository);

        CommitService commitService(repository, storage);
        commitService.commitWithSecondParent(
            "Merge branch '" + sourceBranch + "' into '" + repository.getHeadBranch() + "'",
            theirsId
        );
    }
    else
    {
        if (!storage.saveRepository(repository))
        {
            throw MergeException("Could not persist merge state.");
        }

        throw MergeException("Merge stopped because conflicts must be resolved.");
    }
}

void MergeService::resolve(const string& path, const string& choice)
{
    if (!repository.getMergeState().isActive())
    {
        throw MergeException("No merge is in progress.");
    }

    Conflict* conflict = repository.getMergeState().findConflict(path);

    if (!conflict)
    {
        throw MergeException("File is not conflicted.");
    }

    filesystem::path root = filesystem::u8path(repository.getRootPath());
    string full = (root / filesystem::u8path(path)).u8string();

    if (choice == "ours" || choice == "theirs")
    {
        string id = choice == "ours"
            ? repository.getHeadCommitId()
            : repository.getMergeState().getSourceHeadCommitId();

        string content, hash;
        bool exists = getContent(repository, storage, id, path, content, hash);

        if (exists)
        {
            ServiceUtils::writeWorking(full, content);
            repository.getStagingArea().add(StagingEntry(path, "MODIFIED", hash));

            string stagedPath = storage.getMetadataPath() + "/staging/files/" + path;

            if (!FileManager::writeFile(stagedPath, content))
            {
                throw MergeException("Could not stage resolution.");
            }
        }
        else
        {
            FileManager::removeFile(full);
            repository.getStagingArea().add(StagingEntry(path, "DELETED", ""));
        }
    }
    else if (choice == "manual")
    {
        string content = ServiceUtils::readWorking(full);

        if (ServiceUtils::hasConflictMarkers(content))
        {
            throw MergeException("Conflict markers remain in the manually edited file.");
        }

        repository.getStagingArea().add(
            StagingEntry(path, "MODIFIED", Hasher::hashBlob(content)));

        string stagedPath = storage.getMetadataPath() + "/staging/files/" + path;

        if (!FileManager::writeFile(stagedPath, content))
        {
            throw MergeException("Could not save resolved content.");
        }
    }
    else
    {
        throw MergeException("Resolution must be ours, theirs or manual.");
    }

    if (!conflict->setResolved(choice))
    {
        throw MergeException("Could not mark conflict as resolved.");
    }

    if (repository.getMergeState().areAllResolved())
    {
        string source = repository.getMergeState().getSourceBranch();
        string theirsId = repository.getMergeState().getSourceHeadCommitId();
        repository.getMergeState().finish();

        if (!storage.saveRepository(repository))
        {
            throw MergeException("Could not save resolved merge.");
        }

        CommitService commitService(repository, storage);
        commitService.commitWithSecondParent(
            "Merge branch '" + source + "' into '" + repository.getHeadBranch() + "'",
            theirsId
        );
    }
    else if (!storage.saveRepository(repository))
    {
        throw MergeException("Could not save merge progress.");
    }
}

void MergeService::abort()
{
    if (!repository.getMergeState().isActive())
    {
        throw MergeException("No merge is in progress.");
    }

    string oursId = repository.getHeadCommitId();
    filesystem::path root = filesystem::u8path(repository.getRootPath());
    const Commit* head = repository.findCommit(oursId);

    MyArrayList<string> staged = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < staged.size(); ++i)
    {
        if (!head || !head->hasFile(staged[i]))
        {
            FileManager::removeFile((root / filesystem::u8path(staged[i])).u8string());
        }
    }

    MyLinkedList<Conflict>::Node* conflict = repository.getMergeState().getFirstConflict();

    while (conflict != nullptr)
    {
        if (!head || !head->hasFile(conflict->data.getFilePath()))
        {
            FileManager::removeFile(
                (root / filesystem::u8path(conflict->data.getFilePath())).u8string());
        }

        conflict = conflict->next;
    }

    if (head)
    {
        MyArrayList<string> paths = head->getFiles().getKeysInOrder();

        for (size_t i = 0; i < paths.size(); ++i)
        {
            const TrackedFile* file = head->findFile(paths[i]);
            ServiceUtils::writeWorking(
                (root / filesystem::u8path(paths[i])).u8string(),
                ServiceUtils::readTracked(storage, oursId, *file));
        }
    }

    repository.getStagingArea().clear();
    repository.getMergeState().finish();

    FileManager::removeDirectory(storage.getMetadataPath() + "/staging/files");
    FileManager::createDirectories(storage.getMetadataPath() + "/staging/files");

    if (!storage.saveRepository(repository))
    {
        throw MergeException("Could not persist merge abort.");
    }
}

string MergeService::getConflicts() const
{
    if (!repository.getMergeState().isActive())
    {
        return "";
    }

    string result;
    MyLinkedList<Conflict>::Node* current =
        repository.getMergeState().getFirstConflict();

    while (current != nullptr)
    {
        result += "  " + current->data.getFilePath() + "\n";
        current = current->next;
    }

    return result;
}