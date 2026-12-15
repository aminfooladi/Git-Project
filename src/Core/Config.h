#ifndef CONFIG_H
#define CONFIG_H

#include <string>
using namespace std;

class Config
{
private:
    string userName;
    string userEmail;
    string remotePath;

public:
    Config();

    Config(const string& name, const string& email, const string& remote);

    string getUserName() const;
    string getUserEmail() const;
    string getRemotePath() const;

    void setUserName(const string& name);
    void setUserEmail(const string& email);
    void setRemotePath(const string& path);

    bool hasUser() const;
    bool hasRemote() const;
    bool isValidEmail() const;
};

#endif
