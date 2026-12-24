#include "RepositoryStorage.h"
#include "FileManager.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace
{
    bool writeLine(ofstream& out, const string& value)
    {
        out << value.size() << '\n';
        out << value << '\n';
        return out.good();
    }

    bool readLine(ifstream& in, string& value)
    {
        string lengthLine;

        if (!getline(in, lengthLine))
        {
            return false;
        }

        size_t length = 0;

        try
        {
            length = stoull(lengthLine);
        }
        catch (...)
        {
            return false;
        }

        if (length > 100000000ULL)
        {
            return false;
        }

        value.assign(length, '\0');

        if (length > 0)
        {
            in.read(&value[0], static_cast<std::streamsize>(length));

            if (!in)
            {
                return false;
            }
        }

        in.get();
        return true;
    }

    bool writeBool(ofstream& out, bool value)
    {
        out << (value ? "1\n" : "0\n");
        return out.good();
    }

    bool readBool(ifstream& in, bool& value)
    {
        string line;

        if (!getline(in, line))
        {
            return false;
        }

        if (line != "0" && line != "1")
        {
            return false;
        }

        value = (line == "1");
        return true;
    }

    bool writeNumber(ofstream& out, long long value)
    {
        out << value << '\n';
        return out.good();
    }

    bool readNumber(ifstream& in, long long& value)
    {
        string line;

        if (!getline(in, line))
        {
            return false;
        }

        try
        {
            value = stoll(line);
        }
        catch (...)
        {
            return false;
        }

        return true;
    }

    bool safeName(const string& name)
    {
        if (name.empty() || name == "." || name == "..")
        {
            return false;
        }

        return name.find('/') == string::npos &&
            name.find('\\') == string::npos;
    }

    bool safeRelativePath(const string& value)
    {
        if (value.empty())
        {
            return false;
        }

        fs::path path = fs::u8path(value);

        if (path.is_absolute())
        {
            return false;
        }

        for (const auto& part : path)
        {
            if (part == ".." || part == ".mygit")
            {
                return false;
            }
        }

        return true;
    }

    bool clearDirectoryFiles(const string& directory)
    {
        error_code error;

        if (!fs::exists(fs::u8path(directory), error))
        {
            return !error;
        }

        for (const auto& entry : fs::directory_iterator(fs::u8path(directory), error))
        {
            if (error)
            {
                return false;
            }

            fs::remove_all(entry.path(), error);

            if (error)
            {
                return false;
            }
        }

        return true;
    }

    bool saveCommitMetadata(const string& path, const Commit& commit)
    {
        ofstream out(fs::u8path(path), ios::binary | ios::trunc);

        if (!out)
        {
            return false;
        }

        if (!writeLine(out, commit.getHash()) ||
            !writeLine(out, commit.getParentHash()) ||
            !writeLine(out, commit.getSecondParentHash()) ||
            !writeLine(out, commit.getAuthor()) ||
            !writeNumber(out, commit.getTimestamp()) ||
            !writeLine(out, commit.getMessage()))
        {
            return false;
        }

        MyArrayList<string> paths = commit.getFiles().getKeysInOrder();
        writeNumber(out, static_cast<long long>(paths.size()));

        for (size_t i = 0; i < paths.size(); ++i)
        {
            const TrackedFile* file = commit.findFile(paths[i]);

            if (file == nullptr || !safeRelativePath(file->getPath()))
            {
                return false;
            }

            if (!writeLine(out, file->getPath()) ||
                !writeLine(out, file->getHash()) ||
                !writeLine(out, file->getSourceCommitId()) ||
                !writeBool(out, file->hasCopy()))
            {
                return false;
            }
        }

        return out.good();
    }

    bool loadCommitMetadata(const string& path, Commit& commit)
    {
        ifstream in(fs::u8path(path), ios::binary);

        if (!in)
        {
            return false;
        }

        string hash, parent, secondParent, author, message;
        long long timestamp = 0;

        if (!readLine(in, hash) ||
            !readLine(in, parent) ||
            !readLine(in, secondParent) ||
            !readLine(in, author) ||
            !readNumber(in, timestamp) ||
            !readLine(in, message))
        {
            return false;
        }

        long long count = 0;

        if (!readNumber(in, count) || count < 0 || count > 10000000LL)
        {
            return false;
        }

        Commit loaded(hash, parent, secondParent, author, timestamp, message);

        for (long long i = 0; i < count; ++i)
        {
            string filePath, fileHash, sourceId;
            bool hasCopy = false;

            if (!readLine(in, filePath) ||
                !readLine(in, fileHash) ||
                !readLine(in, sourceId) ||
                !readBool(in, hasCopy))
            {
                return false;
            }

            TrackedFile file(filePath, fileHash, sourceId, hasCopy);

            if (!safeRelativePath(filePath) || !file.isValid() || !loaded.addFile(file))
            {
                return false;
            }
        }

        if (!loaded.isValid())
        {
            return false;
        }

        commit = loaded;
        return true;
    }
}

RepositoryStorage::RepositoryStorage(const string& repositoryPath)
    : workingPath(repositoryPath),
    metadataPath((fs::u8path(repositoryPath) / ".mygit").u8string())
{
}

string RepositoryStorage::getMetadataPath() const
{
    return metadataPath;
}

void RepositoryStorage::setRepositoryPath(const string& repositoryPath)
{
    workingPath = repositoryPath;
    metadataPath = (fs::u8path(repositoryPath) / ".mygit").u8string();
}

string RepositoryStorage::commitDirectory(const string& commitId) const
{
    return metadataPath + "/commits/" + commitId;
}

bool RepositoryStorage::initialize()
{
    return FileManager::createDirectories(metadataPath) &&
        FileManager::createDirectories(metadataPath + "/commits") &&
        FileManager::createDirectories(metadataPath + "/refs/heads") &&
        FileManager::createDirectories(metadataPath + "/staging") &&
        FileManager::createDirectories(metadataPath + "/pull-requests");
}

bool RepositoryStorage::isInitialized() const
{
    return FileManager::isDirectory(metadataPath) &&
        FileManager::isDirectory(metadataPath + "/commits") &&
        FileManager::isFile(metadataPath + "/HEAD");
}

bool RepositoryStorage::saveRepository(const Repository& repository)
{
    if (!initialize())
    {
        return false;
    }

    if (!clearDirectoryFiles(metadataPath + "/refs/heads"))
    {
        return false;
    }

    ofstream head(fs::u8path(metadataPath + "/HEAD"), ios::binary | ios::trunc);

    if (!head ||
        !writeBool(head, repository.isDetachedHead()) ||
        !writeLine(head, repository.getHeadBranch()) ||
        !writeLine(head, repository.getDetachedHeadCommitId()))
    {
        return false;
    }

    const Config& config = repository.getConfig();
    ofstream configFile(fs::u8path(metadataPath + "/config"), ios::binary | ios::trunc);

    if (!configFile ||
        !writeLine(configFile, config.getUserName()) ||
        !writeLine(configFile, config.getUserEmail()) ||
        !writeLine(configFile, config.getRemotePath()))
    {
        return false;
    }

    const BST<string, Commit>& commits = repository.getCommits();
    MyArrayList<string> commitIds = commits.getKeysInOrder();

    for (size_t i = 0; i < commitIds.size(); ++i)
    {
        const Commit* commit = commits.find(commitIds[i]);

        if (!safeName(commitIds[i]) || commit == nullptr)
        {
            return false;
        }

        if (!FileManager::createDirectories(commitDirectory(commitIds[i])) ||
            !FileManager::createDirectories(commitDirectory(commitIds[i]) + "/files"))
        {
            return false;
        }

        if (!saveCommitMetadata(commitDirectory(commitIds[i]) + "/metadata", *commit))
        {
            return false;
        }
    }

    const BranchTree& branches = repository.getBranches();
    MyArrayList<string> names = branches.getBranchNames();
    ofstream branchFile(fs::u8path(metadataPath + "/refs/heads/branches.dat"),
        ios::binary | ios::trunc);

    if (!branchFile)
    {
        return false;
    }

    writeNumber(branchFile, static_cast<long long>(names.size()));

    for (size_t i = 0; i < names.size(); ++i)
    {
        BranchTree::BranchNode* node = branches.find(names[i]);

        if (node == nullptr)
        {
            return false;
        }

        if (!writeLine(branchFile, node->name) ||
            !writeLine(branchFile, node->parentName) ||
            !writeLine(branchFile, node->forkCommitId) ||
            !writeLine(branchFile, node->headCommitId))
        {
            return false;
        }

        writeNumber(branchFile, static_cast<long long>(node->commits.size()));

        MyLinkedList<string>::Node* current = node->commits.getHead();

        while (current != nullptr)
        {
            if (!writeLine(branchFile, current->data))
            {
                return false;
            }

            current = current->next;
        }

        if (!safeName(node->name))
        {
            return false;
        }

        ofstream ref(fs::u8path(metadataPath + "/refs/heads/" + node->name),
            ios::binary | ios::trunc);

        if (!ref || !writeLine(ref, node->headCommitId))
        {
            return false;
        }
    }

    const StagingArea& staging = repository.getStagingArea();
    MyArrayList<string> stagedPaths = staging.getPathsInOrder();
    ofstream stagingFile(fs::u8path(metadataPath + "/staging/index"),
        ios::binary | ios::trunc);

    if (!stagingFile)
    {
        return false;
    }

    writeNumber(stagingFile, static_cast<long long>(stagedPaths.size()));

    for (size_t i = 0; i < stagedPaths.size(); ++i)
    {
        const StagingEntry* entry = staging.find(stagedPaths[i]);

        if (entry == nullptr)
        {
            return false;
        }

        if (!writeLine(stagingFile, entry->getPath()) ||
            !writeLine(stagingFile, entry->getChangeType()) ||
            !writeLine(stagingFile, entry->getHash()))
        {
            return false;
        }
    }

    const MergeState& merge = repository.getMergeState();
    ofstream mergeFile(fs::u8path(metadataPath + "/MERGE_STATE"),
        ios::binary | ios::trunc);

    if (!mergeFile ||
        !writeBool(mergeFile, merge.isActive()) ||
        !writeLine(mergeFile, merge.getSourceBranch()) ||
        !writeLine(mergeFile, merge.getBaseCommitId()) ||
        !writeLine(mergeFile, merge.getSourceHeadCommitId()))
    {
        return false;
    }

    writeNumber(mergeFile, static_cast<long long>(merge.getConflictCount()));

    MyLinkedList<Conflict>::Node* conflict = merge.getFirstConflict();

    while (conflict != nullptr)
    {
        const Conflict& item = conflict->data;

        if (!writeLine(mergeFile, item.getFilePath()) ||
            !writeLine(mergeFile, item.getBaseHash()) ||
            !writeLine(mergeFile, item.getOursHash()) ||
            !writeLine(mergeFile, item.getTheirsHash()) ||
            !writeLine(mergeFile, item.getConflictType()) ||
            !writeBool(mergeFile, item.isResolved()) ||
            !writeLine(mergeFile, item.getResolution()))
        {
            return false;
        }

        conflict = conflict->next;
    }

    return head.good() &&
        configFile.good() &&
        branchFile.good() &&
        stagingFile.good() &&
        mergeFile.good();
}

bool RepositoryStorage::loadRepository(Repository& repository)
{
    if (!isInitialized())
    {
        return false;
    }

    repository.getCommits().clear();
    repository.getBranches().clear();
    repository.getReferences().clear();
    repository.getStagingArea().clear();
    repository.getMergeState().finish();
    repository.setRootPath(workingPath);

    bool detached = false;
    string headBranch, detachedId;
    ifstream head(fs::u8path(metadataPath + "/HEAD"), ios::binary);

    if (!head ||
        !readBool(head, detached) ||
        !readLine(head, headBranch) ||
        !readLine(head, detachedId))
    {
        return false;
    }

    if (detached)
    {
        if (!repository.setDetachedHead(detachedId))
        {
            return false;
        }
    }
    else if (!headBranch.empty() && !repository.setHeadBranch(headBranch))
    {
        return false;
    }

    ifstream configFile(fs::u8path(metadataPath + "/config"), ios::binary);

    if (configFile)
    {
        string name, email, remote;

        if (!readLine(configFile, name) ||
            !readLine(configFile, email) ||
            !readLine(configFile, remote))
        {
            return false;
        }

        repository.getConfig().setUserName(name);
        repository.getConfig().setUserEmail(email);
        repository.getConfig().setRemotePath(remote);
    }

    for (const auto& entry : fs::directory_iterator(fs::u8path(metadataPath + "/commits")))
    {
        if (!entry.is_directory())
        {
            continue;
        }

        string commitId = entry.path().filename().u8string();

        if (!safeName(commitId))
        {
            continue;
        }

        Commit commit;

        if (!loadCommitMetadata(entry.path().u8string() + "/metadata", commit) ||
            !repository.addCommit(commit))
        {
            return false;
        }
    }

    ifstream branchFile(fs::u8path(metadataPath + "/refs/heads/branches.dat"),
        ios::binary);

    if (branchFile)
    {
        long long count = 0;

        if (!readNumber(branchFile, count) || count < 0 || count > 1000000LL)
        {
            return false;
        }

        for (long long i = 0; i < count; ++i)
        {
            string name, parent, forkId, headId;

            if (!readLine(branchFile, name) ||
                !readLine(branchFile, parent) ||
                !readLine(branchFile, forkId) ||
                !readLine(branchFile, headId))
            {
                return false;
            }

            long long commitsCount = 0;

            if (!readNumber(branchFile, commitsCount) ||
                commitsCount < 0 ||
                commitsCount > 10000000LL)
            {
                return false;
            }

            bool created = false;

            if (parent.empty())
            {
                created = repository.getBranches().createRoot(name, headId);
            }
            else
            {
                created = repository.getBranches().createBranch(name, parent, forkId);
            }

            if (!created)
            {
                return false;
            }

            for (long long j = 0; j < commitsCount; ++j)
            {
                string commitId;

                if (!readLine(branchFile, commitId) ||
                    !repository.getBranches().addCommit(name, commitId))
                {
                    return false;
                }
            }

            if (!headId.empty())
            {
                repository.getBranches().updateHead(name, headId);
                repository.getReferences().set(name, headId);
            }
        }
    }

    ifstream stagingFile(fs::u8path(metadataPath + "/staging/index"), ios::binary);

    if (stagingFile)
    {
        long long count = 0;

        if (!readNumber(stagingFile, count) || count < 0 || count > 10000000LL)
        {
            return false;
        }

        for (long long i = 0; i < count; ++i)
        {
            string path, type, hash;

            if (!readLine(stagingFile, path) ||
                !readLine(stagingFile, type) ||
                !readLine(stagingFile, hash))
            {
                return false;
            }

            if (!repository.getStagingArea().add(StagingEntry(path, type, hash)))
            {
                return false;
            }
        }
    }

    ifstream mergeFile(fs::u8path(metadataPath + "/MERGE_STATE"), ios::binary);

    if (mergeFile)
    {
        bool active = false;
        string source, base, sourceHead;

        if (!readBool(mergeFile, active) ||
            !readLine(mergeFile, source) ||
            !readLine(mergeFile, base) ||
            !readLine(mergeFile, sourceHead))
        {
            return false;
        }

        long long count = 0;

        if (!readNumber(mergeFile, count) || count < 0 || count > 1000000LL)
        {
            return false;
        }

        if (active)
        {
            repository.getMergeState().start(source, base, sourceHead);
        }

        for (long long i = 0; i < count; ++i)
        {
            string path, baseHash, ours, theirs, type, resolution;
            bool resolved = false;

            if (!readLine(mergeFile, path) ||
                !readLine(mergeFile, baseHash) ||
                !readLine(mergeFile, ours) ||
                !readLine(mergeFile, theirs) ||
                !readLine(mergeFile, type) ||
                !readBool(mergeFile, resolved) ||
                !readLine(mergeFile, resolution))
            {
                return false;
            }

            Conflict item(path, baseHash, ours, theirs, type);

            if (resolved && !item.setResolved(resolution))
            {
                return false;
            }

            if (active && !repository.getMergeState().addConflict(item))
            {
                return false;
            }
        }
    }

    return true;
}

bool RepositoryStorage::savePullRequests(const MyArrayList<PullRequest>& requests)
{
    if (!initialize() || !clearDirectoryFiles(metadataPath + "/pull-requests"))
    {
        return false;
    }

    for (size_t i = 0; i < requests.size(); ++i)
    {
        const PullRequest& request = requests[i];

        if (!request.isValid())
        {
            return false;
        }

        string path = metadataPath + "/pull-requests/" +
            to_string(request.getId()) + ".pr";
        ofstream out(fs::u8path(path), ios::binary | ios::trunc);

        if (!out ||
            !writeNumber(out, request.getId()) ||
            !writeLine(out, request.getSourceBranch()) ||
            !writeLine(out, request.getTargetBranch()) ||
            !writeLine(out, request.getTitle()) ||
            !writeLine(out, request.getStatus()))
        {
            return false;
        }
    }

    return true;
}

bool RepositoryStorage::loadPullRequests(MyArrayList<PullRequest>& requests)
{
    requests.clear();
    string directory = metadataPath + "/pull-requests";

    if (!FileManager::isDirectory(directory))
    {
        return false;
    }

    for (const auto& entry : fs::directory_iterator(fs::u8path(directory)))
    {
        if (!entry.is_regular_file() || entry.path().extension() != ".pr")
        {
            continue;
        }

        ifstream in(entry.path(), ios::binary);
        long long id = 0;
        string source, target, title, status;

        if (!in ||
            !readNumber(in, id) ||
            !readLine(in, source) ||
            !readLine(in, target) ||
            !readLine(in, title) ||
            !readLine(in, status))
        {
            return false;
        }

        PullRequest request(static_cast<int>(id), source, target, title);

        if (!request.setStatus(status) || !request.isValid())
        {
            return false;
        }

        requests.pushBack(request);
    }

    return true;
}

bool RepositoryStorage::saveFileContent(const string& commitId,
    const string& path,
    const string& content)
{
    if (!safeName(commitId) || !safeRelativePath(path))
    {
        return false;
    }

    string directory = commitDirectory(commitId) + "/files";

    if (!FileManager::createDirectories(directory))
    {
        return false;
    }

    string filePath = directory + "/" + path;
    return FileManager::writeFile(filePath, content);
}

bool RepositoryStorage::loadFileContent(const string& commitId,
    const string& path,
    string& content) const
{
    if (!safeName(commitId) || !safeRelativePath(path))
    {
        return false;
    }

    string filePath = commitDirectory(commitId) + "/files/" + path;
    return FileManager::readFile(filePath, content);
}

bool RepositoryStorage::saveUndoStack(const MyArrayList<string>& stack)
{
    ofstream out(fs::u8path(metadataPath + "/UNDO_STACK"), ios::binary | ios::trunc);

    if (!out)
    {
        return false;
    }

    for (size_t i = 0; i < stack.size(); ++i)
    {
        if (!writeLine(out, stack[i]))
        {
            return false;
        }
    }

    return out.good();
}

bool RepositoryStorage::loadUndoStack(MyArrayList<string>& stack)
{
    stack.clear();

    ifstream in(fs::u8path(metadataPath + "/UNDO_STACK"), ios::binary);

    if (!in)
    {
        return true;
    }

    string line;

    while (readLine(in, line))
    {
        stack.pushBack(line);
    }

    return true;
}