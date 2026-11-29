#pragma once
// Yerleşik egzersiz ve besin veritabanı.
#include <string>
#include <vector>

#include "fittrack/models.hpp"

namespace fittrack::db {

const std::vector<Exercise>& exercises();
const std::vector<Food>& foods();
const Exercise* findExercise(const std::string& name);  // tam eşleşme
const Food* findFood(const std::string& name);

}  // namespace fittrack::db
