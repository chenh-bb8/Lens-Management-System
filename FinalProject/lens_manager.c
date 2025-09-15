/*
 * Lens Manager - Final Project for CS5008
 *
 * This C program allows users to manage and query a camera lens database stored in a CSV file.
 * It supports sorting and combined filtering via command-line arguments.
 *
 * Usage:
 *   ./lens_manager show
 *   ./lens_manager sort_new
 *   ./lens_manager sort_used
 *   ./lens_manager filter <brand_list> <mount_list> <cats> <new_min> <new_max> <used_min> <used_max> <max_aperture>
 *
 *   brand_list = comma-separated list of brands (e.g. "Canon,Nikon") or "" for none
 *   mount_list = comma-separated list of mounts (e.g. "EF,RF") or "" for none
 *   cats       = comma-separated list of {1,2,3} or ""  (1=≤23mm, 2=24–69mm, 3=≥70mm)
 *   new_min    = minimum new-price (float)
 *   new_max    = maximum new-price (float)
 *   used_min   = minimum used-price (float)
 *   used_max   = maximum used-price (float)
 *   max_apert  = maximum aperture (float)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

#define MAX_LENSES 100
#define LINE_LENGTH 256

typedef struct {
    char brand[50];
    char mount[20];
    char focal_length[20];
    float min_focal, max_focal;
    float aperture;
    float new_price, used_price;
    char image_path[100]; // unused
} Lens;

/*─── Sorting utilities ───*/
int get_brand_priority(const char* brand) {
    if      (strcasecmp(brand, "Canon") == 0) return 0;
    else if (strcasecmp(brand, "Sony" ) == 0) return 1;
    else if (strcasecmp(brand, "Nikon")== 0) return 2;
    return 3;
}

int compare_default(const void* a, const void* b) {
    const Lens *l1 = a, *l2 = b;
    int p1 = get_brand_priority(l1->brand),
        p2 = get_brand_priority(l2->brand);
    if (p1 != p2) return p1 - p2;
    int c = strcasecmp(l1->mount, l2->mount);
    if (c) return c;
    if (l1->min_focal < l2->min_focal) return -1;
    if (l1->min_focal > l2->min_focal) return  1;
    if (l1->aperture < l2->aperture)     return -1;
    if (l1->aperture > l2->aperture)     return  1;
    if (l1->new_price < l2->new_price)   return -1;
    if (l1->new_price > l2->new_price)   return  1;
    return 0;
}

int compare_by_new_price(const void* a, const void* b) {
    float x = ((Lens*)a)->new_price, y = ((Lens*)b)->new_price;
    return (x > y) - (x < y);
}

int compare_by_used_price(const void* a, const void* b) {
    float x = ((Lens*)a)->used_price, y = ((Lens*)b)->used_price;
    return (x > y) - (x < y);
}

void sort_lenses(Lens L[], int n, int mode) {
    if      (mode == 1) qsort(L, n, sizeof(Lens), compare_by_new_price);
    else if (mode == 2) qsort(L, n, sizeof(Lens), compare_by_used_price);
    else                qsort(L, n, sizeof(Lens), compare_default);
}

/*─── CSV I/O ───*/
int load_lenses(const char* fn, Lens L[], int maxn) {
    FILE* f = fopen(fn, "r");
    if (!f) { perror(fn); return 0; }
    char line[LINE_LENGTH];
    int cnt = 0;
    while (fgets(line, sizeof line, f) && cnt < maxn) {
        line[strcspn(line, "\n")] = 0;
        char *tk = strtok(line, ","), *dash;
        if (!tk) continue;
        strncpy(L[cnt].brand, tk, sizeof L[cnt].brand-1);
        tk = strtok(NULL, ","); if (!tk) continue;
        strncpy(L[cnt].mount, tk, sizeof L[cnt].mount-1);
        tk = strtok(NULL, ","); if (!tk) continue;
        strncpy(L[cnt].focal_length, tk, sizeof L[cnt].focal_length-1);
        dash = strchr(L[cnt].focal_length, '-');
        if (dash) {
            *dash = '\0';
            L[cnt].min_focal = atof(L[cnt].focal_length);
            L[cnt].max_focal = atof(dash+1);
            *dash = '-';
        } else {
            L[cnt].min_focal = L[cnt].max_focal = atof(L[cnt].focal_length);
        }
        tk = strtok(NULL, ","); if (!tk) continue;
        L[cnt].aperture  = atof(tk);
        tk = strtok(NULL, ","); if (!tk) continue;
        L[cnt].new_price = atof(tk);
        tk = strtok(NULL, ","); if (!tk) continue;
        L[cnt].used_price= atof(tk);
        cnt++;
    }
    fclose(f);
    return cnt;
}

/*─── Display ───*/
void print_lenses(Lens L[], int n) {
    printf("%-10s %-10s %-12s %-8s %12s %12s\n",
           "Brand","Mount","Focal Length","f/","New Price","Used Price");
    printf("---------------------------------------------------------------------\n");
    for (int i = 0; i < n; i++) {
        printf("%-10s %-10s %-12s f/%-4.1f $%11.2f $%11.2f\n",
               L[i].brand, L[i].mount, L[i].focal_length,
               L[i].aperture, L[i].new_price, L[i].used_price);
    }
}

/*─── Helpers ───*/
int is_in_category(float f, int c) {
    if (c==1 && f<=23)         return 1;
    if (c==2 && f>=24 && f<70) return 1;
    if (c==3 && f>=70)         return 1;
    return 0;
}

/*─── Combined Filter ───*/
void filter_combined(
    Lens        L[],        int   n,
    const char* brand_list,
    const char* mount_list,
    int         cats[],     int   cat_cnt,
    float       new_min,
    float       new_max,
    float       used_min,
    float       used_max,
    float       max_aper
) {
    // Header
    print_lenses((Lens[]){{"Brand","Mount","Focal Length",0,0,0,0,0,""}}, 0);
    // Parse brand_list
    char brand_buf[256]; int b_cnt = 0;
    char* brand_filters[10];
    if (brand_list && brand_list[0]) {
        strncpy(brand_buf, brand_list, sizeof brand_buf-1);
        brand_buf[sizeof brand_buf-1] = '\0';
        char* tok = strtok(brand_buf, ",");
        while (tok && b_cnt < 10) {
            brand_filters[b_cnt++] = tok;
            tok = strtok(NULL, ",");
        }
    }
    // Parse mount_list
    char mount_buf[256]; int m_cnt = 0;
    char* mount_filters[10];
    if (mount_list && mount_list[0]) {
        strncpy(mount_buf, mount_list, sizeof mount_buf-1);
        mount_buf[sizeof mount_buf-1] = '\0';
        char* tok = strtok(mount_buf, ",");
        while (tok && m_cnt < 10) {
            mount_filters[m_cnt++] = tok;
            tok = strtok(NULL, ",");
        }
    }
    // Iterate
    for (int i = 0; i < n; i++) {
        Lens* x = &L[i];
        // Brand
        if (b_cnt) {
            bool ok = false;
            for (int j = 0; j < b_cnt; j++) {
                if (strcasecmp(x->brand, brand_filters[j]) == 0) {
                    ok = true; break;
                }
            }
            if (!ok) continue;
        }
        // Mount
        if (m_cnt) {
            bool ok = false;
            for (int j = 0; j < m_cnt; j++) {
                if (strcasecmp(x->mount, mount_filters[j]) == 0) {
                    ok = true; break;
                }
            }
            if (!ok) continue;
        }
        // Focal categories
        if (cat_cnt) {
            bool ok = false;
            for (int j = 0; j < cat_cnt; j++) {
                if (is_in_category(x->min_focal, cats[j]) ||
                    is_in_category(x->max_focal, cats[j])) {
                    ok = true; break;
                }
            }
            if (!ok) continue;
        }
        // Price
        if (!(x->new_price  >= new_min  && x->new_price  <= new_max))  continue;
        if (!(x->used_price >= used_min && x->used_price <= used_max)) continue;
        // Aperture
        if (x->aperture > max_aper) continue;
        // Print match
        printf("%-10s %-10s %-12s f/%-4.1f $%11.2f $%11.2f\n",
               x->brand, x->mount, x->focal_length,
               x->aperture, x->new_price, x->used_price);
    }
}

/*─── Usage ───*/
void print_usage(const char* p) {
    fprintf(stderr,
        "Usage:\n"
        "  %s show\n"
        "  %s sort_new\n"
        "  %s sort_used\n"
        "  %s filter <brand_list> <mount_list> <cats> <new_min> <new_max> <used_min> <used_max> <max_aperture>\n",
        p,p,p,p);
}

/*─── Main ───*/
int main(int argc, char* argv[]) {
    Lens lenses[MAX_LENSES];
    int count = load_lenses("lenses.csv", lenses, MAX_LENSES);
    if (!count) {
        fprintf(stderr, "No data loaded.\n");
        return 1;
    }
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "show") == 0) {
        sort_lenses(lenses, count, 0);
        print_lenses(lenses, count);
    }
    else if (strcmp(argv[1], "sort_new") == 0) {
        sort_lenses(lenses, count, 1);
        print_lenses(lenses, count);
    }
    else if (strcmp(argv[1], "sort_used") == 0) {
        sort_lenses(lenses, count, 2);
        print_lenses(lenses, count);
    }
    else if (strcmp(argv[1], "filter") == 0) {
        if (argc != 10) {
            print_usage(argv[0]);
            return 1;
        }
        char*  brand_list = argv[2];
        char*  mount_list = argv[3];
        char*  cats_buf   = argv[4];
        float  new_min    = atof(argv[5]);
        float  new_max    = atof(argv[6]);
        float  used_min   = atof(argv[7]);
        float  used_max   = atof(argv[8]);
        float  max_aper   = atof(argv[9]);

        int cats[3], cat_cnt = 0;
        if (cats_buf[0]) {
            char* tok = strtok(cats_buf, ",");
            while (tok && cat_cnt < 3) {
                cats[cat_cnt++] = atoi(tok);
                tok = strtok(NULL, ",");
            }
        }

        filter_combined(
            lenses, count,
            brand_list, mount_list,
            cats, cat_cnt,
            new_min, new_max,
            used_min, used_max,
            max_aper
        );
    }
    else {
        print_usage(argv[0]);
        return 1;
    }

    return 0;
}
