# Çalışma Rehberi (ikiniz de bilmelisiniz — bireysel sözlü/canlı görev 20 puan)

Demoda “şu fonksiyonu açıkla”, “şu yürütmeyi izle”, “şu hatayı bul”, “şunu değiştir” istenebilir. Önerilen okuma sırası:

1. `src/types.h` — dört ana yapı. Soru: *Bir `Individual` kopyalanırken neden `memcpy(dst->genes, …)` yapılıyor, struct ataması değil?* (Struct ataması pointer’ı kopyalar → iki birey aynı belleği paylaşır.)
2. `src/individual.c` — `individual_shuffle` (Fisher–Yates: son elemandan başlayıp `[0,i]` içinden eş olasılıklı seç), `count_conflicts` (i<j çiftleri; `|Δsatır| == Δsütun`).
3. `src/validator.c` — Neden fitness’tan farklı yöntem? (Aynı hata iki yerde birden gizlenmesin.) `row+col` ve `row−col+N−1` indeksleri aynı çapraz çizgiyi tanımlar.
4. `src/selection.c` — Turnuva: k rastgele aday, en az çakışmalı kazanır. Rank: ağırlık = `size − rank`, olasılık = ağırlık / `size(size+1)/2`. *Ham çakışmayla rulet neden yanlış?* (Çok çakışan daha büyük dilim alır.)
5. `src/crossover.c` — OX’i `crossover.h`’taki örnekle kâğıtta yapın (TC08). Çocuk neden her zaman permütasyon? (`used[]` ile tekrar engellenir, boş yerler sırayla dolar.)
6. `src/mutation.c` — Swap: iki farklı konum (`j = rng_int(n-1); if (j>=i) j++`). Inversion: `[i..j]` aralığını ters çevir. Olasılık *yavru başına*.
7. `src/ga.c` — Çift tampon (`cur`/`nxt`), elitizm (`order[e]`), tek sayılı popülasyon (ikinci çocuk atılır), bütçe (`result_evaluate` → `EVAL_BUDGET`), durma önceliği: çözüm > jenerasyon sınırı > bütçe. `generations` = bitiş jenerasyonunun indeksi (0 = ilk popülasyon).
8. `src/result.c` — `result_evaluate`: bütçe kontrolü, en iyiyi izleme, sıfır çakışmada doğrulayıcı çağrısı; `result_finalize`: nihai doğrulama.
9. `src/experiment.c` — Seed kuralı `base_seed + i`; özet istatistikler yalnızca **başarılı** koşulların değerlendirme sayısından hesaplanır; dosyalar `.tmp` → `rename`.
10. `tests/test_main.c` — Her test bir gereksinime bağlı; bir testi bozup (örn. OX’te `used[]` satırını silip) fail ettiğini gösterebilmelisiniz.

## Sık sorulabilecek sorular
* Neden `rand()` yerine kendi RNG’miz? → Platformdan bağımsız, aynı seed ⇒ aynı arama.
* Rastgele arama neden `seed ^ sabit` ile tohumlanıyor? → Aksi halde GA’nın ilk 100 bireyi, rastgele aramanın ilk 100 örneğiyle aynı olurdu (pilotta gördük).
* N=4’te A–D neden aynı sonucu veriyor? → Çözüm ilk popülasyonda bulunuyor; seçilim/çaprazlama/mutasyon hiç çalışmıyor.
* “Başarılı koşuların ortalaması” neden tek başına yanıltıcı? → Hayatta kalma yanlılığı: C, sadece şanslı koşularda çözüyor; ortalaması düşük görünüyor ama başarı oranı 9/30.
* Başarısız bir koşu çözümün olmadığını kanıtlar mı? → Hayır; yalnızca belirtilen sınırlar altında bulunamadı.
* Hipotezler desteklendi mi? → H3 (mutasyon) başarı oranı için evet; H2 (seçilim) kısmen/belirsiz; H1’in ilk kısmı (N=8’de rastgele ≥ GA) desteklenmedi.
* Küçük değişiklik görevi örnekleri: turnuva boyutunu 5 yap; OX yerine ikinci bir çaprazlama ekle; mutasyon olasılığını menüden değiştir; log’a ek sütun ekle.

## Yapmanız gerekenler (kalan işler)
1. Kodu okuyun, `make test` ve `./build/nqueens batch experiments/quick_demo.cfg` çalıştırın.
2. `docs/contributions_and_ai_statement.md` içindeki katkı tablosunu **gerçek işbölümünüze** göre düzeltin; git commit’lerini bölümlere göre yapın (her biri kendi adıyla).
3. `docs/report.md` → `docs/report.html` (bkz. `scripts/build_report_html.py`) → tarayıcıdan PDF olarak yazdırın; sayfa sayısını kontrol edin (hedef 10–15).
4. 15–20 dakikalık videoyu kaydedin (komutlar için README'deki örnek komutlara bakın).
