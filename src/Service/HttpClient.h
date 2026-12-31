#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <string>
using namespace std;

class HttpClient
{
public:
    static string get(const string& url);
    static string post(const string& url, const string& body);
    static string post(const string& url, const string& body, const string& apiKey);
};

#endif