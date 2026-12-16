#include "project.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

/* =========================================================================
 * Bellek Takip Sistemi (Tam Bayt Olcumu)
 * ========================================================================= */
#define ALLOC_MAGIC 0xB317A110ULL

typedef struct {
    size_t size;
    uint64_t magic;
} AllocHeader; /* 16 byte hizali (64-bit sistemde) */

static size_t g_current_bytes = 0;
static size_t g_peak_bytes = 0;

void mem_reset_stats(void) {
    g_current_bytes = 0;
    g_peak_bytes = 0;
}

size_t mem_get_current_bytes(void) {
    return g_current_bytes;
}

size_t mem_get_peak_bytes(void) {
    return g_peak_bytes;
}

void *xmalloc(size_t size) {
    size_t actual = (size == 0) ? 1 : size;
    AllocHeader *hdr = (AllocHeader *)malloc(sizeof(AllocHeader) + actual);
    if (!hdr) {
        fprintf(stderr, "Bellek yetersiz (xmalloc: %zu byte)\n", actual);
        exit(EXIT_FAILURE);
    }
    hdr->size = actual;
    hdr->magic = ALLOC_MAGIC;
    g_current_bytes += actual;
    if (g_current_bytes > g_peak_bytes) {
        g_peak_bytes = g_current_bytes;
    }
    return (void *)(hdr + 1);
}

void *xcalloc(size_t count, size_t size) {
    size_t total = count * size;
    void *ptr = xmalloc(total);
    memset(ptr, 0, total == 0 ? 1 : total);
    return ptr;
}

void *xrealloc(void *ptr, size_t new_size) {
    if (!ptr) {
        return xmalloc(new_size);
    }
    AllocHeader *old_hdr = ((AllocHeader *)ptr) - 1;
    if (old_hdr->magic != ALLOC_MAGIC) {
        fprintf(stderr, "Gecersiz isaretci (xrealloc)\n");
        exit(EXIT_FAILURE);
    }
    size_t old_size = old_hdr->size;
    size_t actual = (new_size == 0) ? 1 : new_size;
    AllocHeader *new_hdr = (AllocHeader *)realloc(old_hdr, sizeof(AllocHeader) + actual);
    if (!new_hdr) {
        fprintf(stderr, "Bellek yetersiz (xrealloc: %zu byte)\n", actual);
        exit(EXIT_FAILURE);
    }
    new_hdr->size = actual;
    new_hdr->magic = ALLOC_MAGIC;
    if (g_current_bytes >= old_size) {
        g_current_bytes -= old_size;
    } else {
        g_current_bytes = 0;
    }
    g_current_bytes += actual;
    if (g_current_bytes > g_peak_bytes) {
        g_peak_bytes = g_current_bytes;
    }
    return (void *)(new_hdr + 1);
}

void xfree(void *ptr) {
    if (!ptr) {
        return;
    }
    AllocHeader *hdr = ((AllocHeader *)ptr) - 1;
    if (hdr->magic != ALLOC_MAGIC) {
        fprintf(stderr, "Gecersiz isaretci (xfree)\n");
        exit(EXIT_FAILURE);
    }
    if (g_current_bytes >= hdr->size) {
        g_current_bytes -= hdr->size;
    } else {
        g_current_bytes = 0;
    }
    hdr->magic = 0;
    free(hdr);
}

/* =========================================================================
 * Yuksek Cozunurluklu Zamanlayici
 * ========================================================================= */
double get_time_ms(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int init = 0;
    if (!init) {
        QueryPerformanceFrequency(&freq);
        init = 1;
    }
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return ((double)now.QuadPart * 1000.0) / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
#endif
}

/* Deterministik PRNG (xorshift32) */
static uint32_t rng_next(uint32_t *state) {
    uint32_t x = *state;
    if (x == 0) x = 2463534242U;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static int rng_range(uint32_t *state, int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (int)(rng_next(state) % (uint32_t)(hi - lo + 1));
}

/* =========================================================================
 * Hashing (Acik Adresleme + Lineer Yoklama)
 * ========================================================================= */
static uint64_t mix_u64(uint64_t k) {
    k ^= k >> 33;
    k *= 0xff51afd7ed558ccdULL;
    k ^= k >> 33;
    k *= 0xc4ceb9fe1a85ec53ULL;
    k ^= k >> 33;
    return k;
}

uint64_t hash_str_key(const char *s) {
    uint64_t h = 14695981039346656037ULL;
    while (*s) {
        h ^= (unsigned char)(*s++);
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t hash_pair_key(int a, int b) {
    uint32_t lo = (uint32_t)(a < b ? a : b);
    uint32_t hi = (uint32_t)(a < b ? b : a);
    return ((uint64_t)lo << 32) | (uint64_t)hi;
}

HashTable *ht_create(size_t initial_capacity) {
    size_t cap = 16;
    while (cap < initial_capacity) {
        cap <<= 1;
    }
    HashTable *ht = (HashTable *)xmalloc(sizeof(HashTable));
    ht->keys = (uint64_t *)xmalloc(cap * sizeof(uint64_t));
    ht->values = (int *)xmalloc(cap * sizeof(int));
    ht->used = (unsigned char *)xcalloc(cap, sizeof(unsigned char));
    ht->capacity = cap;
    ht->count = 0;
    return ht;
}

void ht_destroy(HashTable *ht) {
    if (!ht) return;
    xfree(ht->keys);
    xfree(ht->values);
    xfree(ht->used);
    xfree(ht);
}

static void ht_rehash(HashTable *ht, size_t new_cap) {
    uint64_t *old_keys = ht->keys;
    int *old_vals = ht->values;
    unsigned char *old_used = ht->used;
    size_t old_cap = ht->capacity;

    ht->keys = (uint64_t *)xmalloc(new_cap * sizeof(uint64_t));
    ht->values = (int *)xmalloc(new_cap * sizeof(int));
    ht->used = (unsigned char *)xcalloc(new_cap, sizeof(unsigned char));
    ht->capacity = new_cap;
    ht->count = 0;

    for (size_t i = 0; i < old_cap; ++i) {
        if (old_used[i]) {
            ht_insert(ht, old_keys[i], old_vals[i]);
        }
    }
    xfree(old_keys);
    xfree(old_vals);
    xfree(old_used);
}

int ht_insert(HashTable *ht, uint64_t key, int value) {
    if ((ht->count + 1) * 10 >= ht->capacity * 7) {
        ht_rehash(ht, ht->capacity * 2);
    }
    size_t mask = ht->capacity - 1;
    size_t idx = (size_t)(mix_u64(key) & mask);
    while (ht->used[idx]) {
        if (ht->keys[idx] == key) {
            ht->values[idx] = value;
            return 0; /* Guncellendi (yeni eklenmedi) */
        }
        idx = (idx + 1) & mask;
    }
    ht->used[idx] = 1;
    ht->keys[idx] = key;
    ht->values[idx] = value;
    ht->count++;
    return 1; /* Yeni eklendi */
}

int ht_find(const HashTable *ht, uint64_t key, int *out_value) {
    size_t mask = ht->capacity - 1;
    size_t idx = (size_t)(mix_u64(key) & mask);
    while (ht->used[idx]) {
        if (ht->keys[idx] == key) {
            if (out_value) *out_value = ht->values[idx];
            return 1;
        }
        idx = (idx + 1) & mask;
    }
    return 0;
}

/* =========================================================================
 * Varsayilan Konfigurasyon
 * ========================================================================= */
Config default_config(void) {
    Config c;
    c.day_start_min = 9 * 60;      /* 09:00 */
    c.lunch_start_min = 12 * 60;   /* 12:00 */
    c.lunch_end_min = 13 * 60;     /* 13:00 */
    c.day_end_min = 17 * 60;       /* 17:00 */
    c.room_break_min = 30;         /* Derslik arasi 30 dk (Hard) */
    c.student_break_min = 30;      /* Ogrenci arasi 30 dk (Soft) */
    c.max_exams_per_grade_day = 3; /* Sinif bazli gunde max 3 sinav (Hard) */
    c.default_ects_limit = 30;
    c.manual_ects_limit = 40;
    c.seed = 2026U;
    return c;
}

/* =========================================================================
 * Merge Sort (Bol ve Yonet)
 * ========================================================================= */
static void merge_int_by_key_rec(int *arr, int *tmp, int left, int right,
                                   const int *keys, int descending) {
    if (right - left <= 1) return;
    int mid = left + (right - left) / 2;
    merge_int_by_key_rec(arr, tmp, left, mid, keys, descending);
    merge_int_by_key_rec(arr, tmp, mid, right, keys, descending);

    int i = left, j = mid, k = left;
    while (i < mid && j < right) {
        int take_left = descending ? (keys[arr[i]] >= keys[arr[j]])
                                   : (keys[arr[i]] <= keys[arr[j]]);
        if (take_left) {
            tmp[k++] = arr[i++];
        } else {
            tmp[k++] = arr[j++];
        }
    }
    while (i < mid) tmp[k++] = arr[i++];
    while (j < right) tmp[k++] = arr[j++];
    for (int t = left; t < right; ++t) arr[t] = tmp[t];
}

void merge_sort_int_by_key(int *arr, int n, const int *keys, int descending) {
    if (n <= 1) return;
    int *tmp = (int *)xmalloc((size_t)n * sizeof(int));
    merge_int_by_key_rec(arr, tmp, 0, n, keys, descending);
    xfree(tmp);
}

static int cmp_assignment(const ExamAssignment *a, const ExamAssignment *b) {
    if (a->day != b->day) return (a->day < b->day) ? -1 : 1;
    if (a->start_min != b->start_min) return (a->start_min < b->start_min) ? -1 : 1;
    return (a->course_id < b->course_id) ? -1 : (a->course_id > b->course_id ? 1 : 0);
}

static void merge_assignments_rec(ExamAssignment *arr, ExamAssignment *tmp, int left, int right) {
    if (right - left <= 1) return;
    int mid = left + (right - left) / 2;
    merge_assignments_rec(arr, tmp, left, mid);
    merge_assignments_rec(arr, tmp, mid, right);

    int i = left, j = mid, k = left;
    while (i < mid && j < right) {
        if (cmp_assignment(&arr[i], &arr[j]) <= 0) {
            tmp[k++] = arr[i++];
        } else {
            tmp[k++] = arr[j++];
        }
    }
    while (i < mid) tmp[k++] = arr[i++];
    while (j < right) tmp[k++] = arr[j++];
    for (int t = left; t < right; ++t) arr[t] = tmp[t];
}

void merge_sort_assignments(ExamAssignment *arr, int n) {
    if (n <= 1) return;
    ExamAssignment *tmp = (ExamAssignment *)xmalloc((size_t)n * sizeof(ExamAssignment));
    merge_assignments_rec(arr, tmp, 0, n);
    xfree(tmp);
}

static void merge_course_codes_rec(int *idx, int *tmp, int left, int right, const Dataset *ds) {
    if (right - left <= 1) return;
    int mid = left + (right - left) / 2;
    merge_course_codes_rec(idx, tmp, left, mid, ds);
    merge_course_codes_rec(idx, tmp, mid, right, ds);

    int i = left, j = mid, k = left;
    while (i < mid && j < right) {
        if (strcmp(ds->courses[idx[i]].code, ds->courses[idx[j]].code) <= 0) {
            tmp[k++] = idx[i++];
        } else {
            tmp[k++] = idx[j++];
        }
    }
    while (i < mid) tmp[k++] = idx[i++];
    while (j < right) tmp[k++] = idx[j++];
    for (int t = left; t < right; ++t) idx[t] = tmp[t];
}

void merge_sort_course_indices_by_code(int *indices, int n, const Dataset *ds) {
    if (n <= 1) return;
    int *tmp = (int *)xmalloc((size_t)n * sizeof(int));
    merge_course_codes_rec(indices, tmp, 0, n, ds);
    xfree(tmp);
}

/* =========================================================================
 * Binary Search (Arama)
 * ========================================================================= */
int binary_search_int(const int *arr, int n, int target) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (arr[mid] == target) return mid;
        if (arr[mid] < target) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

int binary_search_student_by_no(const Dataset *ds, long long student_no) {
    int lo = 0, hi = ds->student_count - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        long long cur = ds->students[mid].student_no;
        if (cur == student_no) return mid;
        if (cur < student_no) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

int binary_search_course_by_code(const int *sorted_course_indices, int n,
                                 const Dataset *ds, const char *code) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int c_idx = sorted_course_indices[mid];
        int cmp = strcmp(ds->courses[c_idx].code, code);
        if (cmp == 0) return c_idx;
        if (cmp < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

/* =========================================================================
 * Ders Secimi (Sube Kriteri + AKTS Siniri + Binary Search Cakisma Kontrolu)
 * ========================================================================= */
int add_or_find_student(Dataset *ds, long long student_no, int grade_level,
                        SectionTimePreference pref, const Config *cfg, int *out_created) {
    int existing = binary_search_student_by_no(ds, student_no);
    if (existing >= 0) {
        if (out_created) *out_created = 0;
        return existing;
    }

    if (grade_level < 1 || grade_level > MAX_GRADES) grade_level = 1;
    if (pref < CRIT_ANY_TIME || pref > CRIT_AFTERNOON_ONLY) pref = CRIT_ANY_TIME;

    int old_n = ds->student_count;
    ds->students = (Student *)xrealloc(ds->students, (size_t)(old_n + 1) * sizeof(Student));

    int pos = old_n;
    while (pos > 0 && ds->students[pos - 1].student_no > student_no) {
        ds->students[pos] = ds->students[pos - 1];
        pos--;
    }

    memset(&ds->students[pos], 0, sizeof(Student));
    ds->students[pos].student_id = old_n;
    ds->students[pos].student_no = student_no;
    ds->students[pos].grade_level = grade_level;
    ds->students[pos].ects_limit = cfg->default_ects_limit;
    ds->students[pos].current_ects = 0;
    ds->students[pos].pref = pref;
    ds->students[pos].enrolled_count = 0;
    ds->student_count = old_n + 1;

    if (out_created) *out_created = 1;
    return pos;
}

int try_enroll_student_section(Dataset *ds, int student_idx, int section_id,
                               int allow_manual_override, char *reason_buf, size_t reason_len) {
    if (student_idx < 0 || student_idx >= ds->student_count ||
        section_id < 0 || section_id >= ds->section_count) {
        if (reason_buf) snprintf(reason_buf, reason_len, "Gecersiz ogrenci veya sube ID.");
        return 0;
    }

    Student *st = &ds->students[student_idx];
    Section *sec = &ds->sections[section_id];
    Course *crs = &ds->courses[sec->course_id];

    if (st->enrolled_count >= MAX_STUDENT_COURSES) {
        if (reason_buf) snprintf(reason_buf, reason_len, "Maksimum ders sayisi asildi.");
        return 0;
    }

    /* Binary Search ile ayni dersi (farkli subeden bile olsa) alip almadigini kontrol et */
    if (binary_search_int(st->enrolled_course_ids, st->enrolled_count, crs->course_id) >= 0) {
        if (reason_buf) snprintf(reason_buf, reason_len, "Ogrenci bu dersi (%s) zaten aliyor.", crs->code);
        return 0;
    }

    if (sec->enrolled_count >= sec->quota) {
        if (reason_buf) snprintf(reason_buf, reason_len, "Sube kontenjani dolu (%d/%d).",
                                 sec->enrolled_count, sec->quota);
        return 0;
    }

    int effective_ects_limit = allow_manual_override ? 40 : st->ects_limit;
    if (st->current_ects + crs->ects > effective_ects_limit) {
        if (reason_buf) snprintf(reason_buf, reason_len, "AKTS limiti asiliyor (%d + %d > %d).",
                                 st->current_ects, crs->ects, effective_ects_limit);
        return 0;
    }

    /* Kriter bazli sube saat tercihi (manuel gecersiz kilinmadiysa) */
    if (!allow_manual_override) {
        if (st->pref == CRIT_MORNING_ONLY && sec->lecture_start_min >= 12 * 60) {
            if (reason_buf) snprintf(reason_buf, reason_len, "Sube saati ogleden sonra (kriter: sabah).");
            return 0;
        }
        if (st->pref == CRIT_AFTERNOON_ONLY && sec->lecture_start_min < 12 * 60) {
            if (reason_buf) snprintf(reason_buf, reason_len, "Sube saati sabah (kriter: ogleden sonra).");
            return 0;
        }
    }

    /* Haftalik ders programi cakisma kontrolu */
    for (int i = 0; i < st->enrolled_count; ++i) {
        const Section *existing = &ds->sections[st->enrolled_section_ids[i]];
        if (existing->lecture_day == sec->lecture_day &&
            existing->lecture_start_min < sec->lecture_end_min &&
            sec->lecture_start_min < existing->lecture_end_min) {
            if (reason_buf) snprintf(reason_buf, reason_len, "Haftalik ders saati cakismasi var.");
            return 0;
        }
    }

    /* enrolled_course_ids sirali kalacak sekilde ekle (Binary Search korunur) */
    int pos = st->enrolled_count;
    while (pos > 0 && st->enrolled_course_ids[pos - 1] > crs->course_id) {
        st->enrolled_course_ids[pos] = st->enrolled_course_ids[pos - 1];
        st->enrolled_section_ids[pos] = st->enrolled_section_ids[pos - 1];
        pos--;
    }
    st->enrolled_course_ids[pos] = crs->course_id;
    st->enrolled_section_ids[pos] = sec->section_id;
    st->enrolled_count++;
    st->current_ects += crs->ects;

    sec->enrolled_count++;
    crs->total_enrolled++;
    ds->actual_enrollments++;

    if (reason_buf) snprintf(reason_buf, reason_len, "Kayit basarili.");
    return 1;
}

/* =========================================================================
 * Akademik Ders Cizelgesi Uzerinden Otomatik Haftalik Ders Programi (Backtracking)
 * (Gazi Uni. Bilgisayar Muh. M.T.O.K. 3. Sinif 2026-2027 Guz Gercek Programi +
 *  1., 2. ve 4. Sinif Ornek Akademik Katalogu)
 * ========================================================================= */
typedef struct {
    int section_no;
    int day;        /* 0:Pzt, 1:Sal, 2:Car, 3:Per, 4:Cum */
    int start_min;
    int end_min;
    const char *room_code;
} CatalogSection;

typedef struct {
    const char *code;
    int grade_level;
    int ects;
    int section_count;
    CatalogSection sections[4];
} CatalogCourse;

/* Gercek 3. Sinif 2026-2027 Guz Programi (8 ders, 17 sube, toplam 30 AKTS) */
static const CatalogCourse g_grade3_catalog[] = {
    {"ENG301", 3, 2, 2, {
        {1, 0,  8*60+30, 12*60+20, "TF_A106"},
        {2, 1,  8*60+30, 12*60+20, "TF_A107"}
    }},
    {"BMT311", 3, 4, 2, {
        {1, 0, 13*60+30, 17*60+20, "TF_B-101"},
        {2, 1, 13*60+30, 17*60+20, "TF_B-101"}
    }},
    {"BMT303", 3, 4, 2, {
        {1, 2, 14*60+30, 18*60+20, "TF_BM_Bil_Lab6"},
        {2, 0, 13*60+30, 17*60+20, "TF_BM_Bil_Lab6"}
    }},
    {"BMT313", 3, 5, 3, {
        {1, 1,  8*60+30, 12*60+20, "TF_B-15"},
        {2, 3,  8*60+30, 12*60+20, "TF_B-01"},
        {3, 4, 13*60+30, 17*60+20, "TF_B-06"}
    }},
    {"BMT315", 3, 4, 2, {
        {1, 1, 13*60+30, 17*60+20, "TF_BM_Samsung_Lab"},
        {2, 2, 14*60+30, 18*60+20, "TF_BM_Samsung_Lab"}
    }},
    {"BMT305", 3, 4, 2, {
        {1, 3, 13*60+30, 16*60+20, "TF_B-101"},
        {2, 2,  9*60+30, 12*60+20, "TF_B-101"}
    }},
    {"BMT317", 3, 5, 2, {
        {1, 3,  9*60+30, 12*60+20, "TF_B-06"},
        {2, 3, 13*60+30, 16*60+20, "TF_BM_Bil_Lab6"}
    }},
    {"ISG301", 3, 2, 2, {
        {1, 1, 19*60+30, 21*60+20, "TF_B-203"},
        {2, 2, 19*60+30, 21*60+20, "TF_B-203"}
    }}
};

/* 1., 2. ve 4. siniflar icin ornek akademik ders cizelgeleri */
static const CatalogCourse g_grade1_catalog[] = {
    {"BMT101", 1, 6, 2, {{1, 0, 8*60+30, 12*60+20, "TF_B-101"}, {2, 1, 8*60+30, 12*60+20, "TF_B-101"}}},
    {"MAT101", 1, 6, 2, {{1, 0, 13*60+30, 16*60+20, "TF_A106"}, {2, 2, 9*60+30, 12*60+20, "TF_A106"}}},
    {"FIZ101", 1, 5, 2, {{1, 1, 13*60+30, 16*60+20, "TF_B-15"},  {2, 3, 9*60+30, 12*60+20, "TF_B-15"}}},
    {"BMT103", 1, 5, 2, {{1, 2, 13*60+30, 17*60+20, "TF_BM_Bil_Lab6"}, {2, 3, 13*60+30, 17*60+20, "TF_BM_Bil_Lab6"}}},
    {"ENG101", 1, 4, 2, {{1, 4, 8*60+30, 11*60+20, "TF_A107"},  {2, 1, 8*60+30, 11*60+20, "TF_A107"}}},
    {"TRK101", 1, 4, 2, {{1, 4, 13*60+30, 15*60+20, "TF_B-06"}, {2, 2, 17*60+30, 19*60+20, "TF_B-06"}}}
};

static const CatalogCourse g_grade2_catalog[] = {
    {"BMT201", 2, 5, 2, {{1, 0, 9*60+30, 12*60+20, "TF_B-101"}, {2, 2, 9*60+30, 12*60+20, "TF_B-101"}}},
    {"BMT203", 2, 5, 2, {{1, 0, 13*60+30, 17*60+20, "TF_BM_Bil_Lab6"}, {2, 1, 13*60+30, 17*60+20, "TF_BM_Bil_Lab6"}}},
    {"BMT205", 2, 5, 2, {{1, 1, 9*60+30, 12*60+20, "TF_B-15"},  {2, 3, 9*60+30, 12*60+20, "TF_B-15"}}},
    {"BMT207", 2, 5, 2, {{1, 2, 13*60+30, 16*60+20, "TF_B-01"}, {2, 3, 13*60+30, 16*60+20, "TF_B-01"}}},
    {"MAT201", 2, 5, 2, {{1, 3, 9*60+30, 12*60+20, "TF_A106"},  {2, 4, 9*60+30, 12*60+20, "TF_A106"}}},
    {"BMT209", 2, 5, 2, {{1, 4, 13*60+30, 16*60+20, "TF_B-06"}, {2, 1, 13*60+30, 16*60+20, "TF_B-06"}}}
};

static const CatalogCourse g_grade4_catalog[] = {
    {"BMT401", 4, 6, 2, {{1, 0, 9*60+30, 12*60+20, "TF_B-101"}, {2, 1, 9*60+30, 12*60+20, "TF_B-101"}}},
    {"BMT403", 4, 5, 2, {{1, 0, 13*60+30, 16*60+20, "TF_BM_Samsung_Lab"}, {2, 2, 13*60+30, 16*60+20, "TF_BM_Samsung_Lab"}}},
    {"BMT405", 4, 5, 2, {{1, 1, 13*60+30, 16*60+20, "TF_B-15"}, {2, 3, 13*60+30, 16*60+20, "TF_B-15"}}},
    {"BMT407", 4, 5, 2, {{1, 2, 9*60+30, 12*60+20, "TF_B-01"},  {2, 3, 9*60+30, 12*60+20, "TF_B-01"}}},
    {"BMT409", 4, 5, 2, {{1, 3, 13*60+30, 16*60+20, "TF_B-06"}, {2, 4, 9*60+30, 12*60+20, "TF_B-06"}}},
    {"BMT499", 4, 4, 2, {{1, 4, 13*60+30, 16*60+20, "TF_BM_Bil_Lab6"}, {2, 2, 16*60+30, 19*60+20, "TF_BM_Bil_Lab6"}}}
};

typedef struct {
    const CatalogCourse *courses;
    int n_courses;
    int ects_limit;
    int cur_pick[16];     /* -1 = secilmedi, >=0 = section index */
    int best_pick[16];
    int best_count;
    int best_ects;
    int best_days;
    int full_solutions;
} WeeklyBtCtx;

static int sections_overlap(const CatalogSection *a, const CatalogSection *b) {
    return (a->day == b->day && a->start_min < b->end_min && b->start_min < a->end_min);
}

static int count_distinct_days(const WeeklyBtCtx *ctx, const int *pick) {
    int mask = 0;
    for (int i = 0; i < ctx->n_courses; ++i) {
        if (pick[i] >= 0) {
            mask |= (1 << ctx->courses[i].sections[pick[i]].day);
        }
    }
    int cnt = 0;
    for (int d = 0; d < 5; ++d) {
        if (mask & (1 << d)) cnt++;
    }
    return cnt;
}

static void weekly_bt_dfs(WeeklyBtCtx *ctx, int idx, int cur_cnt, int cur_ects) {
    if (idx == ctx->n_courses) {
        int days = count_distinct_days(ctx, ctx->cur_pick);
        if (cur_cnt == ctx->n_courses) {
            ctx->full_solutions++;
        }
        int is_better = 0;
        if (cur_cnt > ctx->best_count) is_better = 1;
        else if (cur_cnt == ctx->best_count && cur_ects > ctx->best_ects) is_better = 1;
        else if (cur_cnt == ctx->best_count && cur_ects == ctx->best_ects && days < ctx->best_days) is_better = 1;

        if (is_better) {
            ctx->best_count = cur_cnt;
            ctx->best_ects = cur_ects;
            ctx->best_days = days;
            memcpy(ctx->best_pick, ctx->cur_pick, (size_t)ctx->n_courses * sizeof(int));
        }
        return;
    }

    /* Budama: kalan derslerin hepsi eklense bile best_count gecilemiyorsa dur */
    if (cur_cnt + (ctx->n_courses - idx) < ctx->best_count) {
        return;
    }

    const CatalogCourse *crs = &ctx->courses[idx];

    /* 1. Bu dersi AKTS limitini asmadan uygun subelerinden biriyle almayi dene */
    if (cur_ects + crs->ects <= ctx->ects_limit) {
        for (int s = 0; s < crs->section_count; ++s) {
            const CatalogSection *cand = &crs->sections[s];
            int conflict = 0;
            for (int prev = 0; prev < idx; ++prev) {
                if (ctx->cur_pick[prev] >= 0) {
                    const CatalogSection *ps = &ctx->courses[prev].sections[ctx->cur_pick[prev]];
                    if (sections_overlap(cand, ps)) {
                        conflict = 1;
                        break;
                    }
                }
            }
            if (!conflict) {
                ctx->cur_pick[idx] = s;
                weekly_bt_dfs(ctx, idx + 1, cur_cnt + 1, cur_ects + crs->ects);
                ctx->cur_pick[idx] = -1;
            }
        }
    }

    /* 2. Bu dersi atla (AKTS yetersizse veya tum subeleri cakisiyorsa en cok dersi bulmak icin) */
    ctx->cur_pick[idx] = -1;
    weekly_bt_dfs(ctx, idx + 1, cur_cnt, cur_ects);
}

void run_academic_weekly_planner(int grade_level, int ects_limit) {
    static const char *day_names[5] = {"Pazartesi", "Sali", "Carsamba", "Persembe", "Cuma"};
    const CatalogCourse *cat = NULL;
    int n_courses = 0;
    const char *title = "";

    if (grade_level == 1) {
        cat = g_grade1_catalog;
        n_courses = (int)(sizeof(g_grade1_catalog) / sizeof(g_grade1_catalog[0]));
        title = "1. Sinif Akademik Ders Programi";
    } else if (grade_level == 2) {
        cat = g_grade2_catalog;
        n_courses = (int)(sizeof(g_grade2_catalog) / sizeof(g_grade2_catalog[0]));
        title = "2. Sinif Akademik Ders Programi";
    } else if (grade_level == 3) {
        cat = g_grade3_catalog;
        n_courses = (int)(sizeof(g_grade3_catalog) / sizeof(g_grade3_catalog[0]));
        title = "3. Sinif (2026-2027 Guz M.T.O.K. Gercek Program)";
    } else {
        cat = g_grade4_catalog;
        n_courses = (int)(sizeof(g_grade4_catalog) / sizeof(g_grade4_catalog[0]));
        title = "4. Sinif Akademik Ders Programi";
    }

    WeeklyBtCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.courses = cat;
    ctx.n_courses = n_courses;
    ctx.ects_limit = ects_limit;
    ctx.best_days = 99;
    for (int i = 0; i < 16; ++i) {
        ctx.cur_pick[i] = -1;
        ctx.best_pick[i] = -1;
    }

    double t0 = get_time_ms();
    weekly_bt_dfs(&ctx, 0, 0, 0);
    double t1 = get_time_ms();

    printf("\n================================================================================\n");
    printf("  OTOMATIK CAKISMASIZ HAFTALIK DERS PROGRAMI — %s\n", title);
    printf("================================================================================\n");
    printf("  Secilen Ders: %d / %d | Toplam AKTS: %d / %d | Okul Gunu: %d gun\n",
           ctx.best_count, n_courses, ctx.best_ects, ects_limit, ctx.best_days);
    printf("  Algoritma: Backtracking | Bulunan Tam Cakismasiz Kombinasyon: %d | Sure: %.3f ms\n",
           ctx.full_solutions, t1 - t0);
    printf("--------------------------------------------------------------------------------\n");
    printf("  %-11s %-13s %-10s %-8s %-20s %-5s\n",
           "Gun", "Saat Araligi", "Ders Kodu", "Sube", "Derslik", "AKTS");
    printf("--------------------------------------------------------------------------------\n");

    int order[16];
    int keys[16];
    int out_n = 0;
    for (int i = 0; i < n_courses; ++i) {
        if (ctx.best_pick[i] >= 0) {
            const CatalogSection *sec = &cat[i].sections[ctx.best_pick[i]];
            order[out_n] = i;
            keys[i] = sec->day * 1500 + sec->start_min;
            out_n++;
        }
    }
    merge_sort_int_by_key(order, out_n, keys, 0);

    for (int i = 0; i < out_n; ++i) {
        int c_idx = order[i];
        const CatalogCourse *crs = &cat[c_idx];
        const CatalogSection *sec = &crs->sections[ctx.best_pick[c_idx]];
        printf("  %-11s %02d:%02d - %02d:%02d %-10s Sube-%-3d %-20s %-5d\n",
               day_names[sec->day],
               sec->start_min / 60, sec->start_min % 60,
               sec->end_min / 60, sec->end_min % 60,
               crs->code, sec->section_no, sec->room_code, crs->ects);
    }
    printf("--------------------------------------------------------------------------------\n");

    if (ctx.best_count < n_courses) {
        printf("  Not: AKTS siniri (%d) nedeniyle alinmayan dersler: ", ects_limit);
        int first = 1;
        for (int i = 0; i < n_courses; ++i) {
            if (ctx.best_pick[i] < 0) {
                printf("%s%s(%d AKTS)", first ? "" : ", ", cat[i].code, cat[i].ects);
                first = 0;
            }
        }
        printf("\n");
    }
}

/* =========================================================================
 * Sentetik Veri Uretici (100 - 50.000 Kayit)
 * ========================================================================= */
Dataset *generate_synthetic_dataset(int target_enrollments, const Config *cfg) {
    uint32_t rng = cfg->seed ^ (uint32_t)(target_enrollments * 2654435761U);

    Dataset *ds = (Dataset *)xcalloc(1, sizeof(Dataset));
    ds->target_enrollments = target_enrollments;

    if (target_enrollments <= 150) {
        ds->course_count = 16;
        ds->student_count = 28;
        ds->room_count = 6;
        ds->instructor_count = 7;
    } else if (target_enrollments <= 1200) {
        ds->course_count = 48;
        ds->student_count = 240;
        ds->room_count = 12;
        ds->instructor_count = 16;
    } else if (target_enrollments <= 6000) {
        ds->course_count = 110;
        ds->student_count = 1150;
        ds->room_count = 22;
        ds->instructor_count = 32;
    } else if (target_enrollments <= 12000) {
        ds->course_count = 180;
        ds->student_count = 2300;
        ds->room_count = 32;
        ds->instructor_count = 48;
    } else {
        ds->course_count = 320;
        ds->student_count = 11000;
        ds->room_count = 56;
        ds->instructor_count = 80;
    }

    ds->courses = (Course *)xcalloc((size_t)ds->course_count, sizeof(Course));
    ds->sections = (Section *)xcalloc((size_t)(ds->course_count * MAX_SECTIONS_PER_C), sizeof(Section));
    ds->students = (Student *)xcalloc((size_t)ds->student_count, sizeof(Student));
    ds->rooms = (Room *)xcalloc((size_t)ds->room_count, sizeof(Room));

    /* Derslikler (cesitli kapasiteler: kucuk sinif + orta sinif + buyuk amfi) */
    const int room_caps[6] = {40, 55, 75, 100, 140, 220};
    for (int r = 0; r < ds->room_count; ++r) {
        ds->rooms[r].room_id = r;
        int cap = room_caps[r % 6];
        ds->rooms[r].capacity = cap;
        if (cap >= 140) {
            snprintf(ds->rooms[r].name, MAX_NAME_LEN, "Amfi-%d", r + 1);
        } else {
            snprintf(ds->rooms[r].name, MAX_NAME_LEN, "D-%d", 101 + r);
        }
    }

    /* Dersler ve subeleri */
    const int durations[4] = {45, 60, 90, 120};
    const int ects_opts[4] = {3, 4, 5, 6};
    const int lec_starts[6] = {9 * 60, 10 * 60, 11 * 60, 13 * 60, 14 * 60, 15 * 60};
    int sec_idx = 0;

    for (int c = 0; c < ds->course_count; ++c) {
        Course *crs = &ds->courses[c];
        crs->course_id = c;
        crs->grade_level = (c % 4) + 1;
        snprintf(crs->code, MAX_CODE_LEN, "BMT%d%02d", crs->grade_level, (c / 4) + 1);
        snprintf(crs->name, MAX_NAME_LEN, "Bilgisayar Muh. Dersi %d", c + 1);
        crs->ects = ects_opts[rng_range(&rng, 0, 3)];
        crs->exam_duration_min = durations[rng_range(&rng, 0, 3)];
        crs->instructor_id = rng_range(&rng, 0, ds->instructor_count - 1);

        int n_sec = (target_enrollments <= 150) ? rng_range(&rng, 1, 2) : rng_range(&rng, 2, 3);
        crs->section_count = n_sec;
        int avg_per_course = (target_enrollments / ds->course_count) + 30;
        int per_sec_quota = (avg_per_course / n_sec) + 25;
        if (per_sec_quota < 25) per_sec_quota = 25;

        for (int s = 0; s < n_sec; ++s) {
            Section *sec = &ds->sections[sec_idx];
            sec->section_id = sec_idx;
            sec->course_id = c;
            sec->section_no = s + 1;
            sec->quota = per_sec_quota;
            sec->enrolled_count = 0;
            sec->lecture_day = (c + s * 2) % 5;
            /* Subelerden biri sabah biri ogleden sonra olsun ki kriter secimi anlamli calissin */
            int slot_pick = (s % 2 == 0) ? rng_range(&rng, 0, 2) : rng_range(&rng, 3, 5);
            sec->lecture_start_min = lec_starts[slot_pick];
            sec->lecture_end_min = sec->lecture_start_min + 90;
            crs->section_ids[s] = sec_idx;
            sec_idx++;
        }
    }
    ds->section_count = sec_idx;

    /* Ogrenciler (student_no artan sirada -> Binary Search dogrudan calisir) */
    for (int st = 0; st < ds->student_count; ++st) {
        ds->students[st].student_id = st;
        ds->students[st].student_no = 2300000LL + st + 1;
        ds->students[st].grade_level = (st % 4) + 1;
        ds->students[st].ects_limit = cfg->default_ects_limit;
        ds->students[st].current_ects = 0;
        int p = rng_range(&rng, 0, 9);
        if (p < 6) ds->students[st].pref = CRIT_ANY_TIME;
        else if (p < 8) ds->students[st].pref = CRIT_MORNING_ONLY;
        else ds->students[st].pref = CRIT_AFTERNOON_ONLY;
    }

    /* Hedef enrollment sayisina ulasana kadar ogrenci ders secimi simule et */
    int attempts = 0;
    int max_attempts = target_enrollments * 15 + 1000;
    while (ds->actual_enrollments < target_enrollments && attempts < max_attempts) {
        attempts++;
        int st_idx = rng_range(&rng, 0, ds->student_count - 1);
        const Student *st = &ds->students[st_idx];
        if (st->enrolled_count >= MAX_STUDENT_COURSES || st->current_ects >= st->ects_limit - 2) {
            continue;
        }

        /* %75 kendi sinif duzeyinden ders sec, %25 ortak/farkli sinif dersi sec (gercekci cakisma) */
        int c_idx = rng_range(&rng, 0, ds->course_count - 1);
        if (rng_range(&rng, 0, 99) < 75) {
            for (int k = 0; k < 5; ++k) {
                int cand = rng_range(&rng, 0, ds->course_count - 1);
                if (ds->courses[cand].grade_level == st->grade_level) {
                    c_idx = cand;
                    break;
                }
            }
        }
        const Course *crs = &ds->courses[c_idx];
        int sec_pick = crs->section_ids[rng_range(&rng, 0, crs->section_count - 1)];
        try_enroll_student_section(ds, st_idx, sec_pick, 0, NULL, 0);
    }

    /* Cok sikisik durumda kalan kayitlari manuel esnek kuralla tamamla */
    attempts = 0;
    while (ds->actual_enrollments < target_enrollments && attempts < max_attempts) {
        attempts++;
        int st_idx = rng_range(&rng, 0, ds->student_count - 1);
        int sec_pick = rng_range(&rng, 0, ds->section_count - 1);
        try_enroll_student_section(ds, st_idx, sec_pick, 1, NULL, 0);
    }

    return ds;
}

/* Kucuk olcekli Backtracking/Branch-and-Bound kiyaslamasi icin ilk max_courses dersi cikar */
Dataset *extract_course_subset(const Dataset *src, int max_courses, const Config *cfg) {
    (void)cfg;
    int V = (max_courses < src->course_count) ? max_courses : src->course_count;
    Dataset *sub = (Dataset *)xcalloc(1, sizeof(Dataset));
    sub->course_count = V;
    sub->room_count = src->room_count;
    sub->instructor_count = src->instructor_count;

    sub->courses = (Course *)xcalloc((size_t)V, sizeof(Course));
    sub->rooms = (Room *)xmalloc((size_t)sub->room_count * sizeof(Room));
    memcpy(sub->rooms, src->rooms, (size_t)sub->room_count * sizeof(Room));

    int total_sec = 0;
    for (int c = 0; c < V; ++c) {
        sub->courses[c] = src->courses[c];
        sub->courses[c].total_enrolled = 0;
        total_sec += sub->courses[c].section_count;
    }

    sub->section_count = total_sec;
    sub->sections = (Section *)xcalloc((size_t)total_sec, sizeof(Section));
    int *sec_map = (int *)xmalloc((size_t)src->section_count * sizeof(int));
    for (int i = 0; i < src->section_count; ++i) sec_map[i] = -1;

    int cur_sec = 0;
    for (int c = 0; c < V; ++c) {
        for (int s = 0; s < sub->courses[c].section_count; ++s) {
            int old_sid = src->courses[c].section_ids[s];
            sub->sections[cur_sec] = src->sections[old_sid];
            sub->sections[cur_sec].section_id = cur_sec;
            sub->sections[cur_sec].enrolled_count = 0;
            sub->courses[c].section_ids[s] = cur_sec;
            sec_map[old_sid] = cur_sec;
            cur_sec++;
        }
    }

    /* En az 1 dersi ilk V icinde olan ogrencileri kopyala */
    int kept_students = 0;
    for (int st = 0; st < src->student_count; ++st) {
        const Student *s = &src->students[st];
        for (int i = 0; i < s->enrolled_count; ++i) {
            if (s->enrolled_course_ids[i] < V) {
                kept_students++;
                break;
            }
        }
    }

    sub->student_count = kept_students;
    sub->students = (Student *)xcalloc((size_t)(kept_students > 0 ? kept_students : 1), sizeof(Student));
    int out_st = 0;
    for (int st = 0; st < src->student_count; ++st) {
        const Student *s = &src->students[st];
        int has_any = 0;
        for (int i = 0; i < s->enrolled_count; ++i) {
            if (s->enrolled_course_ids[i] < V) {
                has_any = 1;
                break;
            }
        }
        if (!has_any) continue;
        Student *ns = &sub->students[out_st++];
        *ns = *s;
        ns->student_id = out_st - 1;
        ns->enrolled_count = 0;
        ns->current_ects = 0;
        for (int i = 0; i < s->enrolled_count; ++i) {
            int cid = s->enrolled_course_ids[i];
            if (cid < V) {
                int new_sid = sec_map[s->enrolled_section_ids[i]];
                ns->enrolled_course_ids[ns->enrolled_count] = cid;
                ns->enrolled_section_ids[ns->enrolled_count] = new_sid;
                ns->enrolled_count++;
                ns->current_ects += sub->courses[cid].ects;
                sub->sections[new_sid].enrolled_count++;
                sub->courses[cid].total_enrolled++;
                sub->actual_enrollments++;
            }
        }
    }
    sub->target_enrollments = sub->actual_enrollments;
    xfree(sec_map);
    return sub;
}

void free_dataset(Dataset *ds) {
    if (!ds) return;
    xfree(ds->courses);
    xfree(ds->sections);
    xfree(ds->students);
    xfree(ds->rooms);
    xfree(ds);
}

/* =========================================================================
 * Cakisma Grafi Olusturucu (Hashing ile O(1) cift tekillestirme)
 * ========================================================================= */
ConflictGraph *build_conflict_graph(const Dataset *ds) {
    int V = ds->course_count;
    ConflictGraph *g = (ConflictGraph *)xcalloc(1, sizeof(ConflictGraph));
    g->course_count = V;
    g->adj = (AdjNode **)xcalloc((size_t)V, sizeof(AdjNode *));
    g->degrees = (int *)xcalloc((size_t)V, sizeof(int));

    if (V <= 2000) {
        g->adj_matrix = (unsigned char *)xcalloc((size_t)V * (size_t)V, sizeof(unsigned char));
    }

    size_t est_pairs = (size_t)ds->student_count * 10 + 64;
    HashTable *pair_ht = ht_create(est_pairs);

    for (int st = 0; st < ds->student_count; ++st) {
        const Student *s = &ds->students[st];
        for (int i = 0; i < s->enrolled_count; ++i) {
            int u = s->enrolled_course_ids[i];
            for (int j = i + 1; j < s->enrolled_count; ++j) {
                int v = s->enrolled_course_ids[j];
                uint64_t key = hash_pair_key(u, v);
                int prev_cnt = 0;
                if (ht_find(pair_ht, key, &prev_cnt)) {
                    ht_insert(pair_ht, key, prev_cnt + 1);
                } else {
                    ht_insert(pair_ht, key, 1);

                    AdjNode *n1 = (AdjNode *)xmalloc(sizeof(AdjNode));
                    n1->neighbor_course_id = v;
                    n1->shared_students = 1;
                    n1->next = g->adj[u];
                    g->adj[u] = n1;
                    g->degrees[u]++;

                    AdjNode *n2 = (AdjNode *)xmalloc(sizeof(AdjNode));
                    n2->neighbor_course_id = u;
                    n2->shared_students = 1;
                    n2->next = g->adj[v];
                    g->adj[v] = n2;
                    g->degrees[v]++;

                    if (g->adj_matrix) {
                        g->adj_matrix[(size_t)u * V + v] = 1;
                        g->adj_matrix[(size_t)v * V + u] = 1;
                    }
                }
            }
        }
    }

    ht_destroy(pair_ht);
    return g;
}

void free_conflict_graph(ConflictGraph *g) {
    if (!g) return;
    for (int i = 0; i < g->course_count; ++i) {
        AdjNode *cur = g->adj[i];
        while (cur) {
            AdjNode *nxt = cur->next;
            xfree(cur);
            cur = nxt;
        }
    }
    xfree(g->adj);
    xfree(g->degrees);
    xfree(g->adj_matrix);
    xfree(g);
}

int graph_has_edge(const ConflictGraph *g, int u, int v) {
    if (u == v) return 0;
    if (g->adj_matrix) {
        return g->adj_matrix[(size_t)u * g->course_count + v] != 0;
    }
    AdjNode *cur = g->adj[u];
    while (cur) {
        if (cur->neighbor_course_id == v) return 1;
        cur = cur->next;
    }
    return 0;
}

/* =========================================================================
 * Takvim Dogrulayici (ScheduleValidator - Hard & Soft Metrikler)
 * ========================================================================= */
typedef struct {
    int start_min;
    int end_min;
    int course_id;
} RoomEvent;

ValidationReport validate_schedule(const Dataset *ds, const ConflictGraph *g,
                                   const Config *cfg, const ExamAssignment *assignments) {
    (void)g;
    ValidationReport rep;
    memset(&rep, 0, sizeof(rep));
    int V = ds->course_count;

    int grade_day_counts[MAX_DAYS][MAX_GRADES];
    memset(grade_day_counts, 0, sizeof(grade_day_counts));

    long total_assigned_seats = 0;
    long total_students_placed = 0;

    /* 1. Ders bazli kontroller: Kapasite, ogle arasi, pencere, sinif-gun limiti */
    for (int c = 0; c < V; ++c) {
        const ExamAssignment *ea = &assignments[c];
        const Course *crs = &ds->courses[c];

        if (ea->day < 0 || ea->day >= MAX_DAYS ||
            ea->start_min < cfg->day_start_min ||
            ea->end_min > cfg->day_end_min ||
            (ea->start_min < cfg->lunch_end_min && ea->end_min > cfg->lunch_start_min)) {
            rep.lunch_or_window_violations++;
        }

        if (ea->day >= 0 && ea->day < MAX_DAYS) {
            int gr = crs->grade_level - 1;
            if (gr >= 0 && gr < MAX_GRADES) {
                grade_day_counts[ea->day][gr]++;
            }
        }

        int cap_sum = 0;
        for (int r = 0; r < ea->room_count; ++r) {
            int rid = ea->room_ids[r];
            if (rid >= 0 && rid < ds->room_count) {
                cap_sum += ds->rooms[rid].capacity;
            }
        }
        if (cap_sum < crs->total_enrolled) {
            rep.room_capacity_violations++;
        }
        total_assigned_seats += cap_sum;
        total_students_placed += crs->total_enrolled;
    }

    for (int d = 0; d < MAX_DAYS; ++d) {
        for (int gr = 0; gr < MAX_GRADES; ++gr) {
            if (grade_day_counts[d][gr] > cfg->max_exams_per_grade_day) {
                rep.grade_daily_limit_violations +=
                    (grade_day_counts[d][gr] - cfg->max_exams_per_grade_day);
            }
        }
    }

    /* 2. Derslik bazli 30 dk ara kontrolu */
    RoomEvent *events = (RoomEvent *)xmalloc((size_t)(V + 1) * sizeof(RoomEvent));
    for (int r = 0; r < ds->room_count; ++r) {
        for (int d = 0; d < MAX_DAYS; ++d) {
            int ev_cnt = 0;
            for (int c = 0; c < V; ++c) {
                const ExamAssignment *ea = &assignments[c];
                if (ea->day != d) continue;
                for (int k = 0; k < ea->room_count; ++k) {
                    if (ea->room_ids[k] == r) {
                        events[ev_cnt].start_min = ea->start_min;
                        events[ev_cnt].end_min = ea->end_min;
                        events[ev_cnt].course_id = c;
                        ev_cnt++;
                        break;
                    }
                }
            }
            /* Basit insertion sort (gunluk tek derslikte az sayida sinav var) */
            for (int i = 1; i < ev_cnt; ++i) {
                RoomEvent key = events[i];
                int j = i - 1;
                while (j >= 0 && events[j].start_min > key.start_min) {
                    events[j + 1] = events[j];
                    j--;
                }
                events[j + 1] = key;
            }
            for (int i = 1; i < ev_cnt; ++i) {
                if (events[i].start_min < events[i - 1].end_min + cfg->room_break_min) {
                    rep.room_break_violations++;
                }
            }
        }
    }
    xfree(events);

    /* 3. Ogrenci cakismalari (Hard) + Ogrenci 30 dk ara hedefi (Soft) */
    for (int st = 0; st < ds->student_count; ++st) {
        const Student *s = &ds->students[st];
        for (int i = 0; i < s->enrolled_count; ++i) {
            const ExamAssignment *ea1 = &assignments[s->enrolled_course_ids[i]];
            for (int j = i + 1; j < s->enrolled_count; ++j) {
                const ExamAssignment *ea2 = &assignments[s->enrolled_course_ids[j]];
                if (ea1->day != ea2->day) continue;

                if (ea1->start_min < ea2->end_min && ea2->start_min < ea1->end_min) {
                    rep.student_overlap_violations++;
                } else {
                    rep.soft_student_pairs_checked++;
                    int gap = (ea1->end_min <= ea2->start_min)
                                  ? (ea2->start_min - ea1->end_min)
                                  : (ea1->start_min - ea2->end_min);
                    if (gap < cfg->student_break_min) {
                        rep.soft_student_break_misses++;
                    }
                }
            }
        }
    }

    /* 4. Ogretim uyesi farkli ders cakismasi (Soft kural) */
    for (int i = 0; i < V; ++i) {
        for (int j = i + 1; j < V; ++j) {
            if (ds->courses[i].instructor_id != ds->courses[j].instructor_id) continue;
            if (assignments[i].day == assignments[j].day &&
                assignments[i].start_min < assignments[j].end_min &&
                assignments[j].start_min < assignments[i].end_min) {
                rep.soft_instructor_conflicts++;
            }
        }
    }

    rep.total_violations = rep.student_overlap_violations +
                           rep.room_capacity_violations +
                           rep.room_break_violations +
                           rep.lunch_or_window_violations +
                           rep.grade_daily_limit_violations;

    if (total_assigned_seats > 0) {
        rep.avg_room_utilization_pct =
            ((double)total_students_placed * 100.0) / (double)total_assigned_seats;
    }
    return rep;
}

void free_schedule_result(ScheduleResult *res) {
    if (!res) return;
    xfree(res->assignments);
    res->assignments = NULL;
}

/* =========================================================================
 * Yazdirma ve Sorgulama Ekranlari (Binary Search Destekli)
 * ========================================================================= */
static void fmt_min(int m, char *buf, size_t len) {
    if (m < 0) m = 0;
    int hh = (m / 60) % 24;
    int mm = m % 60;
    snprintf(buf, len, "%02d:%02d", hh, mm);
}

void print_schedule_table(const Dataset *ds, const ScheduleResult *res, int max_rows) {
    if (!res || !res->assignments) {
        printf("Henuz olusturulmus bir takvim yok.\n");
        return;
    }

    ExamAssignment *sorted = (ExamAssignment *)xmalloc((size_t)res->course_count * sizeof(ExamAssignment));
    memcpy(sorted, res->assignments, (size_t)res->course_count * sizeof(ExamAssignment));
    merge_sort_assignments(sorted, res->course_count);

    printf("\n=== SINAV TAKVIMI (%s) ===\n", res->solver_name);
    printf("%-6s %-13s %-5s %-10s %-5s %-6s %-s\n",
           "Gun", "Saat Araligi", "Sure", "Ders Kodu", "Snf", "Ogr.", "Derslikler (Kapasite / Pay)");
    printf("-------------------------------------------------------------------------------------\n");

    int shown = (max_rows > 0 && max_rows < res->course_count) ? max_rows : res->course_count;
    char t1[16], t2[16];
    for (int i = 0; i < shown; ++i) {
        const ExamAssignment *ea = &sorted[i];
        const Course *crs = &ds->courses[ea->course_id];
        fmt_min(ea->start_min, t1, sizeof(t1));
        fmt_min(ea->end_min, t2, sizeof(t2));
        printf("Gun-%-2d %s - %s %-3ddk %-10s %-5d %-6d ",
               ea->day + 1, t1, t2, crs->exam_duration_min,
               crs->code, crs->grade_level, crs->total_enrolled);
        for (int r = 0; r < ea->room_count; ++r) {
            const Room *rm = &ds->rooms[ea->room_ids[r]];
            printf("%s(%d/%d)%s", rm->name, ea->room_allocations[r], rm->capacity,
                   (r + 1 < ea->room_count) ? ", " : "");
        }
        printf("\n");
    }
    if (shown < res->course_count) {
        printf("... (%d ders daha var, tamamini gormek icin 0 girin)\n", res->course_count - shown);
    }
    printf("-------------------------------------------------------------------------------------\n");
    printf("Ozet: %d ders | %d oturum(renk) | %d gun | Sure: %.3f ms | Peak RAM: %.2f KB\n",
           res->course_count, res->colors_used, res->days_used,
           res->elapsed_ms, (double)res->peak_memory_bytes / 1024.0);
    printf("Dogrulama -> Hard Ihlal: %d | Soft Hoca Cakismasi: %d | Soft Ogrenci <30dk: %d/%d | Doluluk: %.1f%%\n",
           res->report.total_violations, res->report.soft_instructor_conflicts,
           res->report.soft_student_break_misses, res->report.soft_student_pairs_checked,
           res->report.avg_room_utilization_pct);

    xfree(sorted);
}

void print_student_schedule(const Dataset *ds, const ScheduleResult *res, long long student_no) {
    if (!res || !res->assignments) {
        printf("Once bir sinav takvimi olusturun.\n");
        return;
    }
    int idx = binary_search_student_by_no(ds, student_no);
    if (idx < 0) {
        printf("Ogrenci bulunamadi (Ogrenci No: %lld).\n", student_no);
        return;
    }
    const Student *st = &ds->students[idx];
    printf("\n--- Ogrenci No: %lld (Sinif: %d, AKTS: %d/%d, Ders: %d) ---\n",
           st->student_no, st->grade_level, st->current_ects, st->ects_limit, st->enrolled_count);
    if (st->enrolled_count == 0) {
        printf("  Bu ogrencinin henuz kayitli dersi yok. [2] ile ders ekleyebilirsiniz.\n");
        return;
    }

    ExamAssignment *list = (ExamAssignment *)xmalloc((size_t)(st->enrolled_count + 1) * sizeof(ExamAssignment));
    for (int i = 0; i < st->enrolled_count; ++i) {
        list[i] = res->assignments[st->enrolled_course_ids[i]];
    }
    merge_sort_assignments(list, st->enrolled_count);

    char t1[16], t2[16];
    for (int i = 0; i < st->enrolled_count; ++i) {
        const ExamAssignment *ea = &list[i];
        const Course *crs = &ds->courses[ea->course_id];
        fmt_min(ea->start_min, t1, sizeof(t1));
        fmt_min(ea->end_min, t2, sizeof(t2));
        printf("  Gun-%-2d %s - %s | %-8s (%3d dk) | Salonlar: ",
               ea->day + 1, t1, t2, crs->code, crs->exam_duration_min);
        for (int r = 0; r < ea->room_count; ++r) {
            printf("%s%s", ds->rooms[ea->room_ids[r]].name, (r + 1 < ea->room_count) ? ", " : "");
        }
        printf("\n");
    }
    xfree(list);
}

void print_course_schedule(const Dataset *ds, const ScheduleResult *res, const char *course_code) {
    if (!res || !res->assignments) {
        printf("Once bir sinav takvimi olusturun.\n");
        return;
    }
    int *sorted_idx = (int *)xmalloc((size_t)ds->course_count * sizeof(int));
    for (int i = 0; i < ds->course_count; ++i) sorted_idx[i] = i;
    merge_sort_course_indices_by_code(sorted_idx, ds->course_count, ds);

    int cid = binary_search_course_by_code(sorted_idx, ds->course_count, ds, course_code);
    xfree(sorted_idx);

    if (cid < 0) {
        printf("Ders bulunamadi (%s).\n", course_code);
        return;
    }
    const Course *crs = &ds->courses[cid];
    const ExamAssignment *ea = &res->assignments[cid];
    char t1[16], t2[16];
    fmt_min(ea->start_min, t1, sizeof(t1));
    fmt_min(ea->end_min, t2, sizeof(t2));
    printf("\nDers: %s (%s) | Sinif: %d | Sube sayisi: %d | Toplam Ogr: %d | Sure: %d dk\n",
           crs->code, crs->name, crs->grade_level, crs->section_count,
           crs->total_enrolled, crs->exam_duration_min);
    printf("Sinav Zamani: Gun-%d  %s - %s | Derslikler: ", ea->day + 1, t1, t2);
    for (int r = 0; r < ea->room_count; ++r) {
        const Room *rm = &ds->rooms[ea->room_ids[r]];
        printf("%s(%d/%d)%s", rm->name, ea->room_allocations[r], rm->capacity,
               (r + 1 < ea->room_count) ? ", " : "");
    }
    printf("\n");
}
