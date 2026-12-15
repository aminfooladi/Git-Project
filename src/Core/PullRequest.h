#ifndef PULL_REQUEST_H
#define PULL_REQUEST_H

#include <string>
using namespace std;

class PullRequest
{
private:
    int id;
    string sourceBranch;
    string targetBranch;
    string title;
    string status;

public:
    PullRequest();
    PullRequest(int requestId, const string& source, const string& target,
                const string& requestTitle);

    int getId() const;
    string getSourceBranch() const;
    string getTargetBranch() const;
    string getTitle() const;
    string getStatus() const;

    void setTitle(const string& requestTitle);
    bool setStatus(const string& newStatus);

    bool isOpen() const;
    bool isValid() const;
};

#endif
