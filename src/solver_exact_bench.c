#include "project.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * Heap Sort (Yerinde O(n log n) Siralama - Merge Sort ile Kiyaslama)
 * ========================================================================= */
static void heapify_down(int *arr, int n, int i, const int *keys, int descending) {
    while (1) {
        int extreme = i;
        int left = 2 * i + 1;
        int right = 2 * i + 2;

        if (left < n) {
            /* Azalan siralama icin min-heap (kucuk kok sona atilir -> bas taraf buyuk olur)
               Artan siralama icin max-heap (buyuk kok sona atilir -> bas taraf kucuk olur) */
            int better = descending ? (keys[arr[left]] < keys[arr[extreme]])
                                    : (keys[arr[left]] > keys[arr[extreme]]);
            if (better) extreme = left;
        }
        if (right < n) {
            int better = descending ? (keys[arr[right]] < keys[arr[extreme]])
                                    : (keys[arr[right]] > keys[arr[extreme]]);
            if (better) extreme = right;
        }
        if (extreme == i) break;

        int tmp = arr[i];
        arr[i] = arr[extreme];
        arr[extreme] = tmp;
        i = extreme;
    }
}

void heap_sort_int_by_key(int *arr, int n, const int *keys, int descending) {
    if (n <= 1) return;
    for (int i = n / 2 - 1; i >= 0; --i) {
        heapify_down(arr, n, i, keys, descending);
    }
    for (int i = n - 1; i > 0; --i) {
        int tmp = arr[0];
        arr[0] = arr[i];
        arr[i] = tmp;
        heapify_down(arr, i, 0, keys, descending);
    }
}

/* =========================================================================
 * Backtracking (Graph Coloring - Iteratif Derinlesmeli Kesin Cozum)
 * ========================================================================= */
typedef struct {
    const ConflictGraph *g;
    const int *order;
    int V;
    int target_k;
    int *colors;
    unsigned long long nodes;
    double start_ms;
    double timeout_ms;
    int timed_out;
} BacktrackCtx;

static int bt_can_assign(const ConflictGraph *g, const int *colors, int u, int col) {
    AdjNode *cur = g->adj[u];
    while (cur) {
        if (colors[cur->neighbor_course_id] == col) {
            return 0;
        }
        cur = cur->next;
    }
    return 1;
}

static int bt_search(BacktrackCtx *ctx, int depth, int max_used_color) {
    ctx->nodes++;
    if ((ctx->nodes & 4095ULL) == 0ULL) {
        if (get_time_ms() - ctx->start_ms > ctx->timeout_ms) {
            ctx->timed_out = 1;
            return 0;
        }
    }
    if (ctx->timed_out) return 0;
    if (depth == ctx->V) return 1;

    int u = ctx->order[depth];
    int limit = max_used_color + 1;
    if (limit >= ctx->target_k) limit = ctx->target_k - 1;

    for (int col = 0; col <= limit; ++col) {
        if (bt_can_assign(ctx->g, ctx->colors, u, col)) {
            ctx->colors[u] = col;
            int next_max = (col > max_used_color) ? col : max_used_color;
            if (bt_search(ctx, depth + 1, next_max)) {
                return 1;
            }
            ctx->colors[u] = -1;
            if (ctx->timed_out) return 0;
        }
    }
    return 0;
}

ScheduleResult solve_backtracking_schedule(const Dataset *ds, const ConflictGraph *g,
                                           const Config *cfg, double timeout_ms) {
    ScheduleResult res;
    memset(&res, 0, sizeof(res));
    snprintf(res.solver_name, sizeof(res.solver_name), "Backtracking (Kesin Cozum)");
    res.course_count = ds->course_count;
    res.assignments = (ExamAssignment *)xcalloc((size_t)ds->course_count, sizeof(ExamAssignment));

    mem_reset_stats();
    double t0 = get_time_ms();

    int V = g->course_count;
    int *order = (int *)xmalloc((size_t)V * sizeof(int));
    int *colors = (int *)xmalloc((size_t)V * sizeof(int));
    for (int i = 0; i < V; ++i) {
        order[i] = i;
        colors[i] = -1;
    }
    heap_sort_int_by_key(order, V, g->degrees, 1);

    /* Acgozlu cozum ust siniri belirler ama Backtracking k=1'den itibaren dener */
    int *greedy_cols = (int *)xmalloc((size_t)V * sizeof(int));
    int greedy_k = V;
    greedy_graph_coloring(ds, g, greedy_cols, &greedy_k);

    BacktrackCtx ctx;
    ctx.g = g;
    ctx.order = order;
    ctx.V = V;
    ctx.colors = colors;
    ctx.nodes = 0;
    ctx.start_ms = t0;
    ctx.timeout_ms = timeout_ms;
    ctx.timed_out = 0;

    int solved_k = -1;
    for (int k = 1; k <= greedy_k; ++k) {
        for (int i = 0; i < V; ++i) colors[i] = -1;
        ctx.target_k = k;
        if (bt_search(&ctx, 0, -1)) {
            solved_k = k;
            res.optimal_found = 1;
            break;
        }
        if (ctx.timed_out) {
            break;
        }
    }

    if (solved_k < 0) {
        /* Zaman asiminda acgozlu cozume dus */
        memcpy(colors, greedy_cols, (size_t)V * sizeof(int));
        solved_k = greedy_k;
        res.optimal_found = 0;
    }

    build_schedule_from_colors(ds, g, cfg, colors, solved_k, res.assignments);
    double t1 = get_time_ms();

    res.colors_used = solved_k;
    res.elapsed_ms = t1 - t0;
    res.peak_memory_bytes = mem_get_peak_bytes();
    res.nodes_explored = ctx.nodes;

    int max_day = -1;
    for (int i = 0; i < V; ++i) {
        if (res.assignments[i].day > max_day) max_day = res.assignments[i].day;
    }
    res.days_used = max_day + 1;
    res.report = validate_schedule(ds, g, cfg, res.assignments);

    xfree(greedy_cols);
    xfree(colors);
    xfree(order);
    return res;
}

/* =========================================================================
 * Branch and Bound (Graph Coloring - Alt/Ust Sinir Budamali Kesin Cozum)
 * ========================================================================= */
typedef struct {
    const ConflictGraph *g;
    const int *order;
    int V;
    int lower_bound;
    int best_k;
    int *cur_colors;
    int *best_colors;
    unsigned long long nodes;
    double start_ms;
    double timeout_ms;
    int timed_out;
} BnBCtx;

/* Acgozlu maximal clique ile alt sinir (Lower Bound) bul */
static int compute_clique_lower_bound(const ConflictGraph *g, const int *order_desc) {
    int V = g->course_count;
    int *clique = (int *)xmalloc((size_t)V * sizeof(int));
    int c_size = 0;

    for (int i = 0; i < V; ++i) {
        int u = order_desc[i];
        int ok = 1;
        for (int j = 0; j < c_size; ++j) {
            if (!graph_has_edge(g, u, clique[j])) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            clique[c_size++] = u;
        }
    }
    xfree(clique);
    return (c_size > 0) ? c_size : 1;
}

static void bnb_search(BnBCtx *ctx, int depth, int max_used_color) {
    ctx->nodes++;
    if ((ctx->nodes & 4095ULL) == 0ULL) {
        if (get_time_ms() - ctx->start_ms > ctx->timeout_ms) {
            ctx->timed_out = 1;
            return;
        }
    }
    if (ctx->timed_out || ctx->best_k <= ctx->lower_bound) {
        return;
    }

    /* Budama (Bounding): Simdiden best_k kadar renge ulastiysak daha iyi cozum cikamaz */
    if (max_used_color + 1 >= ctx->best_k) {
        return;
    }

    if (depth == ctx->V) {
        ctx->best_k = max_used_color + 1;
        memcpy(ctx->best_colors, ctx->cur_colors, (size_t)ctx->V * sizeof(int));
        return;
    }

    int u = ctx->order[depth];
    int max_try = max_used_color + 1;
    if (max_try >= ctx->best_k - 1) {
        max_try = ctx->best_k - 2; /* best_k'yi iyilestirecek renk siniri */
    }

    for (int col = 0; col <= max_try; ++col) {
        if (bt_can_assign(ctx->g, ctx->cur_colors, u, col)) {
            ctx->cur_colors[u] = col;
            int next_max = (col > max_used_color) ? col : max_used_color;
            bnb_search(ctx, depth + 1, next_max);
            ctx->cur_colors[u] = -1;
            if (ctx->timed_out || ctx->best_k <= ctx->lower_bound) {
                return;
            }
        }
    }
}

ScheduleResult solve_branch_and_bound_schedule(const Dataset *ds, const ConflictGraph *g,
                                               const Config *cfg, double timeout_ms) {
    ScheduleResult res;
    memset(&res, 0, sizeof(res));
    snprintf(res.solver_name, sizeof(res.solver_name), "Branch and Bound (Budamali Kesin)");
    res.course_count = ds->course_count;
    res.assignments = (ExamAssignment *)xcalloc((size_t)ds->course_count, sizeof(ExamAssignment));

    mem_reset_stats();
    double t0 = get_time_ms();

    int V = g->course_count;
    int *order = (int *)xmalloc((size_t)V * sizeof(int));
    int *cur_colors = (int *)xmalloc((size_t)V * sizeof(int));
    int *best_colors = (int *)xmalloc((size_t)V * sizeof(int));
    for (int i = 0; i < V; ++i) {
        order[i] = i;
        cur_colors[i] = -1;
    }
    heap_sort_int_by_key(order, V, g->degrees, 1);

    /* Ust sinir (Upper Bound) baslangic cozumunu Acgozlu Graph Coloring'den al */
    int ub_k = V;
    greedy_graph_coloring(ds, g, best_colors, &ub_k);
    int lb_k = compute_clique_lower_bound(g, order);

    BnBCtx ctx;
    ctx.g = g;
    ctx.order = order;
    ctx.V = V;
    ctx.lower_bound = lb_k;
    ctx.best_k = ub_k;
    ctx.cur_colors = cur_colors;
    ctx.best_colors = best_colors;
    ctx.nodes = 0;
    ctx.start_ms = t0;
    ctx.timeout_ms = timeout_ms;
    ctx.timed_out = 0;

    if (ub_k > lb_k) {
        bnb_search(&ctx, 0, -1);
    }

    res.optimal_found = ctx.timed_out ? 0 : 1;
    build_schedule_from_colors(ds, g, cfg, ctx.best_colors, ctx.best_k, res.assignments);
    double t1 = get_time_ms();

    res.colors_used = ctx.best_k;
    res.elapsed_ms = t1 - t0;
    res.peak_memory_bytes = mem_get_peak_bytes();
    res.nodes_explored = ctx.nodes;

    int max_day = -1;
    for (int i = 0; i < V; ++i) {
        if (res.assignments[i].day > max_day) max_day = res.assignments[i].day;
    }
    res.days_used = max_day + 1;
    res.report = validate_schedule(ds, g, cfg, res.assignments);

    xfree(best_colors);
    xfree(cur_colors);
    xfree(order);
    return res;
}

/* =========================================================================
 * Tam Benchmark Suite (100 - 50.000 Olcegi + Kucuk Olcek Kesin Kiyaslama)
 * ========================================================================= */
static int count_graph_edges(const ConflictGraph *g) {
    long sum = 0;
    for (int i = 0; i < g->course_count; ++i) sum += g->degrees[i];
    return (int)(sum / 2);
}

void run_full_benchmark_suite(const Config *cfg, const char *csv_path) {
    FILE *fp = fopen(csv_path, "w");
    if (!fp) {
        printf("HATA: %s dosyasi yazilamadi.\n", csv_path);
        return;
    }

    fprintf(fp, "deney_tipi,kayit_sayisi,ders_sayisi,kenar_sayisi,algoritma,oturum_k,gun_sayisi,"
                "sure_ms,bellek_kb,dugum_sayisi,doluluk_yuzde,hard_ihlal,soft_hoca_cakisma,"
                "soft_ogrenci_30dk_ihlal,optimalden_sapma_yuzde\n");

    const int scales[5] = {100, 1000, 5000, 10000, 50000};

    printf("\n=== [BOLUM 1] OLCEKLENEBILIRLIK VE SIRALAMA KIYASLAMA (100 - 50.000) ===\n");
    printf("%-8s %-6s %-6s | %-10s %-10s | %-10s %-4s %-4s %-8s %-7s %-5s\n",
           "Kayit", "Ders", "Kenar", "Merge(ms)", "Heap(ms)", "Greedy(ms)",
           "k", "Gun", "RAM(KB)", "Doluluk", "Ihlal");
    printf("-----------------------------------------------------------------------------------------------\n");

    for (int s = 0; s < 5; ++s) {
        int n = scales[s];
        Dataset *ds = generate_synthetic_dataset(n, cfg);
        ConflictGraph *g = build_conflict_graph(ds);
        int edges = count_graph_edges(g);

        /* Siralama kiyaslamasi: Merge Sort vs Heap Sort (kayit/ders dizisi uzerinde) */
        int sort_n = ds->actual_enrollments;
        int *arr_m = (int *)xmalloc((size_t)sort_n * sizeof(int));
        int *arr_h = (int *)xmalloc((size_t)sort_n * sizeof(int));
        int *keys = (int *)xmalloc((size_t)sort_n * sizeof(int));
        for (int i = 0; i < sort_n; ++i) {
            arr_m[i] = i;
            arr_h[i] = i;
            keys[i] = (int)((i * 2654435761U) % 100000U);
        }

        mem_reset_stats();
        double tm0 = get_time_ms();
        merge_sort_int_by_key(arr_m, sort_n, keys, 1);
        double tm_ms = get_time_ms() - tm0;
        double tm_kb = (double)mem_get_peak_bytes() / 1024.0;

        mem_reset_stats();
        double th0 = get_time_ms();
        heap_sort_int_by_key(arr_h, sort_n, keys, 1);
        double th_ms = get_time_ms() - th0;
        double th_kb = (double)mem_get_peak_bytes() / 1024.0;

        xfree(arr_m);
        xfree(arr_h);
        xfree(keys);

        /* Acgozlu Graph Coloring + Interval Partitioning + Greedy Bin Packing */
        ScheduleResult rg = solve_greedy_schedule(ds, g, cfg);

        printf("%-8d %-6d %-6d | %-10.3f %-10.3f | %-10.3f %-4d %-4d %-8.2f %6.1f%% %-5d\n",
               ds->actual_enrollments, ds->course_count, edges,
               tm_ms, th_ms, rg.elapsed_ms, rg.colors_used, rg.days_used,
               (double)rg.peak_memory_bytes / 1024.0,
               rg.report.avg_room_utilization_pct, rg.report.total_violations);

        fprintf(fp, "Siralama,%d,%d,%d,Merge Sort,0,0,%.4f,%.2f,0,0.0,0,0,0,0.00\n",
                ds->actual_enrollments, ds->course_count, edges, tm_ms, tm_kb);
        fprintf(fp, "Siralama,%d,%d,%d,Heap Sort,0,0,%.4f,%.2f,0,0.0,0,0,0,0.00\n",
                ds->actual_enrollments, ds->course_count, edges, th_ms, th_kb);
        fprintf(fp, "Takvim,%d,%d,%d,Acgozlu Graph Coloring + BinPack,%d,%d,%.4f,%.2f,%llu,%.2f,%d,%d,%d,0.00\n",
                ds->actual_enrollments, ds->course_count, edges,
                rg.colors_used, rg.days_used, rg.elapsed_ms,
                (double)rg.peak_memory_bytes / 1024.0,
                rg.nodes_explored, rg.report.avg_room_utilization_pct,
                rg.report.total_violations, rg.report.soft_instructor_conflicts,
                rg.report.soft_student_break_misses);

        free_schedule_result(&rg);
        free_conflict_graph(g);
        free_dataset(ds);
    }

    /* Bolum 2: Kucuk olceklerde Kesin (Backtracking & Branch and Bound) vs Acgozlu */
    printf("\n=== [BOLUM 2] KUCUK OLCEK KESIN vs ACGOZLU KIYASLAMA (10 - 22 DERS) ===\n");
    printf("%-6s %-6s | %-20s | %-4s %-4s %-10s %-10s %-8s %-7s\n",
           "Ders", "Kenar", "Algoritma", "k", "Gun", "Sure(ms)", "Dugum", "Sapma%", "Ihlal");
    printf("----------------------------------------------------------------------------------------\n");

    Dataset *base_ds = generate_synthetic_dataset(1000, cfg);
    const int sub_sizes[4] = {10, 14, 18, 22};

    for (int i = 0; i < 4; ++i) {
        Dataset *sub = extract_course_subset(base_ds, sub_sizes[i], cfg);
        ConflictGraph *sg = build_conflict_graph(sub);
        int edges = count_graph_edges(sg);

        ScheduleResult r_bt = solve_backtracking_schedule(sub, sg, cfg, 5000.0);
        ScheduleResult r_bb = solve_branch_and_bound_schedule(sub, sg, cfg, 5000.0);
        ScheduleResult r_gr = solve_greedy_schedule(sub, sg, cfg);

        int opt_k = (r_bb.colors_used > 0) ? r_bb.colors_used : r_bt.colors_used;
        double gap_gr = (opt_k > 0) ? (((double)(r_gr.colors_used - opt_k) * 100.0) / (double)opt_k) : 0.0;

        printf("%-6d %-6d | %-20s | %-4d %-4d %-10.3f %-10llu %6.2f%% %-7d\n",
               sub->course_count, edges, "Backtracking", r_bt.colors_used, r_bt.days_used,
               r_bt.elapsed_ms, r_bt.nodes_explored, 0.0, r_bt.report.total_violations);
        printf("%-6d %-6d | %-20s | %-4d %-4d %-10.3f %-10llu %6.2f%% %-7d\n",
               sub->course_count, edges, "Branch and Bound", r_bb.colors_used, r_bb.days_used,
               r_bb.elapsed_ms, r_bb.nodes_explored, 0.0, r_bb.report.total_violations);
        printf("%-6d %-6d | %-20s | %-4d %-4d %-10.3f %-10d %6.2f%% %-7d\n",
               sub->course_count, edges, "Acgozlu Coloring", r_gr.colors_used, r_gr.days_used,
               r_gr.elapsed_ms, 0, gap_gr, r_gr.report.total_violations);
        printf("----------------------------------------------------------------------------------------\n");

        fprintf(fp, "KucukOlcek,%d,%d,%d,Backtracking,%d,%d,%.4f,%.2f,%llu,%.2f,%d,%d,%d,0.00\n",
                sub->actual_enrollments, sub->course_count, edges,
                r_bt.colors_used, r_bt.days_used, r_bt.elapsed_ms,
                (double)r_bt.peak_memory_bytes / 1024.0, r_bt.nodes_explored,
                r_bt.report.avg_room_utilization_pct, r_bt.report.total_violations,
                r_bt.report.soft_instructor_conflicts, r_bt.report.soft_student_break_misses);
        fprintf(fp, "KucukOlcek,%d,%d,%d,Branch and Bound,%d,%d,%.4f,%.2f,%llu,%.2f,%d,%d,%d,0.00\n",
                sub->actual_enrollments, sub->course_count, edges,
                r_bb.colors_used, r_bb.days_used, r_bb.elapsed_ms,
                (double)r_bb.peak_memory_bytes / 1024.0, r_bb.nodes_explored,
                r_bb.report.avg_room_utilization_pct, r_bb.report.total_violations,
                r_bb.report.soft_instructor_conflicts, r_bb.report.soft_student_break_misses);
        fprintf(fp, "KucukOlcek,%d,%d,%d,Acgozlu Graph Coloring,%d,%d,%.4f,%.2f,0,%.2f,%d,%d,%d,%.2f\n",
                sub->actual_enrollments, sub->course_count, edges,
                r_gr.colors_used, r_gr.days_used, r_gr.elapsed_ms,
                (double)r_gr.peak_memory_bytes / 1024.0,
                r_gr.report.avg_room_utilization_pct, r_gr.report.total_violations,
                r_gr.report.soft_instructor_conflicts, r_gr.report.soft_student_break_misses,
                gap_gr);

        free_schedule_result(&r_bt);
        free_schedule_result(&r_bb);
        free_schedule_result(&r_gr);
        free_conflict_graph(sg);
        free_dataset(sub);
    }

    free_dataset(base_ds);
    fclose(fp);
    printf("\nTum benchmark sonuclari '%s' dosyasina yazildi.\n", csv_path);
}
