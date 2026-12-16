#ifndef PROJECT_H
#define PROJECT_H

#include <stddef.h>
#include <stdint.h>

/* =========================================================================
 * BMT317 - Sure, Kapasite ve Cakisma Kisitli Ders Secimi ve
 *          Sinav Takvimi Optimizasyon Sistemi (Saf C)
 *
 * Kullanilan Algoritmalar (BMT317 Yönergesi Bolum 2 Listesinden):
 *  - Arama         : Binary Search
 *  - Siralama      : Merge Sort, Heap Sort
 *  - Acgozlu       : Interval Partitioning, Greedy Bin Packing Heuristics
 *  - Graf & Diger  : Graph Coloring, Hashing, Backtracking, Branch and Bound
 * ========================================================================= */

#define MAX_CODE_LEN       16
#define MAX_NAME_LEN       48
#define MAX_SECTIONS_PER_C 4
#define MAX_ROOMS_PER_EXAM 8
#define MAX_STUDENT_COURSES 12
#define MAX_DAYS           30
#define MAX_GRADES         4

/* Tercihli ders secimi kriteri (hoca secimi yok, sadece sube/saat kriteri) */
typedef enum {
    CRIT_ANY_TIME = 0,
    CRIT_MORNING_ONLY = 1,
    CRIT_AFTERNOON_ONLY = 2
} SectionTimePreference;

typedef struct {
    int day_start_min;      /* 09:00 -> 540 */
    int lunch_start_min;    /* 12:00 -> 720 */
    int lunch_end_min;      /* 13:00 -> 780 */
    int day_end_min;        /* 17:00 -> 1020 */
    int room_break_min;     /* Hard: 30 dk derslik ara suresi */
    int student_break_min;  /* Soft: 30 dk ogrenci ara suresi hedefi */
    int max_exams_per_grade_day; /* Hard: sinif duzeyi basina gunluk max 3 sinav */
    int default_ects_limit; /* Ornek: 30 AKTS */
    int manual_ects_limit;  /* Manuel ekstra kriterde 40 AKTS */
    unsigned int seed;
} Config;

typedef struct {
    int section_id;
    int course_id;
    int section_no;         /* 1, 2, 3... */
    int quota;
    int enrolled_count;
    int lecture_day;        /* 0..4 (Pzt-Cum) ders secimi cakisma kontrolu icin */
    int lecture_start_min;  /* Ders saati baslangici */
    int lecture_end_min;    /* Ders saati bitisi */
} Section;

typedef struct {
    int course_id;
    char code[MAX_CODE_LEN];
    char name[MAX_NAME_LEN];
    int ects;
    int grade_level;        /* 1..4 */
    int exam_duration_min;  /* 45, 60, 90, 120 */
    int instructor_id;      /* Soft hoca cakismasi icin (ders seciminde secilmez) */
    int total_enrolled;     /* Tum subelerin toplam ogrenci sayisi */
    int section_ids[MAX_SECTIONS_PER_C];
    int section_count;
} Course;

typedef struct {
    int student_id;
    long long student_no;   /* Binary Search sorgusu icin sirali tutulabilir */
    int grade_level;        /* 1..4 */
    int ects_limit;
    int current_ects;
    SectionTimePreference pref;
    int enrolled_course_ids[MAX_STUDENT_COURSES];
    int enrolled_section_ids[MAX_STUDENT_COURSES];
    int enrolled_count;
} Student;

typedef struct {
    int room_id;
    char name[MAX_NAME_LEN];
    int capacity;
} Room;

typedef struct {
    int target_enrollments; /* 100, 1000, 5000, 10000, 50000 */
    int course_count;
    int section_count;
    int student_count;
    int room_count;
    int instructor_count;
    int actual_enrollments;

    Course *courses;
    Section *sections;
    Student *students;
    Room *rooms;
} Dataset;

/* Komsu listesi dugumu (Conflict Graph - sadece hard ogrenci cakismalari) */
typedef struct AdjNode {
    int neighbor_course_id;
    int shared_students;
    struct AdjNode *next;
} AdjNode;

typedef struct {
    int course_count;
    AdjNode **adj;
    int *degrees;
    /* Hizli O(1) komsuluk sorgusu icin bitset / komsuluk matrisi (küçük/orta V icin) */
    unsigned char *adj_matrix;
} ConflictGraph;

/* Tek bir dersin sinav atamasi (tum subeler ayni anda, gerekirse coklu derslikte) */
typedef struct {
    int course_id;
    int color;              /* Graph Coloring oturum numarasi (0..k-1) */
    int day;                /* 0..MAX_DAYS-1 */
    int start_min;          /* Dakika cinsinden baslangic */
    int end_min;            /* Dakika cinsinden bitis */
    int room_ids[MAX_ROOMS_PER_EXAM];
    int room_allocations[MAX_ROOMS_PER_EXAM]; /* Her derslige dusen ogrenci payi */
    int room_count;
} ExamAssignment;

typedef struct {
    int total_violations;
    int student_overlap_violations;
    int room_capacity_violations;
    int room_break_violations;
    int lunch_or_window_violations;
    int grade_daily_limit_violations;

    /* Soft metrikler */
    int soft_student_break_misses;
    int soft_student_pairs_checked;
    int soft_instructor_conflicts;
    double avg_room_utilization_pct;
} ValidationReport;

typedef struct {
    char solver_name[48];
    int course_count;
    int colors_used;
    int days_used;
    double elapsed_ms;
    size_t peak_memory_bytes;
    unsigned long long nodes_explored;
    int optimal_found;
    ExamAssignment *assignments; /* course_count elemanli (course_id sirali) */
    ValidationReport report;
} ScheduleResult;

/* =========================================================================
 * Bellek Takip Araclari (Exact byte-level malloc tracking)
 * ========================================================================= */
void mem_reset_stats(void);
size_t mem_get_current_bytes(void);
size_t mem_get_peak_bytes(void);
void *xmalloc(size_t size);
void *xcalloc(size_t count, size_t size);
void *xrealloc(void *ptr, size_t new_size);
void xfree(void *ptr);

/* Zaman olcumu (milisaniye) */
double get_time_ms(void);

/* =========================================================================
 * Hashing (Acik adresleme tablosu - C'de kendi implementasyonumuz)
 * ========================================================================= */
typedef struct {
    uint64_t *keys;
    int *values;
    unsigned char *used;
    size_t capacity;
    size_t count;
} HashTable;

HashTable *ht_create(size_t initial_capacity);
void ht_destroy(HashTable *ht);
int ht_insert(HashTable *ht, uint64_t key, int value);
int ht_find(const HashTable *ht, uint64_t key, int *out_value);
uint64_t hash_str_key(const char *s);
uint64_t hash_pair_key(int a, int b);

/* =========================================================================
 * core.c - Veri, Ders Secimi, Graf, Siralama, Arama ve Dogrulayici
 * ========================================================================= */
Config default_config(void);
Dataset *generate_synthetic_dataset(int target_enrollments, const Config *cfg);
Dataset *extract_course_subset(const Dataset *src, int max_courses, const Config *cfg);
void free_dataset(Dataset *ds);

/* Ders secimi ve otomatik haftalik ders programi olusturma (Activity Selection / Interval Scheduling) */
int add_or_find_student(Dataset *ds, long long student_no, int grade_level,
                        SectionTimePreference pref, const Config *cfg, int *out_created);
int try_enroll_student_section(Dataset *ds, int student_idx, int section_id,
                               int allow_manual_override, char *reason_buf, size_t reason_len);
int auto_build_student_schedule(Dataset *ds, int student_idx, int preferred_section_no,
                                SectionTimePreference pref, int ects_limit);
void print_student_weekly_program(const Dataset *ds, int student_idx);

/* Cakisma Grafi (Sadece ortak ogrenci cakismalari hard kenar) */
ConflictGraph *build_conflict_graph(const Dataset *ds);
void free_conflict_graph(ConflictGraph *g);
int graph_has_edge(const ConflictGraph *g, int u, int v);

/* Merge Sort (core.c) */
void merge_sort_int_by_key(int *arr, int n, const int *keys, int descending);
void merge_sort_assignments(ExamAssignment *arr, int n);
void merge_sort_course_indices_by_code(int *indices, int n, const Dataset *ds);

/* Binary Search (core.c) */
int binary_search_int(const int *arr, int n, int target);
int binary_search_student_by_no(const Dataset *ds, long long student_no);
int binary_search_course_by_code(const int *sorted_course_indices, int n,
                                 const Dataset *ds, const char *code);

/* Validator & Yardimcilar */
ValidationReport validate_schedule(const Dataset *ds, const ConflictGraph *g,
                                   const Config *cfg, const ExamAssignment *assignments);
void free_schedule_result(ScheduleResult *res);
void print_schedule_table(const Dataset *ds, const ScheduleResult *res, int max_rows);
void print_student_schedule(const Dataset *ds, const ScheduleResult *res, long long student_no);
void print_course_schedule(const Dataset *ds, const ScheduleResult *res, const char *course_code);

/* =========================================================================
 * solver_greedy.c - Acgozlu Graph Coloring + Interval Partitioning +
 *                   Greedy Bin Packing Heuristics
 * ========================================================================= */
int greedy_graph_coloring(const Dataset *ds, const ConflictGraph *g,
                          int *out_colors, int *out_num_colors);

int build_schedule_from_colors(const Dataset *ds, const ConflictGraph *g,
                               const Config *cfg, const int *colors,
                               int num_colors, ExamAssignment *out_assignments);

ScheduleResult solve_greedy_schedule(const Dataset *ds, const ConflictGraph *g, const Config *cfg);

/* =========================================================================
 * solver_exact_bench.c - Backtracking, Branch and Bound, Heap Sort, Benchmark
 * ========================================================================= */
void heap_sort_int_by_key(int *arr, int n, const int *keys, int descending);

ScheduleResult solve_backtracking_schedule(const Dataset *ds, const ConflictGraph *g,
                                           const Config *cfg, double timeout_ms);

ScheduleResult solve_branch_and_bound_schedule(const Dataset *ds, const ConflictGraph *g,
                                               const Config *cfg, double timeout_ms);

void run_full_benchmark_suite(const Config *cfg, const char *csv_path);

#endif /* PROJECT_H */
