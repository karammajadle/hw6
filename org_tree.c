
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "org_tree.h"

static void trim_inplace(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    size_t start = 0;
    while (start < n && isspace((unsigned char)s[start])) start++;
    size_t end = n;
    while (end > start && isspace((unsigned char)s[end-1])) end--;

    if (start > 0) memmove(s, s + start, end - start);
    s[end - start] = '\0';
}

static Node* make_node(const char *first, const char *second, const char *fp, const char *pos) {
    Node *node = (Node*)calloc(1, sizeof(Node));
    if (!node) return NULL;

    snprintf(node->first, MAX_FIELD, "%s", first ? first : "");
    snprintf(node->second, MAX_FIELD, "%s", second ? second : "");
    snprintf(node->fingerprint, MAX_FIELD, "%s", fp ? fp : "");
    snprintf(node->position, MAX_POS, "%s", pos ? pos : "");
    node->left = node->right = node->next = NULL;
    return node;
}

static void print_node_4lines(const Node *n) {
    if (!n) return;
    printf("First Name: %s\n", n->first);
    printf("Second Name: %s\n", n->second);
    printf("Fingerprint: %s\n", n->fingerprint);
    printf("Position: %s\n\n", n->position);
}

static void append_support(Node **head, Node *support) {
    if (!support) return;
    support->next = NULL;

    if (!(*head)) {
        *head = support;
        return;
    }
    Node *cur = *head;
    while (cur->next) cur = cur->next;
    cur->next = support;
}

Org build_org_from_clean_file(const char *path) {
    Org org;
    org.boss = NULL;
    org.left_hand = NULL;
    org.right_hand = NULL;

    FILE *f = fopen(path, "r");
    if (!f) {
        /* As per assignment: print error and return "empty" org. */
        printf("Error opening file: %s\n", path);
        return org;
    }

    char line[512];
    char first[MAX_FIELD] = {0};
    char second[MAX_FIELD] = {0};
    char fp[MAX_FIELD] = {0};
    char pos[MAX_POS] = {0};

    int got_fields = 0;

    while (fgets(line, sizeof(line), f)) {
        /* Skip blank lines; entries are separated by blank line. */
        if (line[0] == '\n' || line[0] == '\r') {
            continue;
        }

        if (strncmp(line, "First Name:", 11) == 0) {
            strncpy(first, line + 11, sizeof(first)-1); first[sizeof(first)-1]='\0';
            trim_inplace(first);
            got_fields |= 1;
        } else if (strncmp(line, "Second Name:", 12) == 0) {
            strncpy(second, line + 12, sizeof(second)-1); second[sizeof(second)-1]='\0';
            trim_inplace(second);
            got_fields |= 2;
        } else if (strncmp(line, "Fingerprint:", 12) == 0) {
            strncpy(fp, line + 12, sizeof(fp)-1); fp[sizeof(fp)-1]='\0';
            trim_inplace(fp);
            got_fields |= 4;
        } else if (strncmp(line, "Position:", 9) == 0) {
            strncpy(pos, line + 9, sizeof(pos)-1); pos[sizeof(pos)-1]='\0';
            trim_inplace(pos);
            got_fields |= 8;
        }

        if (got_fields == 0xF) {
            Node *node = make_node(first, second, fp, pos);
            if (!node) {
                printf("Error: memory allocation failed\n");
                fclose(f);
                free_org(&org);
                return org;
            }

            if (strcmp(pos, "Boss") == 0) {
                org.boss = node;
            } else if (strcmp(pos, "Left Hand") == 0) {
                org.left_hand = node;
            } else if (strcmp(pos, "Right Hand") == 0) {
                org.right_hand = node;
            } else if (strcmp(pos, "Support Left") == 0) {
                /* store support list head in left_hand->left */
                if (org.left_hand) {
                    append_support(&org.left_hand->left, node);
                } else {
                    /* If clean file is malformed order, just leak into org as best effort:
                       keep as isolated list under boss->left later if possible. */
                    append_support(&org.left_hand, node);
                }
            } else if (strcmp(pos, "Support Right") == 0) {
                if (org.right_hand) {
                    append_support(&org.right_hand->left, node);
                } else {
                    append_support(&org.right_hand, node);
                }
            } else {
                /* Unknown position: free node and ignore */
                free(node);
            }

            /* reset */
            first[0] = second[0] = fp[0] = pos[0] = '\0';
            got_fields = 0;
        }
    }

    fclose(f);

    /* Connect boss children if present */
    if (org.boss) {
        org.boss->left = org.left_hand;
        org.boss->right = org.right_hand;
    }

    return org;
}

void print_tree_order(const Org *org) {
    if (!org) return;

    /* Boss -> Left Hand -> Left Supports -> Right Hand -> Right Supports */
    if (org->boss) print_node_4lines(org->boss);

    if (org->left_hand) {
        print_node_4lines(org->left_hand);
        Node *cur = org->left_hand->left; /* head of support-left list */
        while (cur) {
            print_node_4lines(cur);
            cur = cur->next;
        }
    }

    if (org->right_hand) {
        print_node_4lines(org->right_hand);
        Node *cur = org->right_hand->left; /* head of support-right list */
        while (cur) {
            print_node_4lines(cur);
            cur = cur->next;
        }
    }
}

static void free_support_list(Node *head) {
    Node *cur = head;
    while (cur) {
        Node *nxt = cur->next;
        free(cur);
        cur = nxt;
    }
}

void free_org(Org *org) {
    if (!org) return;

    /* Free supports first (stored as lists under hand->left) */
    if (org->left_hand) {
        free_support_list(org->left_hand->left);
        org->left_hand->left = NULL;
    }
    if (org->right_hand) {
        free_support_list(org->right_hand->left);
        org->right_hand->left = NULL;
    }

    if (org->boss) {
        free(org->boss);
        org->boss = NULL;
    }
    if (org->left_hand) {
        free(org->left_hand);
        org->left_hand = NULL;
    }
    if (org->right_hand) {
        free(org->right_hand);
        org->right_hand = NULL;
    }
}
