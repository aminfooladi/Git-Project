#include "RemoteService.h"
#include "../Storage/RepositoryStorage.h"
#include "ServiceUtils.h"
#include "BranchService.h"
#include "WorkspaceService.h"
#include <filesystem>
#include <sstream>

namespace
{
    namespace fs = std::filesystem;

    bool copyDirectory(const fs::path& from, const fs::path& to)
    {
        error_code error;

        if (!fs::exists(from, error))
        {
            return false;
        }

        fs::create_directories(to, error);

        if (error)
        {
            return false;
        }

        for (fs::recursive_directory_iterator it(from, error), end;
            it != end && !error; ++it)
        {
            fs::path rel = it->path().lexically_relative(from);
            fs::path dest = to / rel;

            if (it->is_directory())
            {
                fs::create_directories(dest, error);
            }
            else if (it->is_regular_file())
            {
                fs::create_directories(dest.parent_path(), error);
                fs::copy_file(it->path(), dest,
                    fs::copy_options::overwrite_existing, error);
            }

            if (error)
            {
                return false;
            }
        }

        return true;
    }

    bool ancestor(const Repository& repository,
        const string& older,
        const string& newer)
    {
        string id = newer;

        while (!id.empty())
        {
            if (id == older)
            {
                return true;
            }

            const Commit* commit = repository.findCommit(id);

            if (!commit)
            {
                return false;
            }

            id = commit->getParentHash();
        }

        return older.empty();
    }

    void copyCommitObjects(const Repository& from,
        const StorageInterface& fromStore,
        Repository& to,
        const StorageInterface& toStore,
        const string& head)
    {
        string id = head;

        while (!id.empty() && !to.hasCommit(id))
        {
            const Commit* commit = from.findCommit(id);

            if (!commit)
            {
                throw RemoteException("Remote history contains a missing commit.");
            }

            fs::path src = fs::u8path(fromStore.getMetadataPath() + "/commits/" + id);
            fs::path dst = fs::u8path(toStore.getMetadataPath() + "/commits/" + id);

            if (!copyDirectory(src, dst))
            {
                throw RemoteException("Could not transfer commit object: " + id);
            }

            if (!to.addCommit(*commit))
            {
                throw RemoteException("Could not register transferred commit: " + id);
            }

            id = commit->getParentHash();
        }
    }
}

RemoteService::RemoteService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store)
{
}

void RemoteService::requireRemote() const
{
    if (!repository.getConfig().hasRemote())
    {
        throw RemoteException("Remote path is not configured. Run git remote first.");
    }
}

void RemoteService::setRemote(const string& path)
{
    if (path.empty())
    {
        throw RemoteException("Remote path cannot be empty.");
    }

    error_code error;
    fs::path remotePath = fs::absolute(fs::u8path(path), error);

    if (error)
    {
        throw RemoteException("Invalid remote path.");
    }

    fs::path local = fs::weakly_canonical(
        fs::u8path(repository.getRootPath()), error);

    if (!error && fs::weakly_canonical(remotePath, error) == local)
    {
        throw RemoteException("Remote path cannot be the local working directory.");
    }

    repository.getConfig().setRemotePath(remotePath.u8string());

    if (!storage.saveRepository(repository))
    {
        throw RemoteException("Could not save remote configuration.");
    }
}

void RemoteService::push(const string& branchName)
{
    requireRemote();

    if (repository.getMergeState().isActive())
    {
        throw RemoteException("Cannot push during a merge.");
    }

    BranchTree::BranchNode* localBranch = repository.getBranches().find(branchName);

    if (!localBranch || localBranch->headCommitId.empty())
    {
        throw RemoteException("Local branch has no commits.");
    }

    string remotePath = repository.getConfig().getRemotePath();
    Repository remote(remotePath);
    RepositoryStorage remoteStore(remotePath);

    if (!remoteStore.isInitialized())
    {
        if (fs::exists(fs::u8path(remotePath)) &&
            !fs::is_empty(fs::u8path(remotePath)))
        {
            throw RemoteException(
                "Remote directory is not empty and is not a mygit repository.");
        }

        if (!remoteStore.initialize())
        {
            throw RemoteException("Could not initialize remote repository.");
        }

        remote.getBranches().createRoot("main");
        remote.setHeadBranch("main");
        remote.setRootPath(remotePath);
        remote.getConfig().setUserName(repository.getConfig().getUserName());
        remote.getConfig().setUserEmail(repository.getConfig().getUserEmail());

        if (!remoteStore.saveRepository(remote))
        {
            throw RemoteException("Could not initialize remote metadata.");
        }
    }
    else if (!remoteStore.loadRepository(remote))
    {
        throw RemoteException("Could not load remote repository.");
    }

    string remoteHead;
    const string* ref = remote.getReferences().get(branchName);

    if (ref)
    {
        remoteHead = *ref;
    }

    if (!remoteHead.empty() &&
        !ancestor(repository, remoteHead, localBranch->headCommitId))
    {
        throw RemoteException(
            "Push rejected: remote contains commits not present in local history.");
    }

    copyCommitObjects(repository, storage, remote, remoteStore,
        localBranch->headCommitId);

    if (!remote.getBranches().find(branchName))
    {
        if (remote.getBranches().isEmpty())
        {
            remote.getBranches().createRoot(branchName);
        }
        else
        {
            string parentName = localBranch->parentName;

            if (parentName.empty() || !remote.getBranches().find(parentName))
            {
                parentName = remote.getBranches().getRoot()->name;
            }

            if (!remote.getBranches().createBranch(
                branchName, parentName, localBranch->forkCommitId))
            {
                throw RemoteException("Could not create remote branch reference.");
            }
        }
    }

    string cursor = localBranch->headCommitId;
    MyArrayList<string> pending;

    while (!cursor.empty() && cursor != remoteHead)
    {
        pending.pushBack(cursor);
        const Commit* commit = repository.findCommit(cursor);

        if (!commit)
        {
            throw RemoteException("Local commit history is incomplete.");
        }

        cursor = commit->getParentHash();
    }

    for (size_t i = pending.size(); i > 0; --i)
    {
        if (!remote.getBranches().addCommit(branchName, pending[i - 1]))
        {
            throw RemoteException("Could not update remote branch history.");
        }
    }

    remote.getReferences().set(branchName, localBranch->headCommitId);
    remote.getConfig().setRemotePath("");

    if (!remoteStore.saveRepository(remote))
    {
        throw RemoteException("Could not save remote repository.");
    }
}

void RemoteService::pull(const string& branchName)
{
    requireRemote();

    if (repository.getMergeState().isActive())
    {
        throw RemoteException("Cannot pull during a merge.");
    }

    WorkspaceService workspace(repository, storage);

    if (!workspace.isClean())
    {
        throw RemoteException(
            "Pull requires a completely clean working area and staging area.");
    }

    string remotePath = repository.getConfig().getRemotePath();
    Repository remote(remotePath);
    RepositoryStorage remoteStore(remotePath);

    if (!remoteStore.loadRepository(remote))
    {
        throw RemoteException("Remote repository is unavailable.");
    }

    BranchTree::BranchNode* remoteBranch = remote.getBranches().find(branchName);

    if (!remoteBranch || remoteBranch->headCommitId.empty())
    {
        throw RemoteException("Remote branch does not exist.");
    }

    string localHead = repository.getHeadCommitId();

    if (!localHead.empty() &&
        !ancestor(remote, localHead, remoteBranch->headCommitId))
    {
        throw RemoteException(
            "Pull rejected: local branch contains unpublished commits.");
    }

    string id = remoteBranch->headCommitId;
    MyArrayList<string> pending;

    while (!id.empty() && !repository.hasCommit(id))
    {
        const Commit* commit = remote.findCommit(id);

        if (!commit)
        {
            throw RemoteException("Remote history is incomplete.");
        }

        pending.pushBack(id);
        id = commit->getParentHash();
    }

    copyCommitObjects(remote, remoteStore, repository, storage,
        remoteBranch->headCommitId);

    if (!repository.getBranches().find(branchName))
    {
        if (repository.getBranches().isEmpty())
        {
            repository.getBranches().createRoot(branchName);
        }
        else
        {
            repository.getBranches().createBranch(
                branchName, repository.getBranches().getRoot()->name, localHead);
        }
    }
    ServiceUtils::recordUndo(repository, storage);
    for (size_t i = pending.size(); i > 0; --i)
    {
        repository.getBranches().addCommit(branchName, pending[i - 1]);
    }

    repository.getBranches().updateHead(branchName, remoteBranch->headCommitId);
    repository.getReferences().set(branchName, remoteBranch->headCommitId);

    if (!repository.isDetachedHead() &&
        repository.getHeadBranch() == branchName)
    {
        const Commit* oldCommit = localHead.empty()
            ? nullptr : repository.findCommit(localHead);
        const Commit* target = repository.findCommit(remoteBranch->headCommitId);
        fs::path root = fs::u8path(repository.getRootPath());

        if (oldCommit)
        {
            MyArrayList<string> oldPaths = oldCommit->getFiles().getKeysInOrder();

            for (size_t i = 0; i < oldPaths.size(); ++i)
            {
                if (!target || !target->hasFile(oldPaths[i]))
                {
                    FileManager::removeFile(
                        (root / fs::u8path(oldPaths[i])).u8string());
                }
            }
        }

        if (target)
        {
            MyArrayList<string> paths = target->getFiles().getKeysInOrder();

            for (size_t i = 0; i < paths.size(); ++i)
            {
                const TrackedFile* file = target->findFile(paths[i]);
                ServiceUtils::writeWorking(
                    (root / fs::u8path(paths[i])).u8string(),
                    ServiceUtils::readTracked(
                        storage, remoteBranch->headCommitId, *file));
            }
        }
    }

    if (!storage.saveRepository(repository))
    {
        throw RemoteException("Could not save pulled repository.");
    }
}

void RemoteService::clone(const string& remotePath, const string& localPath)
{
    if (localPath.empty() || remotePath.empty())
    {
        throw RemoteException("Clone paths cannot be empty.");
    }

    error_code error;
    fs::path source = fs::absolute(fs::u8path(remotePath), error);

    if (error)
    {
        throw RemoteException("Invalid remote path.");
    }

    fs::path destination = fs::absolute(fs::u8path(localPath), error);

    if (error)
    {
        throw RemoteException("Invalid local path.");
    }

    if (fs::exists(destination) && !fs::is_empty(destination))
    {
        throw RemoteException(
            "Clone destination must not exist or must be empty.");
    }

    Repository remote(source.u8string());
    RepositoryStorage remoteStore(source.u8string());

    if (!remoteStore.loadRepository(remote))
    {
        throw RemoteException("Source is not a valid mygit repository.");
    }

    fs::create_directories(destination, error);

    if (error || !copyDirectory(fs::u8path(remoteStore.getMetadataPath()),
        destination / ".mygit"))
    {
        throw RemoteException("Could not copy remote repository.");
    }

    repository = Repository(destination.u8string());
    storage.setRepositoryPath(destination.u8string());

    if (!storage.loadRepository(repository))
    {
        throw RemoteException("Could not open cloned repository.");
    }

    repository.getConfig().setRemotePath(source.u8string());
    string mainHead;
    const string* ref = repository.getReferences().get("main");

    if (ref)
    {
        mainHead = *ref;
    }

    if (!mainHead.empty())
    {
        const Commit* commit = repository.findCommit(mainHead);

        if (commit)
        {
            MyArrayList<string> paths = commit->getFiles().getKeysInOrder();

            for (size_t i = 0; i < paths.size(); ++i)
            {
                const TrackedFile* file = commit->findFile(paths[i]);
                ServiceUtils::writeWorking(
                    (destination / fs::u8path(paths[i])).u8string(),
                    ServiceUtils::readTracked(storage, mainHead, *file));
            }
        }
    }

    if (!storage.saveRepository(repository))
    {
        throw RemoteException("Could not save clone configuration.");
    }
}

int RemoteService::createPullRequest(const string& source,
    const string& target,
    const string& title)
{
    requireRemote();

    if (source == target || title.empty())
    {
        throw RemoteException("Invalid pull request details.");
    }

    string path = repository.getConfig().getRemotePath();
    Repository remote(path);
    RepositoryStorage remoteStore(path);

    if (!remoteStore.loadRepository(remote))
    {
        throw RemoteException("Remote repository is unavailable.");
    }

    BranchTree::BranchNode* sourceBranch = remote.getBranches().find(source);
    BranchTree::BranchNode* targetBranch = remote.getBranches().find(target);

    if (!sourceBranch || !targetBranch ||
        sourceBranch->headCommitId.empty() ||
        targetBranch->headCommitId.empty())
    {
        throw RemoteException(
            "Both branches must be pushed before opening a pull request.");
    }

    MyArrayList<PullRequest> requests;

    if (!remoteStore.loadPullRequests(requests))
    {
        requests.clear();
    }

    for (size_t i = 0; i < requests.size(); ++i)
    {
        if (requests[i].isOpen())
        {
            throw RemoteException("Only one OPEN pull request is allowed at a time.");
        }
    }

    if (!ancestor(remote, targetBranch->headCommitId, sourceBranch->headCommitId))
    {
        throw RemoteException("Pull request requires fast-forward history.");
    }

    int id = 1;

    for (size_t i = 0; i < requests.size(); ++i)
    {
        if (requests[i].getId() >= id)
        {
            id = requests[i].getId() + 1;
        }
    }

    requests.pushBack(PullRequest(id, source, target, title));

    if (!remoteStore.savePullRequests(requests))
    {
        throw RemoteException("Could not save pull request.");
    }

    return id;
}

string RemoteService::listPullRequests() const
{
    requireRemote();
    string path = repository.getConfig().getRemotePath();
    RepositoryStorage remoteStore(path);
    MyArrayList<PullRequest> requests;

    if (!remoteStore.loadPullRequests(requests))
    {
        throw RemoteException("Could not load pull requests.");
    }

    ostringstream out;

    for (size_t i = 0; i < requests.size(); ++i)
    {
        out << requests[i].getId() << " | "
            << requests[i].getTitle() << " | "
            << requests[i].getSourceBranch() << " -> "
            << requests[i].getTargetBranch() << " | "
            << requests[i].getStatus() << '\n';
    }

    return out.str();
}

void RemoteService::rejectPullRequest(int id)
{
    requireRemote();
    string path = repository.getConfig().getRemotePath();
    RepositoryStorage remoteStore(path);
    MyArrayList<PullRequest> requests;

    if (!remoteStore.loadPullRequests(requests))
    {
        throw RemoteException("Could not load pull requests.");
    }

    bool found = false;

    for (size_t i = 0; i < requests.size(); ++i)
    {
        if (requests[i].getId() == id && requests[i].isOpen())
        {
            requests[i].setStatus("REJECTED");
            found = true;
        }
    }

    if (!found)
    {
        throw RemoteException("OPEN pull request not found.");
    }

    if (!remoteStore.savePullRequests(requests))
    {
        throw RemoteException("Could not save pull request.");
    }
}

void RemoteService::acceptPullRequest(int id)
{
    requireRemote();
    string path = repository.getConfig().getRemotePath();
    Repository remote(path);
    RepositoryStorage remoteStore(path);

    if (!remoteStore.loadRepository(remote))
    {
        throw RemoteException("Remote repository unavailable.");
    }

    MyArrayList<PullRequest> requests;

    if (!remoteStore.loadPullRequests(requests))
    {
        throw RemoteException("Could not load pull requests.");
    }

    PullRequest* chosen = nullptr;

    for (size_t i = 0; i < requests.size(); ++i)
    {
        if (requests[i].getId() == id && requests[i].isOpen())
        {
            chosen = &requests[i];
        }
    }

    if (!chosen)
    {
        throw RemoteException("OPEN pull request not found.");
    }

    BranchTree::BranchNode* sourceBranch =
        remote.getBranches().find(chosen->getSourceBranch());
    BranchTree::BranchNode* targetBranch =
        remote.getBranches().find(chosen->getTargetBranch());

    if (!sourceBranch || !targetBranch ||
        !ancestor(remote, targetBranch->headCommitId, sourceBranch->headCommitId))
    {
        throw RemoteException("Pull request is no longer fast-forwardable.");
    }

    string sourceId = sourceBranch->headCommitId;
    MyArrayList<string> pending;

    while (!sourceId.empty() && sourceId != targetBranch->headCommitId)
    {
        pending.pushBack(sourceId);
        const Commit* commit = remote.findCommit(sourceId);

        if (!commit)
        {
            throw RemoteException("Remote commit history is incomplete.");
        }

        sourceId = commit->getParentHash();
    }

    for (size_t i = pending.size(); i > 0; --i)
    {
        remote.getBranches().addCommit(chosen->getTargetBranch(), pending[i - 1]);
    }

    remote.getBranches().updateHead(
        chosen->getTargetBranch(), sourceBranch->headCommitId);
    remote.getReferences().set(
        chosen->getTargetBranch(), sourceBranch->headCommitId);
    chosen->setStatus("MERGED");

    if (!remoteStore.saveRepository(remote) ||
        !remoteStore.savePullRequests(requests))
    {
        throw RemoteException("Could not persist accepted pull request.");
    }
}