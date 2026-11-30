# TO DO LIST

Daftar tugas berbasis C yang bisa dibuka lewat browser atau terminal. Kamu bisa menambah kategori dan tugas, menandai tugas selesai, membatalkan tanda selesai, menghapus tugas, dan melihat progres.

## Jalankan versi web

Siapkan GCC dan browser di Linux, macOS, atau WSL. Jalankan perintah berikut dari folder proyek.

```sh
gcc -std=c11 -Wall -Wextra -DWEB_MODE to_do_list.c web/server.c -o daftar_web
./daftar_web
```

Buka [Daftar Tugas](http://127.0.0.1:8000) di browser. Gunakan tombol **Tambah kategori** atau **Tambah tugas**, lalu klik kotak centang untuk mengubah status tugas.

Jika muncul pesan `Address already in use`, jalankan `./daftar_web 8080` dan buka [Daftar Tugas di port 8080](http://127.0.0.1:8080). Tekan **Ctrl+C** di terminal untuk menghentikan server.

Server HTTP dan logika daftar tugas ditulis dalam C. Antarmuka memakai HTML, CSS, dan JavaScript. Versi web berjalan tanpa Python.

Semua tab yang terhubung ke server yang sama berbagi daftar. Memuat ulang halaman mempertahankan data. Saat server dimulai ulang, daftar kembali ke data contoh.

## Deploy ke Vercel

Versi Vercel menjalankan logika C lewat WebAssembly di browser. Data disimpan di browser masing-masing dan dimuat kembali saat halaman di-refresh. Tab yang membaca data lama perlu dimuat ulang jika daftar sudah berubah di tab lain.

1. Commit kode sumber dan `vercel.json`, lalu push ke GitHub.
2. Di Vercel, pilih **Add New → Project**, lalu impor repo `mfinjeong/TO-DO-LIST`.
3. Gunakan root repo sebagai **Root Directory**. Konfigurasi repo memilih preset **Other**, menjalankan `sh scripts/build-vercel.sh`, dan menerbitkan folder `dist`.
4. Klik **Deploy**.

Untuk membuat build yang sama secara lokal, jalankan:

```sh
sh scripts/build-vercel.sh
```

Script memakai Emscripten yang tersedia atau mengunduh versi yang ditentukan. Instalasi toolchain memakai Python 3 saat build. Aplikasi yang diterbitkan berjalan tanpa server Python. Hasil kompilasi di `dist/` diabaikan Git.

## Jalankan versi terminal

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

### Menu terminal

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

Perubahan di versi terminal tersimpan selama program berjalan. Saat program dibuka kembali, daftar dimulai dari data contoh.

## Commit perubahan

`.gitignore` mengecualikan hasil kompilasi `daftar_web`, `to_do_list`, versi `.exe`, file objek `.o`, dan folder build `dist/`. Stage file proyek dan periksa daftar yang akan masuk commit.

```sh
git add -- .gitignore README.md to_do_list.c web/ scripts/ vercel.json
git diff --cached --name-status
```

Jika daftar sudah sesuai, buat commit.

```sh
git commit -m "Tambah antarmuka web dengan server C"
```
