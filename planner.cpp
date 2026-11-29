#include "fittrack/planner.hpp"

#include <algorithm>

namespace fittrack {
namespace {

using Names = std::vector<std::string>;

const Names kPush = {"Bench Press", "Overhead Press", "Incline Dumbbell Press", "Lateral Raise", "Triceps Pushdown", "Şınav"};
const Names kPull = {"Barfiks", "Barbell Row", "Lat Pulldown", "Biceps Curl", "Deadlift", "Plank"};
const Names kLegs = {"Squat", "Leg Press", "Lunge", "Leg Curl", "Calf Raise", "Crunch"};
const Names kUpper = {"Bench Press", "Barbell Row", "Overhead Press", "Lat Pulldown", "Biceps Curl", "Triceps Pushdown"};
const Names kLower = {"Squat", "Deadlift", "Lunge", "Leg Curl", "Calf Raise", "Plank"};
const Names kFullA = {"Squat", "Bench Press", "Barbell Row", "Plank", "Biceps Curl", "Calf Raise"};
const Names kFullB = {"Deadlift", "Overhead Press", "Lat Pulldown", "Crunch", "Triceps Pushdown", "Lunge"};
const Names kFullC = {"Leg Press", "Incline Dumbbell Press", "Barfiks", "Lunge", "Lateral Raise", "Plank"};

struct Template {
    std::string title;
    const Names* exercises;
};

std::vector<Template> templatesFor(int days) {
    switch (days) {
        case 2: return {{"Tüm Vücut A", &kFullA}, {"Tüm Vücut B", &kFullB}};
        case 3: return {{"Tüm Vücut A", &kFullA}, {"Tüm Vücut B", &kFullB}, {"Tüm Vücut C", &kFullC}};
        case 4: return {{"Üst Vücut 1", &kUpper}, {"Alt Vücut 1", &kLower}, {"Üst Vücut 2", &kUpper}, {"Alt Vücut 2", &kLower}};
        case 5: return {{"İtiş (Push)", &kPush}, {"Çekiş (Pull)", &kPull}, {"Bacak", &kLegs}, {"Üst Vücut", &kUpper}, {"Alt Vücut", &kLower}};
        default: return {{"İtiş 1", &kPush}, {"Çekiş 1", &kPull}, {"Bacak 1", &kLegs}, {"İtiş 2", &kPush}, {"Çekiş 2", &kPull}, {"Bacak 2", &kLegs}};
    }
}

}  // namespace

std::vector<PlanDay> generatePlan(Goal goal, Level level, int daysPerWeek) {
    const int days = std::clamp(daysPerWeek, 2, 6);
    const size_t perDay = level == Level::Beginner ? 4 : level == Level::Intermediate ? 5 : 6;
    const int sets = level == Level::Advanced ? 4 : 3;
    const std::string reps = goal == Goal::Lose ? "12-15" : goal == Goal::Gain ? "6-10" : "8-12";

    std::vector<PlanDay> plan;
    int n = 1;
    for (const auto& t : templatesFor(days)) {
        PlanDay day;
        day.title = "Gün " + std::to_string(n++) + " – " + t.title;
        const size_t take = std::min(perDay, t.exercises->size());
        for (size_t i = 0; i < take; ++i) {
            const std::string& name = (*t.exercises)[i];
            const bool isoMetric = (name == "Plank");
            day.exercises.push_back({name, sets, isoMetric ? "30-60 sn" : reps});
        }
        if (goal == Goal::Lose)
            day.exercises.push_back({level == Level::Beginner ? "Yürüyüş" : "Koşu", 1, "20-30 dk"});
        plan.push_back(std::move(day));
    }
    return plan;
}

}  // namespace fittrack
