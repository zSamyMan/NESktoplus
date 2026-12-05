#include "frontend-common/GameList.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <unordered_set>

namespace fs = std::filesystem;

namespace
{
    // As strings da lista são sempre UTF-8; no Windows, path::string() usaria a
    // página de código ANSI e corromperia nomes acentuados. A forma genérica usa
    // '/' em todo sistema, igual aos caminhos que chegam do Qt
    fs::path toPath(const std::string& utf8) { return fs::u8path(utf8); }
    std::string toUtf8(const fs::path& path) { return path.generic_u8string(); }

    bool hasNesExtension(const fs::path& path)
    {
        std::string ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
        return ext == ".nes";
    }

    std::string trim(const std::string& text)
    {
        size_t first = text.find_first_not_of(" _-");
        size_t last  = text.find_last_not_of(" _-");
        return first == std::string::npos ? "" : text.substr(first, last - first + 1);
    }
}

void GameList::scan(bool full)
{
    std::vector<GameEntry> found;
    for (const std::string& path : findFiles())
    {
        const GameEntry* known = full ? nullptr : find(path);
        found.push_back(known ? *known : inspect(path));
    }

    std::sort(found.begin(), found.end(), [](const GameEntry& a, const GameEntry& b) { return a.title < b.title; });
    games = std::move(found);
}

const GameEntry* GameList::find(const std::string& path) const
{
    for (const GameEntry& game : games)
        if (game.path == path) return &game;
    return nullptr;
}

std::vector<std::string> GameList::findFiles() const
{
    std::vector<std::string> files;
    std::unordered_set<std::string> seen;
    std::error_code ec;

    auto consider = [&](const fs::directory_entry& entry)
    {
        if (entry.is_regular_file(ec) && hasNesExtension(entry.path()))
        {
            std::string path = toUtf8(fs::weakly_canonical(entry.path(), ec));
            if (seen.insert(path).second) files.push_back(path);
        }
    };

    for (const Directory& dir : dirs)
    {
        const fs::path root = toPath(dir.path);
        if (!fs::is_directory(root, ec)) continue;
        auto options = fs::directory_options::skip_permission_denied;
        if (dir.recursive)
            for (const auto& entry : fs::recursive_directory_iterator(root, options, ec)) consider(entry);
        else
            for (const auto& entry : fs::directory_iterator(root, options, ec)) consider(entry);
    }
    return files;
}

GameEntry GameList::inspect(const std::string& path)
{
    GameEntry game;
    game.path     = path;
    game.fileName = toUtf8(toPath(path).filename());
    game.title    = titleFromFileName(game.fileName);

    std::error_code ec;
    game.fileSize = fs::file_size(toPath(path), ec);

    CartridgePort cartridge(path);
    game.status     = cartridge.status();
    game.format     = cartridge.fileFormat();
    game.mirroring  = cartridge.mirroring();
    game.mapperId   = cartridge.mapperId();
    game.prgSize    = cartridge.prgSize();
    game.chrSize    = cartridge.chrSize();
    game.usesChrRam = cartridge.usesChrRam();
    return game;
}

// "Legend of Zelda, The (U) [!].nes" -> "The Legend of Zelda"
std::string GameList::titleFromFileName(const std::string& fileName)
{
    std::string name = toUtf8(toPath(fileName).stem());

    std::string clean;
    int depth = 0;
    for (char c : name)
    {
        if (c == '(' || c == '[') depth++;
        else if ((c == ')' || c == ']') && depth > 0) depth--;
        else if (depth == 0) clean += (c == '_') ? ' ' : c;
    }
    clean = trim(clean);

    for (const char* article : { ", The", ", A", ", An" })
    {
        std::string suffix = article;
        if (clean.size() > suffix.size() && clean.compare(clean.size() - suffix.size(), suffix.size(), suffix) == 0)
            clean = suffix.substr(2) + " " + clean.substr(0, clean.size() - suffix.size());
    }
    return clean.empty() ? name : clean;
}
