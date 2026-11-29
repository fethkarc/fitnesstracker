# FitTrack 💪

Modern C++17 ile yazılmış, bağımlılıksız ve çapraz platform bir **fitness takip uygulaması** (komut satırı).
Antrenman, beslenme, su ve kilo takibini tek yerde yapar; kalori/makro hedeflerini ve haftalık programı senin için hesaplar.

## Özellikler

| Alan | Neler var? |
|---|---|
| **Profil & hedefler** | BMI, BMR (Mifflin-St Jeor), TDEE, hedefe göre günlük kalori ve protein/karbonhidrat/yağ hedefi, su hedefi |
| **Antrenman** | Kuvvet (set × tekrar × kg) ve kardiyo (süre) kaydı, MET tabanlı kalori yakımı, 26 yerleşik egzersiz |
| **Kişisel rekorlar** | Epley formülü ile tahmini 1RM, yeni rekor bildirimi, antrenman serisi (streak) |
| **Beslenme** | 33 yerleşik besin (100 g değerleri), öğün bazlı kayıt, manuel besin ekleme, aranabilir liste |
| **Su & kilo** | Hızlı su ekleme, kilo geçmişi, 30 günlük değişim, hedef kiloya ilerleme yüzdesi |
| **Raporlar** | İlerleme çubuklu günlük özet, 7 günlük rapor, kas grubu başına haftalık set sayısı |
| **Program üretici** | Hedef, seviye ve haftalık gün sayısına (2–6) göre Full Body / Üst-Alt / Push-Pull-Legs programı |
| **Veri** | Düz metin (TSV) dosyalarında saklanır; Git ile takip etmesi ve elle düzenlemesi kolay |

## Derleme ve çalıştırma

Gereksinimler: C++17 destekli derleyici (GCC 9+, Clang 10+, MSVC 2019+) ve CMake 3.16+.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure   # testleri çalıştır
./build/fittrack                              # Windows: build\Release\fittrack.exe
```

CMake kullanmadan (Linux/macOS):

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o fittrack
```

Seçenekler:

```
fittrack [--data-dir <klasör>] [--version] [--help]
```

Veriler varsayılan olarak `./fittrack_data` klasörüne yazılır. Başka bir yer için `--data-dir` veya `FITTRACK_DIR` ortam değişkenini kullan.

## Proje yapısı

```
.
├── CMakeLists.txt
├── include/fittrack/    # Genel başlık dosyaları
│   ├── models.hpp       # Profil, egzersiz, besin, kayıt yapıları
│   ├── calculator.hpp   # BMI/BMR/TDEE, makro, 1RM, kalori
│   ├── database.hpp     # Yerleşik egzersiz ve besin listesi
│   ├── tracker.hpp      # İş mantığı: kayıtlar, özetler, rekorlar
│   ├── planner.hpp      # Haftalık program üretici
│   ├── storage.hpp      # Dosyaya kaydet / yükle
│   ├── date_utils.hpp   # Tarih işlemleri
│   └── cli.hpp          # Etkileşimli menü
├── src/                 # Uygulamalar (cli.cpp + main.cpp arayüzdür, kalanı çekirdek)
├── tests/test_main.cpp  # Bağımlılıksız birim testleri
└── .github/workflows/ci.yml   # Linux / macOS / Windows CI
```

Çekirdek (`fittrack_core`) arayüzden bağımsızdır; ileride GUI (Qt/ImGui) ya da REST API eklemek için doğrudan kullanılabilir.

## Hesaplama yöntemleri

- **BMR:** `10·kg + 6.25·cm − 5·yaş + 5` (erkek) / `− 161` (kadın)
- **TDEE:** BMR × aktivite katsayısı (1.2 – 1.9)
- **Hedef kalori:** kilo vermek −500 kcal (alt sınır: erkek 1500 / kadın 1200), kilo almak +300 kcal
- **Makrolar:** protein 1.6–2.0 g/kg, yağ kalorinin %25'i, kalan karbonhidrat
- **Kalori yakımı:** `MET × kg × saat` (kuvvet setlerinde set başına ~2,5 dk varsayılır)
- **1RM:** `ağırlık × (1 + tekrar/30)` (Epley)

> ⚠️ Bu uygulama genel bilgilendirme amaçlıdır; tıbbi veya diyetisyen tavsiyesi yerine geçmez. Sağlık sorunun varsa veya yeni bir programa başlamadan önce uzmana danış.

## GitHub'a yükleme

```bash
cd fitness-tracker
git init -b main
git add .
git commit -m "İlk sürüm: FitTrack"
git remote add origin https://github.com/<kullanici-adi>/fitness-tracker.git
git push -u origin main
```

## Yol haritası

- [ ] Kullanıcı tanımlı egzersiz ve besinler
- [ ] CSV/JSON dışa aktarma
- [ ] Antrenman şablonlarını kaydetme
- [ ] Grafik çıktısı (kilo / kalori trendi)
- [ ] GUI veya web arayüzü

## Katkı

Fork → dal aç → değişiklik yap → `ctest` geçsin → Pull Request gönder. Yeni özellikler için `tests/` altına test eklemeyi unutma.

## Lisans

MIT — ayrıntılar için [LICENSE](LICENSE).
