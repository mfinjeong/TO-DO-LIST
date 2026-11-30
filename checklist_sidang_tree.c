#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME 48
#define MAX_DEPTH 32

typedef struct Node {
    char name[MAX_NAME];
    bool is_task;
    bool done;
    int depth;
    struct Node *first_child;
    struct Node *next_sibling;
} Node;

static Node *create_node(const char *name, bool is_task, int depth) {
    Node *node = malloc(sizeof(*node));
    if (!node) {
        perror("Gagal mengalokasikan memori");
        return NULL;
    }

    snprintf(node->name, sizeof(node->name), "%s", name);
    node->is_task = is_task;
    node->done = false;
    node->depth = depth;
    node->first_child = NULL;
    node->next_sibling = NULL;
    return node;
}

static void free_tree(Node *node) {
    if (!node)
        return;
    free_tree(node->first_child);
    free_tree(node->next_sibling);
    free(node);
}

static Node *find_node(Node *node, const char *name) {
    if (!node)
        return NULL;
    if (strcmp(node->name, name) == 0)
        return node;

    Node *found = find_node(node->first_child, name);
    return found ? found : find_node(node->next_sibling, name);
}

static void append_child(Node *parent, Node *child) {
    Node **position = &parent->first_child;
    while (*position)
        position = &(*position)->next_sibling;
    *position = child;
}

static bool delete_node(Node *parent, const char *name) {
    Node **position = &parent->first_child;
    while (*position) {
        if (strcmp((*position)->name, name) == 0) {
            Node *target = *position;
            *position = target->next_sibling;
            target->next_sibling = NULL;
            free_tree(target);
            return true;
        }
        if (delete_node(*position, name))
            return true;
        position = &(*position)->next_sibling;
    }
    return false;
}

static void print_node(const Node *node, bool is_last,
                       const bool ancestor_has_next[]) {
    for (int i = 0; i < node->depth - 1; i++)
        printf("%s", ancestor_has_next[i] ? "|   " : "    ");
    if (node->depth > 0)
        printf("%s", is_last ? "`-- " : "|-- ");

    if (node->is_task)
        printf("[%c] %s\n", node->done ? 'x' : ' ', node->name);
    else
        printf("%s/\n", node->name);

    for (const Node *child = node->first_child; child; child = child->next_sibling) {
        bool next[MAX_DEPTH] = {false};
        memcpy(next, ancestor_has_next, sizeof(next));
        if (node->depth > 0 && node->depth <= MAX_DEPTH)
            next[node->depth - 1] = !is_last;
        print_node(child, child->next_sibling == NULL, next);
    }
}

static void show_tree(const Node *root) {
    bool ancestor_has_next[MAX_DEPTH] = {false};
    print_node(root, true, ancestor_has_next);
}

static void count_tasks(const Node *node, int *total, int *done) {
    if (!node)
        return;
    if (node->is_task) {
        (*total)++;
        if (node->done)
            (*done)++;
    }
    count_tasks(node->first_child, total, done);
    count_tasks(node->next_sibling, total, done);
}

static bool add_seed(Node *parent, const char *name, bool is_task) {
    Node *node = create_node(name, is_task, parent->depth + 1);
    if (!node)
        return false;
    append_child(parent, node);
    return true;
}

static bool seed_tree(Node *root) {
    Node *dokumen = create_node("Dokumen", false, 1);
    Node *presentasi = create_node("Presentasi", false, 1);
    Node *demo = create_node("Demo", false, 1);
    Node *latihan = create_node("Latihan", false, 1);
    if (!dokumen || !presentasi || !demo || !latihan) {
        free(dokumen);
        free(presentasi);
        free(demo);
        free(latihan);
        return false;
    }

    append_child(root, dokumen);
    append_child(root, presentasi);
    append_child(root, demo);
    append_child(root, latihan);

    return add_seed(dokumen, "Periksa_Laporan", true) &&
           add_seed(dokumen, "Siapkan_File_Final", true) &&
           add_seed(presentasi, "Susun_Slide", true) &&
           add_seed(presentasi, "Atur_Durasi", true) &&
           add_seed(demo, "Uji_Demo", true) &&
           add_seed(demo, "Siapkan_Data", true) &&
           add_seed(latihan, "Latihan_Presentasi", true) &&
           add_seed(latihan, "Siapkan_Jawaban", true);
}

static bool valid_name(const char *name) {
    return name && *name && strlen(name) < MAX_NAME;
}

static bool read_line(char *buffer, size_t size) {
    if (!fgets(buffer, (int)size, stdin))
        return false;

    size_t length = strlen(buffer);
    if (length > 0 && buffer[length - 1] != '\n') {
        int ch = getchar();
        if (ch != '\n' && ch != EOF) {
            while ((ch = getchar()) != '\n' && ch != EOF)
                ;
            printf("Input terlalu panjang, coba lagi.\n");
            buffer[0] = '\0';
        }
    }
    return true;
}

static void show_help(void) {
    printf("Perintah (gunakan nama tanpa spasi, contoh: Latihan_Presentasi):\n"
           "  kategori <induk> <nama>  - tambah kategori\n"
           "  tugas <kategori> <nama>  - tambah tugas\n"
           "  selesai <nama_tugas>     - tandai tugas selesai\n"
           "  batal <nama_tugas>       - tandai tugas belum selesai\n"
           "  hapus <nama>             - hapus tugas/kategori beserta isinya\n"
           "  lihat                    - tampilkan tree\n"
           "  ringkasan                - tampilkan progres tugas\n"
           "  bantuan                  - tampilkan bantuan\n"
           "  keluar                   - tutup program\n");
}

int main(void) {
    Node *root = create_node("Persiapan_Sidang", false, 0);
    if (!root)
        return EXIT_FAILURE;
    if (!seed_tree(root)) {
        free_tree(root);
        return EXIT_FAILURE;
    }

    printf("Checklist Persiapan Sidang Proyek (Tree)\n");
    show_tree(root);
    show_help();

    char line[160];
    for (;;) {
        printf("\n> ");
        fflush(stdout);
        if (!read_line(line, sizeof(line))) {
            printf("\n");
            break;
        }

        char *command = strtok(line, " \t\r\n");
        if (!command)
            continue;
        char *arg1 = strtok(NULL, " \t\r\n");
        char *arg2 = strtok(NULL, " \t\r\n");
        char *extra = strtok(NULL, " \t\r\n");

        if (strcmp(command, "keluar") == 0 && !arg1) {
            break;
        } else if (strcmp(command, "bantuan") == 0 && !arg1) {
            show_help();
        } else if (strcmp(command, "lihat") == 0 && !arg1) {
            show_tree(root);
        } else if (strcmp(command, "ringkasan") == 0 && !arg1) {
            int total = 0;
            int done = 0;
            count_tasks(root, &total, &done);
            printf("Progres: %d dari %d tugas selesai (%.0f%%).\n",
                   done, total, total ? 100.0 * done / total : 0.0);
        } else if (strcmp(command, "kategori") == 0 || strcmp(command, "tugas") == 0) {
            bool is_task = strcmp(command, "tugas") == 0;
            Node *parent = arg1 ? find_node(root, arg1) : NULL;
            if (!arg1 || !valid_name(arg2) || extra) {
                printf("Format: %s <induk> <nama>\n", command);
            } else if (!parent || parent->is_task) {
                printf("Induk tidak ditemukan atau bukan kategori.\n");
            } else if (parent->depth >= MAX_DEPTH) {
                printf("Kategori sudah mencapai kedalaman maksimum.\n");
            } else if (find_node(root, arg2)) {
                printf("Nama '%s' sudah digunakan.\n", arg2);
            } else {
                Node *node = create_node(arg2, is_task, parent->depth + 1);
                if (node) {
                    append_child(parent, node);
                    show_tree(root);
                }
            }
        } else if (strcmp(command, "selesai") == 0 || strcmp(command, "batal") == 0) {
            Node *task = arg1 ? find_node(root, arg1) : NULL;
            if (!arg1 || extra) {
                printf("Format: %s <nama_tugas>\n", command);
            } else if (!task || !task->is_task) {
                printf("Tugas '%s' tidak ditemukan.\n", arg1);
            } else {
                task->done = strcmp(command, "selesai") == 0;
                show_tree(root);
            }
        } else if (strcmp(command, "hapus") == 0) {
            if (!arg1 || extra || strcmp(arg1, root->name) == 0) {
                printf("Format: hapus <nama> (selain '%s')\n", root->name);
            } else if (!delete_node(root, arg1)) {
                printf("Nama '%s' tidak ditemukan.\n", arg1);
            } else {
                show_tree(root);
            }
        } else {
            printf("Perintah tidak dikenal. Ketik 'bantuan' untuk melihat perintah.\n");
        }
    }

    free_tree(root);
    return EXIT_SUCCESS;
}
