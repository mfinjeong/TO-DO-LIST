#define _POSIX_C_SOURCE 200809L

#include "server.h"

#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define BATAS_BODY 4096

typedef void (*HandlerApi)(FILE *, void *, char *);

static void header_respons(FILE *out, const char *status, const char *tipe) {
    fprintf(out, "HTTP/1.1 %s\r\nContent-Type: %s; charset=utf-8\r\n"
            "Cache-Control: no-store\r\nConnection: close\r\n\r\n", status, tipe);
}

static void respons_error(FILE *out, const char *status, const char *pesan) {
    header_respons(out, status, "application/json");
    fprintf(out, "{\"pesan\":\"%s\"}", pesan);
}

static void kirim_aset(FILE *out, const char *path) {
    const char *nama = NULL;
    const char *tipe = NULL;
    if (strcmp(path, "/") == 0) {
        nama = "web/index.html";
        tipe = "text/html";
    } else if (strcmp(path, "/style.css") == 0) {
        nama = "web/style.css";
        tipe = "text/css";
    } else if (strcmp(path, "/app.js") == 0) {
        nama = "web/app.js";
        tipe = "text/javascript";
    }
    if (!nama) {
        respons_error(out, "404 Not Found", "Halaman tidak ditemukan.");
        return;
    }
    FILE *file = fopen(nama, "rb");
    if (!file) {
        respons_error(out, "500 Internal Server Error", "Jalankan server dari folder proyek.");
        return;
    }
    header_respons(out, "200 OK", tipe);
    char buffer[4096];
    size_t jumlah;
    while ((jumlah = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        if (fwrite(buffer, 1, jumlah, out) != jumlah)
            break;
    }
    fclose(file);
}

static bool baca_header(FILE *in, size_t *panjang, bool *tipe_valid) {
    char baris[2048];
    bool ada_panjang = false;
    for (int i = 0; i < 64 && fgets(baris, sizeof(baris), in); i++) {
        char *akhir = strstr(baris, "\r\n");
        if (!akhir)
            return false;
        *akhir = '\0';
        if (*baris == '\0')
            return true;
        char *nilai = strchr(baris, ':');
        if (!nilai)
            return false;
        *nilai++ = '\0';
        nilai += strspn(nilai, " \t");
        if (strcasecmp(baris, "Transfer-Encoding") == 0)
            return false;
        if (strcasecmp(baris, "Content-Type") == 0)
            *tipe_valid = strcmp(nilai, "application/x-todo") == 0;
        if (strcasecmp(baris, "Content-Length") == 0) {
            if (ada_panjang || *nilai < '0' || *nilai > '9')
                return false;
            char *sisa;
            unsigned long angka = strtoul(nilai, &sisa, 10);
            if (*sisa || angka > BATAS_BODY)
                return false;
            *panjang = (size_t)angka;
            ada_panjang = true;
        }
    }
    return false;
}

static void layani(FILE *in, FILE *out, void *data, HandlerApi api) {
    char baris[2048], metode[8], path[1024], versi[16];
    int posisi = 0;
    if (!fgets(baris, sizeof(baris), in))
        return;
    size_t panjang = 0;
    bool tipe_valid = false;
    if (sscanf(baris, "%7s %1023s %15s%n", metode, path, versi, &posisi) != 3 ||
        strcmp(baris + posisi, "\r\n") != 0 ||
        (strcmp(versi, "HTTP/1.1") != 0 && strcmp(versi, "HTTP/1.0") != 0) ||
        !baca_header(in, &panjang, &tipe_valid)) {
        respons_error(out, "400 Bad Request", "Permintaan tidak valid.");
        return;
    }

    bool endpoint = strcmp(path, "/api/daftar") == 0;
    if (strcmp(metode, "GET") == 0) {
        if (endpoint) {
            header_respons(out, "200 OK", "application/json");
            api(out, data, NULL);
        } else {
            kirim_aset(out, path);
        }
        return;
    }
    if (!endpoint || strcmp(metode, "POST") != 0) {
        respons_error(out, "404 Not Found", "Halaman tidak ditemukan.");
        return;
    }
    if (!tipe_valid) {
        respons_error(out, "415 Unsupported Media Type", "Format permintaan tidak didukung.");
        return;
    }
    char perintah[BATAS_BODY + 1];
    if (panjang == 0 || fread(perintah, 1, panjang, in) != panjang ||
        memchr(perintah, '\0', panjang) || memchr(perintah, '\r', panjang) ||
        memchr(perintah, '\n', panjang)) {
        respons_error(out, "400 Bad Request", "Permintaan tidak valid.");
        return;
    }
    perintah[panjang] = '\0';
    header_respons(out, "200 OK", "application/json");
    api(out, data, perintah);
}

int jalankan_server(int argc, char **argv, void *data, HandlerApi api) {
    unsigned long port = 8000;
    if (argc == 2) {
        char *akhir;
        port = strtoul(argv[1], &akhir, 10);
        if (*akhir || port == 0 || port > 65535)
            port = 0;
    }
    if (argc > 2 || port == 0) {
        fprintf(stderr, "Cara pakai: %s [port]\n", argv[0]);
        return EXIT_FAILURE;
    }

    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }
    int aktif = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &aktif, sizeof(aktif));
    struct sockaddr_in alamat = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK),
        .sin_port = htons((unsigned short)port),
    };
    if (bind(server, (struct sockaddr *)&alamat, sizeof(alamat)) < 0 ||
        listen(server, 16) < 0) {
        perror("Server gagal dijalankan");
        close(server);
        return EXIT_FAILURE;
    }

    signal(SIGPIPE, SIG_IGN);
    printf("Buka http://127.0.0.1:%lu\n", port);
    fflush(stdout);
    for (;;) {
        int klien = accept(server, NULL, NULL);
        if (klien < 0) {
            if (errno == EINTR)
                continue;
            perror("accept");
            close(server);
            return EXIT_FAILURE;
        }
        struct timeval batas = {.tv_sec = 2};
        setsockopt(klien, SOL_SOCKET, SO_RCVTIMEO, &batas, sizeof(batas));
        setsockopt(klien, SOL_SOCKET, SO_SNDTIMEO, &batas, sizeof(batas));
        int fd_out = dup(klien);
        FILE *in = fdopen(klien, "r");
        FILE *out = fd_out < 0 ? NULL : fdopen(fd_out, "w");
        if (in && out)
            layani(in, out, data, api);
        if (out)
            fclose(out);
        else if (fd_out >= 0)
            close(fd_out);
        if (in)
            fclose(in);
        else
            close(klien);
    }
}
