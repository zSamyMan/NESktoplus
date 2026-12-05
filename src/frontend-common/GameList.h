#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "core/cartridge/CartridgePort.h"

// Informações de um arquivo .nes, obtidas do cabeçalho
struct GameEntry
{
    std::string path;
    std::string fileName;
    std::string title;
    uint64_t    fileSize = 0;

    CartridgePort::Status     status    = CartridgePort::Status::NotNesFile;
    CartridgePort::FileFormat format    = CartridgePort::FileFormat::INES;
    CartridgePort::Mirroring  mirroring = CartridgePort::Mirroring::Horizontal;
    uint16_t mapperId   = 0;
    size_t   prgSize    = 0;
    size_t   chrSize    = 0;
    bool     usesChrRam = false;

    bool isPlayable() const { return status == CartridgePort::Status::Ok; }
};

// Catálogo de jogos encontrados nos diretórios configurados
class GameList
{
    public:
        struct Directory
        {
            std::string path;
            bool        recursive = false;
        };

        void setDirectories(std::vector<Directory> directories) { dirs = std::move(directories); }
        const std::vector<Directory>& directories() const       { return dirs; }

        // full = false mantém os jogos já conhecidos e só inspeciona arquivos novos
        void scan(bool full);

        const std::vector<GameEntry>& entries() const { return games; }
        const GameEntry* find(const std::string& path) const;

        static GameEntry   inspect(const std::string& path);
        static std::string titleFromFileName(const std::string& fileName);

    private:
        std::vector<std::string> findFiles() const;

        std::vector<Directory> dirs;
        std::vector<GameEntry> games;
};
