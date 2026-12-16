#include "project.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static void clear_stdin_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

int main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    Config cfg = default_config();

    /* Komut satirindan dogrudan benchmark calistirma destegi */
    if (argc > 1 && strcmp(argv[1], "--benchmark") == 0) {
        run_full_benchmark_suite(&cfg, "benchmark_results.csv");
        return 0;
    }

    Dataset *ds = NULL;
    ConflictGraph *graph = NULL;
    ScheduleResult active_res;
    memset(&active_res, 0, sizeof(active_res));

    int choice = -1;
    while (choice != 0) {
        printf("\n======================================================================\n");
        printf("  BMT317 - DERS SECIMI VE SINAV TAKVIMI OPTIMIZASYON SISTEMI (C)\n");
        printf("======================================================================\n");
        if (ds) {
            printf("  Aktif Veri: %d kayit | %d ders | %d sube | %d ogrenci | %d derslik\n",
                   ds->actual_enrollments, ds->course_count, ds->section_count,
                   ds->student_count, ds->room_count);
        } else {
            printf("  Aktif Veri: Yok (Once 1 ile sentetik veri uretin)\n");
        }
        printf("----------------------------------------------------------------------\n");
        printf("  [1] Sentetik Veri Seti Uret (100 / 1000 / 5000 / 10000 / 50000)\n");
        printf("  [2] Otomatik Haftalik Ders Programi Olustur (Kriter + Sube + AKTS)\n");
        printf("  [3] Sinav Takvimi Olustur (Acgozlu Graph Coloring + Interval/BinPack)\n");
        printf("  [4] Sinav Takvimi Olustur (Backtracking & Branch and Bound - Kucuk)\n");
        printf("  [5] Takvim Goruntule & Sorgula (Binary Search: Ogrenci / Ders)\n");
        printf("  [6] Tam Performans & Olceklenebilirlik Testi -> benchmark_results.csv\n");
        printf("  [0] Cikis\n");
        printf("======================================================================\n");
        printf("Seciminiz: ");
        if (scanf("%d", &choice) != 1) {
            clear_stdin_line();
            choice = -1;
            continue;
        }
        clear_stdin_line();

        if (choice == 1) {
            int n = 1000;
            printf("Hedef kayit sayisi (100, 1000, 5000, 10000, 50000): ");
            if (scanf("%d", &n) != 1 || n < 10) {
                clear_stdin_line();
                printf("Gecersiz sayi.\n");
                continue;
            }
            clear_stdin_line();
            free_schedule_result(&active_res);
            free_conflict_graph(graph);
            free_dataset(ds);

            mem_reset_stats();
            double t0 = get_time_ms();
            ds = generate_synthetic_dataset(n, &cfg);
            graph = build_conflict_graph(ds);
            double t1 = get_time_ms();
            printf("Veri ve cakisma grafi olusturuldu: %.3f ms | Peak RAM: %.2f KB\n",
                   t1 - t0, (double)mem_get_peak_bytes() / 1024.0);
        } else if (choice == 2) {
            if (!ds) { printf("Once [1] ile veri uretin.\n"); continue; }
            long long st_no = ds->students[0].student_no;
            printf("Mevcut ogrenci no araligi: %lld - %lld (veya kendi numaranizi girin)\n",
                   ds->students[0].student_no, ds->students[ds->student_count - 1].student_no);
            printf("Ogrenci No: ");
            if (scanf("%lld", &st_no) != 1 || st_no <= 0) {
                clear_stdin_line();
                printf("Gecersiz ogrenci numarasi.\n");
                continue;
            }
            clear_stdin_line();

            int st_idx = binary_search_student_by_no(ds, st_no);
            int gr = 3;
            if (st_idx < 0) {
                printf("Ogrenci No %lld icin yeni profil olusturuluyor.\n", st_no);
                printf("Sinif duzeyi (1-4): ");
                if (scanf("%d", &gr) != 1 || gr < 1 || gr > 4) gr = 3;
                clear_stdin_line();
            } else {
                gr = ds->students[st_idx].grade_level;
                printf("Mevcut ogrenci bulundu (Sinif: %d).\n", gr);
            }

            int pref_sec = 0, pref_time = 0, ects_lim = cfg.default_ects_limit;
            printf("Sube tercihi (0:Farketmez, 1:Sube-1, 2:Sube-2, 3:Sube-3): ");
            if (scanf("%d", &pref_sec) != 1 || pref_sec < 0 || pref_sec > 3) pref_sec = 0;
            clear_stdin_line();

            printf("Ders saati tercihi (0:Farketmez, 1:Sabah 09-12, 2:Ogleden Sonra 13-17): ");
            if (scanf("%d", &pref_time) != 1 || pref_time < 0 || pref_time > 2) pref_time = 0;
            clear_stdin_line();

            printf("AKTS siniri (varsayilan %d): ", cfg.default_ects_limit);
            if (scanf("%d", &ects_lim) != 1 || ects_lim < 6 || ects_lim > 45) {
                ects_lim = cfg.default_ects_limit;
            }
            clear_stdin_line();

            if (st_idx < 0) {
                int created = 0;
                st_idx = add_or_find_student(ds, st_no, gr, (SectionTimePreference)pref_time, &cfg, &created);
            }

            double t0 = get_time_ms();
            int placed = auto_build_student_schedule(ds, st_idx, pref_sec,
                                                     (SectionTimePreference)pref_time, ects_lim);
            double t1 = get_time_ms();

            printf("\n%d ders otomatik olarak cakismasiz yerlestirildi (Sure: %.3f ms).\n", placed, t1 - t0);
            print_student_weekly_program(ds, st_idx);

            free_conflict_graph(graph);
            graph = build_conflict_graph(ds);
            free_schedule_result(&active_res);
            active_res = solve_greedy_schedule(ds, graph, &cfg);
            print_student_schedule(ds, &active_res, st_no);
        } else if (choice == 3) {
            if (!ds || !graph) { printf("Once [1] ile veri uretin.\n"); continue; }
            free_schedule_result(&active_res);
            active_res = solve_greedy_schedule(ds, graph, &cfg);
            print_schedule_table(ds, &active_res, 20);
        } else if (choice == 4) {
            if (!ds || !graph) { printf("Once [1] ile veri uretin.\n"); continue; }
            int sub_n = 16;
            printf("Kesin cozum icin kac derslik alt kume test edilsin? (onerilen 10-20): ");
            if (scanf("%d", &sub_n) != 1 || sub_n < 2) { clear_stdin_line(); continue; }
            clear_stdin_line();
            Dataset *sub_ds = extract_course_subset(ds, sub_n, &cfg);
            ConflictGraph *sub_g = build_conflict_graph(sub_ds);

            ScheduleResult r_bt = solve_backtracking_schedule(sub_ds, sub_g, &cfg, 5000.0);
            ScheduleResult r_bb = solve_branch_and_bound_schedule(sub_ds, sub_g, &cfg, 5000.0);
            ScheduleResult r_gr = solve_greedy_schedule(sub_ds, sub_g, &cfg);

            printf("\n--- Kucuk Olcek (%d ders) Kesin vs Acgozlu Karsilastirma ---\n", sub_ds->course_count);
            printf("  Backtracking     : k=%d oturum | %d gun | %.3f ms | dugum=%llu | hard_ihlal=%d\n",
                   r_bt.colors_used, r_bt.days_used, r_bt.elapsed_ms, r_bt.nodes_explored, r_bt.report.total_violations);
            printf("  Branch and Bound : k=%d oturum | %d gun | %.3f ms | dugum=%llu | hard_ihlal=%d\n",
                   r_bb.colors_used, r_bb.days_used, r_bb.elapsed_ms, r_bb.nodes_explored, r_bb.report.total_violations);
            printf("  Acgozlu Coloring : k=%d oturum | %d gun | %.3f ms | hard_ihlal=%d\n",
                   r_gr.colors_used, r_gr.days_used, r_gr.elapsed_ms, r_gr.report.total_violations);

            free_schedule_result(&r_bt);
            free_schedule_result(&r_bb);
            free_schedule_result(&r_gr);
            free_conflict_graph(sub_g);
            free_dataset(sub_ds);
        } else if (choice == 5) {
            if (!active_res.assignments) { printf("Once [3] ile takvim olusturun.\n"); continue; }
            int sub = 0;
            printf("1: Tam Takvim | 2: Ogrenci No ile Sorgula | 3: Ders Kodu ile Sorgula: ");
            if (scanf("%d", &sub) != 1) { clear_stdin_line(); continue; }
            clear_stdin_line();
            if (sub == 1) {
                int rows = 30;
                printf("Kac satir gosterilsin (0 = hepsi): ");
                if (scanf("%d", &rows) != 1) rows = 30;
                clear_stdin_line();
                print_schedule_table(ds, &active_res, rows);
            } else if (sub == 2) {
                long long sno = 0;
                printf("Ogrenci No (ornek %lld): ", ds->students[0].student_no);
                if (scanf("%lld", &sno) == 1) print_student_schedule(ds, &active_res, sno);
                clear_stdin_line();
            } else if (sub == 3) {
                char code[MAX_CODE_LEN];
                printf("Ders Kodu (ornek %s): ", ds->courses[0].code);
                if (scanf("%15s", code) == 1) print_course_schedule(ds, &active_res, code);
                clear_stdin_line();
            }
        } else if (choice == 6) {
            run_full_benchmark_suite(&cfg, "benchmark_results.csv");
        }
    }

    free_schedule_result(&active_res);
    free_conflict_graph(graph);
    free_dataset(ds);
    return 0;
}
