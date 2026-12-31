#include "HttpClient.h"
#include "VcsException.h"
#include <curl/curl.h>

namespace
{
    size_t writeCallback(char* ptr, size_t size, size_t nmemb, void* userdata)
    {
        string* response = static_cast<string*>(userdata);
        response->append(ptr, size * nmemb);
        return size * nmemb;
    }
}

string HttpClient::get(const string& url)
{
    CURL* curl = curl_easy_init();

    if (!curl)
    {
        throw VcsException("Could not initialize HTTP client.");
    }

    string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    CURLcode result = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK)
    {
        throw VcsException("HTTP GET failed: " + string(curl_easy_strerror(result)));
    }

    return response;
}

string HttpClient::post(const string& url, const string& body)
{
    CURL* curl = curl_easy_init();

    if (!curl)
    {
        throw VcsException("Could not initialize HTTP client.");
    }

    string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    CURLcode result = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK)
    {
        throw VcsException("HTTP POST failed: " + string(curl_easy_strerror(result)));
    }

    return response;
}

string HttpClient::post(const string& url, const string& body, const string& apiKey)
{
    CURL* curl = curl_easy_init();

    if (!curl)
    {
        throw VcsException("Could not initialize HTTP client.");
    }

    string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, ("Authorization: Bearer " + apiKey).c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    CURLcode result = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK)
    {
        throw VcsException("HTTP POST failed: " + string(curl_easy_strerror(result)));
    }

    return response;
}