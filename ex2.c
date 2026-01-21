
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "org_tree.h"
#define FP_LEN 9

static void print_success(int mask, char *op, char* fingerprint, char* First_Name, char* Second_Name)
{
    /* Use CRLF to match the reference outputs (Windows-style line endings). */
    printf("Successful Decrypt! The Mask used was mask_%d of type (%s) and The fingerprint was %.*s belonging to %s %s\n",
                       mask, op, FP_LEN, fingerprint, First_Name, Second_Name);
}

static void print_unsuccess()
{
    /* Use CRLF to match the reference outputs (Windows-style line endings). */
    printf("Unsuccesful decrypt, Looks like he got away\n");
}

static int read_cipher_bytes(const char *path, uint8_t out[FP_LEN]) {
    FILE *f = fopen(path, "r");
    if (!f) {
        printf("Error opening file: %s\n", path);
        return 0;
    }

    char line[128];
    int idx = 0;
    while (idx < FP_LEN && fgets(line, sizeof(line), f)) {
        /* strip newline */
        size_t n = strcspn(line, "\n");
        line[n] = '\0';
        if (n == 0) continue;

        /* expect 8 bits */
        uint8_t v = 0;
        for (size_t i = 0; i < 8 && line[i]; i++) {
            v <<= 1;
            if (line[i] == '1') v |= 1;
        }
        out[idx++] = v;
    }

    fclose(f);
    return (idx == FP_LEN);
}

static int fingerprint_matches(const char fp[FP_LEN+1], const uint8_t cipher[FP_LEN], int mask, int is_xor) {
    for (int i = 0; i < FP_LEN; i++) {
        uint8_t plain = (uint8_t)fp[i];
        uint8_t c = is_xor ? (uint8_t)(plain ^ (uint8_t)mask) : (uint8_t)(plain & (uint8_t)mask);
        if (c != cipher[i]) return 0;
    }
    return 1;
}

static int try_node(const Node *node, const uint8_t cipher[FP_LEN], int start_s) {
    if (!node) return 0;

    for (int mask = start_s; mask <= start_s + 10; mask++) {
        if (fingerprint_matches(node->fingerprint, cipher, mask, 1)) {
            print_success(mask, "XOR", (char*)node->fingerprint, (char*)node->first, (char*)node->second);
            return 1;
        }
        if (fingerprint_matches(node->fingerprint, cipher, mask, 0)) {
            print_success(mask, "AND", (char*)node->fingerprint, (char*)node->first, (char*)node->second);
            return 1;
        }
    }
    return 0;
}

static int search_org_for_match(const Org *org, const uint8_t cipher[FP_LEN], int start_s) {
    if (!org) return 0;

    if (org->boss && try_node(org->boss, cipher, start_s)) return 1;

    if (org->left_hand) {
        if (try_node(org->left_hand, cipher, start_s)) return 1;
        const Node *cur = org->left_hand->left; /* support-left head */
        while (cur) {
            if (try_node(cur, cipher, start_s)) return 1;
            cur = cur->next;
        }
    }

    if (org->right_hand) {
        if (try_node(org->right_hand, cipher, start_s)) return 1;
        const Node *cur = org->right_hand->left; /* support-right head */
        while (cur) {
            if (try_node(cur, cipher, start_s)) return 1;
            cur = cur->next;
        }
    }

    return 0;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        printf("Usage: %s <clean_file.txt> <cipher_bits.txt> <mask_start_s>\n", argv[0]);
        return 0;
    }

    const char *clean_path = argv[1];
    const char *cipher_path = argv[2];
    int start_s = atoi(argv[3]);

    uint8_t cipher[FP_LEN] = {0};
    if (!read_cipher_bytes(cipher_path, cipher)) {
        /* read_cipher_bytes already printed the error message on open failure;
           if format is wrong, just treat as unsuccessful. */
        return 0;
    }

    Org org = build_org_from_clean_file(clean_path);
    /* build_org_from_clean_file prints error and returns empty org on open failure */
    if (!org.boss && !org.left_hand && !org.right_hand) {
        /* if file open failed, exit gracefully */
        return 0;
    }

    if (!search_org_for_match(&org, cipher, start_s)) {
        print_unsuccess();
    }

    free_org(&org);
    return 0;
}
