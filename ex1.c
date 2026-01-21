
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct {
    char first[128];
    char second[128];
    char fingerprint[16]; /* 9 + '\0' */
    char position[32];
} Entry;

static int fp_seen(const Entry *arr, int n, const char *fp) {
    for (int i = 0; i < n; i++) {
        if (strcmp(arr[i].fingerprint, fp) == 0) return 1;
    }
    return 0;
}

static int pos_rank(const char *pos) {
    if (strcmp(pos, "Boss") == 0) return 0;
    if (strcmp(pos, "Right Hand") == 0) return 1;
    if (strcmp(pos, "Left Hand") == 0) return 2;
    if (strcmp(pos, "Support_Right") == 0) return 3;
    if (strcmp(pos, "Support_Left") == 0) return 4;
    return 5;
}

static void write_entries(FILE *out, const Entry *arr, int n, int rank) {
    for (int i = 0; i < n; i++) {
        if (pos_rank(arr[i].position) != rank) continue;
        fprintf(out, "First Name: %s\n", arr[i].first);
        fprintf(out, "Second Name: %s\n", arr[i].second);
        fprintf(out, "Fingerprint: %s\n", arr[i].fingerprint);
        fprintf(out, "Position: %s\n\n", arr[i].position);
    }
}

/* Create an "uncorrupted" stream:
   keep only A-Z, a-z, 0-9 and ':'.
   This also removes whitespace and the corruption characters (# ? ! @ & $ .). */
static char *make_stream(const char *buf, size_t len) {
    char *s = (char*)malloc(len + 1);
    if (!s) return NULL;
    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)buf[i];
        if (isalnum(c) || c == ':') {
            s[j++] = (char)c;
        }
    }
    s[j] = '\0';
    return s;
}

static void copy_slice(char *dst, size_t dst_sz, const char *a, const char *b) {
    if (!dst || dst_sz == 0) return;
    size_t n = (size_t)(b - a);
    if (n >= dst_sz) n = dst_sz - 1;
    memcpy(dst, a, n);
    dst[n] = '\0';
}

static int normalize_position(char *pos) {
    /* pos currently without spaces and punctuation, e.g. "RightHand" */
    if (strcmp(pos, "Boss") == 0) {
        strcpy(pos, "Boss");
        return 1;
    }
    if (strcmp(pos, "RightHand") == 0) {
        strcpy(pos, "Right Hand");
        return 1;
    }
    if (strcmp(pos, "LeftHand") == 0) {
        strcpy(pos, "Left Hand");
        return 1;
    }
    if (strcmp(pos, "SupportRight") == 0) {
        strcpy(pos, "Support_Right");
        return 1;
    }
    if (strcmp(pos, "SupportLeft") == 0) {
        strcpy(pos, "Support_Left");
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        printf("Usage: %s <input_corrupted.txt> <output_clean.txt>\n", argv[0]);
        return 0;
    }

    const char *in_path = argv[1];
    const char *out_path = argv[2];

    FILE *in = fopen(in_path, "rb");
    if (!in) {
        printf("Error opening file: %s\n", in_path);
        return 0;
    }

    fseek(in, 0, SEEK_END);
    long szl = ftell(in);
    if (szl < 0) szl = 0;
    fseek(in, 0, SEEK_SET);

    size_t sz = (size_t)szl;
    char *buf = (char*)malloc(sz + 1);
    if (!buf) {
        printf("Error: memory allocation failed\n");
        fclose(in);
        return 0;
    }
    size_t got = fread(buf, 1, sz, in);
    buf[got] = '\0';
    fclose(in);

    char *stream = make_stream(buf, got);
    free(buf);
    if (!stream) {
        printf("Error: memory allocation failed\n");
        return 0;
    }

    const char *L1 = "FirstName:";
    const char *L2 = "SecondName:";
    const char *L3 = "Fingerprint:";
    const char *L4 = "Position:";

    Entry *entries = NULL;
    int count = 0, cap = 0;

    const char *p = stream;
    while (1) {
        const char *s1 = strstr(p, L1);
        if (!s1) break;
        const char *v1 = s1 + strlen(L1);

        const char *s2 = strstr(v1, L2);
        if (!s2) break;
        const char *v2 = s2 + strlen(L2);

        const char *s3 = strstr(v2, L3);
        if (!s3) break;
        const char *v3 = s3 + strlen(L3);

        const char *s4 = strstr(v3, L4);
        if (!s4) break;
        const char *v4 = s4 + strlen(L4);

        const char *next = strstr(v4, L1);
        const char *end4 = next ? next : (stream + strlen(stream));

        Entry e;
        memset(&e, 0, sizeof(e));
        copy_slice(e.first, sizeof(e.first), v1, s2);
        copy_slice(e.second, sizeof(e.second), v2, s3);
        copy_slice(e.fingerprint, sizeof(e.fingerprint), v3, s4);
        copy_slice(e.position, sizeof(e.position), v4, end4);

        /* fingerprints must be exactly 9 chars */
        if (strlen(e.fingerprint) == 9 && normalize_position(e.position)) {
            if (!fp_seen(entries, count, e.fingerprint)) {
                if (count == cap) {
                    int new_cap = (cap == 0) ? 16 : cap * 2;
                    Entry *tmp = (Entry*)realloc(entries, (size_t)new_cap * sizeof(Entry));
                    if (!tmp) {
                        printf("Error: memory allocation failed\n");
                        free(entries);
                        free(stream);
                        return 0;
                    }
                    entries = tmp;
                    cap = new_cap;
                }
                entries[count++] = e;
            }
        }

        p = end4;
    }

    free(stream);

    FILE *out = fopen(out_path, "w");
    if (!out) {
        printf("Error opening file: %s\n", out_path);
        free(entries);
        return 0;
    }

    write_entries(out, entries, count, 0);
    write_entries(out, entries, count, 1);
    write_entries(out, entries, count, 2);
    write_entries(out, entries, count, 3);
    write_entries(out, entries, count, 4);

    fclose(out);
    free(entries);
    return 0;
}
