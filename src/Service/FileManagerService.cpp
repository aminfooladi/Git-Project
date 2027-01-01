#include "FileManagerService.h"
#include "ServiceUtils.h"
#include "../Storage/FileManager.h"
#include "../DataStructures/FileTree.h"
#include <filesystem>
#include <sstream>

FileManagerService::FileManagerService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store), currentDirectory("")
{
}

string FileManagerService::getCurrentDirectory() const
{
    if (currentDirectory.empty())
    {
        return "/";
    }

    return currentDirectory;
}

string FileManagerService::resolvePath(const string& path) const
{
    if (path.empty() || path == ".")
    {
        return currentDirectory;
    }

    if (path == "/")
    {
        return "";
    }

    string combined;

    if (path[0] == '/')
    {
        combined = path.substr(1);
    }
    else if (currentDirectory.empty())
    {
        combined = path;
    }
    else
    {
        combined = currentDirectory + "/" + path;
    }

    filesystem::path normalized = filesystem::u8path(combined).lexically_normal();

    string result = normalized.generic_u8string();

    if (result == ".")
    {
        return "";
    }

    if (result.find("..") != string::npos)
    {
        throw FileManagerException("Path is outside the working area: " + path);
    }

    return result;
}

bool FileManagerService::isInsideRoot(const string& fullPath) const
{
    if (fullPath.find("..") != string::npos)
    {
        return false;
    }

    if (fullPath.find(".mygit") != string::npos)
    {
        return false;
    }

    return true;
}

void FileManagerService::touch(const string& path)
{
    string relative = resolvePath(path);

    if (!isInsideRoot(relative))
    {
        throw FileManagerException("Invalid path: " + path);
    }

    string full = repository.getRootPath() + "/" + relative;

    if (!FileManager::writeFile(full, ""))
    {
        throw FileManagerException("Could not create file: " + path);
    }
}

void FileManagerService::write(const string& path, const string& text, bool append)
{
    string relative = resolvePath(path);

    if (!isInsideRoot(relative))
    {
        throw FileManagerException("Invalid path: " + path);
    }

    string full = repository.getRootPath() + "/" + relative;

    if (append)
    {
        string existing;

        if (FileManager::exists(full))
        {
            FileManager::readFile(full, existing);
        }

        if (!FileManager::writeFile(full, existing + text))
        {
            throw FileManagerException("Could not write file: " + path);
        }
    }
    else
    {
        if (!FileManager::writeFile(full, text))
        {
            throw FileManagerException("Could not write file: " + path);
        }
    }
}

string FileManagerService::cat(const string& path)
{
    string relative = resolvePath(path);

    if (!isInsideRoot(relative))
    {
        throw FileManagerException("Invalid path: " + path);
    }

    string full = repository.getRootPath() + "/" + relative;
    string content;

    if (!FileManager::readFile(full, content))
    {
        throw FileManagerException("Could not read file: " + path);
    }

    return content;
}

void FileManagerService::makeDirectory(const string& path)
{
    string relative = resolvePath(path);

    if (!isInsideRoot(relative))
    {
        throw FileManagerException("Invalid path: " + path);
    }

    string full = repository.getRootPath() + "/" + relative;

    if (!FileManager::createDirectories(full))
    {
        throw FileManagerException("Could not create directory: " + path);
    }
}

void FileManagerService::changeDirectory(const string& path)
{
    string relative = resolvePath(path);

    string full = repository.getRootPath() + "/" + relative;

    if (!FileManager::isDirectory(full))
    {
        throw FileManagerException("Directory does not exist: " + path);
    }

    currentDirectory = relative;
}

string FileManagerService::list(const string& path)
{
    string relative = path.empty() ? currentDirectory : resolvePath(path);

    if (!isInsideRoot(relative))
    {
        throw FileManagerException("Invalid path: " + path);
    }

    string full = repository.getRootPath() + "/" + relative;

    if (!FileManager::isDirectory(full))
    {
        throw FileManagerException("Not a directory: " + path);
    }

    ostringstream out;
    filesystem::path dir(full);

    for (const auto& entry : filesystem::directory_iterator(dir))
    {
        string name = entry.path().filename().u8string();

        if (name == ".mygit")
        {
            continue;
        }

        if (entry.is_directory())
        {
            out << name << "/\n";
        }
        else
        {
            out << name << "\n";
        }
    }

    return out.str();
}

void FileManagerService::remove(const string& path, bool recursive)
{
    string relative = resolvePath(path);

    if (!isInsideRoot(relative))
    {
        throw FileManagerException("Invalid path: " + path);
    }

    string full = repository.getRootPath() + "/" + relative;

    if (FileManager::isDirectory(full))
    {
        if (!recursive)
        {
            throw FileManagerException("Cannot remove directory without -r: " + path);
        }

        if (!FileManager::removeDirectory(full))
        {
            throw FileManagerException("Could not remove directory: " + path);
        }
    }
    else
    {
        if (!FileManager::removeFile(full))
        {
            throw FileManagerException("Could not remove file: " + path);
        }
    }
}

string FileManagerService::tree(const string& path)
{
    string relative = path.empty() ? currentDirectory : resolvePath(path);

    if (!isInsideRoot(relative))
    {
        throw FileManagerException("Invalid path: " + path);
    }

    string full = repository.getRootPath() + "/" + relative;

    if (!FileManager::isDirectory(full))
    {
        throw FileManagerException("Not a directory: " + path);
    }

    FileTree fileTree;
    filesystem::path root(full);
    string rootName = root.filename().u8string();

    if (rootName.empty())
    {
        rootName = ".";
    }

    fileTree.setRoot(rootName);

    for (const auto& entry : filesystem::recursive_directory_iterator(root))
    {
        string rel = entry.path().lexically_relative(root).generic_u8string();

        if (rel.find(".mygit") != string::npos)
        {
            continue;
        }

        bool isDir = entry.is_directory();
        fileTree.addPath(rel, isDir);
    }

    MyArrayList<string> lines = fileTree.buildTreeLines();
    ostringstream out;

    for (size_t i = 0; i < lines.size(); ++i)
    {
        out << lines[i] << '\n';
    }

    return out.str();
}