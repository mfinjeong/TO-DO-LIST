# TO DO LIST

Program terminal berbasis C untuk mengelola daftar tugas. Tugas dikelompokkan dalam kategori dan ditampilkan sebagai pohon bernomor. Progres menunjukkan jumlah tugas yang sudah selesai.

## Buka versi web

Di Linux, macOS, atau WSL, siapkan GCC lalu jalankan dari folder proyek.

```sh
gcc -std=c11 -Wall -Wextra -DWEB_MODE to_do_list.c web/server.c -o daftar_web
./daftar_web
```

Buka [Daftar Tugas](http://127.0.0.1:8000) di browser. Jika port 8000 sedang dipakai, jalankan `./daftar_web 8080` dan buka alamat yang tercetak di terminal.

Server HTTP, penyimpanan pohon kategori dan tugas, validasi nama, serta perhitungan progres berjalan di C. Semua tab berbagi daftar selama server berjalan. Memuat ulang halaman mempertahankan daftar, sedangkan memulai ulang server mengembalikannya ke data contoh.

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
