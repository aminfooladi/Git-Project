#include "WorkspaceService.h"
#include "../Algorithms/MerkleTree.h"
#include "ServiceUtils.h"
#include <filesystem>
#include <sstream>

WorkspaceService::WorkspaceService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store)
{
}

void WorkspaceService::ensureReady() const
{
    if (!storage.isInitialized())
    {
        throw WorkspaceException("Not a mygit repository.");
    }
}

string WorkspaceService::absolutePath(const string& relative) const
{
    if (!ServiceUtils::safeRelative(relative))
    {
        throw WorkspaceException("Invalid path.");
    }

    filesystem::path root = filesystem::weakly_canonical(
        filesystem::u8path(repository.getRootPath()));
    filesystem::path full = filesystem::weakly_canonical(
        root / filesystem::u8path(relative));
    filesystem::path rel = full.lexically_relative(root);

    if (rel.empty() || rel.generic_u8string().find("..") == 0)
    {
        throw WorkspaceException("Path is outside the working area.");
    }

    return full.u8string();
}

void WorkspaceService::add(const string& input)
{
    ensureReady();

    if (repository.isDetachedHead())
    {
        throw WorkspaceException("Cannot stage files in detached HEAD.");
    }

    string path = input == "." ? repository.getRootPath() : absolutePath(input);
    filesystem::path root = filesystem::u8path(repository.getRootPath());
    filesystem::path selected = filesystem::u8path(path);

    if (!filesystem::exists(selected))
    {
        throw WorkspaceException("Path does not exist: " + input);
    }

    auto stageOne = [&](const filesystem::path& file)
        {
            if (!filesystem::is_regular_file(file))
            {
                return;
            }

            string relative = ServiceUtils::normalize(file.lexically_relative(root));

            if (!ServiceUtils::safeRelative(relative))
            {
                return;
            }

            string content = ServiceUtils::readWorking(file.u8string());
            string hash = Hasher::hashBlob(content);
            const Commit* head = ServiceUtils::headCommit(repository);
            const TrackedFile* old = head ? head->findFile(relative) : nullptr;

            if (old && old->getHash() == hash)
            {
                repository.getStagingArea().remove(relative);
                return;
            }

            string type = old ? "MODIFIED" : "ADDED";
            repository.getStagingArea().add(StagingEntry(relative, type, hash));

            string staged = storage.getMetadataPath() + "/staging/files/" + relative;

            if (!FileManager::writeFile(staged, content))
            {
                throw WorkspaceException("Could not stage file: " + relative);
            }
        };

    if (filesystem::is_regular_file(selected))
    {
        stageOne(selected);
    }
    else
    {
        for (auto it = filesystem::recursive_directory_iterator(selected);
            it != filesystem::recursive_directory_iterator(); ++it)
        {
            if (it->is_symlink())
            {
                if (it->is_directory())
                {
                    it.disable_recursion_pending();
                }
                continue;
            }

            if (it->is_directory() && it->path().filename() == ".mygit")
            {
                it.disable_recursion_pending();
                continue;
            }

            if (it->is_regular_file())
            {
                stageOne(it->path());
            }
        }
    }

    const Commit* head = ServiceUtils::headCommit(repository);

    if (head)
    {
        MyArrayList<string> paths = head->getFiles().getKeysInOrder();

        for (size_t i = 0; i < paths.size(); ++i)
        {
            string full = (root / filesystem::u8path(paths[i])).u8string();
            bool selectedPath = input == "." || paths[i] == input ||
                paths[i].find(input + "/") == 0;

            if (selectedPath && !FileManager::exists(full))
            {
                repository.getStagingArea().add(StagingEntry(paths[i], "DELETED", ""));
            }
        }
    }

    ServiceUtils::save(repository, storage);
}

void WorkspaceService::remove(const string& relative)
{
    ensureReady();

    if (!ServiceUtils::safeRelative(relative))
    {
        throw WorkspaceException("Invalid file path.");
    }

    const Commit* head = ServiceUtils::headCommit(repository);
    bool tracked = head && head->hasFile(relative);
    const StagingEntry* staged = repository.getStagingArea().find(relative);

    if (!tracked && staged == nullptr)
    {
        throw WorkspaceException("File is not tracked: " + relative);
    }

    string full = absolutePath(relative);

    if (FileManager::exists(full) && !FileManager::removeFile(full))
    {
        throw WorkspaceException("Could not remove file: " + relative);
    }

    if (staged && staged->getChangeType() == "ADDED" && !tracked)
    {
        repository.getStagingArea().remove(relative);
    }
    else
    {
        repository.getStagingArea().add(StagingEntry(relative, "DELETED", ""));
    }

    ServiceUtils::save(repository, storage);
}

string WorkspaceService::status() const
{
    ensureReady();

    ostringstream out;

    if (repository.isDetachedHead())
    {
        out << "HEAD detached at " << repository.getHeadCommitId() << '\n';
    }
    else
    {
        out << "On branch " << repository.getHeadBranch() << '\n';
    }

    if (repository.getMergeState().isActive())
    {
        out << "Merge in progress\n";
    }

    out << "Staged:\n";
    MyArrayList<string> staged = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < staged.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(staged[i]);
        out << "  " << entry->getChangeType() << " " << entry->getPath() << '\n';
    }

    out << "Modified:\n";

    for (size_t i = 0; i < staged.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(staged[i]);

        if (entry->getChangeType() == "DELETED")
        {
            continue;
        }

        string full = absolutePath(staged[i]);

        if (FileManager::exists(full) && Hasher::hashFile(full) != entry->getHash())
        {
            out << "  " << staged[i] << '\n';
        }
    }

    const Commit* head = ServiceUtils::headCommit(repository);

    if (head)
    {
        MyArrayList<string> tracked = head->getFiles().getKeysInOrder();

        for (size_t i = 0; i < tracked.size(); ++i)
        {
            const StagingEntry* entry = repository.getStagingArea().find(tracked[i]);

            if (entry)
            {
                continue;
            }

            string full = absolutePath(tracked[i]);

            if (!FileManager::exists(full))
            {
                continue;
            }

            if (Hasher::hashFile(full) != head->findFile(tracked[i])->getHash())
            {
                out << "  " << tracked[i] << '\n';
            }
        }
    }

    out << "Deleted:\n";

    if (head)
    {
        MyArrayList<string> tracked = head->getFiles().getKeysInOrder();

        for (size_t i = 0; i < tracked.size(); ++i)
        {
            if (repository.getStagingArea().contains(tracked[i]))
            {
                continue;
            }

            if (!FileManager::exists(absolutePath(tracked[i])))
            {
                out << "  " << tracked[i] << '\n';
            }
        }
    }

    out << "Untracked:\n";
    filesystem::path root = filesystem::u8path(repository.getRootPath());

    for (auto it = filesystem::recursive_directory_iterator(root);
        it != filesystem::recursive_directory_iterator(); ++it)
    {
        if (it->is_symlink())
        {
            if (it->is_directory())
            {
                it.disable_recursion_pending();
            }
            continue;
        }

        if (it->is_directory() && it->path().filename() == ".mygit")
        {
            it.disable_recursion_pending();
            continue;
        }

        if (!it->is_regular_file())
        {
            continue;
        }

        string rel = ServiceUtils::normalize(it->path().lexically_relative(root));

        if ((!head || !head->hasFile(rel)) &&
            !repository.getStagingArea().contains(rel))
        {
            out << "  " << rel << '\n';
        }
    }

    return out.str();
}

string WorkspaceService::listFiles() const
{
    ensureReady();

    MyArrayList<string> all;
    const Commit* head = ServiceUtils::headCommit(repository);

    if (head)
    {
        MyArrayList<string> keys = head->getFiles().getKeysInOrder();

        for (size_t i = 0; i < keys.size(); ++i)
        {
            all.pushBack(keys[i]);
        }
    }

    MyArrayList<string> staged = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < staged.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(staged[i]);

        if (entry->getChangeType() == "DELETED")
        {
            continue;
        }

        bool found = false;

        for (size_t j = 0; j < all.size(); ++j)
        {
            if (all[j] == staged[i])
            {
                found = true;
            }
        }

        if (!found)
        {
            all.pushBack(staged[i]);
        }
    }

    ostringstream out;

    for (size_t i = 0; i < all.size(); ++i)
    {
        out << all[i] << '\n';
    }

    return out.str();
}

void WorkspaceService::restore(const string& relative, bool stagedOnly)
{
    ensureReady();

    if (!ServiceUtils::safeRelative(relative))
    {
        throw WorkspaceException("Invalid path.");
    }

    if (stagedOnly)
    {
        if (!repository.getStagingArea().remove(relative))
        {
            throw WorkspaceException("File is not staged.");
        }

        string staged = storage.getMetadataPath() + "/staging/files/" + relative;
        FileManager::removeFile(staged);
        ServiceUtils::save(repository, storage);
        return;
    }

    const StagingEntry* staged = repository.getStagingArea().find(relative);
    const Commit* head = ServiceUtils::headCommit(repository);

    if (staged && staged->getChangeType() != "DELETED")
    {
        string content;

        if (!FileManager::readFile(storage.getMetadataPath() + "/staging/files/" + relative, content))
        {
            throw WorkspaceException("Staged content is missing.");
        }

        ServiceUtils::writeWorking(absolutePath(relative), content);
        return;
    }

    const TrackedFile* tracked = head ? head->findFile(relative) : nullptr;

    if (!tracked)
    {
        throw WorkspaceException("No committed or staged version exists for this file.");
    }

    string content = ServiceUtils::readTracked(
        storage, repository.getHeadCommitId(), *tracked);
    ServiceUtils::writeWorking(absolutePath(relative), content);
    repository.getStagingArea().remove(relative);
    ServiceUtils::save(repository, storage);
}

bool WorkspaceService::isClean() const
{
    if (!repository.getStagingArea().isEmpty())
    {
        return false;
    }

    const Commit* head = ServiceUtils::headCommit(repository);
    filesystem::path root = filesystem::u8path(repository.getRootPath());

    for (auto it = filesystem::recursive_directory_iterator(root);
        it != filesystem::recursive_directory_iterator(); ++it)
    {
        if (it->is_symlink())
        {
            if (it->is_directory())
            {
                it.disable_recursion_pending();
            }
            continue;
        }

        if (it->is_directory() && it->path().filename() == ".mygit")
        {
            it.disable_recursion_pending();
            continue;
        }

        if (!it->is_regular_file())
        {
            continue;
        }

        string rel = ServiceUtils::normalize(it->path().lexically_relative(root));
        const TrackedFile* file = head ? head->findFile(rel) : nullptr;

        if (!file || Hasher::hashFile(it->path().u8string()) != file->getHash())
        {
            return false;
        }
    }

    if (head)
    {
        MyArrayList<string> paths = head->getFiles().getKeysInOrder();

        for (size_t i = 0; i < paths.size(); ++i)
        {
            if (!FileManager::exists((root / filesystem::u8path(paths[i])).u8string()))
            {
                return false;
            }
        }
    }

    return true;
}

string WorkspaceService::blocks(const string& path) const
{
    ensureReady();

    if (!ServiceUtils::safeRelative(path))
    {
        throw WorkspaceException("Invalid path.");
    }

    string fullPath = absolutePath(path);

    if (!FileManager::exists(fullPath))
    {
        throw WorkspaceException("File does not exist: " + path);
    }

    string currentContent = ServiceUtils::readWorking(fullPath);

    const Commit* head = ServiceUtils::headCommit(repository);
    string oldContent;

    if (head)
    {
        const TrackedFile* tracked = head->findFile(path);

        if (tracked)
        {
            oldContent = ServiceUtils::readTracked(
                storage, repository.getHeadCommitId(), *tracked);
        }
    }

    MerkleTree tree;
    tree.buildFromContent(currentContent, 1024);

    ostringstream out;
    out << "File: " << path << "\n";
    out << "Blocks: " << tree.getBlockCount() << "\n";
    out << "Block size: " << tree.getBlockSize() << " bytes\n";
    out << "Root hash: " << tree.getRootHash() << "\n";

    MyArrayList<size_t> changed = tree.getChangedBlocks(oldContent, currentContent);

    if (changed.isEmpty())
    {
        out << "Changed blocks: (none)\n";
    }
    else
    {
        out << "Changed blocks:";

        for (size_t i = 0; i < changed.size(); ++i)
        {
            out << " " << changed[i];
        }

        out << "\n";
    }

    return out.str();
}