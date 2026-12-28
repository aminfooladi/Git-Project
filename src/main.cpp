#include <iostream>
#include <Windows.h>
#include <string>
#include <filesystem>
#include "Core/Repository.h"
#include "Storage/RepositoryStorage.h"
#include "Service/Service.h"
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
        fileManagerService
    );

    view.run();
    return 0;
}