#ifndef CONSOLE_VIEW_H
#define CONSOLE_VIEW_H

#include <iostream>
#include <string>
#include "../Service/Service.h"
#include "../DataStructures/MyArrayList.h"
using namespace std;

class ConsoleView
{
private:
    string rootPath;
    RepositoryService& repositoryService;
    WorkspaceService& workspaceService;
    CommitService& commitService;
    BranchService& branchService;
    HistoryService& historyService;
    MergeService& mergeService;
    RemoteService& remoteService;
    ResetService& resetService;
    FileManagerService& fileManagerService;
    AiService& aiService;
    string lastError;

    void printHelp(ostream& out) const;
    void printPrompt(ostream& out) const;
    bool execute(const MyArrayList<string>& args, ostream& out);
    bool requireRepository(ostream& out) const;
    string absolutePath(const string& path) const;
    static MyArrayList<string> splitCommand(const string& line);

public:
    ConsoleView(const string& path,
        RepositoryService& repository,
        WorkspaceService& workspace,
        CommitService& commit,
        BranchService& branch,
        HistoryService& history,
        MergeService& merge,
        RemoteService& remote,
        ResetService& resetService,
        FileManagerService& fileManager,
        AiService& ai);

    void run(istream& in = cin, ostream& out = cout);
};

#endif