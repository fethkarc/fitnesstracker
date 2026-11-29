#include "fittrack/database.hpp"

namespace fittrack::db {

const std::vector<Exercise>& exercises() {
    static const std::vector<Exercise> v = {
        // Kuvvet
        {"Bench Press", "Göğüs", 5.0, true},
        {"Incline Dumbbell Press", "Göğüs", 5.0, true},
        {"Şınav", "Göğüs", 3.8, true},
        {"Lat Pulldown", "Sırt", 4.5, true},
        {"Barbell Row", "Sırt", 5.0, true},
        {"Barfiks", "Sırt", 5.0, true},
        {"Deadlift", "Sırt", 6.0, true},
        {"Squat", "Bacak", 6.0, true},
        {"Leg Press", "Bacak", 5.0, true},
        {"Lunge", "Bacak", 4.5, true},
        {"Leg Curl", "Bacak", 3.5, true},
        {"Calf Raise", "Bacak", 3.0, true},
        {"Overhead Press", "Omuz", 5.0, true},
        {"Lateral Raise", "Omuz", 3.5, true},
        {"Biceps Curl", "Kol", 3.5, true},
        {"Triceps Pushdown", "Kol", 3.5, true},
        {"Plank", "Karın", 3.3, true},
        {"Crunch", "Karın", 3.8, true},
        // Kardiyo
        {"Koşu", "Kardiyo", 9.8, false},
        {"Yürüyüş", "Kardiyo", 3.5, false},
        {"Bisiklet", "Kardiyo", 7.5, false},
        {"Yüzme", "Kardiyo", 7.0, false},
        {"İp Atlama", "Kardiyo", 11.0, false},
        {"Eliptik", "Kardiyo", 5.0, false},
        {"HIIT", "Kardiyo", 8.0, false},
        {"Yoga", "Kardiyo", 2.5, false},
    };
    return v;
}

const std::vector<Food>& foods() {
    // 100 g başına: kcal, protein, karbonhidrat, yağ
    static const std::vector<Food> v = {
        {"Tavuk göğsü (pişmiş)", 165, 31, 0, 3.6},
        {"Dana kıyma (pişmiş)", 250, 26, 0, 15},
        {"Somon", 208, 20, 0, 13},
        {"Ton balığı", 132, 28, 0, 1},
        {"Yumurta", 143, 12.6, 0.7, 9.5},
        {"Süt", 61, 3.2, 4.8, 3.3},
        {"Yoğurt", 61, 3.5, 4.7, 3.3},
        {"Lor peyniri", 98, 11, 3.4, 4.3},
        {"Beyaz peynir", 264, 14, 4, 21},
        {"Pirinç pilavı", 130, 2.7, 28, 0.3},
        {"Bulgur pilavı", 83, 3.1, 18.6, 0.2},
        {"Makarna (haşlanmış)", 131, 5, 25, 1.1},
        {"Yulaf ezmesi", 389, 16.9, 66, 6.9},
        {"Tam buğday ekmeği", 247, 13, 41, 3.4},
        {"Beyaz ekmek", 265, 9, 49, 3.2},
        {"Simit", 290, 9, 56, 3},
        {"Nohut (haşlanmış)", 164, 8.9, 27.4, 2.6},
        {"Kırmızı mercimek (haşlanmış)", 116, 9, 20, 0.4},
        {"Patates (haşlanmış)", 87, 1.9, 20, 0.1},
        {"Tatlı patates", 86, 1.6, 20, 0.1},
        {"Elma", 52, 0.3, 14, 0.2},
        {"Muz", 89, 1.1, 23, 0.3},
        {"Portakal", 47, 0.9, 12, 0.1},
        {"Domates", 18, 0.9, 3.9, 0.2},
        {"Salatalık", 15, 0.7, 3.6, 0.1},
        {"Brokoli", 34, 2.8, 7, 0.4},
        {"Avokado", 160, 2, 9, 15},
        {"Zeytin", 115, 0.8, 6, 11},
        {"Zeytinyağı", 884, 0, 0, 100},
        {"Badem", 579, 21, 22, 50},
        {"Ceviz", 654, 15, 14, 65},
        {"Fıstık ezmesi", 588, 25, 20, 50},
        {"Bal", 304, 0.3, 82, 0},
        {"Whey protein tozu", 380, 78, 8, 6},
    };
    return v;
}

const Exercise* findExercise(const std::string& name) {
    for (const auto& e : exercises()) if (e.name == name) return &e;
    return nullptr;
}

const Food* findFood(const std::string& name) {
    for (const auto& f : foods()) if (f.name == name) return &f;
    return nullptr;
}

}  // namespace fittrack::db
