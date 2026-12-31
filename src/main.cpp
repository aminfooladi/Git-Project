#include <iostream>
#include <Windows.h>
#include <string>
#include <filesystem>
#include <cstdlib>
#include "Core/Repository.h"
#include "Storage/RepositoryStorage.h"
#include "Service/Service.h"
#include "Service/BotService.h"
#include "View/ConsoleView.h"
using namespace std;

int main(int argc, char* argv[])
{
    SetConsoleOutputCP(CP_UTF8);

    string rootPath;

    if (argc >= 2)
    {
        rootPath = filesystem::absolute(filesystem::u8path(argv[1])).u8string();
    }
    else
    {
        rootPath = filesystem::current_path().u8string();
    }

    Repository repository(rootPath);
    RepositoryStorage storage(rootPath);

    if (storage.isInitialized())
    {
        storage.loadRepository(repository);
    }

    RepositoryService repositoryService(repository, storage);
    WorkspaceService workspaceService(repository, storage);
    CommitService commitService(repository, storage);
    BranchService branchService(repository, storage);
    HistoryService historyService(repository, storage);
    MergeService mergeService(repository, storage);
    RemoteService remoteService(repository, storage);
    ResetService resetService(repository, storage);
    FileManagerService fileManagerService(repository, storage);
    AiService aiService(repository, storage);

    ConsoleView view(
        rootPath,
        repositoryService,
        workspaceService,
        commitService,
        branchService,
        historyService,
        mergeService,
        remoteService,
        resetService,
        fileManagerService,
        aiService
    );

    string botToken = getenv("MYGIT_BOT_TOKEN") ? getenv("MYGIT_BOT_TOKEN") : "";
    string allowedUsers = getenv("MYGIT_BOT_USERS") ? getenv("MYGIT_BOT_USERS") : "";

    BotService botService(repository, storage);

    if (!botToken.empty() && !allowedUsers.empty())
    {
        cerr << "Starting Bale bot..." << endl;
        botService.start(botToken, allowedUsers);
    }
    else
    {
        cerr << "Bot not started (missing MYGIT_BOT_TOKEN or MYGIT_BOT_USERS)." << endl;
    }

    view.run();

    botService.stop();
    return 0;
}