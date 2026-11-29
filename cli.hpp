#pragma once
#include "fittrack/storage.hpp"
#include "fittrack/tracker.hpp"

namespace fittrack {

// Etkileşimli menüyü çalıştırır; çıkış kodunu döndürür.
int runCli(Tracker& tracker, const Storage& storage);

}  // namespace fittrack
