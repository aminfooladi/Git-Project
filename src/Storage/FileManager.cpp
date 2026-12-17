#include "FileManager.h"
#include <filesystem>
#include <fstream>
#include <iterator>

namespace fs = std::filesystem;

bool FileManager::exists(const string& path)
{
    std::error_code error;
    return fs::exists(fs::u8path(path), error) && !error;
}

bool FileManager::isFile(const string& path)
{
    std::error_code error;
    return fs::is_regular_file(fs::u8path(path), error) && !error;
}

bool FileManager::isDirectory(const string& path)
{
    std::error_code error;
    return fs::is_directory(fs::u8path(path), error) && !error;
}

bool FileManager::createDirectories(const string& path)
{
    if (path.empty()) return false;
    std::error_code error;
    if (fs::exists(fs::u8path(path), error)) return !error && fs::is_directory(fs::u8path(path), error);
    return fs::create_directories(fs::u8path(path), error) && !error;
}

bool FileManager::readFile(const string& path, string& content)
{
    std::ifstream input(fs::u8path(path), std::ios::binary);
    if (!input) return false;
    content.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    return input.good() || input.eof();
}

bool FileManager::writeFile(const string& path, const string& content)
{
    fs::path filePath = fs::u8path(path);
    std::error_code error;
    if (!filePath.parent_path().empty()) fs::create_directories(filePath.parent_path(), error);
    if (error) return false;
    std::ofstream output(filePath, std::ios::binary | std::ios::trunc);
    if (!output) return false;
    output.write(content.data(), static_cast<std::streamsize>(content.size()));
    return output.good();
}

bool FileManager::copyFile(const string& source, const string& destination)
{
    std::error_code error;
    fs::path target = fs::u8path(destination);
    if (!target.parent_path().empty()) fs::create_directories(target.parent_path(), error);
    if (error) return false;
    fs::copy_file(fs::u8path(source), target, fs::copy_options::overwrite_existing, error);
    return !error;
}

bool FileManager::removeFile(const string& path)
{
    std::error_code error;
    bool removed = fs::remove(fs::u8path(path), error);
    return removed && !error;
}

bool FileManager::removeDirectory(const string& path)
{
    std::error_code error;
    fs::remove_all(fs::u8path(path), error);
    return !error;
}
