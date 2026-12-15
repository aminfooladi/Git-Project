#include "Config.h"

Config::Config()
    : userName(""), userEmail(""), remotePath("")
{
}

Config::Config(const string& name, const string& email, const string& remote)
    : userName(name), userEmail(email), remotePath(remote)
{
}

string Config::getUserName() const
{
    return userName;
}

string Config::getUserEmail() const
{
    return userEmail;
}

string Config::getRemotePath() const
{
    return remotePath;
}

void Config::setUserName(const string& name)
{
    userName = name;
}

void Config::setUserEmail(const string& email)
{
    userEmail = email;
}

void Config::setRemotePath(const string& path)
{
    remotePath = path;
}

bool Config::hasUser() const
{
    return !userName.empty() && !userEmail.empty();
}

bool Config::hasRemote() const
{
    return !remotePath.empty();
}

bool Config::isValidEmail() const
{
    return userEmail.find('@') != string::npos;
}
