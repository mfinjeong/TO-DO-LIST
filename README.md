# TO DO LIST

Program terminal berbasis C untuk mengelola daftar tugas. Tugas dikelompokkan dalam kategori dan ditampilkan sebagai pohon bernomor. Progres menunjukkan jumlah tugas yang sudah selesai.

## Kompilasi dan jalankan

Siapkan GCC yang mendukung C11. Buka terminal di folder yang berisi `to_do_list.c`.

**Linux atau macOS**

```sh
gcc -std=c11 -Wall -Wextra to_do_list.c -o to_do_list
./to_do_list
```

**Windows (PowerShell dengan GCC)**

```powershell
gcc -std=c11 -Wall -Wextra to_do_list.c -o to_do_list.exe
.\to_do_list.exe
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

Program mulai dengan tiga kategori contoh, yaitu Pribadi, Belajar, dan Pekerjaan. Untuk menandai tugas `2.1 Baca materi kuliah` sebagai selesai, pilih menu `3`, masukkan kategori `2`, lalu masukkan nomor tugas `1`. Tanda `[ ]` berubah menjadi `[x]`, dan progres menunjukkan 1 dari 3 tugas selesai.

Saat diminta nama kategori atau tugas, tekan Enter tanpa mengetik nama untuk membatalkan.

**Penyimpanan:** Perubahan hanya berlaku selama program berjalan. Setiap kali program dibuka kembali, checklist dimulai dari data contoh.
