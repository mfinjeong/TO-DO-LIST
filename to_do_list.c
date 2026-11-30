#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PANJANG_NAMA 64

typedef struct Simpul {
    char nama[PANJANG_NAMA];
    bool tugas;
    bool selesai;
    struct Simpul *anak;
    struct Simpul *saudara;
} Simpul;

// Anak pertama membuka cabang. Saudara menunjuk simpul berikutnya di cabang itu.
static bool tambah_anak(Simpul *induk, const char *nama, bool tugas) {
    Simpul *baru = malloc(sizeof(*baru));
    if (!baru) {
        fputs("Memori penuh. Data gagal ditambahkan.\n", stderr);
        return false;
    }

    *baru = (Simpul){.tugas = tugas};
    strcpy(baru->nama, nama);

    Simpul **posisi = &induk->anak;
    while (*posisi)
        posisi = &(*posisi)->saudara;
    *posisi = baru;
    return true;
}

static void bebaskan_cabang(Simpul *induk) {
    while (induk->anak) {
        Simpul *anak = induk->anak;
        induk->anak = anak->saudara;
        bebaskan_cabang(anak);
        free(anak);
    }
}

typedef enum {
    TAMBAH_OK, TAMBAH_KOSONG, TAMBAH_PANJANG, TAMBAH_DUPLIKAT, TAMBAH_GAGAL
} HasilTambah;

static HasilTambah tambah_nama(Simpul *induk, char *nama, bool tugas) {
    size_t akhir = strlen(nama);
    if (akhir >= PANJANG_NAMA)
        return TAMBAH_PANJANG;
    while (akhir > 0 && isspace((unsigned char)nama[akhir - 1]))
        akhir--;
    nama[akhir] = '\0';
    while (isspace((unsigned char)*nama))
        nama++;
    if (!*nama)
        return TAMBAH_KOSONG;

    for (const Simpul *anak = induk->anak; anak; anak = anak->saudara) {
        if (strcmp(anak->nama, nama) == 0)
            return TAMBAH_DUPLIKAT;
    }
    return tambah_anak(induk, nama, tugas) ? TAMBAH_OK : TAMBAH_GAGAL;
}

static void hapus_anak(Simpul *induk, Simpul *anak) {
    Simpul **posisi = &induk->anak;
    while (*posisi != anak)
        posisi = &(*posisi)->saudara;
    *posisi = anak->saudara;
    free(anak);
}

static Simpul *anak_ke(Simpul *induk, int nomor) {
    if (nomor < 1)
        return NULL;
    Simpul *anak = induk->anak;
    while (anak && --nomor > 0)
        anak = anak->saudara;
    return anak;
}

static void hitung_progres(const Simpul *simpul, int *total, int *selesai) {
    if (simpul->tugas) {
        (*total)++;
        if (simpul->selesai)
            (*selesai)++;
    }
    for (const Simpul *anak = simpul->anak; anak; anak = anak->saudara)
        hitung_progres(anak, total, selesai);
}

#ifndef WEB_MODE
// Setiap kategori punya maksimal satu tingkat anak, yaitu tugas.
static void tampilkan_cabang(const Simpul *simpul, const char *awalan,
                            int nomor_kategori, int nomor_tugas) {
    printf("%s%s ", awalan, simpul->saudara ? "├──" : "└──");
    if (simpul->tugas) {
        printf("%d.%d  [%c] %s\n", nomor_kategori, nomor_tugas,
               simpul->selesai ? 'x' : ' ', simpul->nama);
        return;
    }

    printf("%d  %s\n", nomor_kategori, simpul->nama);
    const char *awalan_tugas = simpul->saudara ? "│   " : "    ";
    int nomor = 1;
    for (const Simpul *anak = simpul->anak; anak; anak = anak->saudara)
        tampilkan_cabang(anak, awalan_tugas, nomor_kategori, nomor++);
}

static void tampilkan_pohon(const Simpul *akar) {
    printf("\n%s\n", akar->nama);
    int nomor = 1;
    for (const Simpul *kategori = akar->anak; kategori; kategori = kategori->saudara)
        tampilkan_cabang(kategori, "", nomor++, 0);
}

static void tampilkan_progres(const Simpul *induk) {
    int total = 0;
    int selesai = 0;
    hitung_progres(induk, &total, &selesai);
    printf("\nProgres: %d dari %d tugas selesai.\n", selesai, total);
}

static bool baca_pilihan(const char *pesan, int maksimum, int *pilihan) {
    for (;;) {
        char baris[64];
        size_t panjang = 0;
        bool salah = false;
        int ch;
        fputs(pesan, stdout);
        fflush(stdout);
        while ((ch = getchar()) != '\n' && ch != EOF) {
            if (ch == '\0' || panjang == sizeof(baris) - 1)
                salah = true;
            else
                baris[panjang++] = (char)ch;
        }
        if (ch == EOF && (ferror(stdin) || (panjang == 0 && !salah)))
            return false;
        baris[panjang] = '\0';
        if (!salah) {
            char *awal = baris;
            while (isspace((unsigned char)*awal))
                ++awal;
            if (*awal >= '0' && *awal <= '9') {
                char *akhir;
                errno = 0;
                long angka = strtol(awal, &akhir, 10);
                while (isspace((unsigned char)*akhir))
                    ++akhir;
                if (errno == 0 && *akhir == '\0' && angka >= 0 && angka <= maksimum) {
                    *pilihan = (int)angka;
                    return true;
                }
            }
        }
        printf("Pilihan tidak valid. Masukkan angka 0-%d.\n", maksimum);
        if (ch == EOF)
            return false;
    }
}

static Simpul *pilih_anak(Simpul *induk, const char *pesan) {
    int jumlah = 0;
    for (const Simpul *anak = induk->anak; anak; anak = anak->saudara)
        jumlah++;
    if (jumlah == 0) {
        printf("Belum ada tugas di %s.\n", induk->nama);
        return NULL;
    }

    int nomor;
    if (!baca_pilihan(pesan, jumlah, &nomor) || nomor == 0)
        return NULL;

    return anak_ke(induk, nomor);
}

static void masukkan_anak(Simpul *induk, bool tugas) {
    const char *jenis = tugas ? "tugas" : "kategori";
    char baris[PANJANG_NAMA + 1];

    printf("Nama %s (kosongkan untuk batal): ", jenis);
    fflush(stdout);
    if (!fgets(baris, sizeof(baris), stdin))
        return;

    size_t akhir = strcspn(baris, "\n");
    if (akhir == PANJANG_NAMA) {
        int karakter;
        while ((karakter = getchar()) != '\n' && karakter != EOF)
            ;
        printf("Nama maksimal %d karakter.\n", PANJANG_NAMA - 1);
        return;
    }

    baris[akhir] = '\0';
    HasilTambah hasil = tambah_nama(induk, baris, tugas);
    const char *nama = baris;
    while (isspace((unsigned char)*nama))
        nama++;
    if (hasil == TAMBAH_DUPLIKAT)
        printf("Nama \"%s\" sudah ada di daftar ini.\n", nama);
    if (hasil == TAMBAH_OK)
        printf("\"%s\" ditambahkan ke %s.\n", nama, induk->nama);
}

static void ubah_tugas(Simpul *kategori, bool hapus) {
    printf("Kategori %s\n", kategori->nama);
    Simpul *tugas = pilih_anak(
        kategori, "Pilih angka setelah titik (0 = kembali): ");
    if (!tugas)
        return;

    if (!hapus) {
        tugas->selesai = !tugas->selesai;
        printf("%s ditandai %s.\n", tugas->nama,
               tugas->selesai ? "selesai" : "belum selesai");
        return;
    }

    printf("%s dihapus.\n", tugas->nama);
    hapus_anak(kategori, tugas);
}

#endif

static bool isi_contoh(Simpul *akar) {
    const char *contoh[][2] = {
        {"Pribadi", "Beli kebutuhan harian"},
        {"Belajar", "Baca materi kuliah"},
        {"Pekerjaan", "Balas email"}
    };

    for (size_t i = 0; i < sizeof(contoh) / sizeof(contoh[0]); i++) {
        if (!tambah_anak(akar, contoh[i][0], false))
            return false;
    }

    Simpul *kategori = akar->anak;
    for (size_t i = 0; kategori; i++, kategori = kategori->saudara) {
        if (!tambah_anak(kategori, contoh[i][1], true))
            return false;
    }
    return true;
}

#ifndef WEB_MODE
int main(void) {
    Simpul akar = {.nama = "Daftar Tugas"};
    if (!isi_contoh(&akar)) {
        bebaskan_cabang(&akar);
        return EXIT_FAILURE;
    }

    puts("TO DO LIST");
    puts("[x] selesai, [ ] belum selesai");

    while (!feof(stdin) && !ferror(stdin)) {
        tampilkan_pohon(&akar);
        tampilkan_progres(&akar);
        puts("\n1. Tambah kategori\n"
             "2. Tambah tugas\n"
             "3. Centang atau batal centang\n"
             "4. Hapus tugas\n"
             "0. Keluar");

        int pilihan;
        if (!baca_pilihan("Pilih menu: ", 4, &pilihan) || pilihan == 0)
            break;

        putchar('\n');
        if (pilihan == 1) {
            masukkan_anak(&akar, false);
            continue;
        }

        Simpul *kategori = pilih_anak(&akar, "Nomor kategori (0 = kembali): ");
        if (!kategori)
            continue;

        if (pilihan == 2)
            masukkan_anak(kategori, true);
        else
            ubah_tugas(kategori, pilihan == 4);
    }

    bebaskan_cabang(&akar);
    if (ferror(stdin)) {
        fputs("Gagal membaca input.\n", stderr);
        return EXIT_FAILURE;
    }
    puts("\nProgram selesai.");
    return EXIT_SUCCESS;
}
#endif

#ifdef WEB_MODE
#include <limits.h>
#ifdef WASM_MODE
#include <emscripten/emscripten.h>
#else
#include "web/server.h"
#endif
static void teks_json(FILE *out, const char *teks) {
    fputc('"', out);
    for (const unsigned char *p = (const unsigned char *)teks; *p; p++) {
        if (*p == '"' || *p == '\\')
            fprintf(out, "\\%c", *p);
        else if (*p < 32)
            fprintf(out, "\\u%04x", (unsigned int)*p);
        else
            fputc(*p, out);
    }
    fputc('"', out);
}

static void status_json(FILE *out, const Simpul *akar, unsigned long versi, const char *pesan) {
    int total = 0, selesai = 0;
    hitung_progres(akar, &total, &selesai);
    int persen = total ? (int)((100LL * selesai + total / 2) / total) : 0;
    fprintf(out, "{\"versi\":%lu,\"total\":%d,\"selesai\":%d,\"persen\":%d,\"pesan\":",
           versi, total, selesai, persen);
    teks_json(out, pesan);
    fputs(",\"kategori\":[", out);
    for (const Simpul *kategori = akar->anak; kategori; kategori = kategori->saudara) {
        int jumlah = 0, tuntas = 0;
        hitung_progres(kategori, &jumlah, &tuntas);
        fputs("{\"nama\":", out);
        teks_json(out, kategori->nama);
        fprintf(out, ",\"total\":%d,\"selesai\":%d,\"tugas\":[", jumlah, tuntas);
        for (const Simpul *tugas = kategori->anak; tugas; tugas = tugas->saudara) {
            fputs("{\"nama\":", out);
            teks_json(out, tugas->nama);
            fprintf(out, ",\"selesai\":%s}%s", tugas->selesai ? "true" : "false",
                   tugas->saudara ? "," : "");
        }
        fprintf(out, "]}%s", kategori->saudara ? "," : "");
    }
    fputs("]}", out);
}

static const char *jalankan(Simpul *akar, char aksi, int kategori, int tugas, char *nama) {
    Simpul *induk = aksi == 'K' ? akar : anak_ke(akar, kategori);
    if (!induk)
        return "Kategori tidak ditemukan.";
    if (aksi == 'K' || aksi == 'T') {
        switch (tambah_nama(induk, nama, aksi == 'T')) {
        case TAMBAH_OK: return "";
        case TAMBAH_KOSONG: return "Masukkan nama terlebih dahulu.";
        case TAMBAH_PANJANG: return "Nama maksimal 63 byte.";
        case TAMBAH_DUPLIKAT: return "Nama ini sudah ada di daftar.";
        case TAMBAH_GAGAL: return "Memori penuh. Data gagal ditambahkan.";
        }
    }
    Simpul *anak = anak_ke(induk, tugas);
    if (!anak)
        return "Tugas tidak ditemukan.";
    if (aksi == 'C')
        anak->selesai = !anak->selesai;
    else if (aksi == 'H')
        hapus_anak(induk, anak);
    else
        return "Tindakan tidak dikenal.";
    return "";
}

typedef struct {
    Simpul akar;
    unsigned long versi;
} DaftarWeb;

static bool baca_angka(char **posisi, char pemisah, unsigned long *nilai) {
    if (**posisi < '0' || **posisi > '9')
        return false;
    char *akhir;
    errno = 0;
    *nilai = strtoul(*posisi, &akhir, 10);
    if (errno || *akhir != pemisah)
        return false;
    *posisi = akhir + 1;
    return true;
}

static void api_daftar(FILE *out, void *data, char *perintah) {
    DaftarWeb *daftar = data;
    const char *pesan = "";
    if (perintah) {
        unsigned long versi, kategori, tugas;
        char *posisi = *perintah && perintah[1] ? perintah + 2 : perintah;
        if (!*perintah || !strchr("KTCH", *perintah) || perintah[1] != ' ' ||
            strpbrk(perintah, "\r\n") || !baca_angka(&posisi, ' ', &versi) ||
            !baca_angka(&posisi, ' ', &kategori) || kategori > INT_MAX ||
            !baca_angka(&posisi, '|', &tugas) || tugas > INT_MAX) {
            pesan = "Perintah tidak valid.";
        } else if (versi != daftar->versi) {
            pesan = "Daftar baru saja berubah. Coba lagi.";
        } else {
            pesan = jalankan(&daftar->akar, *perintah, (int)kategori, (int)tugas, posisi);
            if (!*pesan)
                daftar->versi++;
        }
    }
    status_json(out, &daftar->akar, daftar->versi, pesan);
}

#ifdef WASM_MODE
static DaftarWeb daftar_browser = {.akar.nama = "Daftar Tugas"};

EMSCRIPTEN_KEEPALIVE
int mulai_daftar(void) {
    bebaskan_cabang(&daftar_browser.akar);
    daftar_browser.versi = 0;
    return isi_contoh(&daftar_browser.akar);
}

EMSCRIPTEN_KEEPALIVE
void akses_daftar(char *perintah) {
    api_daftar(stdout, &daftar_browser, perintah);
    putchar('\n');
    fflush(stdout);
}
#else
int main(int argc, char **argv) {
    DaftarWeb daftar = {.akar.nama = "Daftar Tugas"};
    int hasil = EXIT_FAILURE;
    if (isi_contoh(&daftar.akar))
        hasil = jalankan_server(argc, argv, &daftar, api_daftar);
    bebaskan_cabang(&daftar.akar);
    return hasil;
}
#endif
#endif
