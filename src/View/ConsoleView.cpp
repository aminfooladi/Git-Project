#include "ConsoleView.h"
#include <sstream>
#include <cctype>
#include <filesystem>

ConsoleView::ConsoleView(const string& path,
    RepositoryService& repository,
    WorkspaceService& workspace,
    CommitService& commit,
    BranchService& branch,
    HistoryService& history,
    MergeService& merge,
    RemoteService& remote,
    ResetService& reset,
    FileManagerService& fileManager,
    AiService& ai)
    : rootPath(path),
    repositoryService(repository),
    workspaceService(workspace),
    commitService(commit),
    branchService(branch),
    historyService(history),
    mergeService(merge),
    remoteService(remote),
    resetService(reset),
    fileManagerService(fileManager),
    aiService(ai)
{
}

MyArrayList<string> ConsoleView::splitCommand(const string& line)
{
    MyArrayList<string> result;
    string current;
    bool inQuotes = false;
    bool tokenStarted = false;

    for (size_t i = 0; i < line.size(); ++i)
    {
        char ch = line[i];

        if (ch == '\\' && inQuotes)
        {
            if (i + 1 < line.size() && (line[i + 1] == '"' || line[i + 1] == '\\'))
            {
                current += line[++i];
            }
            else
            {
                current += ch;
            }

            tokenStarted = true;
        }
        else if (ch == '"')
        {
            inQuotes = !inQuotes;
            tokenStarted = true;
        }
        else if (isspace(static_cast<unsigned char>(ch)) && !inQuotes)
        {
            if (tokenStarted)
            {
                result.pushBack(current);
                current.clear();
                tokenStarted = false;
            }
        }
        else
        {
            current += ch;
            tokenStarted = true;
        }
    }

    if (tokenStarted)
    {
        result.pushBack(current);
    }

    if (inQuotes)
    {
        return MyArrayList<string>();
    }

    return result;
}

void ConsoleView::printPrompt(ostream& out) const
{
    string dir = fileManagerService.getCurrentDirectory();

    if (dir == "/")
    {
        out << rootPath << "> ";
    }
    else
    {
        out << rootPath << "/" << dir << "> ";
    }
}

void ConsoleView::printHelp(ostream& out) const
{
    out << "Available commands:\n"
        << "  help\n"
        << "  exit\n"
        << "  git init\n"
        << "  git register <name> <email>\n"
        << "  git add <path | .>\n"
        << "  git rm <file_path>\n"
        << "  git ls-files\n"
        << "  git status\n"
        << "  git commit -m \"<message>\"\n"
        << "  git commit --auto\n"
        << "  git commit --voice\n"
        << "  git restore [--staged] <file_path>\n"
        << "  git log\n"
        << "  git show <commit_id>\n"
        << "  git search \"<keyword>\"\n"
        << "  git search --prefix \"<prefix>\"\n"
        << "  git remote <remote_path>\n"
        << "  git clone <remote_path> <local_path>\n"
        << "  git push <branch_name>\n"
        << "  git pull <branch_name>\n"
        << "  git branch [<branch_name>]\n"
        << "  git checkout <branch_name | commit_id>\n"
        << "  git merge <source_branch>\n"
        << "  git merge --abort\n"
        << "  git conflict resolve <file_path> --use <ours | theirs | manual>\n"
        << "  git revert <commit_id>\n"
        << "  git pull-request <source> <target> -m \"<title>\"\n"
        << "  git pull-request --list\n"
        << "  git pull-request --accept <id>\n"
        << "  git pull-request --reject <id>\n"
        << "  git diff [--staged] [<path>]\n"
        << "  git blocks <path>\n"
        << "  git reset [--soft | --mixed | --hard] <commit_id>\n"
        << "  git reset --undo\n"
        << "  git explain\n"
        << "File commands:\n"
        << "  touch <file>\n"
        << "  write [-a] <file> \"<text>\"\n"
        << "  cat <file>\n"
        << "  mkdir <dir>\n"
        << "  cd <dir>\n"
        << "  ls [<dir>]\n"
        << "  rm [-r] <path>\n"
        << "  tree [<dir>]\n";
}

bool ConsoleView::requireRepository(ostream& out) const
{
    if (!repositoryService.isInitialized())
    {
        out << "Error: Not a mygit repository. Run git init or git clone first.\n";
        return false;
    }

    return true;
}

string ConsoleView::absolutePath(const string& path) const
{
    filesystem::path value = filesystem::u8path(path);

    if (!value.is_absolute())
    {
        value = filesystem::u8path(rootPath) / value;
    }

    return filesystem::absolute(value).u8string();
}

bool ConsoleView::execute(const MyArrayList<string>& args, ostream& out)
{
    if (args.isEmpty())
    {
        return true;
    }

    if (args[0] == "help")
    {
        if (args.size() != 1)
        {
            out << "Error: Invalid command syntax.\n";
        }
        else
        {
            printHelp(out);
        }

        return true;
    }

    if (args[0] == "exit")
    {
        if (args.size() != 1)
        {
            out << "Error: Invalid command syntax.\n";
        }

        return false;
    }

    if (args[0] == "touch" || args[0] == "write" || args[0] == "cat" ||
        args[0] == "mkdir" || args[0] == "cd" || args[0] == "ls" ||
        args[0] == "rm" || args[0] == "tree")
    {
        try
        {
            if (args[0] == "touch")
            {
                if (args.size() != 2)
                {
                    out << "Error: Usage: touch <file>\n";
                    return true;
                }

                fileManagerService.touch(args[1]);
                out << "File created: " << args[1] << "\n";
            }
            else if (args[0] == "write")
            {
                if (args.size() == 3)
                {
                    fileManagerService.write(args[1], args[2], false);
                    out << "File written: " << args[1] << "\n";
                }
                else if (args.size() == 4 && args[1] == "-a")
                {
                    fileManagerService.write(args[2], args[3], true);
                    out << "File appended: " << args[2] << "\n";
                }
                else
                {
                    out << "Error: Usage: write [-a] <file> \"<text>\"\n";
                }
            }
            else if (args[0] == "cat")
            {
                if (args.size() != 2)
                {
                    out << "Error: Usage: cat <file>\n";
                    return true;
                }

                out << fileManagerService.cat(args[1]);
            }
            else if (args[0] == "mkdir")
            {
                if (args.size() != 2)
                {
                    out << "Error: Usage: mkdir <dir>\n";
                    return true;
                }

                fileManagerService.makeDirectory(args[1]);
                out << "Directory created: " << args[1] << "\n";
            }
            else if (args[0] == "cd")
            {
                if (args.size() != 2)
                {
                    out << "Error: Usage: cd <dir>\n";
                    return true;
                }

                fileManagerService.changeDirectory(args[1]);
                out << "Current directory: " << fileManagerService.getCurrentDirectory() << "\n";
            }
            else if (args[0] == "ls")
            {
                string path = (args.size() == 2) ? args[1] : "";
                out << fileManagerService.list(path);
            }
            else if (args[0] == "rm")
            {
                bool recursive = false;
                string path;

                if (args.size() == 2)
                {
                    path = args[1];
                }
                else if (args.size() == 3 && args[1] == "-r")
                {
                    recursive = true;
                    path = args[2];
                }
                else
                {
                    out << "Error: Usage: rm [-r] <path>\n";
                    return true;
                }

                fileManagerService.remove(path, recursive);
                out << "Removed: " << path << "\n";
            }
            else if (args[0] == "tree")
            {
                string path = (args.size() == 2) ? args[1] : "";
                out << fileManagerService.tree(path);
            }
        }
        catch (const VcsException& error)
        {
            lastError = error.what();
            out << "Error: " << error.what() << "\n";
        }
        catch (const exception& error)
        {
            lastError = error.what();
            out << "Error: " << error.what() << "\n";
        }

        return true;
    }

    if (args[0] != "git")
    {
        out << "Error: Unknown command. Type help to see available commands.\n";
        return true;
    }

    if (args.size() < 2)
    {
        out << "Error: Invalid command syntax.\n";
        return true;
    }

    string command = args[1];

    try
    {
        if (command == "init")
        {
            if (args.size() != 2)
            {
                throw VcsException("Usage: git init");
            }

            repositoryService.init();
            out << "Initialized empty mygit repository in "
                << rootPath + "/.mygit" << "\n";
        }
        else if (command == "clone")
        {
            if (args.size() != 4)
            {
                throw VcsException("Usage: git clone <remote_path> <local_path>");
            }

            string remotePath = absolutePath(args[2]);
            string localPath = absolutePath(args[3]);
            remoteService.clone(remotePath, localPath);
            rootPath = localPath;
            out << "Cloned repository into " << rootPath << "\n";
        }
        else
        {
            if (!requireRepository(out))
            {
                return true;
            }

            if (command == "register")
            {
                if (args.size() != 4)
                {
                    throw VcsException("Usage: git register <name> <email>");
                }

                repositoryService.registerUser(args[2], args[3]);
                out << "User registered successfully.\n";
            }
            else if (command == "add")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git add <path | .>");
                }

                workspaceService.add(args[2]);
                out << "Files added to staging.\n";
            }
            else if (command == "rm")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git rm <file_path>");
                }

                workspaceService.remove(args[2]);
                out << "File removed and staged.\n";
            }
            else if (command == "ls-files")
            {
                if (args.size() != 2)
                {
                    throw VcsException("Usage: git ls-files");
                }

                string result = workspaceService.listFiles();
                out << (result.empty() ? "No tracked files.\n" : result);
            }
            else if (command == "status")
            {
                if (args.size() != 2)
                {
                    throw VcsException("Usage: git status");
                }

                out << workspaceService.status();
            }
            else if (command == "commit")
            {
                if (args.size() == 4 && args[2] == "-m")
                {
                    out << "Commit created: " << commitService.commit(args[3]) << "\n";
                }
                else if (args.size() == 3 && args[2] == "--auto")
                {
                    out << "Commit created: " << commitService.commitAuto(aiService) << "\n";
                }
                else if (args.size() == 3 && args[2] == "--voice")
                {
                    out << "Commit created: " << commitService.commitVoice() << "\n";
                }
                else
                {
                    throw VcsException("Usage: git commit -m \"<message>\" | git commit --auto | git commit --voice");
                }
            }
            else if (command == "restore")
            {
                bool stagedOnly = false;
                string path;

                if (args.size() == 3)
                {
                    path = args[2];
                }
                else if (args.size() == 4 && args[2] == "--staged")
                {
                    stagedOnly = true;
                    path = args[3];
                }
                else
                {
                    throw VcsException("Usage: git restore [--staged] <file_path>");
                }

                workspaceService.restore(path, stagedOnly);
                out << "Restore completed.\n";
            }
            else if (command == "log")
            {
                if (args.size() != 2)
                {
                    throw VcsException("Usage: git log");
                }

                out << historyService.log();
            }
            else if (command == "show")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git show <commit_id>");
                }

                out << historyService.show(args[2]);
            }
            else if (command == "search")
            {
                if (args.size() == 3 && args[2] != "--prefix")
                {
                    out << historyService.search(args[2]);
                }
                else if (args.size() == 4 && args[2] == "--prefix")
                {
                    out << historyService.searchPrefix(args[3]);
                }
                else
                {
                    throw VcsException("Usage: git search \"<keyword>\" | git search --prefix \"<prefix>\"");
                }
            }
            else if (command == "diff")
            {
                bool stagedOnly = false;
                string path;

                if (args.size() == 2)
                {
                }
                else if (args.size() == 3)
                {
                    if (args[2] == "--staged")
                    {
                        stagedOnly = true;
                    }
                    else
                    {
                        path = args[2];
                    }
                }
                else if (args.size() == 4 && args[2] == "--staged")
                {
                    stagedOnly = true;
                    path = args[3];
                }
                else
                {
                    throw VcsException("Usage: git diff [--staged] [<path>]");
                }

                out << historyService.diff(path, stagedOnly);
            }
            else if (command == "reset")
            {
                if (args.size() == 3 && args[2] == "--undo")
                {
                    resetService.undo();
                    out << "Undo completed.\n";
                }
                else if (args.size() == 3)
                {
                    if (args[2] == "--soft" || args[2] == "--mixed" || args[2] == "--hard")
                    {
                        throw VcsException("Usage: git reset [--soft | --mixed | --hard] <commit_id>");
                    }

                    resetService.reset(args[2], "mixed");
                    out << "Reset completed (mixed).\n";
                }
                else if (args.size() == 4)
                {
                    string mode = args[2].substr(2);
                    resetService.reset(args[3], mode);
                    out << "Reset completed (" << mode << ").\n";
                }
                else
                {
                    throw VcsException("Usage: git reset [--soft | --mixed | --hard] <commit_id> | git reset --undo");
                }
            }
            else if (command == "blocks")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git blocks <path>");
                }

                out << workspaceService.blocks(args[2]);
            }
            else if (command == "remote")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git remote <remote_path>");
                }

                remoteService.setRemote(absolutePath(args[2]));
                out << "Remote repository configured.\n";
            }
            else if (command == "push")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git push <branch_name>");
                }

                remoteService.push(args[2]);
                out << "Push completed.\n";
            }
            else if (command == "pull")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git pull <branch_name>");
                }

                remoteService.pull(args[2]);
                out << "Pull completed.\n";
            }
            else if (command == "branch")
            {
                if (args.size() == 2)
                {
                    out << branchService.tree();
                }
                else if (args.size() == 3)
                {
                    branchService.create(args[2]);
                    out << "Branch created: " << args[2] << "\n";
                }
                else
                {
                    throw VcsException("Usage: git branch [<branch_name>]");
                }
            }
            else if (command == "checkout")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git checkout <branch_name | commit_id>");
                }

                bool isBranch = branchService.isBranch(args[2]);
                branchService.checkout(args[2]);

                if (isBranch)
                {
                    out << "Switched to branch '" << args[2] << "'\n";
                }
                else
                {
                    out << "HEAD is now at " << args[2] << "\n";
                }
            }
            else if (command == "merge")
            {
                if (args.size() == 3 && args[2] == "--abort")
                {
                    mergeService.abort();
                    out << "Merge aborted.\n";
                }
                else if (args.size() == 3)
                {
                    mergeService.merge(args[2]);
                    out << "Merge completed.\n";
                }
                else
                {
                    throw VcsException("Usage: git merge <source_branch> | git merge --abort");
                }
            }
            else if (command == "conflict")
            {
                if (args.size() != 6 ||
                    args[2] != "resolve" ||
                    args[4] != "--use")
                {
                    throw VcsException(
                        "Usage: git conflict resolve <file_path> --use <ours | theirs | manual>");
                }

                mergeService.resolve(args[3], args[5]);
                out << "Conflict resolved: " << args[3] << "\n";
            }
            else if (command == "revert")
            {
                if (args.size() != 3)
                {
                    throw VcsException("Usage: git revert <commit_id>");
                }

                out << "Revert commit created: "
                    << commitService.revert(args[2]) << "\n";
            }
            else if (command == "explain")
            {
                if (args.size() != 2)
                {
                    throw VcsException("Usage: git explain");
                }

                if (lastError.empty())
                {
                    out << "No error has occurred yet.\n";
                }
                else
                {
                    out << aiService.explainLastError(lastError);
                }
            }
            else if (command == "pull-request")
            {
                if (args.size() == 3 && args[2] == "--list")
                {
                    out << remoteService.listPullRequests();
                }
                else if (args.size() == 4 && args[2] == "--accept")
                {
                    remoteService.acceptPullRequest(stoi(args[3]));
                    out << "Pull request accepted.\n";
                }
                else if (args.size() == 4 && args[2] == "--reject")
                {
                    remoteService.rejectPullRequest(stoi(args[3]));
                    out << "Pull request rejected.\n";
                }
                else if (args.size() == 6 && args[4] == "-m")
                {
                    int id = remoteService.createPullRequest(
                        args[2], args[3], args[5]);
                    out << "Pull request created: " << id << "\n";
                }
                else
                {
                    throw VcsException(
                        "Usage: git pull-request <source> <target> -m \"<title>\" | --list | --accept <id> | --reject <id>");
                }
            }
            else
            {
                out << "Error: Unknown git command. Type help to see available commands.\n";
            }
        }
    }
    catch (const VcsException& error)
    {
        lastError = error.what();

        string conflicts = mergeService.getConflicts();

        if (command == "merge" && !conflicts.empty())
        {
            out << "CONFLICT: merge stopped; resolve the following files:\n";
            out << conflicts;
            out << "Use git conflict resolve <file_path> --use <ours | theirs | manual>.\n";
        }
        else
        {
            out << "Error: " << error.what() << "\n";
        }
    }
    catch (const exception& error)
    {
        lastError = error.what();
        out << "Error: Invalid input or unexpected failure: "
            << error.what() << "\n";
    }

    return true;
}

void ConsoleView::run(istream& in, ostream& out)
{
    out << "Amin's Git is starting...\n";
    out << "Type help to see available commands.\n";

    string line;

    while (true)
    {
        printPrompt(out);

        if (!getline(in, line))
        {
            break;
        }

        MyArrayList<string> args = splitCommand(line);

        if (args.isEmpty() && !line.empty())
        {
            out << "Error: Invalid command syntax or unmatched quotation mark.\n";
            continue;
        }

        if (!execute(args, out))
        {
            break;
        }
    }
}