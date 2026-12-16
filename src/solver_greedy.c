#include "project.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * Acgozlu Graph Coloring (Derece Siralamali + Soft Hoca Tercihi)
 * ========================================================================= */
int greedy_graph_coloring(const Dataset *ds, const ConflictGraph *g,
                          int *out_colors, int *out_num_colors) {
    int V = g->course_count;
    if (V <= 0) {
        *out_num_colors = 0;
        return 1;
    }

    int *order = (int *)xmalloc((size_t)V * sizeof(int));
    for (int i = 0; i < V; ++i) {
        order[i] = i;
        out_colors[i] = -1;
    }

    /* Dugumleri cakisma derecesine gore azalan sirada Merge Sort ile sirala */
    merge_sort_int_by_key(order, V, g->degrees, 1);

    int *forbidden_stamp = (int *)xcalloc((size_t)(V + 1), sizeof(int));
    int *instructor_hits = (int *)xcalloc((size_t)(V + 1), sizeof(int));
    int max_color_used = -1;

    for (int idx = 0; idx < V; ++idx) {
        int u = order[idx];
        int stamp = idx + 1;

        AdjNode *cur = g->adj[u];
        while (cur) {
            int nb = cur->neighbor_course_id;
            if (out_colors[nb] >= 0) {
                forbidden_stamp[out_colors[nb]] = stamp;
            }
            cur = cur->next;
        }

        /* Mevcut renkler icinde soft hoca cakismasini say */
        for (int c = 0; c <= max_color_used + 1; ++c) {
            instructor_hits[c] = 0;
        }
        int my_inst = ds->courses[u].instructor_id;
        for (int v = 0; v < V; ++v) {
            if (out_colors[v] >= 0 && ds->courses[v].instructor_id == my_inst) {
                instructor_hits[out_colors[v]]++;
            }
        }

        /* Hard cakismasi olmayan en iyi rengi sec (once mevcut renklerde minimum soft hoca cakismasi) */
        int best_color = -1;
        int best_soft = 1000000;
        for (int c = 0; c <= max_color_used; ++c) {
            if (forbidden_stamp[c] != stamp) {
                if (instructor_hits[c] < best_soft) {
                    best_soft = instructor_hits[c];
                    best_color = c;
                    if (best_soft == 0) break;
                }
            }
        }

        if (best_color < 0) {
            max_color_used++;
            best_color = max_color_used;
        }
        out_colors[u] = best_color;
    }

    *out_num_colors = max_color_used + 1;
    xfree(order);
    xfree(forbidden_stamp);
    xfree(instructor_hits);
    return 1;
}

/* =========================================================================
 * Interval Partitioning + Greedy Bin Packing Heuristics
 * (Ogle arasi 12-13, pencere 09-12 / 13-17, 30 dk derslik ara,
 *  sinif bazli gunluk max 3 sinav, coklu derslik bolme, soft hedefler)
 * ========================================================================= */
typedef struct {
    int day;
    int start_min;
    int end_min;
} RoomBooking;

typedef struct {
    RoomBooking *items;
    int count;
    int cap;
} RoomBookingList;

static void add_room_booking(RoomBookingList *list, int day, int start_min, int end_min) {
    if (list->count >= list->cap) {
        int new_cap = (list->cap == 0) ? 8 : list->cap * 2;
        list->items = (RoomBooking *)xrealloc(list->items, (size_t)new_cap * sizeof(RoomBooking));
        list->cap = new_cap;
    }
    list->items[list->count].day = day;
    list->items[list->count].start_min = start_min;
    list->items[list->count].end_min = end_min;
    list->count++;
}

static int is_room_free_at(const RoomBookingList *list, int day, int start_min, int end_min, int break_min) {
    for (int i = 0; i < list->count; ++i) {
        const RoomBooking *b = &list->items[i];
        if (b->day != day) continue;
        if (!(end_min + break_min <= b->start_min || b->end_min + break_min <= start_min)) {
            return 0;
        }
    }
    return 1;
}

/* Greedy Bin Packing Heuristics: Tek derslik yeterse Best-Fit (en kucuk sigan),
 * yetmezse First-Fit Decreasing ile birden fazla bos derslige bol */
static int pack_rooms_for_slot(const Dataset *ds, const RoomBookingList *room_bookings,
                               const int *rooms_desc, int day, int start_min, int end_min,
                               int break_min, int needed_students,
                               int *out_room_ids, int *out_allocs, int *out_room_cnt) {
    int R = ds->room_count;
    int best_single = -1;
    int best_single_cap = 1000000000;

    for (int i = 0; i < R; ++i) {
        int rid = rooms_desc[i];
        int cap = ds->rooms[rid].capacity;
        if (cap >= needed_students && cap < best_single_cap) {
            if (is_room_free_at(&room_bookings[rid], day, start_min, end_min, break_min)) {
                best_single = rid;
                best_single_cap = cap;
            }
        }
    }

    if (best_single >= 0) {
        out_room_ids[0] = best_single;
        out_allocs[0] = needed_students;
        *out_room_cnt = 1;
        return 1;
    }

    /* Tek derslik yetmiyorsa buyukten kucuge birden fazla bos derslige bol */
    int remaining = needed_students;
    int cnt = 0;
    for (int i = 0; i < R && remaining > 0 && cnt < MAX_ROOMS_PER_EXAM; ++i) {
        int rid = rooms_desc[i];
        if (!is_room_free_at(&room_bookings[rid], day, start_min, end_min, break_min)) {
            continue;
        }
        int cap = ds->rooms[rid].capacity;
        int take = (remaining < cap) ? remaining : cap;
        out_room_ids[cnt] = rid;
        out_allocs[cnt] = take;
        cnt++;
        remaining -= take;
    }

    if (remaining > 0) {
        return 0; /* Bu saatte toplam bos kapasite yetmedi */
    }
    *out_room_cnt = cnt;
    return 1;
}

int build_schedule_from_colors(const Dataset *ds, const ConflictGraph *g,
                               const Config *cfg, const int *colors,
                               int num_colors, ExamAssignment *out_assignments) {
    (void)num_colors;
    int V = ds->course_count;
    int R = ds->room_count;

    /* Dersleri (color, -total_enrolled) sirasina gore duzenle */
    int *order = (int *)xmalloc((size_t)V * sizeof(int));
    int *enroll_keys = (int *)xmalloc((size_t)V * sizeof(int));
    for (int i = 0; i < V; ++i) {
        order[i] = i;
        enroll_keys[i] = ds->courses[i].total_enrolled;
        out_assignments[i].course_id = i;
        out_assignments[i].color = colors[i];
        out_assignments[i].day = -1;
        out_assignments[i].start_min = -1;
        out_assignments[i].end_min = -1;
        out_assignments[i].room_count = 0;
    }

    /* Once toplam ogrenciye gore azalan sirala, sonra renge gore grupla */
    merge_sort_int_by_key(order, V, enroll_keys, 1);
    merge_sort_int_by_key(order, V, colors, 0);

    /* Derslikleri kapasiteye gore azalan sirala */
    int *rooms_desc = (int *)xmalloc((size_t)R * sizeof(int));
    int *room_caps = (int *)xmalloc((size_t)R * sizeof(int));
    for (int r = 0; r < R; ++r) {
        rooms_desc[r] = r;
        room_caps[r] = ds->rooms[r].capacity;
    }
    merge_sort_int_by_key(rooms_desc, R, room_caps, 1);

    RoomBookingList *room_bookings = (RoomBookingList *)xcalloc((size_t)R, sizeof(RoomBookingList));
    int grade_day_cnt[MAX_DAYS][MAX_GRADES];
    memset(grade_day_cnt, 0, sizeof(grade_day_cnt));

    /* Ayni renkteki ilk dersin oturdugu slotu hatirla ki renk paralel hizalansin */
    int max_c = (num_colors > 0) ? num_colors : V;
    int *color_pref_day = (int *)xmalloc((size_t)(max_c + 1) * sizeof(int));
    int *color_pref_start = (int *)xmalloc((size_t)(max_c + 1) * sizeof(int));
    for (int c = 0; c <= max_c; ++c) {
        color_pref_day[c] = -1;
        color_pref_start[c] = -1;
    }

    /* Aday baslangic saatleri: 09:00..11:15 ve 13:00..16:15 (15 dk adimlarla) */
    int cand_starts[40];
    int cand_cnt = 0;
    for (int t = cfg->day_start_min; t < cfg->lunch_start_min; t += 15) {
        cand_starts[cand_cnt++] = t;
    }
    for (int t = cfg->lunch_end_min; t < cfg->day_end_min; t += 15) {
        cand_starts[cand_cnt++] = t;
    }

    int tmp_rooms[MAX_ROOMS_PER_EXAM];
    int tmp_allocs[MAX_ROOMS_PER_EXAM];
    int tmp_rcnt = 0;
    int success = 1;

    for (int idx = 0; idx < V; ++idx) {
        int cid = order[idx];
        const Course *crs = &ds->courses[cid];
        int dur = crs->exam_duration_min;
        int gr = crs->grade_level - 1;
        int col = colors[cid];

        int best_day = -1;
        int best_start = -1;
        long long best_score = 1000000000LL;
        int best_rooms[MAX_ROOMS_PER_EXAM];
        int best_allocs[MAX_ROOMS_PER_EXAM];
        int best_rcnt = 0;

        /* En erken uygun gunde minimum soft ihlalli saati sec (Interval Partitioning) */
        for (int day = 0; day < MAX_DAYS; ++day) {
            if (gr >= 0 && gr < MAX_GRADES &&
                grade_day_cnt[day][gr] >= cfg->max_exams_per_grade_day) {
                continue;
            }

            int found_on_this_day = 0;
            for (int s_i = 0; s_i < cand_cnt; ++s_i) {
                int st_min = cand_starts[s_i];
                int en_min = st_min + dur;

                /* Ogle arasi ve gun sonu siniri kontrolu (Hard) */
                if (st_min < cfg->day_start_min || en_min > cfg->day_end_min) continue;
                if (st_min < cfg->lunch_end_min && en_min > cfg->lunch_start_min) continue;

                /* Hard ogrenci cakismasi kontrolu (yerlesmis komsularla) */
                int hard_conflict = 0;
                int student_soft_miss = 0;
                AdjNode *cur = g->adj[cid];
                while (cur) {
                    int nb = cur->neighbor_course_id;
                    const ExamAssignment *nba = &out_assignments[nb];
                    if (nba->day == day) {
                        if (st_min < nba->end_min && nba->start_min < en_min) {
                            hard_conflict = 1;
                            break;
                        }
                        int gap = (en_min <= nba->start_min)
                                      ? (nba->start_min - en_min)
                                      : (st_min - nba->end_min);
                        if (gap < cfg->student_break_min) {
                            student_soft_miss++;
                        }
                    }
                    cur = cur->next;
                }
                if (hard_conflict) continue;

                /* Derslik kapasite + 30 dk ara kontrolu (Greedy Bin Packing) */
                if (!pack_rooms_for_slot(ds, room_bookings, rooms_desc, day, st_min, en_min,
                                         cfg->room_break_min, crs->total_enrolled,
                                         tmp_rooms, tmp_allocs, &tmp_rcnt)) {
                    continue;
                }

                /* Soft hoca cakismasi kontrolu (ayni hoca baska derste) */
                int inst_soft = 0;
                for (int other = 0; other < V; ++other) {
                    if (other == cid || out_assignments[other].day != day) continue;
                    if (ds->courses[other].instructor_id == crs->instructor_id &&
                        st_min < out_assignments[other].end_min &&
                        out_assignments[other].start_min < en_min) {
                        inst_soft++;
                    }
                }

                /* Ayni renkteki oturuma hizalanma bonusu */
                int align_penalty = 1;
                if (col >= 0 && col <= max_c && color_pref_day[col] == day &&
                    color_pref_start[col] == st_min) {
                    align_penalty = 0;
                }

                long long score = (long long)inst_soft * 10000LL +
                                  (long long)student_soft_miss * 100LL +
                                  (long long)align_penalty * 10LL +
                                  (long long)(st_min - cfg->day_start_min);

                if (!found_on_this_day || score < best_score) {
                    found_on_this_day = 1;
                    best_day = day;
                    best_start = st_min;
                    best_score = score;
                    best_rcnt = tmp_rcnt;
                    memcpy(best_rooms, tmp_rooms, (size_t)tmp_rcnt * sizeof(int));
                    memcpy(best_allocs, tmp_allocs, (size_t)tmp_rcnt * sizeof(int));
                    if (inst_soft == 0 && student_soft_miss == 0 && align_penalty == 0) {
                        break;
                    }
                }
            }

            if (found_on_this_day) {
                break; /* En erken uygun gunde en iyi slot bulundu */
            }
        }

        if (best_day < 0) {
            success = 0;
            break;
        }

        out_assignments[cid].day = best_day;
        out_assignments[cid].start_min = best_start;
        out_assignments[cid].end_min = best_start + dur;
        out_assignments[cid].room_count = best_rcnt;
        for (int r = 0; r < best_rcnt; ++r) {
            int rid = best_rooms[r];
            out_assignments[cid].room_ids[r] = rid;
            out_assignments[cid].room_allocations[r] = best_allocs[r];
            add_room_booking(&room_bookings[rid], best_day, best_start, best_start + dur);
        }
        if (gr >= 0 && gr < MAX_GRADES) {
            grade_day_cnt[best_day][gr]++;
        }
        if (col >= 0 && col <= max_c && color_pref_day[col] < 0) {
            color_pref_day[col] = best_day;
            color_pref_start[col] = best_start;
        }
    }

    for (int r = 0; r < R; ++r) {
        xfree(room_bookings[r].items);
    }
    xfree(room_bookings);
    xfree(rooms_desc);
    xfree(room_caps);
    xfree(order);
    xfree(enroll_keys);
    xfree(color_pref_day);
    xfree(color_pref_start);

    return success;
}

ScheduleResult solve_greedy_schedule(const Dataset *ds, const ConflictGraph *g, const Config *cfg) {
    ScheduleResult res;
    memset(&res, 0, sizeof(res));
    snprintf(res.solver_name, sizeof(res.solver_name), "Acgozlu Graph Coloring + BinPack");
    res.course_count = ds->course_count;
    res.assignments = (ExamAssignment *)xcalloc((size_t)ds->course_count, sizeof(ExamAssignment));

    mem_reset_stats();
    double t0 = get_time_ms();

    int *colors = (int *)xmalloc((size_t)ds->course_count * sizeof(int));
    int num_colors = 0;
    greedy_graph_coloring(ds, g, colors, &num_colors);
    build_schedule_from_colors(ds, g, cfg, colors, num_colors, res.assignments);

    double t1 = get_time_ms();

    res.colors_used = num_colors;
    res.elapsed_ms = t1 - t0;
    res.peak_memory_bytes = mem_get_peak_bytes();
    res.optimal_found = 0;

    int max_day = -1;
    for (int i = 0; i < ds->course_count; ++i) {
        if (res.assignments[i].day > max_day) max_day = res.assignments[i].day;
    }
    res.days_used = max_day + 1;
    res.report = validate_schedule(ds, g, cfg, res.assignments);

    xfree(colors);
    return res;
}
