#ifndef SERVICE_UTILS_H
#define SERVICE_UTILS_H

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
#include "../Storage/FileManager.h"
#include "../Algorithms/Hasher.h"
#include "../DataStructures/MyStack.h"
#include "VcsException.h"
using namespace std;

namespace ServiceUtils
{
    namespace fs = std::filesystem;

    inline bool safeRelative(const string& value)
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

    inline string normalize(const fs::path& path)
    {
        return path.generic_u8string();
    }

    inline string readTracked(const StorageInterface& storage,
        const string& containingCommitId,
        const TrackedFile& file)
    {
        string content;
        string source = file.hasCopy() ? containingCommitId : file.getSourceCommitId();

        if (source.empty() || !storage.loadFileContent(source, file.getPath(), content))
        {
            throw WorkspaceException("Cannot read stored file: " + file.getPath());
        }

        return content;
    }

    inline string headPath(const Repository& repo)
    {
        return repo.getRootPath();
    }

    inline const Commit* headCommit(const Repository& repo)
    {
        string id = repo.getHeadCommitId();

        if (id.empty())
        {
            return nullptr;
        }

        return repo.findCommit(id);
    }

    inline void save(Repository& repo, StorageInterface& storage)
    {
        if (!storage.saveRepository(repo))
        {
            throw RepositoryException("Could not save repository metadata.");
        }
    }

    inline string readWorking(const string& path)
    {
        ifstream in(fs::u8path(path), ios::binary);

        if (!in)
        {
            throw WorkspaceException("Cannot read file: " + path);
        }

        ostringstream out;
        out << in.rdbuf();

        if (in.bad())
        {
            throw WorkspaceException("Cannot read file: " + path);
        }

        return out.str();
    }

    inline void writeWorking(const string& path, const string& content)
    {
        if (!FileManager::writeFile(path, content))
        {
            throw WorkspaceException("Cannot write file: " + path);
        }
    }

    inline bool hasConflictMarkers(const string& content)
    {
        if (content.find("<<<<<<< ours") != string::npos)
        {
            return true;
        }

        if (content.find("=======\n") != string::npos)
        {
            return true;
        }

        if (content.find(">>>>>>> theirs") != string::npos)
        {
            return true;
        }

        return false;
    }

    inline void recordUndo(Repository& repository, StorageInterface& storage)
    {
        if (repository.isDetachedHead())
        {
            return;
        }

        string branch = repository.getHeadBranch();
        string currentCommit = repository.getHeadCommitId();

        if (branch.empty() || currentCommit.empty())
        {
            return;
        }

        string entry = branch + " " + currentCommit;
        repository.getUndoStack().push(entry);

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
    }
}

#endif