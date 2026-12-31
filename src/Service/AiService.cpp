#define _HAS_STD_BYTE 0

#include "json.hpp"
#include "AiService.h"
#include "VcsException.h"
#include "HttpClient.h"
#include "ServiceUtils.h"
#include "../Storage/FileManager.h"
#include <sstream>
#include <cstdlib>

using json = nlohmann::json;

AiService::AiService(Repository& repo, StorageInterface& store)
    : repository(repo), storage(store),
    apiKey(getenv("GAPGPT_API_KEY") ? getenv("GAPGPT_API_KEY") : ""),
    apiBase("https://api.gapgpt.ir/v1/chat/completions"),
    model("gpt-6-luna")
{
}

string AiService::buildCommitPrompt()
{
    string prompt = "You write commit messages. Reply with only one English line in Conventional Commits style (type: summary), under 72 characters.\n\n";

    MyArrayList<string> stagedPaths = repository.getStagingArea().getPathsInOrder();

    for (size_t i = 0; i < stagedPaths.size(); ++i)
    {
        const StagingEntry* entry = repository.getStagingArea().find(stagedPaths[i]);
        prompt += entry->getChangeType() + " " + entry->getPath() + "\n";

        if (entry->getChangeType() != "DELETED")
        {
            string content;
            string stagedPath = storage.getMetadataPath() + "/staging/files/" + entry->getPath();

            if (FileManager::readFile(stagedPath, content))
            {
                prompt += "--- new content ---\n";

                size_t lines = 0;
                size_t pos = 0;

                while (pos < content.size() && lines < 200)
                {
                    size_t nl = content.find('\n', pos);

                    if (nl == string::npos)
                    {
                        prompt += content.substr(pos) + "\n";
                        break;
                    }

                    prompt += content.substr(pos, nl - pos + 1);
                    pos = nl + 1;
                    lines++;
                }
            }
        }
    }

    return prompt;
}

string AiService::callGapGpt(const string& prompt)
{
    if (apiKey.empty())
    {
        throw VcsException("GAPGPT_API_KEY environment variable is not set.");
    }

    json body;
    body["model"] = model;
    body["messages"] = json::array({
        {{"role", "system"}, {"content", "You are a helpful assistant."}},
        {{"role", "user"}, {"content", prompt}}
        });

    string response;

    try
    {
        response = HttpClient::post(apiBase, body.dump(), apiKey);
    }
    catch (const VcsException& error)
    {
        throw VcsException(string("GapGPT API request failed: ") + error.what());
    }

    json data = json::parse(response);

    if (data.contains("error"))
    {
        throw VcsException("GapGPT API error: " + data["error"].dump());
    }

    if (data.contains("choices") && data["choices"].is_array() && !data["choices"].empty())
    {
        return data["choices"][0]["message"]["content"].get<string>();
    }

    throw VcsException("Unexpected GapGPT API response.");
}

string AiService::generateCommitMessage()
{
    return callGapGpt(buildCommitPrompt());
}

string AiService::explainLastError(const string& lastError)
{
    string prompt = "Explain this error in at most 3 sentences in English:\n" + lastError;
    return callGapGpt(prompt);
}