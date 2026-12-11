# İzlenen Adımlar (Plan) ve Durum

| Adım | Çıktı | Durum |
|---|---|---|
| 1. Gereksinimlerin çıkarılması, proje seçimi | `docs/01_gereksinimler_TR.md` | ✅ |
| 2. Tasarım: modül ayrımı, veri yapıları, test planı | `src/types.h`, aşağıdaki modül listesi | ✅ |
| 3. Altyapı: RNG (xoshiro256**, platformdan bağımsız tekrarlanabilirlik), sayı ayrıştırma | `rng.c`, `util.c` | ✅ |
| 4. Temsil, başlatma (Fisher–Yates), fitness, **bağımsız doğrulayıcı** | `individual.c`, `validator.c` | ✅ |
| 5. Yapılandırma ve doğrulaması | `config.c` | ✅ |
| 6. Seçilim (turnuva, lineer rank) | `selection.c` | ✅ |
| 7. OX çaprazlama, swap + inversion mutasyon | `crossover.c`, `mutation.c` | ✅ |
| 8. GA döngüsü: elitizm, tek sayılı popülasyon, bütçe/jenerasyon sonlandırma, loglama | `ga.c`, `result.c`, `logger.c` | ✅ |
| 9. Rastgele arama taban çizgisi | `ga.c` (`random_search_run`) | ✅ |
| 10. Toplu deney modu + özet istatistikler (C’de) | `experiment.c`, `stats.c` | ✅ |
| 11. Konsol menüsü ve komut satırı | `ui.c`, `main.c` | ✅ |
| 12. Doğruluk testleri (45) + ASan + `leaks` + `-Werror` | `tests/test_main.c`, `docs/test_results.md` | ✅ |
| 13. Deney planı (hipotez dondurma) → pilot → ana deney (600 koşu) | `docs/experiment_plan.md`, `results/` | ✅ |
| 14. Sonuçların bağımsız doğrulanması, grafikler, Fisher/Wilson | `scripts/*.py`, `docs/figures/` | ✅ |
| 15. Rapor, README, katkı tablosu, AI beyanı, demo senaryosu | `docs/report.md`, `README.md` … | ✅ |
| 16. **Sizin yapacağınız:** kodu okuyup anlama, katkı tablosunu gerçeğe göre düzeltme, AI beyanını onaylama, **demo videosu**, git commit’leri | `docs/03_calisma_rehberi_TR.md` | ⏳ |
