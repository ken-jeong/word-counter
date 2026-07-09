/* benchCompare.c — 자료구조별 단어 빈도 카운터 성능 비교
 *
 * 동일한 기능(집계/단어탐색/단어정렬/빈도정렬/빈도탐색)을
 * 4가지 자료구조로 구현하고 각 단계별 소요 시간을 측정한다.
 *   1. 비정렬 배열  : 선형 탐색 O(n)
 *   2. 정렬 배열    : 이진 탐색 O(log n), 삽입 시 memmove O(n)
 *   3. 이진 탐색 트리: 평균 O(log n) (비균형)
 *   4. 해시 테이블  : 평균 O(1) (uthash, 기존 과제 구현)
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "uthash.h"

#define FILE_PATH "../words/tom-word-list.txt"
#define SEARCH_REPS 10 /* 탐색 단계 반복 횟수(평균으로 보고) */

typedef struct { const char *word; int count; } Pair;

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e3 + ts.tv_nsec / 1e6;
}

/* ---------- 토큰 로드: 파일 전체를 읽어 포인터 배열로 ---------- */
static char **load_tokens(size_t *n_out) {
    FILE *fp = fopen(FILE_PATH, "r");
    if (!fp) { perror(FILE_PATH); exit(1); }
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *buf = malloc(sz + 1);
    fread(buf, 1, sz, fp);
    buf[sz] = '\0';
    fclose(fp);

    size_t cap = 1024, n = 0;
    char **toks = malloc(cap * sizeof(*toks));
    for (char *t = strtok(buf, " \t\r\n"); t; t = strtok(NULL, " \t\r\n")) {
        if (n == cap) toks = realloc(toks, (cap *= 2) * sizeof(*toks));
        toks[n++] = t;
    }
    *n_out = n;
    return toks; /* buf는 프로그램 종료까지 유지 (토큰이 참조) */
}

/* ---------- 정렬 비교 함수 ---------- */
static int cmp_word_asc(const void *a, const void *b) {
    return strcmp(((const Pair *)a)->word, ((const Pair *)b)->word);
}
static int cmp_freq_desc(const void *a, const void *b) {
    const Pair *pa = a, *pb = b;
    if (pa->count != pb->count) return pb->count - pa->count;
    return strcmp(pa->word, pb->word);
}

/* ================== 1. 비정렬 배열 ================== */
typedef struct { Pair *v; size_t n; } Arr;

static void *arr_build(char **toks, size_t n) {
    Arr *a = malloc(sizeof(*a));
    a->v = malloc(n * sizeof(Pair)); /* 최악(전부 고유) 크기로 한 번에 할당 */
    a->n = 0;
    for (size_t i = 0; i < n; i++) {
        size_t j;
        for (j = 0; j < a->n; j++)
            if (strcmp(a->v[j].word, toks[i]) == 0) { a->v[j].count++; break; }
        if (j == a->n) { a->v[a->n].word = toks[i]; a->v[a->n++].count = 1; }
    }
    return a;
}
static int arr_find(void *ds, const char *w) {
    Arr *a = ds;
    for (size_t j = 0; j < a->n; j++)
        if (strcmp(a->v[j].word, w) == 0) return a->v[j].count;
    return -1;
}
static size_t arr_extract(void *ds, Pair *out) {
    Arr *a = ds;
    memcpy(out, a->v, a->n * sizeof(Pair));
    return a->n;
}
static void arr_destroy(void *ds) { free(((Arr *)ds)->v); free(ds); }

/* ================== 2. 정렬 배열 (이진 탐색) ================== */
/* 이진 탐색: 있으면 인덱스, 없으면 ~(삽입 위치) 반환 */
static long sarr_bsearch(Arr *a, const char *w) {
    size_t lo = 0, hi = a->n;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        int c = strcmp(a->v[mid].word, w);
        if (c == 0) return (long)mid;
        if (c < 0) lo = mid + 1; else hi = mid;
    }
    return ~(long)lo;
}
static void *sarr_build(char **toks, size_t n) {
    Arr *a = malloc(sizeof(*a));
    a->v = malloc(n * sizeof(Pair));
    a->n = 0;
    for (size_t i = 0; i < n; i++) {
        long p = sarr_bsearch(a, toks[i]);
        if (p >= 0) { a->v[p].count++; continue; }
        size_t at = (size_t)~p;
        memmove(a->v + at + 1, a->v + at, (a->n - at) * sizeof(Pair));
        a->v[at].word = toks[i];
        a->v[at].count = 1;
        a->n++;
    }
    return a;
}
static int sarr_find(void *ds, const char *w) {
    long p = sarr_bsearch(ds, w);
    return p >= 0 ? ((Arr *)ds)->v[p].count : -1;
}
/* extract 결과가 이미 단어 오름차순 → 단어 정렬 비용 = 복사뿐 */

/* ================== 3. 이진 탐색 트리 (비균형) ================== */
typedef struct BNode { const char *word; int count; struct BNode *l, *r; } BNode;

static void *bst_build(char **toks, size_t n) {
    BNode *root = NULL;
    for (size_t i = 0; i < n; i++) {
        BNode **p = &root;
        while (*p) {
            int c = strcmp(toks[i], (*p)->word);
            if (c == 0) break;
            p = c < 0 ? &(*p)->l : &(*p)->r;
        }
        if (*p) { (*p)->count++; continue; }
        BNode *nd = malloc(sizeof(*nd));
        nd->word = toks[i]; nd->count = 1; nd->l = nd->r = NULL;
        *p = nd;
    }
    return root;
}
static int bst_find(void *ds, const char *w) {
    BNode *p = ds;
    while (p) {
        int c = strcmp(w, p->word);
        if (c == 0) return p->count;
        p = c < 0 ? p->l : p->r;
    }
    return -1;
}
static size_t bst_inorder(BNode *p, Pair *out, size_t i) {
    if (!p) return i;
    i = bst_inorder(p->l, out, i);
    out[i].word = p->word; out[i++].count = p->count;
    return bst_inorder(p->r, out, i);
}
static size_t bst_extract(void *ds, Pair *out) { return bst_inorder(ds, out, 0); }
static void bst_free(BNode *p) {
    if (!p) return;
    bst_free(p->l); bst_free(p->r); free(p);
}
static void bst_destroy(void *ds) { bst_free(ds); }

/* ================== 4. 해시 테이블 (uthash) ================== */
typedef struct { const char *word; int count; UT_hash_handle hh; } HEntry;
typedef struct { HEntry *t; } Hash; /* uthash 헤드 포인터 보관용 */

static void *hash_build(char **toks, size_t n) {
    Hash *h = malloc(sizeof(*h));
    h->t = NULL;
    for (size_t i = 0; i < n; i++) {
        HEntry *e;
        HASH_FIND_STR(h->t, toks[i], e);
        if (e) { e->count++; continue; }
        e = malloc(sizeof(*e));
        e->word = toks[i]; e->count = 1;
        HASH_ADD_KEYPTR(hh, h->t, e->word, strlen(e->word), e);
    }
    return h;
}
static int hash_find(void *ds, const char *w) {
    HEntry *e;
    HASH_FIND_STR(((Hash *)ds)->t, w, e);
    return e ? e->count : -1;
}
static size_t hash_extract(void *ds, Pair *out) {
    size_t i = 0;
    HEntry *cur, *tmp;
    HASH_ITER(hh, ((Hash *)ds)->t, cur, tmp) {
        out[i].word = cur->word; out[i++].count = cur->count;
    }
    return i;
}
static void hash_destroy(void *ds) {
    Hash *h = ds;
    HEntry *cur, *tmp;
    HASH_ITER(hh, h->t, cur, tmp) { HASH_DEL(h->t, cur); free(cur); }
    free(h);
}

/* ================== 벤치마크 하네스 ================== */
typedef struct {
    const char *name;
    void *(*build)(char **, size_t);
    int (*find)(void *, const char *);
    size_t (*extract)(void *, Pair *); /* DS의 자연 순서로 복사 */
    int extract_sorted;                /* extract 결과가 이미 단어 오름차순인가 */
    void (*destroy)(void *);
} DS;

int main(void) {
    size_t ntok;
    char **toks = load_tokens(&ntok);

    DS list[] = {
        { "비정렬 배열", arr_build,  arr_find,  arr_extract, 0, arr_destroy  },
        { "정렬 배열",   sarr_build, sarr_find, arr_extract, 1, arr_destroy  },
        { "BST",         bst_build,  bst_find,  bst_extract, 1, bst_destroy  },
        { "해시 테이블", hash_build, hash_find, hash_extract, 0, hash_destroy },
    };
    int nds = sizeof(list) / sizeof(*list);

    /* 정답 기준(고유 단어 목록)은 해시로 먼저 산출 */
    void *ref = hash_build(toks, ntok);
    Pair *uniq = malloc(ntok * sizeof(Pair));
    size_t nuniq = hash_extract(ref, uniq);
    hash_destroy(ref);

    printf("입력 단어 총 %zu개, 고유 단어 %zu개 (탐색 %d회 반복 평균)\n\n",
           ntok, nuniq, SEARCH_REPS);
    printf("%-14s %12s %12s %12s %12s %12s\n",
           "자료구조", "집계(ms)", "단어탐색(ms)", "단어정렬(ms)",
           "빈도정렬(ms)", "빈도탐색(ms)");

    Pair *work = malloc(nuniq * sizeof(Pair));
    for (int d = 0; d < nds; d++) {
        DS *ds = &list[d];
        double t0, t_build, t_search, t_wsort, t_fsort, t_fsearch;

        /* 집계: 전체 토큰 삽입/증가 */
        t0 = now_ms();
        void *h = ds->build(toks, ntok);
        t_build = now_ms() - t0;

        /* 검증: 고유 단어 수와 빈도가 기준과 일치하는지 */
        size_t got = ds->extract(h, work);
        if (got != nuniq) { fprintf(stderr, "%s: 고유 단어 수 불일치\n", ds->name); return 1; }
        for (size_t i = 0; i < nuniq; i++)
            if (ds->find(h, uniq[i].word) != uniq[i].count) {
                fprintf(stderr, "%s: '%s' 빈도 불일치\n", ds->name, uniq[i].word);
                return 1;
            }

        /* 단어 탐색: 고유 단어 전체를 각각 조회 */
        t0 = now_ms();
        for (int r = 0; r < SEARCH_REPS; r++)
            for (size_t i = 0; i < nuniq; i++)
                ds->find(h, uniq[i].word);
        t_search = (now_ms() - t0) / SEARCH_REPS;

        /* 단어 오름차순 정렬: 추출 + (필요 시) qsort */
        t0 = now_ms();
        ds->extract(h, work);
        if (!ds->extract_sorted)
            qsort(work, nuniq, sizeof(Pair), cmp_word_asc);
        t_wsort = now_ms() - t0;

        /* 빈도 내림차순 정렬: 추출 + qsort */
        t0 = now_ms();
        ds->extract(h, work);
        qsort(work, nuniq, sizeof(Pair), cmp_freq_desc);
        t_fsort = now_ms() - t0;

        /* 빈도 탐색: 특정 빈도와 일치하는 단어 선형 탐색 (구조 무관 O(u)) */
        volatile int hits = 0;
        t0 = now_ms();
        for (int r = 0; r < SEARCH_REPS; r++)
            for (size_t i = 0; i < nuniq; i++)
                if (work[i].count == 33) hits++;
        t_fsearch = (now_ms() - t0) / SEARCH_REPS;

        printf("%-14s %12.3f %12.3f %12.3f %12.3f %12.3f\n",
               ds->name, t_build, t_search, t_wsort, t_fsort, t_fsearch);
        ds->destroy(h);
    }
    free(work); free(uniq); free(toks);
    return 0;
}
