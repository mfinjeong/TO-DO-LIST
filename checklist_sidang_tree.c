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
        puts("Memori penuh. Data gagal ditambahkan.");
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

static void hitung_progres(const Simpul *simpul, int *total, int *selesai) {
    if (simpul->tugas) {
        (*total)++;
        if (simpul->selesai)
            (*selesai)++;
    }
    for (const Simpul *anak = simpul->anak; anak; anak = anak->saudara)
        hitung_progres(anak, total, selesai);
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

    Simpul *anak = induk->anak;
    for (int i = 1; i < nomor; i++)
        anak = anak->saudara;
    return anak;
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

    while (akhir > 0 && isspace((unsigned char)baris[akhir - 1]))
        akhir--;
    baris[akhir] = '\0';

    const char *nama = baris;
    while (isspace((unsigned char)*nama))
        nama++;
    if (!*nama)
        return;

    for (const Simpul *anak = induk->anak; anak; anak = anak->saudara) {
        if (strcmp(anak->nama, nama) == 0) {
            printf("Nama \"%s\" sudah ada di daftar ini.\n", nama);
            return;
        }
    }
    if (tambah_anak(induk, nama, tugas))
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

    Simpul **posisi = &kategori->anak;
    while (*posisi != tugas)
        posisi = &(*posisi)->saudara;
    *posisi = tugas->saudara;
    printf("%s dihapus.\n", tugas->nama);
    free(tugas);
}

static bool isi_contoh(Simpul *akar) {
    const char *contoh[][2] = {
        {"Dokumen", "Periksa laporan"},
        {"Presentasi", "Susun slide"},
        {"Demo", "Uji demo"}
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

int main(void) {
    Simpul akar = {.nama = "Persiapan sidang"};
    if (!isi_contoh(&akar)) {
        bebaskan_cabang(&akar);
        return EXIT_FAILURE;
    }

    puts("Daftar Tugas Persiapan Sidang");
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
