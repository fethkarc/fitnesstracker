#pragma once
// Uygulamanın temel veri modelleri.
#include <optional>
#include <string>
#include <vector>

namespace fittrack {

enum class Sex { Male = 0, Female = 1 };
enum class Goal { Lose = 0, Maintain = 1, Gain = 2 };
enum class ActivityLevel { Sedentary = 0, Light, Moderate, Active, VeryActive };
enum class Level { Beginner = 0, Intermediate, Advanced };

struct Profile {
    std::string name = "Sporcu";
    int age = 25;
    Sex sex = Sex::Male;
    double heightCm = 175;
    double weightKg = 70;
    ActivityLevel activity = ActivityLevel::Moderate;
    Goal goal = Goal::Maintain;
    double targetWeightKg = 70;
};

struct Exercise {
    std::string name;
    std::string muscleGroup;
    double met;     // Metabolik eşdeğer (kalori hesabı için)
    bool strength;  // true: set/tekrar, false: süre bazlı kardiyo
};

struct Food {  // 100 gram başına değerler
    std::string name;
    double kcal, protein, carb, fat;
};

struct WorkoutEntry {
    std::string date;
    std::string exercise;
    int sets = 0;
    int reps = 0;
    double weightKg = 0;
    int minutes = 0;
    double calories = 0;
};

struct MealEntry {
    std::string date;
    std::string meal;
    std::string food;
    double grams = 0;
    double kcal = 0, protein = 0, carb = 0, fat = 0;
};

struct WeightEntry {
    std::string date;
    double kg = 0;
};

struct WaterEntry {
    std::string date;
    int ml = 0;
};

struct Data {
    std::optional<Profile> profile;
    std::vector<WorkoutEntry> workouts;
    std::vector<MealEntry> meals;
    std::vector<WeightEntry> weights;
    std::vector<WaterEntry> water;
};

inline const char* label(Sex s) { return s == Sex::Male ? "Erkek" : "Kadın"; }

inline const char* label(Goal g) {
    switch (g) {
        case Goal::Lose: return "Kilo vermek";
        case Goal::Maintain: return "Kiloyu korumak";
        case Goal::Gain: return "Kilo / kas almak";
    }
    return "";
}

inline const char* label(ActivityLevel a) {
    switch (a) {
        case ActivityLevel::Sedentary: return "Hareketsiz (masa başı)";
        case ActivityLevel::Light: return "Hafif aktif (haftada 1-3 gün)";
        case ActivityLevel::Moderate: return "Orta aktif (haftada 3-5 gün)";
        case ActivityLevel::Active: return "Çok aktif (haftada 6-7 gün)";
        case ActivityLevel::VeryActive: return "Ekstra aktif (ağır iş / günde 2 antrenman)";
    }
    return "";
}

inline const char* label(Level l) {
    switch (l) {
        case Level::Beginner: return "Başlangıç";
        case Level::Intermediate: return "Orta";
        case Level::Advanced: return "İleri";
    }
    return "";
}

}  // namespace fittrack
