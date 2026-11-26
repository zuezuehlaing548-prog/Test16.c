/*
 * 과제 16: 순차 탐색과 이진 탐색의 성능 비교
 * 순차 탐색 vs 퀵 정렬 + 이진 탐색
 *
 * 실행 방법:
 *   gcc search_compare.c -o search_compare
 *   ./search_compare dataset_id_ascending.csv
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STUDENTS 40000
#define NAME_LEN 32
#define MAX_K 1000

typedef struct {
    int id;
    char name[NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    int total;
} Student;

/* 이름 비교 횟수를 세는 전역 변수 */
long long compare_count = 0;

/* 이름 비교 함수. 호출할 때마다 1회로 센다. */
int compare_name(const char *a, const char *b) {
    compare_count++;
    return strcmp(a, b);
}

/* ---------- 1. CSV 읽기 ---------- */
int read_csv(const char *path, Student *arr) {
    FILE *fp = fopen(path, "r");
    char line[256];
    int n = 0;

    if (fp == NULL) {
        printf("File open error: %s\n", path);
        return -1;
    }

    /* 첫 줄은 제목이라서 건너뛴다 */
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL && n < MAX_STUDENTS) {
        Student s;
        char gender_buf[8];

        /* 줄 끝의 \r\n 제거 */
        line[strcspn(line, "\r\n")] = '\0';

        if (sscanf(line, "%d,%31[^,],%7[^,],%d,%d,%d",
                   &s.id, s.name, gender_buf,
                   &s.korean, &s.english, &s.math) != 6) {
            continue;
        }
        s.gender = gender_buf[0];
        s.total = s.korean + s.english + s.math;
        arr[n++] = s;
    }

    fclose(fp);
    return n;
}

/* ---------- 학생 정보 출력 ---------- */
void print_student(const Student *s) {
    printf("Search Result\n");
    printf("Name    : %s\n", s->name);
    printf("Korean  : %d\n", s->korean);
    printf("English : %d\n", s->english);
    printf("Math    : %d\n", s->math);
    printf("Total   : %d\n\n", s->total);
}

/* ---------- 2-1. 순차 탐색 ---------- */
/* 동명이인을 모두 찾기 위해 끝까지 비교한다.
   찾은 학생 수를 반환한다. print가 1이면 결과를 출력한다. */
int sequential_search(const Student *arr, int n, const char *name, int print) {
    int found = 0;
    for (int i = 0; i < n; i++) {
        if (compare_name(arr[i].name, name) == 0) {
            found++;
            if (print) print_student(&arr[i]);
        }
    }
    return found;
}

/* ---------- 2-2. 퀵 정렬 ---------- */
void swap_student(Student *a, Student *b) {
    Student t = *a;
    *a = *b;
    *b = t;
}

/* 중간 값을 pivot으로 쓰는 Hoare 분할 방식.
   이름이 같은 데이터가 많아도 느려지지 않는다. */
void quick_sort(Student *arr, int left, int right) {
    while (left < right) {
        char pivot[NAME_LEN];
        int i = left, j = right;

        strcpy(pivot, arr[left + (right - left) / 2].name);

        while (i <= j) {
            while (compare_name(arr[i].name, pivot) < 0) i++;
            while (compare_name(arr[j].name, pivot) > 0) j--;
            if (i <= j) {
                swap_student(&arr[i], &arr[j]);
                i++;
                j--;
            }
        }

        /* 짧은 쪽은 재귀, 긴 쪽은 반복문으로 처리한다 */
        if (j - left < right - i) {
            quick_sort(arr, left, j);
            left = i;
        } else {
            quick_sort(arr, i, right);
            right = j;
        }
    }
}

/* ---------- 2-3. 이진 탐색 ---------- */
/* 같은 이름 중 가장 앞의 위치를 찾는다.
   그 뒤에 오른쪽으로 가면서 동명이인을 추가로 확인한다. */
int binary_search_all(const Student *arr, int n, const char *name, int print) {
    int low = 0, high = n - 1, first = -1;
    int found = 0;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        int c = compare_name(name, arr[mid].name);
        if (c == 0) {
            first = mid;
            high = mid - 1;      /* 더 앞에 같은 이름이 있는지 확인 */
        } else if (c < 0) {
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }

    if (first == -1) return 0;

    /* 동명이인 확인 (이 비교도 횟수에 포함) */
    for (int i = first; i < n; i++) {
        if (compare_name(name, arr[i].name) != 0) break;
        found++;
        if (print) print_student(&arr[i]);
    }
    return found;
}

/* ---------- 검색 이름 목록 만들기 ---------- */
/* 존재하는 이름과 존재하지 않는 이름을 섞는다.
   고정된 seed를 써서 실행할 때마다 같은 목록이 나온다. */
void make_search_list(const Student *arr, int n, char list[][NAME_LEN], int k) {
    srand(12345);
    for (int i = 0; i < k; i++) {
        if (i % 4 == 3) {
            /* 4개 중 1개는 없는 이름 */
            sprintf(list[i], "NoName%d", i);
        } else {
            strcpy(list[i], arr[rand() % n].name);
        }
    }
}

int main(int argc, char *argv[]) {
    static Student original[MAX_STUDENTS];
    static Student sorted[MAX_STUDENTS];
    static char search_list[MAX_K][NAME_LEN];
    const char *path = (argc > 1) ? argv[1] : "dataset_id_ascending.csv";
    /* 검색할 이름은 코드에서 정한다. 입력은 필요 없다. */
    const char *name = (argc > 2) ? argv[2] : "Liam";
    int n;

    n = read_csv(path, original);
    if (n <= 0) return 1;

    /* 이름 하나 검색해서 결과 보여주기 */
    int found = sequential_search(original, n, name, 1);
    if (found == 0) printf("Not found: %s\n\n", name);

    /* ---------- 실험 ---------- */
    /* 검색 이름 목록은 한 번 만들고, K가 커지면 앞에서부터 더 사용한다. */
    make_search_list(original, n, search_list, MAX_K);

    /* 퀵 정렬 비용은 한 번만 측정한다. */
    memcpy(sorted, original, sizeof(Student) * n);
    compare_count = 0;
    quick_sort(sorted, 0, n - 1);
    long long sort_cost = compare_count;

    /* 출력할 K 값들 */
    int ks[] = {1, 2, 5, 10, 15, 20, 30, 50, 100, 200, 500, 1000};
    int ks_count = sizeof(ks) / sizeof(ks[0]);
    int next = 0;

    long long seq_total = 0, bin_search_total = 0;
    int crossover_k = -1;

    printf("Comparison Results\n\n");
    printf("%-8s %-16s %-16s\n", "K", "Sequential", "Quick + Binary");
    printf("--------------------------------------------\n");

    for (int k = 1; k <= MAX_K; k++) {
        /* 같은 이름으로 두 방법을 각각 검색한다 */
        compare_count = 0;
        int a = sequential_search(original, n, search_list[k - 1], 0);
        seq_total += compare_count;

        compare_count = 0;
        int b = binary_search_all(sorted, n, search_list[k - 1], 0);
        bin_search_total += compare_count;

        if (a != b) {
            printf("Result mismatch at K=%d (%s)\n", k, search_list[k - 1]);
        }

        long long bin_total = sort_cost + bin_search_total;

        /* 이진 탐색 방식이 처음으로 더 적어지는 K */
        if (crossover_k == -1 && bin_total < seq_total) {
            crossover_k = k;
        }

        if (next < ks_count && k == ks[next]) {
            printf("%-8d %-16lld %-16lld\n", k, seq_total, bin_total);
            next++;
        }
    }

    printf("\nBinary approach becomes better at K = %d\n", crossover_k);
    return 0;
}
