# CS3005 Dönem Projesi — Gereksinimlerin Açıklaması (Proje 3: N-Queens GA)

**Ekip:** Onur Alp Sabuncu (230201045) · Tufan Efe Sezgin (230201010)
**Seçilen proje:** Proje 3 — *N Queens Genetic Algorithm Solver and Experimental Analysis Platform in C*

## 0. Neden Proje 3?
Üç proje arasında en kolay anlatılan ve savunulan budur: tek bir problem (N-Queens), tek bir veri yapısı
(permütasyon dizisi), dosya formatı/arayüz karmaşası yok ve sonucun doğruluğu **bağımsız bir doğrulayıcı** ile
kanıtlanabiliyor. Proje 1 (görüntü işleme) çok sayıda algoritma (Canny, LBP, 5 filtre …) ve PGM ayrıştırma ister;
Proje 2 (öğrenci kayıt sistemi) çok sayıda iş kuralı, kalıcılık ve veri tutarlılığı ister.

## 1. Tüm projeler için ortak gereksinimler (PDF sayfa 1–2)

| # | Gereksinim | Bu projede nasıl karşılandı |
|---|---|---|
| G1 | Ana uygulama **C** ile; konsol arayüzü yeterli | `src/*.c`, konsol menüsü + komut satırı |
| G2 | Ana varlıklar için **struct**, uygun yerde **pointer + dinamik bellek** | `Individual`, `Population`, `GAConfig`, `RunResult`; kromozomlar `malloc` ile |
| G3 | Anlamlı `.c/.h` ayrımı; kullanıcı etkileşimi / çekirdek işlem / dosya işlemleri ayrı | `ui.c` ↔ `ga.c`, `selection.c` … ↔ `logger.c`, `experiment.c` |
| G4 | Girdi doğrulama, çökmeden hata yönetimi | `util.c` (sıkı sayı ayrıştırma), `config_validate`, menüde yeniden sorma |
| G5 | Dosya işlemleri ve bellek ayırma sonuçları kontrol edilir | her `fopen/malloc/fclose` kontrollü; CSV önce `.tmp`’ye yazılıp `rename` edilir |
| G6 | Ayrılan bellek sonlanmadan önce serbest bırakılır | `*_free` fonksiyonları; `leaks` aracı: 0 leak |
| G7 | Derleyici uyarıları açık, çözülmüş | `-Wall -Wextra -Wpedantic -Wshadow`; `make strict` (`-Werror`) uyarısız |
| G8 | Tüm uygulama `main()` içinde olmamalı; işlemler menüden bağımsız test edilebilmeli | `main.c` 7 satır; `tests/test_main.c` çekirdek fonksiyonları doğrudan çağırır |
| G9 | Gerekli algoritmalar C’de; dış araçlar sadece veri hazırlama/grafik için | GA, seçilim, OX, mutasyon, istatistik hep C; Python yalnızca grafik/ek aralık hesabı |
| G10 | AI kullanımı serbest ama **doğrulama + anlama** şart; kısa AI-kullanım beyanı | `docs/contributions_and_ai_statement.md` |
| G11 | İki öğrenci de kodu, testi, dokümanı yapmalı; **katkı tablosu**; sürüm kontrolü | katkı tablosu + `git` deposu |
| G12 | **≥ 15 belgelenmiş test** (normal, sınır, geçersiz girdi); tekrarlı deney ≠ doğruluk testi | **45 test** (`docs/test_results.md`) |
| G13 | Deneyden önce: araştırma sorusu, hipotez, değişkenler, karşılaştırma koşulları, ölçümler; ham sonuç dosyaları saklanır | `docs/experiment_plan.md`, `results/*.csv` |

## 2. Teslim edilecekler (PDF sayfa 2, “Common deliverables”)
1. Tüm C kaynak/başlık dosyaları → `src/`, `tests/`
2. README (derleme, çalıştırma, bağımlılıklar, örnek komut/menü) → `README.md`
3. Örnek girdi ve test verisi → `experiments/*.cfg`, `tests/data/`
4. Test belgesi (girdi, beklenen, gerçek, geçti/kaldı) → `docs/test_results.md`
5. Deney yapılandırmaları + ham sonuçlar → `experiments/`, `results/`
6. Teknik rapor **≈10–15 sayfa** (ek ve kaynak kod hariç) → `docs/report.md` (+ `report.html`)
7. Katkı tablosu + AI-kullanım beyanı → `docs/contributions_and_ai_statement.md`
8. **15–20 dakikalık demo videosu** → *kayıt sizin yapmanız gereken tek parça*; komutlar: README'deki örnek komutlar

## 3. Proje 3’e özgü gereksinimler (PDF sayfa 12–16)

### 3.1 Problem ve kromozom gösterimi
* **N = 4, 8, 16, 32 desteklenmeli**, belgelenmiş aralıktaki diğer N de kabul edilmeli → desteklenen aralık **1..200**.
* **Permütasyon gösterimi:** `board[sütun] = satır`. Her kromozom 0…N−1 değerlerini **tam bir kez** içerir →
  her satır/sütunda tam bir vezir; geriye sadece **çapraz çakışmalar** kalır.
* Başlangıç popülasyonu **karıştırma (shuffle)** ile üretilir; her sütuna bağımsız rastgele satır atamak YASAK
  (çünkü tekrar üretir). → Fisher–Yates.
* Özel durumlar açıklanmalı: **N=1** trivial çözüm `[0]`; **N=2 ve N=3** çözümsüz; **N ≤ 0** geçersiz.
  Çözümsüz/desteklenmeyen durumda **net bir yanıt** verilmeli (arama yapılmaz, “çözüm yok” denir).

### 3.2 Mimari
* Yapılar: **birey, popülasyon, GA yapılandırması, çalıştırma sonucu.**
* Yapılandırma alanları: tahta boyutu, popülasyon büyüklüğü, maksimum jenerasyon, maksimum **fitness değerlendirme**
  sayısı, seçilim yöntemi, çaprazlama olasılığı, mutasyon olasılığı, elit sayısı, rastgele tohum (seed).
* Kromozom belleği dinamik; **kopyalama dikkatli** olmalı: iki birey aynı yazılabilir belleği paylaşmamalı (derin kopya).
* Başlatma, değerlendirme, seçilim, çaprazlama, mutasyon, yer değiştirme, doğrulama, loglama, kullanıcı etkileşimi
  **ayrı modüller** olmalı.

### 3.3 Çakışma hesabı ve bağımsız doğrulama
* i < j sütunları için **çapraz çakışma:** `|board[i] − board[j]| = |i − j|`. Her çift **bir kez** sayılır.
* **Amaç fonksiyonu:** çakışma sayısı; **düşük iyi**, 0 = çakışmasız.
* **Ayrı bir nihai çözüm doğrulayıcısı:** değer aralığı, tekrar yok, sütun başına tam bir vezir, çapraz çakışma yok.
  Doğrulayıcı **kayıtlı fitness değerine güvenmeden kromozomu doğrudan** kontrol eder. **Raporlanan her çözüm** doğrulanır.

### 3.4 Ebeveyn seçimi
* **Turnuva** seçilimi (turnuva boyutu ayarlanabilir) ve **sıralama (rank) tabanlı** seçilim.
* Rank seçilimde olasılıkların sıralamadan nasıl atandığı belgelenmeli.
* Her yöntemin iyileri nasıl kayırıp zayıfa da şans verdiği açıklanmalı.
* **Ham çakışma sayısını rulet ağırlığı yapmak yasak** (daha çok çakışanı kayırır).

### 3.5 Çaprazlama
* **OX veya PMX**; geçerli permütasyonu korumalı. Küçük **çalışılmış örnek** ile belgelenmeli; ayarlanabilir
  olasılık; çaprazlama atlanınca ebeveynler doğru kopyalanmalı; çocuklarda eksik/tekrar olmamalı; çocuğu değiştirmek
  ebeveyni değiştirmemeli. (İkinci operatör opsiyonel.)

### 3.6 Mutasyon
* **Swap** ve **inversion**; ikisi de permütasyonu korur. Kullanıcı operatörü ve olasılığı seçer.
* Olasılık **yavru başınadır** (0.10 → her yavrunun %10 ihtimalle mutasyona uğraması). Konum/segment uçlarının nasıl
  seçildiği belgelenir.

### 3.7 Yer değiştirme ve elitizm
* Jenerasyonel yer değiştirme + ayarlanabilir **elitizm**: en iyi *k* birey korunur; popülasyon boyutunu geri kazanacak
  kadar yavru üretilir; **tek sayılı popülasyon** işlenir; ebeveyn verisi gerekirken ezilmez; yeni/değişen kromozomların
  fitness’ı yeniden hesaplanır; bellek sahipliği doğru olur. Elit sayısı ≥ 0 ve popülasyondan küçük olmalı.

### 3.8 Sonlandırma ve çıktı
* Durma koşulları: doğrulanmış çözüm bulundu / jenerasyon sınırı / fitness değerlendirme bütçesi.
* Çıktı: çözüm bulundu mu, durma nedeni, en iyi kromozom, en iyi çakışma sayısı, tamamlanan jenerasyon,
  değerlendirme sayısı, geçen süre, yapılandırma ve seed.
* Başarısız çalıştırma **“belirtilen sınırlar altında başarısız arama”** diye etiketlenir; **problemin çözümsüz
  olduğunun kanıtı gibi sunulamaz.** Tahta okunaklı gösterilir (büyük tahtada koordinat listesi yeterli).

### 3.9 İlerleme kaydı
* Her jenerasyon için: jenerasyon no, **en iyi / ortalama / en kötü** çakışma, **kümülatif değerlendirme**.
* **CSV dışa aktarma**; rapordaki yakınsama grafikleri bu loglardan. Erken biten koşuların eksik jenerasyonları
  sessizce “0 çakışma” sayılamaz; farklı uzunluktaki koşuların grafikte nasıl özetlendiği açıklanmalı.

### 3.10 Rastgele arama taban çizgisi
* Rastgele permütasyon üret → değerlendir → en iyiyi tut → çözüm/bütçeye kadar tekrarla. **Aynı kromozom tanımı ve
  aynı doğrulayıcı** kullanılır. GA’nın gerçekten fayda sağlayıp sağlamadığını ölçmek içindir.

### 3.11 Toplu (batch) deney modu ve tekrarlanabilirlik
* Birden çok yapılandırmayı otomatik çalıştıran mod. Kullanıcı belirler: **tahta boyutları listesi, tekrar sayısı,
  seed listesi veya üretim kuralı, seçilen GA yapılandırmaları, değerlendirme bütçesi, çıktı dosya adı.**
* **Aynı seed + aynı yapılandırma ⇒ aynı arama davranışı** (süre hariç). Her koşunun seed, ayar, sonuç, ölçümü saklanır.

### 3.12 Zorunlu deneysel araştırma
* **Soru:** Seçilim yöntemi ve mutasyon oranı, N-Queens GA’sının başarısını ve arama çabasını nasıl etkiler?
* En az 4 yapılandırma: **A** Tournament+Swap+temel oran; **B** Rank+Swap+A ile aynı oran; **C** Tournament+Swap+A’dan
  düşük; **D** Tournament+Swap+A’dan yüksek. **Diğer her şey sabit.**
* **N = 4, 8, 16, 32**; her yapılandırma × N için **≥ 10 bağımsız seed**; her N için belgelenmiş bütçe ve **tüm
  yöntemler için aynı bütçe.** Rastgele arama aynı N, tekrar, bütçe ile karşılaştırılır.
* Raporlanacaklar: **başarı oranı; ilk çözüme kadar değerlendirme (başarılı koşular); süre; başarısızlarda son en iyi
  çakışma; değişkenlik ölçüsü (SD veya IQR).** Yalnız başarılı koşulardan hesaplanan ortalama **öyle etiketlenip
  başarı oranıyla birlikte** sunulur.
* Tartışılacaklar: GA rastgele aramayı geçti mi; N arttıkça ne değişti; mutasyon değişimi başarıyı/hızı iyileştirdi mi;
  seçilim karşılaştırması hipotezi destekledi mi; **koşu/ayar sayısının getirdiği sınırlılıklar.**
* “Her koşuyu çözmek zorunda değilsiniz”: doğru uygulama + **dürüst değerlendirme** beklenir.

### 3.13 Zorunlu test örnekleri → hangi testle karşılandı
| Zorunlu test | Test no |
|---|---|
| Bilinen geçerli kromozom `[1,3,0,2]` (N=4) | TC01 |
| Bilinen çapraz çakışmalı kromozom | TC02, TC03 |
| Tekrarlı / aralık dışı satır değeri | TC04, TC05 |
| Başlatma her zaman permütasyon üretir | TC06 |
| Çaprazlama her zaman permütasyon üretir (çok örnek) | TC08, TC09 |
| Mutasyon permütasyonu korur (çok örnek) | TC11, TC12 |
| Mutasyon olasılığı 0 | TC13 (olasılık 1: TC14) |
| Çaprazlama olasılığı 0 | TC10 |
| Tek sayılı popülasyon | TC23 |
| Geçersiz parametre değerleri | TC18, TC22 (+ TC40–45 deney dosyası) |
| Elitizmin doğruluğu | TC24 |
| Sabit seed ile tekrarlanabilirlik | TC25, TC26, TC39 |
| Değerlendirme bütçesinde sonlanma | TC27, TC28, TC29 |
| Doğru başarısızlık raporlama | TC30 |
| Her iddia edilen çözümün son doğrulaması | TC31 (+ `scripts/verify_results.py` ile 470 çözüm) |

## 4. Değerlendirme (PDF sayfa 17)
| Bileşen | Puan | Tür |
|---|---|---|
| Gerekli işlevsellik ve doğruluk | 25 | Grup |
| Program tasarımı ve C uygulaması | 15 | Grup |
| Test, doğrulama, hata yönetimi | 15 | Grup |
| Deney tasarımı ve analiz | 10 | Grup |
| Dokümantasyon ve tekrarlanabilirlik | 5 | Grup |
| **Bireysel anlama ve canlı görev** | **20** | **Bireysel** |
| Belgelenmiş katkı ve ilerleme | 10 | Bireysel |

> **Önemli:** Demo sırasında *her iki öğrenciye de* bir fonksiyonu açıklama, yürütmeyi izleme, hata teşhisi veya küçük
> değişiklik yapma görevi verilebilir. Bu yüzden `docs/03_calisma_rehberi_TR.md` dosyasını ikiniz de çalışın.

## 5. Önerilen takvim (30 gün)
Gün 1–4 gereksinim/tasarım/test planı · 5–11 çalışan çekirdek · 12–18 tam işlevsellik · 19–22 test + deney planı ·
23–25 deneyler · 26–28 analiz/rapor/düzeltme · 29–30 teslim + bireysel demo.
