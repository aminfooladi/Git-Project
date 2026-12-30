#ifndef BOT_SERVICE_H
#define BOT_SERVICE_H

#include <string>
#include <thread>
#include <atomic>
#include "../Core/Repository.h"
#include "../Storage/StorageInterface.h"
using namespace std;

class BotService
{
private:
    Repository& repository;
    StorageInterface& storage;
    string botToken;
    string apiBase;
    string allowedUsers;
    atomic<bool> running;
    thread workerThread;
    string lastUpdateId;

    void pollLoop();
    void handleUpdate(const string& updateJson);
    void sendMessage(const string& chatId, const string& text);
    bool isAllowed(const string& userId) const;
    string executeCommand(const string& command, const string& args);

public:
    BotService(Repository& repo, StorageInterface& store);
    ~BotService();

    void start(const string& token, const string& allowed);
    void stop();
    bool isRunning() const;
};

#endif