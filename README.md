# Checklist Persiapan Sidang

Program terminal berbasis C untuk mengelola tugas persiapan sidang. Tugas dikelompokkan dalam kategori, ditampilkan sebagai pohon bernomor, dan dihitung progresnya setiap kali menu ditampilkan.

## Kompilasi dan jalankan

Siapkan GCC yang mendukung C11. Buka terminal di folder yang berisi `checklist_sidang_tree.c`.

**Linux atau macOS**

```sh
gcc -std=c11 -Wall -Wextra checklist_sidang_tree.c -o checklist_sidang_tree
./checklist_sidang_tree
```

**Windows (PowerShell dengan GCC)**

```powershell
gcc -std=c11 -Wall -Wextra checklist_sidang_tree.c -o checklist_sidang_tree.exe
.\checklist_sidang_tree.exe
```

## Cara menggunakan

Ketik nomor menu, lalu tekan Enter.

| Menu | Fungsi |
| --- | --- |
| `1` | Tambah kategori dengan memasukkan namanya. |
| `2` | Pilih nomor kategori, lalu masukkan nama tugas baru. |
| `3` | Pilih nomor kategori dan nomor tugas untuk mencentang atau membatalkan centang. |
| `4` | Pilih nomor kategori dan nomor tugas untuk menghapus tugas. |
| `0` | Keluar dari program. Pada pilihan kategori atau tugas, kembali ke menu utama. |

Program mulai dengan tiga kategori contoh, yaitu Dokumen, Presentasi, dan Demo. Untuk menandai tugas `2.1 Susun slide` sebagai selesai, pilih menu `3`, masukkan kategori `2`, lalu masukkan nomor tugas `1`. Tanda `[ ]` berubah menjadi `[x]`, dan progres menunjukkan 1 dari 3 tugas selesai.

Saat diminta nama kategori atau tugas, tekan Enter tanpa mengetik nama untuk membatalkan.

**Penyimpanan:** Perubahan hanya berlaku selama program berjalan. Setiap kali program dibuka kembali, checklist dimulai dari data contoh.
