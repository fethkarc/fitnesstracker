#pragma once
// Hedef, seviye ve gün sayısına göre haftalık antrenman programı üretir.
#include <string>
#include <vector>

#include "fittrack/models.hpp"

namespace fittrack {

struct PlannedExercise {
    std::string name;
    int sets;
    std::string reps;
};

struct PlanDay {
    std::string title;
    std::vector<PlannedExercise> exercises;
};

std::vector<PlanDay> generatePlan(Goal goal, Level level, int daysPerWeek);

}  // namespace fittrack
