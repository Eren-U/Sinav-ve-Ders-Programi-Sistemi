# BMT317 Projesi — AI Devir / Durum Özeti (`AI_HANDOFF_DURUM.md`)

> **Bu dosyanın amacı:** Bu projeyi devralacak AI asistana projenin ders şartlarını, kesinleşen kurallarını, şu an yazılmış çalışan C kodlarının durumunu ve **tam olarak nerede kalınıp sıradaki adımda neyin düzeltilmesi gerektiğini** eksiksiz aktarmaktır.

---

## 1. Proje Kimliği ve Yönerge Kuralları

- **Ders:** BMT317 — Algoritmalar Dönem Projesi ([BMT317_Algoritmalar_Donem_Projesi.pdf](./BMT317_Algoritmalar_Donem_Projesi.pdf))
- **Konu:** Otomatik Sınav ve Akademik Ders Programı Çizelgeleme Sistemi
- **Programlama Dili:** **Saf C** (`gcc` ile derlenen konsol/CLI uygulaması; harici graf/sıralama/hash kütüphanesi kesinlikle kullanılmayacak)
- **GitHub Reposu:** `https://github.com/Eren-U/Sinav-ve-Ders-Programi-Sistemi.git`
- **Çalışma Şekli:** Tüm proje tek bilgisayar / tek kod tabanı üzerinden ilerletiliyor (eski 2 kişilik paralel görev dağıtımı iptal edildi).

### Yönerge Bölüm 2'den Kullanılan Algoritmalar *(Dışarıdan Algoritma İsmi Eklenmeyecek!)*
- **Arama:** `Binary Search`
- **Sıralama:** `Merge Sort`, `Heap Sort` *(kıyaslamalı)*
- **Açgözlü (Greedy):** `Interval Scheduling` / `Activity Selection`, `Interval Partitioning`, `Greedy Bin Packing Heuristics`
- **Graf & Geri İzleme / Diğer:** `Graph Coloring` (Açgözlü), `Backtracking` (Kesin `Graph Coloring`), `Branch and Bound` (Budamalı Kesin `Graph Coloring`), `Hashing` (C'de açık adreslemeli hash tablosu)

---

## 2. Kesinleşen Domain Kuralları (Hard & Soft Kısıtlar)

1. **Veri Kaynağı:** Dışarıdan CSV yükleme yok; `100`, `1.000`, `5.000`, `10.000`, `50.000` kayıt ölçeklerinde sentetik veri + ders programı için örnek/gerçek akademik ders çizelgesi. Yalnızca benchmark sonunda Excel/grafikler için `benchmark_results.csv` üretilir.
2. **Ders Seçimi vs. Sınav Takvimi Ayrımı:**
   - **Ders Programında:** Her dersin şubelerinin sabit haftalık gün/saatleri vardır; öğrenciye **öğretim üyesi seçimi yok**, şubeler üzerinden çakışmasız haftalık ders programı oluşturulur ve **AKTS sınırı** uygulanır. (Otomatik üstten/alttan ders kuralı zorunlu değil.)
   - **Sınav Takviminde:** **Şube ayrımı yoktur.** Aynı dersin tüm şubeleri **aynı gün ve saatte** tek sınav olarak yapılır.
3. **Kontenjan & Çoklu Derslik (Hard):** Bir dersin toplam öğrenci sayısı tek derslik kapasitesini aşarsa, aynı sınav aynı saatte **birden fazla dersliğe bölünerek** yerleştirilir (`Greedy Bin Packing Heuristics`).
4. **Sınav Saatleri & Öğle Arası (Hard):**
   - Aktif sınav blokları: **`09:00 – 12:00`** ve **`13:00 – 17:00`**
   - **`12:00 – 13:00` arası öğle arasıdır**; hiçbir sınav öğle arasına taşamaz.
5. **30 Dakika Ara:**
   - **Hard:** Aynı derslikteki ardışık iki sınav arasında kesin en az **`30 dakika`** ara vardır.
   - **Soft:** Öğrencinin girdiği ardışık sınavlar arasında da elden geldiğince `30 dakika` boşluk hedeflenir.
6. **Günlük Max 3 Sınav Kuralı (Hard — Sınıf Bazlı):** Kişisel öğrenci taraması yerine **sınıf düzeyi (`grade_level` 1–4)** bazında aynı güne aynı sınıftan **en fazla 3 sınav** konulur (`exams_per_day[gun][sinif] <= 3`).
7. **Öğretim Üyesi (Hoca) Çakışması (Soft — Hard Değil!):** Aynı hocanın 2 farklı dersinin aynı saate denk gelmesi *istenmeyen durumdur*, slot seçiminde kaçınılmaya çalışılır ama zorunlu (hard) engel değildir; gerekirse aynı saatte olabilir. *(Aynı dersin farklı dersliklere bölünmesi zaten tek sınavdır.)*

---

## 3. Mevcut Dosya Yapısı ve Çalışan Durum

```text
Sinav-ve-Ders-Programi-Sistemi/
├── src/
│   ├── project.h             # Tum struct'lar (Course, Section, Student, Room, ExamAssignment, ConflictGraph, Config) ve prototipler
│   ├── main.c                # Konsol menusu (CLI) ve --benchmark bayragi
│   ├── core.c                # xmalloc/xfree bellek sayaci, Hashing, sentetik veri uretici, graf kurulumu, Merge Sort, Binary Search, ScheduleValidator
│   ├── solver_greedy.c       # Acgozlu Graph Coloring + Interval Partitioning + Greedy Bin Packing Heuristics (coklu derslik, ogle arasi, 30dk ara, sinif max-3)
│   └── solver_exact_bench.c  # Heap Sort, Backtracking, Branch and Bound ve 100-50.000 benchmark_results.csv motoru
├── benchmark_results.csv     # Son benchmark ciktisi
├── BMT317_Algoritmalar_Donem_Projesi.pdf
└── PROJE_TASLAK_VE_IS_BOLUMU.md
```

### Derleme ve Çalıştırma Komutu (`0` Hata, `0` Uyarı Doğrulandı)
```powershell
gcc -Wall -Wextra -Werror -O2 src/main.c src/core.c src/solver_greedy.c src/solver_exact_bench.c -o sinav_takvimi.exe
.\sinav_takvimi.exe
# veya dogrudan benchmark icin:
.\sinav_takvimi.exe --benchmark
```

### Şu An Sorunsuz Çalışan ve Doğrulanan Kısımlar
- **Sınav Takvimi Motoru (`solver_greedy.c` + `solver_exact_bench.c`):**
  - `100`, `1.000`, `5.000`, `10.000`, `50.000` kayıt ölçeklerinin hepsinde **`Hard Ihlal: 0`** ile çalışıyor (`50.000` kayıt / `320` ders / `41.150` kenar `~11–12 ms`).
  - `Merge Sort` vs `Heap Sort` süre ve bellek (`195.31 KB` vs `0.00 KB`) kıyaslaması çalışıyor.
  - `10–22` derslik küçük alt kümelerde `Backtracking` vs `Branch and Bound` vs Açgözlü `Graph Coloring` kıyaslaması çalışıyor ve `benchmark_results.csv` üretiyor.
- **Sorgulama (`Binary Search`):** Öğrenci no ve ders kodu ile takvim sorgulama çalışıyor.

---

## 4. NEREDE KALDIK? — Sıradaki AI'ın Yapması Gereken Ana Düzeltme

> [!IMPORTANT]
> **Şu Anki Hata / Eksik Akış (Menü `[2]` — Haftalık Ders Programı Oluşturma):**
> Şu anki `main.c` ve `core.c` içindeki `[2]` numaralı seçenek, kullanıcıya gereksiz yere *"Şube tercihi (1/2/3)"* ve *"Ders saati tercihi (Sabah/Öğleden Sonra)"* soruyor ve tamamen rastgele sentetik ders/şube saatleri üzerinden ilerliyor. **Kullanıcı bu akışı yanlış buldu ve değiştirilmesini istiyor.**

### İstenen Doğru Akış (Sıradaki Görev)
1. **Gerçek / Örnek Akademik Ders Çizelgesi Entegrasyonu:**
   - Kullanıcı, elindeki **örnek akademik takvimi / bölüm haftalık ders çizelgesini** (ders kodları, sınıf düzeyleri `1–4`, AKTS değerleri, şubeler ve her şubenin sabit gün/saatleri) yeni AI'a verecek.
   - Bu akademik ders çizelgesi sisteme (örneğin `core.c` içinde hazır katalog olarak) tanımlanacak.
2. **Sade ve Doğru `[2]` Menüsü — Otomatik Haftalık Ders Programı:**
   - Kullanıcıdan **saat tercihi veya şube tercihi SORULMAYACAK**.
   - Sistem kullanıcıdan yalnızca **sınıf düzeyini (`1–4`)** (ve gerekiyorsa öğrenci numarasını) alacak.
   - Verilen akademik ders çizelgesinden **o sınıf düzeyinin derslerini** çekip, her dersin mevcut şubelerinin **sabit haftalık saatleri** arasından **hiçbiri birbiriyle çakışmayan şube kombinasyonunu** algoritmik olarak (ör. `Backtracking` veya `Interval Scheduling` ile) otomatik bulup haftalık ders programı olarak ekrana basacak.
3. **Sınav Takvimiyle Bağlantı:**
   - Oluşturulan bu akademik ders çizelgesi / öğrenci kayıtları üzerinden çakışma grafı (`ConflictGraph`) kurulup mevcut sınav takvimi motoruna (`[3]`, `[4]`, `[5]`, `[6]`) bağlanacak.
   - `100 – 50.000` ölçekli performans testleri (`[6]`) bozulmadan çalışmaya devam edecek.

---

## 5. Git Durumu Notu
- `14fda4a` commit'inde `src/` ve `benchmark_results.csv` `origin/main`'e pushlandı.
- Yerelde `src/project.h`, `src/core.c` ve `src/main.c` üzerinde yapılan son düzenlemeler (`long long student_no`, `add_or_find_student`, `auto_build_student_schedule`) ve bu `AI_HANDOFF_DURUM.md` dosyası, kullanıcı onaylarsa pushlanıp diğer PC'den `git pull` ile alınabilir.

---

## 6. Gerçek Örnek Akademik Ders Programı (3. Sınıf — 2026-2027 Güz)

Kullanıcının paylaştığı **Gazi Üniversitesi Bilgisayar Mühendisliği (M.T.O.K.) / 3. Sınıf — 2026-2027 Güz Ders Programı** verisi (toplam **8 ders**, **17 şube**) aşağıdadır. `[2]` numaralı otomatik ders programı oluşturucu bu yapı üzerinden **kullanıcıya şube/saat sormadan** çakışmasız şube kombinasyonlarını bulmalıdır (`Backtracking` ile tüm geçerli/en uygun kombinasyonlar):

| Ders Kodu | Şube | Gün | Başlangıç – Bitiş | Derslik |
| :--- | :---: | :--- | :---: | :--- |
| `ENG301` | 1 | Pazartesi | `08:30 – 12:20` | `TF_A106` |
| `ENG301` | 2 | Salı | `08:30 – 12:20` | `TF_A107` |
| `BMT311` | 1 | Pazartesi | `13:30 – 17:20` | `TF_B-101` |
| `BMT311` | 2 | Salı | `13:30 – 17:20` | `TF_B-101` |
| `BMT303` | 1 | Çarşamba | `14:30 – 18:20` | `TF_BM_Bil_Lab6` |
| `BMT303` | 2 | Pazartesi | `13:30 – 17:20` | `TF_BM_Bil_Lab6` |
| `BMT313` | 1 | Salı | `08:30 – 12:20` | `TF_B-15` |
| `BMT313` | 2 | Perşembe | `08:30 – 12:20` | `TF_B-01` |
| `BMT313` | 3 | Cuma | `13:30 – 17:20` | `TF_B-06` |
| `BMT315` | 1 | Salı | `13:30 – 17:20` | `TF_BM_Samsung_Lab` |
| `BMT315` | 2 | Çarşamba | `14:30 – 18:20` | `TF_BM_Samsung_Lab` |
| `BMT305` | 1 | Perşembe | `13:30 – 16:20` | `TF_B-101` |
| `BMT305` | 2 | Çarşamba | `09:30 – 12:20` | `TF_B-101` |
| `BMT317` | 1 | Perşembe | `09:30 – 12:20` | `TF_B-06` |
| `BMT317` | 2 | Perşembe | `13:30 – 16:20` | `TF_BM_Bil_Lab6` |
| `ISG301` | 1 | Salı | `19:30 – 21:20` | `TF_B-203` |
| `ISG301` | 2 | Çarşamba | `19:30 – 21:20` | `TF_B-203` |

### Hedeflenen Çıktı Örneği (Kullanıcı Sadece "3. Sınıf" Seçtiğinde)
Sistem bu 8 dersin tamamını çakışmasız verecek şekilde `Backtracking` ile şubeleri otomatik seçer; örneğin:
- `ENG301` -> **Şube 1** (Pazartesi `08:30 – 12:20`, `TF_A106`)
- `BMT311` -> **Şube 1** (Pazartesi `13:30 – 17:20`, `TF_B-101`)
- `BMT313` -> **Şube 1** (Salı `08:30 – 12:20`, `TF_B-15`) *(veya Şube 3 Cuma `13:30 – 17:20`)*
- `BMT315` -> **Şube 1** (Salı `13:30 – 17:20`, `TF_BM_Samsung_Lab`)
- `ISG301` -> **Şube 1** (Salı `19:30 – 21:20`, `TF_B-203`) *(veya Şube 2 Çarşamba)*
- `BMT305` -> **Şube 2** (Çarşamba `09:30 – 12:20`, `TF_B-101`)
- `BMT303` -> **Şube 1** (Çarşamba `14:30 – 18:20`, `TF_BM_Bil_Lab6`)
- `BMT317` -> **Şube 1** (Perşembe `09:30 – 12:20`, `TF_B-06`) *(veya Şube 2 Perşembe `13:30 – 16:20`)*

*(Not: İki farklı çakışmasız ana dal vardır: Pzt `BMT311-Şb1` + Sal `BMT315-Şb1` + Çar `BMT303-Şb1` VEYA Pzt `BMT303-Şb2` + Sal `BMT311-Şb2` + Çar `BMT315-Şb2`. Yeni AI, tüm geçerli kombinasyonları veya en kompakt/en az günlü programı `Backtracking` ile otomatik çıkaracak şekilde `[2]` seçeneğini yeniden yazmalıdır.)*

