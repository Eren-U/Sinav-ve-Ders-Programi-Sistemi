# BMT317 — Proje Taslağı, Kesinleşen Kararlar ve Sıralı 2 Kişilik İş Bölümü

> [!NOTE]
> **Proje Çerçevesi:** Bu belge, [BMT317_Algoritmalar_Donem_Projesi.pdf](./BMT317_Algoritmalar_Donem_Projesi.pdf) yönergesi doğrultusunda güncellenmiş proje taslağıdır. Temel veri yapıları (graf, dinamik diziler, sıralama, arama) ve tüm optimizasyon algoritmaları **hazır kütüphane kullanılmadan saf C diliyle** kodlanacaktır.

---

## 1. Kesinleşen Kararlar

| Alan | Kesinleşen Karar |
| :--- | :--- |
| **Programlama Dili** | **C dili** (`gcc` ile derlenen saf C konsol uygulaması, harici graf/sıralama kütüphanesi yok) |
| **Veri Kaynağı** | Dışarıdan **CSV yükleme olmayacak**; yalnızca yönergedeki **100, 1.000, 5.000, 10.000, 50.000** ölçeklerine göre **sentetik veri** üretilecek |
| **Ders Seçimi (Kriter & Şube)** | Kriter bazlı ders seçimi **olacak**, ancak **öğretim üyesi seçilmeyecek — sadece şube seçilecek** (şube/saat kriteri) |
| **Ders Seçimi (AKTS)** | Öğrenci başına dönemlik **AKTS/kredi sınırı** uygulanacak |
| **Sınav Takvimi & Şube İlişkisi** | Sınav takviminde **şube ayrımı olmayacak**; aynı dersin tüm şubeleri **aynı gün ve saatte** tek sınav olarak planlanacak |
| **Kontenjan & Çoklu Derslik** | Bir dersin toplam öğrenci/kontenjan sayısı tek dersliği aşarsa aynı sınav **birden fazla dersliğe bölünerek** aynı saatte yerleştirilecek |
| **Öğretim Üyesi Çakışması** | **Olacak:** Aynı hoca aynı anda **2 farklı dersin** sınavına giremez. *(Ancak aynı dersin kontenjan nedeniyle farklı dersliklere bölünmesi tek sınav sayıldığı için hoca çakışması oluşturmaz.)* |
| **Sınav Saatleri & Öğle Arası** | Sınav pencereleri: **`09:00 – 12:00`** ve **`13:00 – 17:00`**; **`12:00 – 13:00` arası öğle arası** (hiçbir sınav öğle arasına taşamaz) |
| **Sınavlar Arası Ara Süre** | İki sınav arasında **`30 dakika`** ara bırakılacak |
| **Çıktı & Raporlama** | Tüm algoritmalar bittikten sonra performans testleri koşulup Excel/grafikler için **`.csv` benchmark çıktısı** üretilecek |
| **Geliştirme Modeli** | Çakışmayı önlemek için **sıralı devir (Sequential Handoff):** Önce Kişi 1 omurgayı + 1. algoritmayı bitirip GitHub'a pushlar; Kişi 2 `git pull` ile çalışan kodu alıp kalan algoritmaları ve benchmark'ı yazar |

---

## 2. Hâlâ Açık Kalan Küçük Kararlar *(Sonra Netleştirilecek)*

1. **Günde Maksimum 3 Sınav Kuralı (Eren'in Fikri):** Bir öğrencinin aynı günde en fazla 3 sınava girmesi kısıtı kesin eklensin mi?
2. **Üstten / Alttan Ders Alma Kuralı:** AKTS sınırı kesinleşti; alttan kalan ders önceliği ve üstten ders alma şartı da simülasyona eklensin mi?
3. **30 Dakika Ara Kapsamı:** 30 dakikalık ara sadece aynı derslikteki ardışık sınavlar arasında mı, yoksa aynı öğrencinin iki sınavı arasında da mı zorunlu olacak?
4. **Aşama 1 / Aşama 2 Görev Dağılımı:** Aşama 1'i (omurga + ilk çalışan algoritma) kim yapacak, Aşama 2'yi (pull edip kalan algoritmalar + benchmark) kim devralacak?

---

## 3. Sistem Akışı ve Algoritma Mimarisi (C Dili)

```mermaid
flowchart TD
    D["1. Sentetik Veri Üretici (100 - 50.000 kayıt, sabit seed)"] --> S["2. Ders Seçimi (Şube Kriteri + AKTS Sınırı + Binary Search)"]
    S --> G["3. Ders Bazlı Çakışma Grafı (Ortak Öğrenci + Farklı Derslerde Ortak Hoca)"]
    G --> A1["4a. Kişi 1: Greedy Coloring (Welsh-Powell) + Çoklu Derslik / Öğle Arası / 30 dk Ara Atama"]
    G --> A2["4b. Kişi 2: Backtracking Coloring (Kesin Çözüm) + DSATUR / Heap Sort"]
    A1 --> V["5. Ortak Schedule Validator + Binary Search Sorgulama"]
    A2 --> V
    V --> B["6. Benchmark Motoru -> benchmark.csv (Excel / Grafik)"]
```

### Kritik Domain Kuralı: Ders Şubesi vs. Sınav Salonu Ayrımı
- **Ders Seçiminde:** Öğrenci bir dersin **şubesini** (`BMT317-Şube1`, `BMT317-Şube2`) seçer; bu aşamada AKTS ve şube kontenjanı kontrol edilir.
- **Sınav Takviminde:** `BMT317`'nin tüm şubeleri tek düğümde birleşir. Örneğin toplam `150` öğrenci varsa `BMT317` sınavı aynı gün ve saatte `Amfi-1 (100)` + `D-101 (60)` dersliklerine bölünür.
- **Hoca Çakışması:** `Prof. X` hem `BMT317` hem `BMT212` dersini veriyorsa bu iki düğüm arasında graf kenarı vardır (aynı saatte olamazlar). `BMT317`'nin aynı saatte 2 dersliğe bölünmesi ise tek sınav olduğu için geçerlidir.

### Kullanılacak Algoritmalar ve Yaklaşımlar (BMT317 Şartlarına Tam Uyum)

| Algoritma | Yaklaşım | Projedeki Görevi | Sorumlu |
| :--- | :--- | :--- | :--- |
| **Merge Sort** | Böl-Yönet & Sıralama | Dersleri çakışma derecesine/kontenjana göre; takvimi gün/saat/ders koduna göre sıralama | Kişi 1 |
| **Binary Search** | Böl-Yönet & Arama | Ders seçiminde kayıt/çakışma kontrolü ve takvimde öğrenci no / ders kodu ile $O(\log n)$ sorgulama | Kişi 1 |
| **Greedy Graph Coloring (Welsh-Powell)** | Açgözlü (Greedy) | Büyük ölçekli (100–50.000) veri setlerinde hızlı, çakışmasız oturum atama | Kişi 1 |
| **Greedy Multi-Room Bin Packing (FFD)** | Açgözlü (Greedy) | Kontenjana göre 1 veya birden fazla dersliğe bölme + `09-12 / 13-17`, öğle arası ve `30 dk` ara yerleşimi | Kişi 1 |
| **Backtracking Graph Coloring** | Geri İzleme | Küçük ölçekli alt kümelerde (`10–25` ders) kesin minimum oturum (kromatik sayı) çözümü *(Greedy ile kıyaslama)* | Kişi 2 |
| **DSATUR Coloring** *(ve/veya **Heap Sort**)* | Açgözlü (Dinamik Derece) | Welsh-Powell'a alternatif olarak doygunluk derecesi bazlı renklendirme *(ve/veya sıralama kıyaslaması)* | Kişi 2 |

---

## 4. Sıralı Devir (Sequential Handoff) 2 Kişilik İş Bölümü *(Ana Bölüm)*

> [!IMPORTANT]
> **Neden Sıralı Devir?** C dilinde iki kişinin aynı anda farklı branch'lerde `struct`, pointer, `malloc` ve başlık (`.h`) dosyalarını değiştirmesi merge çakışmalarına ve bozuk derlemelere yol açar. Bu modelde **önce Kişi 1 projeyi tek çalışan algoritma zinciriyle uçtan uca bitirip GitHub'a pushlar; ardından Kişi 2 tek `git pull` ile çalışan sistemi alıp kalan algoritmaları ve benchmark modülünü ekler.**

```mermaid
sequenceDiagram
    participant K1 as Kişi 1 (Aşama 1: Omurga + 1. Algoritma)
    participant GH as GitHub (main branch)
    participant K2 as Kişi 2 (Aşama 2: Kalan Algoritmalar + Benchmark)

    Note over K1: Veri yapıları, Sentetik Veri, Ders Seçimi,<br/>Graf, Merge Sort, Binary Search,<br/>Welsh-Powell + Çoklu Derslik Yerleştirici,<br/>Validator ve Konsol Menüsü
    K1->>GH: Çalışan tam projeyi pushla (v1.0)
    GH->>K2: git pull (hatasız derlenen tam altyapı gelir)
    Note over K2: Hazır Graf/Validator/Yerleştirici üzerine:<br/>Backtracking + DSATUR (+ Heap Sort) +<br/>100-50k Benchmark ve CSV çıktısı
    K2->>GH: Tamamlanmış projeyi pushla (v2.0)
    GH->>K1: git pull (son testler, Excel/grafik ve rapor)
```

---

### Aşama 1 — Kişi 1'in Görevleri *(Omurga + 1. Tam Çözüm)*

Kişi 1'in hedefi, **Kişi 2'nin hiç veri yapısı/graf/menü yazmadan doğrudan algoritma ekleyebileceği** eksiksiz bir C tabanı çıkarmaktır:

1. **Veri Modelleri & Ayarlar (`models.h`, `config.h`):**
   - `Course` (ders kodu, adı, AKTS, sınav süresi, hoca ID, şube listesi, toplam öğrenci sayısı)
   - `Section` (şube ID, kontenjan, ders günü/saati kriter bilgisi)
   - `Student` (öğrenci ID, seçili şubeler, toplam AKTS)
   - `Room` (derslik ID, adı, kapasite)
   - `ExamAssignment` (ders ID, gün, başlangıç/bitiş dakikası, atanan **çoklu derslik listesi**)
   - `Config` (`09:00–12:00`, `13:00–17:00`, `12:00–13:00` öğle arası, `30 dk` ara, seed, ölçek)
2. **Sentetik Veri Üretici (`data_gen.c / .h`):**
   - `100`, `1.000`, `5.000`, `10.000` ve `50.000` kayıt (*enrollment*) üretebilen, sabit `seed` destekli üretici.
   - Gerçekçi ders/şube/hoca/derslik kapasiteleri ve `45 / 60 / 90 / 120 dk` sınav süreleri üretir.
3. **Ders Seçimi Modülü (`enrollment.c / .h`):**
   - Öğrenci şube kriterine göre ders seçer (hoca seçimi yok).
   - AKTS limiti ve ders saati çakışma kontrolü (**Binary Search** ile).
4. **Çakışma Grafı Oluşturucu (`graph.c / .h`):**
   - Kendi yazdığınız `Adjacency List` yapısı (düğüm = **Ders**, şubeler tek derste birleşir).
   - Kenar şartı: İki farklı dersi aynı anda alan en az 1 öğrenci varsa **VEYA** iki farklı dersi aynı öğretim üyesi veriyorsa kenar eklenir.
5. **Sıralama & Arama (`sort_search.c / .h`):**
   - **Merge Sort:** Düğümleri derece/öğrenci sayısına göre ve çıktı takvimini gün/saat/ders koduna göre sıralar.
   - **Binary Search:** Sıralı takvim üzerinde ders kodu veya öğrenci numarası ile sınav arama.
6. **1. Çizelgeleme Algoritması + Yerleştirici (`scheduler_greedy.c / .h`):**
   - **Welsh-Powell Greedy Graph Coloring:** Çakışmasız oturum ataması.
   - **Çoklu Derslik & Zaman Yerleştiricisi (First-Fit Decreasing):** Sınav süresi, `09:00–12:00` & `13:00–17:00`, `12:00–13:00` öğle arası ve `30 dk` ara kuralına göre gün/saat/derslik(ler) ataması.
7. **Doğrulayıcı & Konsol Menüsü (`validator.c`, `main.c`):**
   - `ScheduleValidator`: Öğrenci çakışması, farklı derslerde hoca çakışması, derslik kapasitesi toplamı, öğle arası ve `30 dk` ara ihlallerini kontrol eder.
   - Kişi 2'nin yeni algoritmalarını kolayca takabileceği temiz bir **`Solver` çağrı arayüzü** bırakır.
8. **Devir Teslimi (`git push`):**
   - Derlenen, bellek sızıntısı/çökme olmayan, 100–50.000 arası Greedy ile çalışan projeyi `main`'e pushlar ve Kişi 2'ye devreder.

---

### Aşama 2 — Kişi 2'nin Görevleri *(`git pull` Sonrası Kalan Algoritmalar + Benchmark)*

Kişi 2, `git pull` yaptıktan sonra Kişi 1'in çalıştırdığı veriyi, grafı ve yerleştirici/doğrulayıcıyı **bozmadan** üzerine şu modülleri ekler:

1. **Backtracking Graph Coloring (`solver_backtrack.c / .h`):**
   - Küçük ölçekli veri setlerinde (`10, 15, 20, 25` derslik alt kümelerde) kesin minimum oturum sayısını (kromatik sayı) bulan geri izlemeli algoritma.
   - Üstel maliyete karşı düğüm/süre güvenlik sınırı içerir.
   - Bulduğu oturumları Kişi 1'in hazır zaman/çoklu-derslik yerleştiricisi ve `ScheduleValidator`'ı ile doğrular.
2. **Alternatif Greedy & Sıralama Algoritması (`solver_dsatur.c` ve/veya `heap_sort.c`):**
   - **DSATUR Graph Coloring:** Sabit dereceli Welsh-Powell'dan farklı olarak, o anda komşularında en çok farklı renk bulunan düğümü dinamik seçen açgözlü algoritma (böylece 2 farklı Greedy stratejisi de kıyaslanır).
   - *(Opsiyonel ek güçlendirme)* **Heap Sort:** Sıralama veya derslik/oturum önceliklendirmesinde Merge Sort ile süre/karşılaştırma yapmak için.
3. **Performans & Bellek Ölçüm Motoru (`benchmark.c / .h`):**
   - Tüm ölçeklerde (`100`, `1.000`, `5.000`, `10.000`, `50.000`) Welsh-Powell, DSATUR ve küçük ölçekte Backtracking'i aynı `seed` ile çalıştırır.
   - Ölçülen metrikler: Çalışma süresi (`ms`), bellek kullanımı (`malloc` takip sayacı / bayt), toplam oturum ve gün sayısı, derslik doluluk oranı (`%`), optimal çözüme (Backtracking) göre sapma oranı (`%`).
   - Sonuçları Excel'de doğrudan grafik çizilebilecek **`benchmark_results.csv`** dosyasına yazar.
4. **Menü Entegrasyonu (`main.c`):**
   - Konsol menüsüne "Backtracking ile Çöz", "DSATUR ile Çöz" ve "Performans Testi Çalıştır & CSV Üret" seçeneklerini bağlar.
5. **Teslim (`git push`):**
   - Çalışan tüm algoritmaları ve test çıktısını `main`'e pushlar.

---

### Aşama 3 — Ortak Son Testler, Excel/CSV ve Sunum Paylaşımı

- **Son Testler:** İkiniz de son halini `git pull` edip tüm menü akışlarını ve `ScheduleValidator` sonuçlarını doğrularsınız.
- **Excel / Rapor:** `benchmark_results.csv` dosyasından süre, bellek ve oturum sayısı grafikleri oluşturulur.
- **Sunumda Kod Açıklama Paylaşımı (10 Puan):**
  - **Kişi 1:** Sentetik veri üretimi, şube/AKTS ders seçimi, graf kurulumu (hoca & öğrenci kenarları), Merge Sort, Binary Search, Welsh-Powell ve çoklu derslik/öğle arası/30 dk ara yerleştiricisini anlatır.
  - **Kişi 2:** Backtracking (üstel karmaşıklık), DSATUR (polinom karmaşıklık), optimalden sapma analizi ve 100–50.000 benchmark sonuçlarını anlatır.

---

## 5. GitHub Senkronizasyon Kuralları (Sıralı Akışta)

1. **Tek yönlü net devir:** Kişi 1 Aşama 1'i tamamlayıp `main`'e pushlayana kadar Kişi 2 ana kod dosyalarına dokunmaz (çakışma riski sıfırlanır).
2. **Eren'in 2 PC arası geçişi:** Aşama 1'i 2 farklı bilgisayardan geliştiriyorsan PC değiştirirken yaptıklarını commit + push yap, diğer PC'ye oturunca `git pull` ile devam et.
3. **Derleme standardı:** İki bilgisayarda da aynı komutla derlenip uyarı vermemesi için standart komut kullanın:
   ```bash
   gcc -Wall -Wextra -O2 src/*.c -o sinav_takvimi
   ```
4. **`.gitignore`:** `.exe`, `.o`, `.vscode/`, `tempCodeRunnerFile.*` dosyaları repoya atılmaz; yalnızca kaynak kodlar (`.c`/`.h`), dokümantasyon ve örnek benchmark `.csv` çıktısı tutulur.
