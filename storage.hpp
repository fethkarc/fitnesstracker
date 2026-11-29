#pragma once
// Verileri düz metin dosyalarına (profil + TSV) kaydeder.
#include <filesystem>

#include "fittrack/models.hpp"

namespace fittrack {

class Storage {
public:
    explicit Storage(std::filesystem::path dir) : dir_(std::move(dir)) {}

    Data load() const;
    bool save(const Data& data) const;
    const std::filesystem::path& dir() const { return dir_; }

private:
    std::filesystem::path dir_;
};

}  // namespace fittrack
