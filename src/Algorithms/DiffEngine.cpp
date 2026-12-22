#include "DiffEngine.h"
#include "../DataStructures/MyArrayList.h"
#include <sstream>

static MyArrayList<string> splitLines(const string& content)
{
    MyArrayList<string> lines;
    istringstream input(content);
    string line;

    while (getline(input, line))
    {
        lines.pushBack(line);
    }

    return lines;
}

static string addEndingNewline(const string& content)
{
    if (content.empty() || content.back() == '\n')
    {
        return content;
    }

    return content + "\n";
}

string DiffEngine::createConflict(const string& ours, const string& theirs)
{
    MyArrayList<string> oursLines = splitLines(ours);
    MyArrayList<string> theirsLines = splitLines(theirs);

    size_t oursSize = oursLines.size();
    size_t theirsSize = theirsLines.size();

    int** lcs = new int* [oursSize + 1];

    for (size_t i = 0; i <= oursSize; i++)
    {
        lcs[i] = new int[theirsSize + 1];

        for (size_t j = 0; j <= theirsSize; j++)
        {
            lcs[i][j] = 0;
        }
    }

    for (size_t i = oursSize; i > 0; i--)
    {
        for (size_t j = theirsSize; j > 0; j--)
        {
            if (oursLines[i - 1] == theirsLines[j - 1])
            {
                lcs[i - 1][j - 1] = lcs[i][j] + 1;
            }
            else if (lcs[i][j - 1] > lcs[i - 1][j])
            {
                lcs[i - 1][j - 1] = lcs[i][j - 1];
            }
            else
            {
                lcs[i - 1][j - 1] = lcs[i - 1][j];
            }
        }
    }

    string result;
    size_t i = 0;
    size_t j = 0;

    while (i < oursSize || j < theirsSize)
    {
        if (i < oursSize && j < theirsSize && oursLines[i] == theirsLines[j])
        {
            result += oursLines[i] + "\n";
            i++;
            j++;
        }
        else
        {
            result += "<<<<<<< ours\n";

            while (i < oursSize && (j == theirsSize || oursLines[i] != theirsLines[j]))
            {
                bool inTheirs = false;

                for (size_t k = j; k < theirsSize; k++)
                {
                    if (oursLines[i] == theirsLines[k])
                    {
                        inTheirs = true;
                        break;
                    }
                }

                if (inTheirs)
                {
                    break;
                }

                result += oursLines[i] + "\n";
                i++;
            }

            result += "=======\n";

            while (j < theirsSize && (i == oursSize || oursLines[i] != theirsLines[j]))
            {
                bool inOurs = false;

                for (size_t k = i; k < oursSize; k++)
                {
                    if (theirsLines[j] == oursLines[k])
                    {
                        inOurs = true;
                        break;
                    }
                }

                if (inOurs)
                {
                    break;
                }

                result += theirsLines[j] + "\n";
                j++;
            }

            result += ">>>>>>> theirs\n";
        }
    }

    for (size_t k = 0; k <= oursSize; k++)
    {
        delete[] lcs[k];
    }

    delete[] lcs;

    return result;
}

string DiffEngine::createLineDiff(const string& original, const string& modified)
{
    MyArrayList<string> oldLines = splitLines(original);
    MyArrayList<string> newLines = splitLines(modified);

    size_t oldSize = oldLines.size();
    size_t newSize = newLines.size();

    int** lcs = new int*[oldSize + 1];

    for (size_t i = 0; i <= oldSize; i++)
    {
        lcs[i] = new int[newSize + 1];
        for (size_t j = 0; j <= newSize; j++)
        {
            lcs[i][j] = 0;
        }
    }

    for (size_t i = oldSize; i > 0; i--)
    {
        for (size_t j = newSize; j > 0; j--)
        {
            if (oldLines[i - 1] == newLines[j - 1])
            {
                lcs[i - 1][j - 1] = lcs[i][j] + 1;
            }
            else if (lcs[i][j - 1] > lcs[i - 1][j])
            {
                lcs[i - 1][j - 1] = lcs[i][j - 1];
            }
            else
            {
                lcs[i - 1][j - 1] = lcs[i - 1][j];
            }
        }
    }

    string result;
    size_t i = 0;
    size_t j = 0;

    while (i < oldSize || j < newSize)
    {
        if (i < oldSize && j < newSize && oldLines[i] == newLines[j])
        {
            result += " " + oldLines[i] + "\n";
            i++;
            j++;
        }
        else if (i < oldSize && (j == newSize || lcs[i + 1][j] >= lcs[i][j + 1]))
        {
            result += "-" + oldLines[i] + "\n";
            i++;
        }
        else
        {
            result += "+" + newLines[j] + "\n";
            j++;
        }
    }

    for (size_t k = 0; k <= oldSize; k++)
    {
        delete[] lcs[k];
    }
    delete[] lcs;

    return result;
}
