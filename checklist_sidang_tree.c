#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    const char *name;
    bool is_task;
    bool done;
    struct Node *first_child;
    struct Node *next_sibling;
} Node;

/* Fixed seed: nodes live for the entire menu session. */
static Node *seed_tree(void) {
    static Node tasks[] = {
        {.name = "Periksa_Laporan", .is_task = true},
        {.name = "Siapkan_File_Final", .is_task = true},
        {.name = "Susun_Slide", .is_task = true},
        {.name = "Atur_Durasi", .is_task = true},
        {.name = "Uji_Demo", .is_task = true},
        {.name = "Siapkan_Data", .is_task = true},
        {.name = "Latihan_Presentasi", .is_task = true},
        {.name = "Siapkan_Jawaban", .is_task = true}
    };
    static Node categories[] = {
        {.name = "Dokumen", .first_child = &tasks[0]},
        {.name = "Presentasi", .first_child = &tasks[2]},
        {.name = "Demo", .first_child = &tasks[4]},
        {.name = "Latihan", .first_child = &tasks[6]}
    };
    static Node root = {.name = "Persiapan_Sidang", .first_child = categories};
    size_t count = sizeof(categories) / sizeof(categories[0]);
    for (size_t i = 0; i < count; ++i) {
        tasks[2*i].next_sibling = &tasks[2*i+1];
        if (i + 1 < count)
            categories[i].next_sibling = &categories[i+1];
    }
    return &root;
}

/* Number task nodes in the same preorder used by visit_tasks. */
static void print_tree(const Node *node, const char *prefix, bool root, int *number) {
    bool last = node->next_sibling == NULL;
    if (!root)
        printf("%s%s", prefix, last ? "`-- " : "|-- ");
    if (node->is_task)
        printf("%d. [%c] %s\n", ++*number, node->done ? 'x' : ' ', node->name);
    else
        printf("%s/\n", node->name);

    /* Prefix needs four columns per level for this fixed seed. */
    char child_prefix[16];
    snprintf(child_prefix, sizeof(child_prefix), "%s%s", prefix,
             root ? "" : last ? "    " : "|   ");
    for (const Node *child = node->first_child; child; child = child->next_sibling)
        print_tree(child, child_prefix, false, number);
}

static void show_tree(const Node *root) {
    int number = 0;
    print_tree(root, "", true, &number);
}

/* Preorder traversal: list, count, or select only task nodes. */
static Node *visit_tasks(Node *node, bool list, int target, int *total, int *done) {
    for (; node; node = node->next_sibling) {
        if (node->is_task) {
            ++*total;
            if (node->done)
                ++*done;
            if (list)
                printf("%d. [%c] %s\n", *total, node->done ? 'x' : ' ', node->name);
            if (*total == target)
                return node;
        }
        Node *found = visit_tasks(node->first_child, list, target, total, done);
        if (found)
            return found;
    }
    return NULL;
}

/* Drain the whole line even when invalid; accept a final line without LF. */
static bool read_choice(const char *prompt, int maximum, int *choice) {
    for (;;) {
        char line[64];
        size_t length = 0;
        bool invalid = false;
        int ch;
        fputs(prompt, stdout);
        fflush(stdout);
        while ((ch = getchar()) != '\n' && ch != EOF) {
            if (ch == '\0' || length == sizeof(line) - 1)
                invalid = true;
            else
                line[length++] = (char)ch;
        }
        if (ch == EOF && (ferror(stdin) || (length == 0 && !invalid)))
            return false;
        line[length] = '\0';
        if (!invalid) {
            char *start = line;
            while (isspace((unsigned char)*start))
                ++start;
            if (*start >= '0' && *start <= '9') {
                char *end;
                errno = 0;
                long value = strtol(start, &end, 10);
                while (isspace((unsigned char)*end))
                    ++end;
                if (errno == 0 && *end == '\0' && value >= 0 && value <= maximum) {
                    *choice = (int)value;
                    return true;
                }
            }
        }
        printf("Pilihan tidak valid. Masukkan angka 0-%d.\n", maximum);
        if (ch == EOF)
            return false;
    }
}

int main(void) {
    Node *root = seed_tree();
    puts("Checklist Persiapan Sidang Proyek\n");
    show_tree(root);
    for (;;) {
        int choice;
        int total = 0;
        int done = 0;
        puts("\n1. Daftar tugas\n"
             "2. Lihat pohon kategori\n"
             "3. Ubah status tugas\n"
             "4. Lihat progres\n"
             "0. Keluar");
        if (!read_choice("Pilihan: ", 4, &choice) || choice == 0)
            break;
        switch (choice) {
        case 1:
            visit_tasks(root, true, 0, &total, &done);
            break;
        case 2:
            show_tree(root);
            break;
        case 3: {
            int number;
            visit_tasks(root, true, 0, &total, &done);
            if (!read_choice("Nomor tugas (0 = kembali): ", total, &number))
                goto finish;
            if (number != 0) {
                total = done = 0;
                Node *task = visit_tasks(root, false, number, &total, &done);
                if (task) {
                    task->done = !task->done;
                    printf("Status: %s %s.\n", task->name,
                           task->done ? "selesai" : "belum selesai");
                    putchar('\n');
                    show_tree(root);
                }
            }
            break;
        }
        case 4:
            visit_tasks(root, false, 0, &total, &done);
            printf("Progres: %d dari %d tugas selesai (%.0f%%).\n",
                   done, total, total ? 100.0 * done / total : 0.0);
            break;
        }
    }
finish:
    if (ferror(stdin)) {
        fputs("Gagal membaca input.\n", stderr);
        return EXIT_FAILURE;
    }
    puts("\nProgram selesai.");
    return EXIT_SUCCESS;
}
