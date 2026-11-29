// Bağımlılıksız basit test seti (CTest ile çalışır).
#include <cmath>
#include <filesystem>
#include <iostream>

#include "fittrack/calculator.hpp"
#include "fittrack/database.hpp"
#include "fittrack/date_utils.hpp"
#include "fittrack/planner.hpp"
#include "fittrack/storage.hpp"
#include "fittrack/tracker.hpp"

using namespace fittrack;

static int g_fail = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; ++g_fail; } } while (0)
#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) < (eps))

static void testDates() {
    CHECK(date::isValid("2026-02-28"));
    CHECK(!date::isValid("2026-02-30"));
    CHECK(!date::isValid("26-2-1"));
    CHECK(date::addDays("2026-02-28", 1) == "2026-03-01");
    CHECK(date::addDays("2024-02-28", 1) == "2024-02-29");
    CHECK(date::addDays("2026-01-01", -1) == "2025-12-31");
    CHECK(date::daysBetween("2026-01-01", "2026-01-31") == 30);
}

static void testCalculator() {
    CHECK_NEAR(calc::bmi(70, 175), 22.86, 0.01);
    CHECK(calc::bmiCategory(17) == "Zayıf");
    CHECK(calc::bmiCategory(22) == "Normal");
    CHECK(calc::bmiCategory(27) == "Fazla kilolu");
    CHECK(calc::bmiCategory(32) == "Obez");

    Profile p;
    p.age = 30; p.sex = Sex::Male; p.heightCm = 180; p.weightKg = 80;
    p.activity = ActivityLevel::Moderate;
    CHECK_NEAR(calc::bmr(p), 1780.0, 0.001);
    CHECK_NEAR(calc::tdee(p), 1780.0 * 1.55, 0.001);

    p.goal = Goal::Lose;
    CHECK_NEAR(calc::dailyCalorieTarget(p), 1780.0 * 1.55 - 500.0, 0.001);
    p.goal = Goal::Gain;
    CHECK_NEAR(calc::dailyCalorieTarget(p), 1780.0 * 1.55 + 300.0, 0.001);

    // Alt sınır: çok düşük TDEE'de bile kadınlarda 1200 kcal altına inmez
    Profile small;
    small.sex = Sex::Female; small.age = 60; small.heightCm = 150; small.weightKg = 45;
    small.activity = ActivityLevel::Sedentary; small.goal = Goal::Lose;
    CHECK(calc::dailyCalorieTarget(small) >= 1200.0);

    const auto m = calc::macroTargets(p, 2500);
    CHECK_NEAR(m.protein * 4 + m.carb * 4 + m.fat * 9, 2500, 0.01);

    CHECK_NEAR(calc::oneRepMax(100, 1), 100, 1e-9);
    CHECK_NEAR(calc::oneRepMax(100, 5), 100 * (1 + 5 / 30.0), 1e-9);
    CHECK_NEAR(calc::caloriesBurned(10, 70, 30), 350, 1e-9);
    CHECK_NEAR(calc::idealWaterMl(70), 2450, 1e-9);
}

static void testDatabase() {
    CHECK(db::exercises().size() > 20);
    CHECK(db::foods().size() > 20);
    CHECK(db::findExercise("Squat") != nullptr);
    CHECK(db::findExercise("Yok böyle") == nullptr);
    CHECK(db::findFood("Elma") != nullptr);
}

static void testPlanner() {
    for (int d = 2; d <= 6; ++d) {
        const auto plan = generatePlan(Goal::Gain, Level::Intermediate, d);
        CHECK(static_cast<int>(plan.size()) == d);
        for (const auto& day : plan) {
            CHECK(!day.exercises.empty());
            for (const auto& e : day.exercises) CHECK(db::findExercise(e.name) != nullptr);
        }
    }
    CHECK(generatePlan(Goal::Lose, Level::Beginner, 99).size() == 6);  // sınırlandırılır
    const auto lose = generatePlan(Goal::Lose, Level::Beginner, 3);
    CHECK(lose[0].exercises.back().name == "Yürüyüş");
}

static void testTracker() {
    Tracker t;
    Profile p;
    p.weightKg = 80; p.targetWeightKg = 75; p.goal = Goal::Lose;
    t.setProfile(p);

    const Exercise* squat = db::findExercise("Squat");
    const Exercise* run = db::findExercise("Koşu");
    CHECK(squat && run);

    t.logStrength("2026-11-27", *squat, 3, 5, 100);
    t.logStrength("2026-11-28", *squat, 3, 5, 110);
    t.logCardio("2026-11-29", *run, 30);
    CHECK_NEAR(t.bestOneRm("Squat"), 110 * (1 + 5 / 30.0), 1e-9);
    CHECK(t.currentStreak("2026-11-29") == 3);
    CHECK(t.currentStreak("2026-12-05") == 0);

    const auto s = t.summary("2026-11-29");
    CHECK(s.workoutCount == 1);
    CHECK_NEAR(s.kcalOut, 9.8 * 80 * 0.5, 1e-9);

    const Food* egg = db::findFood("Yumurta");
    CHECK(egg != nullptr);
    t.logMeal("2026-11-29", "Kahvaltı", *egg, 200);
    t.addWater("2026-11-29", 500);
    t.addWater("2026-11-29", 250);
    const auto s2 = t.summary("2026-11-29");
    CHECK_NEAR(s2.kcalIn, 286, 1e-9);
    CHECK(s2.waterMl == 750);

    const auto prs = t.personalRecords();
    CHECK(prs.size() == 1 && prs[0].weightKg == 110);

    const auto wr = t.weeklyReport("2026-11-29");
    CHECK(wr.days.size() == 7);
    CHECK(wr.activeDays == 3);
    CHECK(wr.setsByMuscle.at("Bacak") == 6);
    CHECK_NEAR(wr.avgKcalIn, 286, 1e-9);

    // Kilo takibi ve hedef ilerlemesi
    t.logWeight("2026-11-01", 80);
    t.logWeight("2026-11-29", 78);
    CHECK(t.profile()->weightKg == 78);
    CHECK_NEAR(*t.weightChange("2026-11-29", 30), -2.0, 1e-9);
    CHECK_NEAR(*t.goalProgress(), 40.0, 1e-6);

    CHECK(t.removeLastWorkout());
    CHECK(t.removeLastMeal());
    CHECK(!t.removeLastMeal());
}

static void testStorage() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "fittrack_test_data";
    fs::remove_all(dir);
    Storage storage(dir);

    CHECK(!storage.load().profile.has_value());  // boş klasör

    Tracker t;
    Profile p;
    p.name = "Test Kullanıcı"; p.age = 28; p.sex = Sex::Female; p.heightCm = 165.5; p.weightKg = 60.25;
    p.activity = ActivityLevel::Light; p.goal = Goal::Gain; p.targetWeightKg = 63;
    t.setProfile(p);
    t.logStrength("2026-11-28", *db::findExercise("Bench Press"), 4, 8, 42.5);
    t.logCardio("2026-11-28", *db::findExercise("Yoga"), 45);
    t.logMeal("2026-11-28", "Öğle yemeği", *db::findFood("Somon"), 150);
    t.addWater("2026-11-28", 330);
    CHECK(storage.save(t.data()));

    const Data d = storage.load();
    CHECK(d.profile.has_value());
    CHECK(d.profile->name == "Test Kullanıcı");
    CHECK(d.profile->sex == Sex::Female);
    CHECK(d.profile->goal == Goal::Gain);
    CHECK(d.profile->activity == ActivityLevel::Light);
    CHECK_NEAR(d.profile->heightCm, 165.5, 1e-6);
    CHECK(d.workouts.size() == 2);
    CHECK(d.workouts[0].exercise == "Bench Press" && d.workouts[0].sets == 4 && d.workouts[0].reps == 8);
    CHECK_NEAR(d.workouts[0].weightKg, 42.5, 1e-6);
    CHECK(d.meals.size() == 1 && d.meals[0].food == "Somon");
    CHECK_NEAR(d.meals[0].kcal, 312, 0.1);
    CHECK(d.water.size() == 1 && d.water[0].ml == 330);
    CHECK(d.weights.size() == 1);

    fs::remove_all(dir);
}

int main() {
    testDates();
    testCalculator();
    testDatabase();
    testPlanner();
    testTracker();
    testStorage();
    if (g_fail == 0) std::cout << "Tüm testler geçti.\n";
    else std::cerr << g_fail << " kontrol başarısız.\n";
    return g_fail == 0 ? 0 : 1;
}
