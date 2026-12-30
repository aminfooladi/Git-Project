#define _HAS_STD_BYTE 0

#include "json.hpp"
#include "BotService.h"
#include "VcsException.h"
#include "HttpClient.h"
#include "WorkspaceService.h"
#include "HistoryService.h"
#include "RemoteService.h"
#include <sstream>
#include <chrono>
#include <iostream>

using json = nlohmann::json;

BotService::BotService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store), running(false),
    apiBase("https://tapi.bale.ai")
{
}

BotService::~BotService()
{
    stop();
}

void BotService::start(const string& token, const string& allowed)
{
    if (running)
    {
        return;
    }

    botToken = token;
    allowedUsers = allowed;
    running = true;
    workerThread = thread(&BotService::pollLoop, this);
}

void BotService::stop()
{
    running = false;

    if (workerThread.joinable())
    {
        workerThread.join();
    }
}

bool BotService::isRunning() const
{
    return running;
}

void BotService::pollLoop()
{
    while (running)
    {
        try
        {
            string url = apiBase + "/bot" + botToken + "/getUpdates";

            if (!lastUpdateId.empty())
            {
                url += "?offset=" + lastUpdateId;
            }

            string response = HttpClient::get(url);
            json data = json::parse(response);

            if (data.contains("ok") && data["ok"].get<bool>() == false)
            {
                cerr << "Telegram API error: " << response << endl;
            }
            else if (data.contains("result") && data["result"].is_array())
            {
                for (const auto& update : data["result"])
                {
                    handleUpdate(update.dump());

                    if (update.contains("update_id"))
                    {
                        int id = update["update_id"].get<int>();
                        lastUpdateId = to_string(id + 1);
                    }
                }
            }
        }
        catch (const exception& error)
        {
            cerr << "Bot poll error: " << error.what() << endl;
        }

        this_thread::sleep_for(chrono::seconds(2));
    }
}

void BotService::handleUpdate(const string& updateJson)
{
    try
    {
        json update = json::parse(updateJson);

        if (!update.contains("message"))
        {
            return;
        }

        json message = update["message"];
        string text = message.value("text", "");
        string chatId = to_string(message["chat"]["id"].get<long long>());
        string userId = to_string(message["from"]["id"].get<long long>());

        if (!isAllowed(userId))
        {
            sendMessage(chatId, "Access denied");
            return;
        }

        if (text.empty() || text[0] != '/')
        {
            return;
        }

        size_t space = text.find(' ');
        string command = (space == string::npos) ? text : text.substr(0, space);
        string args = (space == string::npos) ? "" : text.substr(space + 1);

        string result = executeCommand(command, args);
        sendMessage(chatId, result);
    }
    catch (const exception& error)
    {
        cerr << "Bot update error: " << error.what() << endl;
    }
}

void BotService::sendMessage(const string& chatId, const string& text)
{
    try
    {
        string url = apiBase + "/bot" + botToken + "/sendMessage";
        json body;
        body["chat_id"] = chatId;
        body["text"] = text;

        string response = HttpClient::post(url, body.dump());
        json result = json::parse(response);

        if (result.contains("ok") && result["ok"].get<bool>() == false)
        {
            cerr << "Send message failed: " << response << endl;
        }
    }
    catch (const exception& error)
    {
        cerr << "Send message error: " << error.what() << endl;
    }
}

bool BotService::isAllowed(const string& userId) const
{
    if (allowedUsers.empty())
    {
        return false;
    }

    stringstream ss(allowedUsers);
    string item;

    while (getline(ss, item, ','))
    {
        if (item == userId)
        {
            return true;
        }
    }

    return false;
}

string BotService::executeCommand(const string& command, const string& args)
{
    try
    {
        if (command == "/status")
        {
            WorkspaceService workspace(repository, storage);
            return workspace.status();
        }
        else if (command == "/log")
        {
            HistoryService history(repository, storage);
            return history.log();
        }
        else if (command == "/push")
        {
            if (args.empty())
            {
                return "Usage: /push <branch_name>";
            }

            RemoteService remote(repository, storage);
            remote.push(args);
            return "Push completed.";
        }
        else if (command == "/pull")
        {
            if (args.empty())
            {
                return "Usage: /pull <branch_name>";
            }

            RemoteService remote(repository, storage);
            remote.pull(args);
            return "Pull completed.";
        }
        else
        {
            return "Unknown command. Available: /status, /log, /push, /pull";
        }
    }
    catch (const VcsException& error)
    {
        return string("Error: ") + error.what();
    }
    catch (const exception& error)
    {
        return string("Error: ") + error.what();
    }
}