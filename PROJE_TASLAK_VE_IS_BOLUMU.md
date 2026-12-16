# BMT317 — Proje Taslağı, Kesinleşen Kararlar ve Sıralı 2 Kişilik İş Bölümü

> [!NOTE]
> **Proje Çerçevesi:** Bu belge, [BMT317_Algoritmalar_Donem_Projesi.pdf](./BMT317_Algoritmalar_Donem_Projesi.pdf) yönergesi doğrultusunda tüm kararları netleştirilmiş proje planıdır. Temel veri yapıları (graf, dinamik diziler, sıralama, arama) ve tüm optimizasyon algoritmaları **hazır kütüphane kullanılmadan saf C diliyle** kodlanacaktır.

---

## 1. Kesinleşen Tüm Kararlar

| Alan | Kesinleşen Karar |
| :--- | :--- |
| **Programlama Dili** | **C dili** (`gcc` ile derlenen saf C konsol uygulaması, harici graf/sıralama kütüphanesi yok) |
| **Veri Kaynağı** | Dışarıdan **CSV yükleme olmayacak**; yalnızca yönergedeki **100, 1.000, 5.000, 10.000, 50.000** ölçeklerine göre **sentetik veri** üretilecek |
| **Ders Seçimi (Kriter & Şube)** | Kriter bazlı ders seçimi **olacak**, ancak **öğretim üyesi seçilmeyecek — sadece şube seçilecek** (şube/saat kriteri) |
| **Ders Seçimi (AKTS & Üstten/Alttan)** | Öğrenci başına dönemlik **AKTS/kredi sınırı** uygulanacak. Otomatik üstten/alttan ders kuralı **eklenmeyecek**; istenirse ders seçiminde **manuel/ekstra kriter** olarak kullanılabilecek |
| **Sınav Takvimi & Şube İlişkisi** | Sınav takviminde **şube ayrımı olmayacak**; aynı dersin tüm şubeleri **aynı gün ve saatte** tek sınav olarak planlanacak |
| **Kontenjan & Çoklu Derslik** | Bir dersin toplam öğrenci/kontenjan sayısı tek dersliği aşarsa aynı sınav **birden fazla dersliğe bölünerek** aynı saatte yerleştirilecek |
| **Öğretim Üyesi Çakışması** | **Tercihli (Soft Kural — Hard Değil):** Aynı hocanın 2 farklı dersinin aynı saate gelmesi *istenmeyen durumdur*; slot seçiminde kaçınılmaya çalışılır ancak zorunlu (hard) engel değildir, gerekirse aynı saatte olabilir. *(Aynı dersin farklı dersliklere bölünmesi zaten tek sınavdır.)* |
| **Sınav Saatleri & Öğle Arası** | Sınav pencereleri: **`09:00 – 12:00`** ve **`13:00 – 17:00`**; **`12:00 – 13:00` arası öğle arası** (hiçbir sınav öğle arasına taşamaz) |
| **Sınavlar Arası 30 Dk Ara** | **Zorunlu (Hard):** Aynı derslikteki ardışık iki sınav arasında kesin **30 dakika** ara olacak. **Tercihli (Soft):** Öğrencilerin girdiği ardışık sınavlar arasında da elden geldiğince **30 dakika** boşluk bırakılmaya çalışılacak |
| **Günlük Max 3 Sınav Kuralı** | **Sınıf Düzeyi Bazlı:** Kişisel öğrenci taraması yerine, aynı sınıf seviyesinden (ör. *3. sınıf* dersleri) **aynı güne en fazla 3 sınav** konulacak (`exams_per_day[gün][sınıf] <= 3`) |
| **Çıktı & Raporlama** | Tüm algoritmalar bittikten sonra performans testleri koşulup Excel/grafikler için **`.csv` benchmark çıktısı** üretilecek |
| **Geliştirme Modeli & Sahiplik** | **Sıralı devir (Sequential Handoff):** **Aşama 1'i Eren** (omurga + ilk tam algoritma zinciri) bitirip GitHub'a pushlar; **Aşama 2'yi ekip arkadaşı** `git pull` ile alıp kalan algoritmaları ve benchmark'ı yazar |

---

## 2. Sistem Akışı ve Algoritma Mimarisi (C Dili)

```mermaid
flowchart TD
    D["1. Sentetik Veri Üretici (100 - 50.000 kayıt, sabit seed)"] --> S["2. Ders Seçimi (Şube Kriteri + AKTS Sınırı + Binary Search)"]
    S --> G["3. Ders Bazlı Çakışma Grafı (Hard Kenar: Ortak Öğrenci | Soft Tercih: Aynı Hoca)"]
    G --> A1["4a. Eren (Aşama 1): Açgözlü Graph Coloring + Interval Partitioning + Greedy Bin Packing"]
    G --> A2["4b. Arkadaş (Aşama 2): Backtracking + Branch and Bound + Heap Sort"]
    A1 --> V["5. Ortak Schedule Validator + Binary Search Sorgulama"]
    A2 --> V
    V --> B["6. Benchmark Motoru -> benchmark_results.csv (Excel / Grafik)"]
```

### Kritik Domain Kuralları Özeti
- **Ders Şubesi vs. Sınav Salonu:** Ders seçiminde öğrenci **şube** seçer (`BMT317-Şube1`, `Şube2`). Sınav takviminde tüm şubeler tek `BMT317` sınavında birleşir ve toplam öğrenci sayısına göre birden fazla dersliğe bölünebilir.
- **Hoca Çakışması (Soft Kural):** Aynı hocanın verdiği iki *farklı* ders grafın hard kenarı değildir (aynı saate konması sistem tarafından yasaklanmaz). Ancak istenen durum olmadığı için oturum/slot seçiminde aynı hocanın farklı derslerini farklı saatlere koymaya öncelik verilir; kaçınılamazsa yerleştirilir ve raporda soft ihlal sayısı olarak gösterilir. *(Aynı dersin farklı dersliklere bölünmesi tek sınav olduğu için soft ihlal de sayılmaz.)*
- **Sınıf Düzeyi Max 3 Sınav Kuralı:** Her `Course` nesnesi `grade_level` (`1..4`) taşır. Gün içi yerleştirme yapılırken `exams_per_day[day][grade_level] < 3` şartı $O(1)$ sürede kontrol edilir; böylece 50.000 kayıtta ekstra maliyet oluşturmadan aynı sınıf öğrencilerinin günde 3'ten fazla sınava girmesi engellenir.
- **30 Dakika Ara (Hard + Soft):**
  - *Hard:* Bir derslikte sınav `end_min`'de bittiyse o dersliğe yeni sınav en erken `end_min + 30`'da başlayabilir.
  - *Soft:* Bir ders için uygun saat/gün seçilirken, o dersi alan öğrencilerin aynı gün içindeki önceki/sonraki sınavlarıyla arada `>= 30 dk` boşluk bırakan slotlar önceliklendirilir; bulunamazsa çakışmasız en yakın slota yerleştirilip soft-uyum oranı raporlanır.

### Kullanılacak Algoritmalar ve Yaklaşımlar *(Yalnızca Föy Bölüm 2 Listesinden)*

| Algoritma *(Bölüm 2 Adı)* | Föy Kategorisi | Projedeki Görevi | Sorumlu |
| :--- | :--- | :--- | :--- |
| **Merge Sort** | B. Sıralama / C. Böl ve Yönet | Dersleri çakışma derecesine/kontenjana göre; takvimi gün/saat/ders koduna göre sıralama | **Eren (Aşama 1)** |
| **Binary Search** | A. Arama / C. Böl ve Yönet | Ders seçiminde kayıt/çakışma kontrolü ve takvimde öğrenci no / ders kodu ile $O(\log n)$ sorgulama | **Eren (Aşama 1)** |
| **Hashing** | G. Geri İzleme ve Diğer Yaklaşımlar | C'de öğrenci, ders, şube ve hoca ID eşleştirmeleri ile çakışma grafı kurulumunu $O(1)$ ortalama sürede yapma | **Eren (Aşama 1)** |
| **Graph Coloring** *(Açgözlü)* | G. Diğer Yaklaşımlar + D. Açgözlü | Büyük ölçekli (`100–50.000`) veri setlerinde ortak öğrenci çakışması olmadan hızlı oturum atama | **Eren (Aşama 1)** |
| **Interval Partitioning** | D. Açgözlü Algoritmalar | Sınav sürelerini `09:00–12:00` ve `13:00–17:00` pencerelerine, `12:00–13:00` öğle arasına, `30 dk` ara ve sınıf max-3 kuralına göre zaman aralıklarına yerleştirme | **Eren (Aşama 1)** |
| **Greedy Bin Packing Heuristics** | D. Açgözlü Algoritmalar | Aynı saatteki sınavın toplam öğrenci kontenjanını uygun derslik kapasitelerine (1 veya çoklu dersliğe) yerleştirme | **Eren (Aşama 1)** |
| **Backtracking** *(Graph Coloring)* | G. Geri İzleme ve Diğer Yaklaşımlar | Küçük ölçekli alt kümelerde (`10–25` ders) kesin minimum oturum (kromatik sayı) çözümü *(Açgözlü Graph Coloring ile kıyaslama)* | **Ekip Arkadaşı (Aşama 2)** |
| **Branch and Bound** *(Graph Coloring)* | G. Geri İzleme ve Diğer Yaklaşımlar | Alt sınır (*lower bound*) budamasıyla kesin çözümde `Backtracking`'e göre arama uzayını daraltıp süre kıyaslaması yapma | **Ekip Arkadaşı (Aşama 2)** |
| **Heap Sort** | B. Sıralama | Sıralama / önceliklendirme aşamasında `Merge Sort` ile deneysel süre ve bellek kıyaslaması yapma | **Ekip Arkadaşı (Aşama 2)** |

---

## 3. Sıralı Devir (Sequential Handoff) 2 Kişilik İş Bölümü

> [!IMPORTANT]
> **Neden Sıralı Devir?** C dilinde iki kişinin aynı anda farklı branch'lerde `struct`, pointer, `malloc` ve başlık (`.h`) dosyalarını değiştirmesi merge çakışmalarına ve bozuk derlemelere yol açar. Bu modelde **önce Eren (Aşama 1) projeyi tek çalışan algoritma zinciriyle uçtan uca bitirip GitHub'a pushlar; ardından ekip arkadaşı (Aşama 2) tek `git pull` ile çalışan sistemi alıp kalan algoritmaları ve benchmark modülünü ekler.**

```mermaid
sequenceDiagram
    participant E as Eren (Aşama 1: Omurga + 1. Algoritma)
    participant GH as GitHub (main branch)
    participant A as Ekip Arkadaşı (Aşama 2: Kalan Algoritmalar + Benchmark)

    Note over E: Veri yapıları, Sentetik Veri, Hashing,<br/>Ders Seçimi, Graf, Merge Sort, Binary Search,<br/>Açgözlü Graph Coloring + Interval Partitioning +<br/>Greedy Bin Packing, Validator ve Menü
    E->>GH: Çalışan tam projeyi pushla (v1.0)
    GH->>A: git pull (hatasız derlenen tam altyapı gelir)
    Note over A: Hazır Graf/Validator/Yerleştirici üzerine:<br/>Backtracking + Branch and Bound + Heap Sort +<br/>100-50k Benchmark ve CSV çıktısı
    A->>GH: Tamamlanmış projeyi pushla (v2.0)
    GH->>E: git pull (son testler, Excel/grafik ve rapor)
```

---

### Aşama 1 — Eren'in Görevleri *(Omurga + 1. Tam Çözüm)*

Eren'in hedefi, **ekip arkadaşının hiç veri yapısı/graf/menü yazmadan doğrudan algoritma ekleyebileceği** eksiksiz bir C tabanı çıkarmaktır:

1. **Veri Modelleri & Ayarlar (`models.h`, `config.h`):**
   - `Course` (ders kodu, adı, AKTS, `grade_level` [1–4], sınav süresi, hoca ID, şube listesi, toplam öğrenci sayısı)
   - `Section` (şube ID, kontenjan, ders günü/saati kriter bilgisi)
   - `Student` (öğrenci ID, seçili şubeler, toplam AKTS)
   - `Room` (derslik ID, adı, kapasite)
   - `ExamAssignment` (ders ID, gün, başlangıç/bitiş dakikası, atanan **çoklu derslik listesi**)
   - `Config` (`09:00–12:00`, `13:00–17:00`, `12:00–13:00` öğle arası, `30 dk` derslik ara süresi, sınıf başı max `3` sınav/gün, seed, ölçek)
2. **Sentetik Veri Üretici (`data_gen.c / .h`):**
   - `100`, `1.000`, `5.000`, `10.000` ve `50.000` kayıt (*enrollment*) üretebilen, sabit `seed` destekli üretici.
   - Gerçekçi ders/`grade_level`/şube/hoca/derslik kapasiteleri ve `45 / 60 / 90 / 120 dk` sınav süreleri üretir.
3. **Ders Seçimi Modülü (`enrollment.c / .h`):**
   - Öğrenci şube kriterine göre ders seçer (hoca seçimi yok; manuel ekstra kriter desteği opsiyonel olarak sunulabilir).
   - AKTS limiti ve ders saati çakışma kontrolü (**Binary Search** ile).
4. **Çakışma Grafı Oluşturucu (`graph.c / .h`):**
   - Kendi yazdığınız `Adjacency List` yapısı (düğüm = **Ders**, şubeler tek derste birleşir).
   - **Hard Kenar şartı:** İki farklı dersi aynı anda alan en az 1 öğrenci varsa kesin çakışma kenarı eklenir. *(Aynı öğretim üyesinin verdiği farklı dersler ise hard kenar yerine soft-çakışma bilgisi olarak tutulur.)*
5. **Sıralama, Arama & Hashing (`sort_search.c / .h`, `hash.c / .h`):**
   - **Hashing:** Öğrenci, ders, şube ve hoca ID eşleştirmelerini hızlı yapmak için kendi yazdığınız hash tablosu.
   - **Merge Sort:** Düğümleri derece/öğrenci sayısına göre ve çıktı takvimini gün/saat/ders koduna göre sıralar.
   - **Binary Search:** Sıralı takvim üzerinde ders kodu veya öğrenci numarası ile sınav arama.
6. **1. Çizelgeleme Algoritması + Yerleştirici (`scheduler_greedy.c / .h`):**
   - **Açgözlü Graph Coloring:** Çakışmasız oturum ataması.
   - **Interval Partitioning + Greedy Bin Packing Heuristics:** Sınav süresi, `09:00–12:00` & `13:00–17:00`, `12:00–13:00` öğle arası, derslik için zorunlu `30 dk` ara, öğrenci için tercihli `30 dk` ara ve sınıf düzeyinde günlük `<= 3` sınav kuralına göre gün/saat ve çoklu derslik ataması.
7. **Doğrulayıcı & Konsol Menüsü (`validator.c`, `main.c`):**
   - `ScheduleValidator`: Hard kuralları (öğrenci çakışması, derslik kapasitesi toplamı, öğle arası, derslikte `30 dk` ara ve sınıf düzeyi günlük `<= 3` sınav) denetler; ayrıca soft kuralların (öğrenci `30 dk` boşluk ve aynı hoca farklı ders çakışması) uyum oranını raporlar.
   - Ekip arkadaşının yeni algoritmalarını kolayca takabileceği temiz bir **`Solver` çağrı arayüzü** bırakır.
8. **Devir Teslimi (`git push`):**
   - Derlenen, bellek sızıntısı/çökme olmayan, 100–50.000 arası Greedy ile çalışan projeyi `main`'e pushlar ve arkadaşına devreder.

---

### Aşama 2 — Ekip Arkadaşının Görevleri *(`git pull` Sonrası Kalan Algoritmalar + Benchmark)*

Ekip arkadaşı, `git pull` yaptıktan sonra Eren'in çalıştırdığı veriyi, grafı ve yerleştirici/doğrulayıcıyı **bozmadan** üzerine şu modülleri ekler:

1. **Backtracking — Graph Coloring (`solver_backtrack.c / .h`):**
   - Küçük ölçekli veri setlerinde (`10, 15, 20, 25` derslik alt kümelerde) kesin minimum oturum sayısını (kromatik sayı) bulan geri izlemeli algoritma.
   - Üstel maliyete karşı düğüm/süre güvenlik sınırı içerir.
   - Bulduğu oturumları hazır `Interval Partitioning` / `Greedy Bin Packing` yerleştiricisi ve `ScheduleValidator` ile doğrular.
2. **Branch and Bound — Graph Coloring & Heap Sort (`solver_bnb.c`, `heap_sort.c`):**
   - **Branch and Bound:** Mevcut en iyi renk sayısını üst sınır (*upper bound*), alt graf/dereceyi alt sınır (*lower bound*) alarak gereksiz dalları budar ve kesin çözümde `Backtracking` ile süre kıyaslaması yapar.
   - **Heap Sort:** Düğüm/ders sıralama aşamasında `Merge Sort` ile çalışma süresi ve bellek açısından karşılaştırılır.
3. **Performans & Bellek Ölçüm Motoru (`benchmark.c / .h`):**
   - Tüm ölçeklerde (`100`, `1.000`, `5.000`, `10.000`, `50.000`) açgözlü `Graph Coloring`, `Merge Sort` vs `Heap Sort`, küçük ölçekte ise `Backtracking` ve `Branch and Bound` çözümlerini aynı `seed` ile çalıştırır.
   - Ölçülen metrikler: Çalışma süresi (`ms`), bellek kullanımı (`malloc` takip sayacı / bayt), toplam oturum ve gün sayısı, derslik doluluk oranı (`%`), öğrenci 30 dk ara soft-uyum oranı (`%`), optimal çözüme (`Backtracking`/`Branch and Bound`) göre sapma oranı (`%`).
   - Sonuçları Excel'de doğrudan grafik çizilebilecek **`benchmark_results.csv`** dosyasına yazar.
4. **Menü Entegrasyonu (`main.c`):**
   - Konsol menüsüne "Backtracking ile Çöz", "Branch and Bound ile Çöz" ve "Performans Testi Çalıştır & CSV Üret" seçeneklerini bağlar.
5. **Teslim (`git push`):**
   - Çalışan tüm algoritmaları ve test çıktısını `main`'e pushlar.

---

### Aşama 3 — Ortak Son Testler, Excel/CSV ve Sunum Paylaşımı

- **Son Testler:** İkiniz de son halini `git pull` edip tüm menü akışlarını ve `ScheduleValidator` sonuçlarını doğrularsınız.
- **Excel / Rapor:** `benchmark_results.csv` dosyasından süre, bellek ve oturum sayısı grafikleri oluşturulur.
- **Sunumda Kod Açıklama Paylaşımı (10 Puan):**
  - **Eren:** Sentetik veri üretimi, `Hashing`, şube/AKTS ders seçimi, graf kurulumu, `Merge Sort`, `Binary Search`, açgözlü `Graph Coloring`, `Interval Partitioning` ve `Greedy Bin Packing Heuristics` kısımlarını anlatır.
  - **Ekip Arkadaşı:** `Backtracking`, `Branch and Bound` (budama ve hızlanma farkı), `Heap Sort` karşılaştırması, optimalden sapma analizi ve 100–50.000 benchmark sonuçlarını anlatır.

---

## 4. GitHub Senkronizasyon Kuralları (Sıralı Akışta)

1. **Tek yönlü net devir:** Eren Aşama 1'i tamamlayıp `main`'e pushlayana kadar ekip arkadaşı ana kod dosyalarına dokunmaz (çakışma riski sıfırlanır).
2. **Eren'in 2 PC arası geçişi:** Aşama 1'i 2 farklı bilgisayardan geliştiriyorsan PC değiştirirken yaptıklarını commit + push yap, diğer PC'ye oturunca `git pull` ile devam et.
3. **Derleme standardı:** İki bilgisayarda da aynı komutla derlenip uyarı vermemesi için standart komut kullanın:
   ```bash
   gcc -Wall -Wextra -O2 src/*.c -o sinav_takvimi
   ```
4. **`.gitignore`:** `.exe`, `.o`, `.vscode/`, `tempCodeRunnerFile.*` dosyaları repoya atılmaz; yalnızca kaynak kodlar (`.c`/`.h`), dokümantasyon ve örnek benchmark `.csv` çıktısı tutulur.
