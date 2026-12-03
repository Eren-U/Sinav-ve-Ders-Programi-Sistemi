# BMT317 — Taslak Proje Planı, Karar Masası ve 2 Kişilik İş Bölümü

> [!NOTE]
> **Sabit Çerçeve:** Bu belge, [BMT317_Algoritmalar_Donem_Projesi.pdf](./BMT317_Algoritmalar_Donem_Projesi.pdf) yönergesi doğrultusunda **konsol (CLI) uygulaması** olarak planlanmıştır. Yönerge gereği proje adı ve başvuru süreci sabit kabul edilmiş; temel veri yapıları, graf, sıralama, arama, boyama ve paketleme algoritmalarının tamamı hazır kütüphane kullanılmadan ekip tarafından kodlanacaktır. Sentetik veri üretimi yönergedeki **100, 1.000, 5.000, 10.000 ve 50.000** kayıt ölçeklerine göre yapılacaktır.

---

## 1. Bu Hafta Arkadaşınla Masaya Koyulacak Kararlar

Bu bölümdeki maddeler, kodlamaya başlamadan önce ikinizin oturup **"evet / hayır / şu seçenek"** diyerek netleştirmesi gereken kararlardır.

### 1.1 Programlama Dili Seçimi

*(Bu bilgisayarda hem `gcc`/`g++` (`C:\w64devkit\bin`) hem de Java JDK 21 ortamı mevcuttur.)*

| Kriter | Java | C++ | C |
| :--- | :--- | :--- | :--- |
| **2 Kişilik İş Bölümü & Merge** | En temiz (paket ve sınıf sınırı net, merge çakışması düşük) | İyi (`.hpp`/`.cpp` ayrımı ile modüler) | Zor (header, pointer ve global durum çakışma riski) |
| **Veri Okuma & Graf Kurma** | Rahat (temel `List`, `Map`, `BufferedReader` desteği) | Rahat (`std::vector`, `std::unordered_map`, hızlı I/O) | Zahmetli (Hash Table, dinamik dizi ve parser sıfırdan yazılır) |
| **Algoritma Kodlama Şartı** | Graf, Sort, Search, Coloring, Bin Packing tamamen elle yazılır | Graf, Sort, Search, Coloring, Bin Packing tamamen elle yazılır | Her şey tamamen elle yazılır |
| **50.000 Kayıt Performansı** | Çok hızlı (JVM, milisaniyeler) | En hızlılardan (native derleme) | En hızlı (native derleme) |
| **Bellek & Hata Riski** | Güvenli (segfault yok, GC nedeniyle RAM ölçümü yaklaşık) | Orta (dikkatli referans/vektör kullanımıyla güvenli) | Yüksek (`malloc`/`free` ve segfault debug yükü fazla) |
| **Karar Durumu** | `[ ] Seçildi` | `[ ] Seçildi` | `[ ] Seçildi` |

---

### 1.2 Ders Seçimi Modülü Kararları

#### Karar A — Kriter Bazlı Ders Seçimi Özelliği Eklensin mi?
- **Ne demek?** Öğrenci ders seçerken sadece "ders kodunu ekle" yerine; **belirli bir dersi belirli bir öğretim üyesinden almak**, şube/saat aralığı veya öncelik kriteri belirlemek gibi kurallara göre seçim/filtreleme yapabilmesi.
- **Karar sorusu:** Ders seçimi simülasyonuna *"öğretim üyesi / şube tercihi ve kriter filtreleme"* özelliği eklensin mi?
  - **Evet dersek etkisi:** Bir dersin birden fazla şubesi (`BMT317-Şube1 / Prof. X`, `BMT317-Şube2 / Prof. Y`) tanımlanır; öğrenci tercih kriterine göre şube seçer. Bu durum ders seçimi kısmını çok gerçekçi ve özgün yapar ama veri modelini bir katman büyütür.
  - **Hayır dersek etkisi:** Dersler tek şube olarak kalır, ders seçimi daha sade olur ve doğrudan sınav takvimi algoritmalarına odaklanılır.
- **Karar:** `[ ] Evet (Kriter + Şube/Hoca seçimi olsun)` / `[ ] Hayır (Sade kalsın)`

#### Karar B — Üstten / Alttan Ders Alma ve Kredi (AKTS) Sınırı
- **Karar soruları:**
  1. Öğrenci başına **dönemlik maksimum kredi / AKTS limiti** kaç olsun? *(Örn: normal öğrenci 30 AKTS, üstten alan öğrenci 40–45 AKTS)*
  2. **Alttan kalan ders zorunluluğu** ve **üstten ders alma şartı** (ör. alttan dersi varsa önce onu seçmesi veya AGNO ≥ belirli eşik olmadan üst dönem dersini alamaması) eklensin mi?
  3. **Sınav takvimine etkisi:** Alttan veya üstten ders alan öğrenciler **farklı sınıf/dönem derslerini aynı anda aldığı için** çakışma grafında bölüm/sınıf grupları arası beklenmedik köprü kenarlar oluşur — bu da tam olarak gerçekçi çakışma senaryosunu doğurur.
- **Karar:**
  - AKTS limiti: `[ ] 30 (standart) / 40 (üstten)` / `[ ] Farklı değer: ____`
  - Alttan/üstten kuralı: `[ ] Simülasyonda zorunlu kural olsun` / `[ ] Sadece rastgele çoklu dönem dersi alsın`

---

### 1.3 Sınav Süresi, Öğle Arası ve Günlük Limit Kısıtları

#### Karar C — Öğle Arası (Lunch Break) Çakışma Kontrolü
- **Kural:** Sınav süreleri (`45 / 60 / 90 / 120 dk` gibi) yerleştirilirken sabit bir öğle arası penceresi (ör. `12:00 – 13:00` veya `12:30 – 13:30`) korunacak. Bir sınavın başlangıç + süre (+ ara) toplamı öğle arasına taşıyorsa o oturum öğleden sonraya kaydırılacak.
- **Karar sorusu:** Öğle arası saat aralığı ve gün içi sınav çalışma saatleri ne olsun?
  - Örnek seçenek: `09:00 – 17:30` çalışma saati, `12:00 – 13:00` öğle arası.
- **Karar:** Gün başlangıcı `____`, Öğle arası `____ - ____`, Gün bitişi `____`

#### Karar D — Sınavlar Arası Zorunlu Ara Süre (15 dk vs 30 dk)
- **Kural:** Aynı derslikte veya aynı öğrencinin girdiği art arda sınavlar arasında hazırlık/geçiş süresi bırakılacak.
- **Karar sorusu:** Sınavlar arası tampon süre **15 dakika** mı, **30 dakika** mı olsun? *(Ayrıca: Bu ara süre sadece aynı derslikteki geçiş için mi, yoksa aynı öğrencinin iki sınavı arasındaki minimum dinlenme süresi için de mi geçerli olacak?)*
- **Karar:** `[ ] 15 dakika` / `[ ] 30 dakika` | Kapsam: `[ ] Sadece derslik geçişi` / `[ ] Hem derslik hem öğrenci arası`

#### Karar E — ⭐ Ayrı Karar Başlığı (Eren'in Fikri): Bir Öğrencinin Günde En Fazla 3 Sınava Girmesi
- **Kural:** Bir öğrenci aynı sınav gününde farklı saatlerde en fazla **3 sınava** girebilir (4. sınav o öğrenci açısından geçersizdir, başka güne kaydırılmalıdır).
- **Neden kritik bir karar?**
  - Klasik *Graph Coloring* sadece **"aynı anda (aynı saatte) iki sınav çakışmasın"** der; yani bir öğrencinin sabah `09:00`, `11:00`, `13:30`, `15:30` olmak üzere aynı gün 4 sınava girmesini engellemez.
  - Bu kural eklendiğinde algoritmaya **gün bazlı yük kısıtı** girer: bir dersi `G` gününün uygun bir saatine koyarken o dersi alan her öğrencinin `G` günündeki mevcut sınav sayısı `< 3` olmalıdır.
  - **Artısı:** Problem tanımını ve özgünlüğü çok güçlendirir, gerçek üniversite kuralına birebir uyar.
  - **Dikkat edilecek nokta:** Backtracking ve Greedy algoritmalarının ikisi de aynı kısıtı kontrol etmeli; ayrıca gün sayısı yetmezse yeni sınav günü açabilmelidir.
- **Karar:** `[ ] Kesin eklensin (Max 3 sınav/gün)` / `[ ] Opsiyonel / yumuşak kısıt (ceza puanı)` / `[ ] Eklenmesin`

---

### 1.4 Dış Veri (CSV) ve Öğretim Üyesi Çakışması Kararı

#### Karar F — Sentetik Veri Dışında CSV Desteği ve Hoca Çakışması
- Sentetik veri üretimi yönergedeki `100 – 50.000` kayıt şartına göre kesin olarak yapılacaktır. Bunun dışında karar verilecek iki nokta:
  1. **Dosyadan Yükleme (CSV):** Kullanıcı/hoca kendi küçük test CSV'sini (`courses.csv`, `enrollments.csv`, `rooms.csv`) verip çalıştırabilsin mi?
  2. **Öğretim Üyesi Çakışması:** Aynı hocanın verdiği iki farklı dersin sınavı aynı saate konulamaz kuralı eklensin mi? *(Özellikle Karar A'da hoca seçimi eklenirse ikisi birbirini doğal olarak tamamlar.)*
- **Karar:** CSV yükleme `[ ] Olsun` / `[ ] Sadece sentetik` | Hoca çakışması `[ ] Olsun` / `[ ] Sadece öğrenci`

---

## 2. Projenin Genel Taslağı (Mimari Akış)

Kararlardan bağımsız olarak sistemin ana omurgası aşağıdaki boru hattı (*pipeline*) şeklinde çalışacaktır:

```mermaid
flowchart TD
    S1["1. Veri Kaynağı (Ortak Seed'li Sentetik Üretici / Opsiyonel CSV)"] --> S2["2. Ders Seçimi Modülü (AKTS, Üstten/Alttan, Kriter, Çakışma)"]
    S2 --> S3["3. Ortak Çakışma Grafı (Düğüm: Ders/Şube, Kenar: Ortak Öğrenci/Hoca)"]
    S3 --> S4A["4a. Greedy Coloring (Büyük Ölçek: 100 - 50k)"]
    S3 --> S4B["4b. Backtracking Coloring (Küçük Ölçek: Kesin Çözüm)"]
    S4A --> S5["5. Süre + Kapasite + Öğle Arası + Ara Süre + Max 3 Sınav/Gün Atayıcı"]
    S4B --> S5
    S5 --> S6["6. Ortak Schedule Validator + Arama/Sorgulama + Rapor/Benchmark"]
```

---

## 3. 2 Kişilik İş Bölümü ve Senkronizasyon Planı *(Ana Bölüm)*

> [!IMPORTANT]
> **En Büyük Risk ve Çözümü:** İki kişinin ayrı veri yapıları, farklı varsayımlar (örneğin birinin öğle arasını hesaba katıp diğerinin katmaması) veya farklı veri setleri üzerinde kod yazması projenin son haftada birleşememesine yol açar. Aşağıdaki düzen, **iki kişinin paralel çalışıp tek seferde sorunsuz birleşmesi** için tasarlanmıştır.

### 3.1 Senkronizasyonu Garanti Eden 4 Altın Kural

1. **Tek Veri Üretici — Tek Ortak `seed` Kuralı:**
   - Test verisini sadece **tek bir modül** (`DataGenerator`) üretir. İkiniz de kendi algoritmanızı test ederken asla ayrı el yapımı/rastgele veri uydurmazsınız; aynı sabit `seed` (ör. `seed = 2026`) ile üretilmiş ortak veri seti üzerinde çalışırsınız.
   - Bu sayede iki bilgisayarda aynı `1.000` veya `50.000` kayıt üretildiğinde oluşan çakışma grafı **bit düzeyinde aynı** olur.
2. **Ortak Ara Yüz / Sözleşme Önce Yazılır (Koddan Önce İmza):**
   - İkiniz farklı algoritmalar yazacaksınız ama **algoritmaların aldığı girdi ve verdiği çıktı birebir aynı sözleşmeye** uyacak:
     - Girdi sözleşmesi: Ders listesi, öğrenci kayıtları, derslik listesi, çakışma grafı (`Adjacency List`), kısıt ayarları (`Config`: öğle arası, sınav ara süresi, günlük max 3 sınav).
     - Çıktı sözleşmesi: Atama listesi (`Ders -> Gün, Başlangıç Saati, Bitiş Saati, Derslik`).
3. **Kısıt Kuralları İki Taraf İçin Tek `Config` Nesnesinden Okunur:**
   - Öğle arası (`12:00–13:00`), ara süre (`15/30 dk`), günlük max sınav (`3`) gibi parametreler algoritmaların içine sabit sayı (*magic number*) olarak gömülmez; ortak bir ayar yapısından okunur.
4. **Tek Ortak Doğrulayıcı (`ScheduleValidator`):**
   - Hem Greedy sonucunu hem Backtracking sonucunu aynı doğrulayıcı fonksiyon denetler. Bir algoritma "çakışmasız çözdüm" diyorsa Validator şu 5 şartın hepsinden `PASS` almalıdır:
     1. Aynı öğrencinin iki sınavının saat aralığı çakışıyor mu? (Hayır)
     2. Aynı öğrencinin bir günde 3'ten fazla sınavı var mı? (Hayır)
     3. Derslik kapasitesi öğrenci sayısından küçük mü? (Hayır)
     4. Aynı derslikte sınav süresi + ara süre çakışıyor mu? (Hayır)
     5. Herhangi bir sınav öğle arasına veya gün sonu sınırına taşıyor mu? (Hayır)

---

### 3.2 Modül Sahipliği ve Bağlantı Haritası

İşi **Kişi 1 (Veri, Ders Seçimi, Graf, Sıralama & Arama)** ve **Kişi 2 (Optimizasyon Algoritmaları, Kısıt Motoru & Doğrulama)** olarak iki ana kolda bölüşüyoruz:

```mermaid
flowchart LR
    subgraph K1["Kişi 1 Sorumluluğu"]
        M1["Veri Üretici & CSV Yükleyici"]
        M2["Ders Seçimi Simülasyonu"]
        M3["Çakışma Grafı Oluşturucu"]
        M4["Sıralama & Binary Search Sorgulama"]
    end
    subgraph ORTAK["Ortak Çapa (İki Tarafın Bağlandığı Katman)"]
        C1["Ortak Modeller + Config + Validator"]
        C2["Ana Konsol Menüsü & Benchmark"]
    end
    subgraph K2["Kişi 2 Sorumluluğu"]
        M5["Greedy Graph Coloring"]
        M6["Backtracking Coloring"]
        M7["Süre + Kapasite + Öğle Arası Yerleştirici"]
    end

    M1 --> M2 --> M3 --> C1
    C1 --> M5 --> M7
    C1 --> M6 --> M7
    M7 --> C1 --> M4 --> C2
```

#### Kişi 1 — Veri Katmanı, Ders Seçimi, Graf ve Sıralama/Arama Sorumlusu
- **Modüller:**
  1. `DataGenerator` & (karar verilirse) `CsvLoader`: 100 – 50.000 arası kayıt, öğrenci, ders, süre, derslik ve (karar verilirse) hoca/şube üretimi.
  2. `EnrollmentSimulator`: Öğrenci ders seçimi (AKTS/kredi sınırı, üstten/alttan ders kuralı, varsa kriter/hoca seçimi, ders saati çakışma kontrolü).
  3. `ConflictGraphBuilder`: Kayıt listesinden çakışma grafını (komşuluk listesi / düğüm dereceleri) kuran modül.
  4. `Sorting & Searching`: Çakışma derecesine/öğrenci sayısına/takvim saatine göre kendi yazdığı sıralama algoritması + öğrenci/ders sorgulama için `Binary Search`.
- **Diğer kişiye verdiği çıktı:** Hazır, doğrulanmış `ConflictGraph`, `Courses`, `Students`, `Rooms`, `Config`.
- **Sunumda anlatacağı konular:** Veri üretimi ve graf oluşturma maliyeti, ders seçimi kısıtları, sıralama ($O(n \log n)$) ve Binary Search ($O(\log n)$) analizi.

#### Kişi 2 — Çizelgeleme Algoritmaları, Kısıt Motoru ve Doğrulama Sorumlusu
- **Modüller:**
  1. `GreedyColoringSolver`: Büyük ölçekte (50.000 kayda kadar) çakışmasız oturum/renk ataması.
  2. `BacktrackingColoringSolver`: Küçük ölçekte kesin minimum oturum (kromatik sayı) çözümü + zaman/derinlik koruması.
  3. `TimeAndRoomScheduler` *(Interval Bin Packing)*: Atanan sınavları öğrenci kapasitesi, sınav süresi, ara süre (`15/30 dk`), öğle arası ve günlük max 3 sınav kuralına göre gün/saat/dersliklere yerleştirme.
  4. `ScheduleValidator`: Üretilen takvimin 5 kuralı bozup bozmadığını denetleyen bağımsız kontrol modülü.
- **Diğer kişiden aldığı girdi:** `ConflictGraph` + `Courses` + `Students` + `Rooms` + `Config`.
- **Diğer kişiye verdiği çıktı:** Tamamlanmış ve doğrulanmış `ScheduleResult` (Kişi 1'in sıralama ve Binary Search ekranı bunu basar/sorgular).
- **Sunumda anlatacağı konular:** Greedy vs Backtracking farkı, üstel ($O(k^V)$) vs polinom ($O(V^2 + E)$) karmaşıklık, kısıtlı derslik/zaman yerleştirme mantığı.

#### Ortak Sorumluluklar (Birlikte Yapılacaklar)
- **Ortak Sözleşme & `Config`:** Faz 0'da birlikte tanımlanır.
- **Konsol Menüsü (`Main / CLI`):** Her iki tarafın fonksiyonlarını çağıran sade menü.
- **Küçük Altın Test Seti (`golden_small_test`):** 8–10 derslik, elle doğrulanabilen sabit bir test senaryosu — hem Kişi 1'in grafını hem Kişi 2'nin Backtracking/Greedy/Öğle Arası/Max-3-Sınav kurallarını test etmek için ortak referans olur.
- **Performans Ölçümü, Grafikler & Rapor:** Veri toplama ve sunum hazırlığı.

---

### 3.3 Faz Bazlı Paralel Çalışma ve Senkronizasyon (Sync) Noktaları

| Faz | Kişi 1'in İşi | Kişi 2'nin İşi | Zorunlu Senkronizasyon Noktası (*Sync*) |
| :--- | :--- | :--- | :--- |
| **Faz 0 — Kurulum & Sözleşme** | Repo, `.gitignore`, dil seçimi sonrası boş klasör yapısı | Aynı sözleşme üzerinden kısıt kurallarını (`Config`) netleştirme | **Sync #1:** İki taraf ortak veri modelleri + küçük örnek girdi formatı üzerinde anlaşır ve `main`'e ilk iskelet atılır. |
| **Faz 1 — Çekirdek Geliştirme** | `DataGenerator`, `EnrollmentSimulator`, `ConflictGraphBuilder` | Küçük sabit test grafı üzerinde `GreedyColoring` + `BacktrackingColoring` | **Sync #2:** Kişi 1'in ürettiği gerçek `ConflictGraph` çıktısı Kişi 2'nin boyama algoritmalarına bağlanır; ilk çakışmasız oturum çıktısı alınır. |
| **Faz 2 — Kısıtlar & Sorgulama** | Sıralama algoritması + `Binary Search` ile takvim/öğrenci sorgulama ekranı | `TimeAndRoomScheduler` (kapasite, süre, öğle arası, ara süre, max 3 sınav) + `ScheduleValidator` | **Sync #3:** Tam takvim üretilip `Validator` ile doğrulanır, ardından Kişi 1'in sorgulama ekranında test edilir. |
| **Faz 3 — Ölçek, Benchmark & Rapor** | 100–50.000 veri üretim süreleri ve bellek ölçümlerini doğrulama | Greedy vs Backtracking kıyaslama testleri ve `benchmark.csv` üretimi | **Sync #4:** Aynı `seed` ve aynı donanımda tüm benchmark koşulur, rapor grafikleri çıkarılır ve sunum provası yapılır. |

---

### 3.4 GitHub Senkronizasyon Protokolü (2 Kişi + 2 PC)

- **Kural 1 (`main` koruması):** `main` branch'ine asla derlenmeyen kod veya yarım özellik pushlanmaz.
- **Kural 2 (Ayrı çalışma branch'leri):**
  - Kişi 1 (Eren): `feat/data-enrollment-graph`, `feat/sort-search-cli`
  - Kişi 2 (Arkadaşın): `feat/graph-coloring`, `feat/scheduler-validator`
  - Eren kendi 2 bilgisayarı arasında geçiş yaparken yarım kalan işini `wip/eren-...` branch'ine pushlayıp diğer PC'den `git pull` ile alır; bitince kendi `feat/...` branch'inde temizler.
- **Kural 3 (PR öncesi 3 maddelik kontrol):**
  1. Kod hatasız derleniyor mu?
  2. Ortak veri sözleşmesindeki bir alan/fonksiyon imzası değiştiyse diğer kişiye haber verildi mi?
  3. Küçük sabit test setinde (`golden_small_test`) `ScheduleValidator` geçiyor mu?

---

## 4. İlerleyen Süreçte Netleştirilecek Kararlar *(Şimdilik Beklemede)*

Bu başlıklar bu hafta karara bağlanmak zorunda değildir; Faz 0/1'e geçerken veya geliştirme sırasında netleştirilecektir:

1. **Algoritma Alt Varyantları:**
   - Sıralama için **Merge Sort** mu **Heap Sort** mu kullanılacak (ya da biri graf derecesi sıralamada, biri takvim sıralamada mı)?
   - Greedy Graph Coloring için **Welsh-Powell** mı **DSATUR** mı seçilecek?
   - Backtracking için pratik düğüm limiti (ör. `V <= 25`) ve zaman aşımı (`timeout`) süresi kaç saniye olacak?
2. **Temel `class` / `struct` Detayları:**
   - Seçilen programlama diline göre `Course`, `Student`, `Room`, `ExamSlot`, `ConflictGraph` alan tipleri ve bellek düzeni.
3. **Benchmark & Raporlama Detayları:**
   - Süre (ms) ve bellek (KB/MB) ölçüm yöntemi, `benchmark.csv` sütun formatı ve grafik çizim aracı (Excel veya Python `matplotlib`).
