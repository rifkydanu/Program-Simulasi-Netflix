

---

# Simulasi Netflix

## 1. Pendahuluan

Program **Simulasi Netflix** merupakan aplikasi berbasis **terminal (console)** yang dikembangkan menggunakan **bahasa pemrograman C**. Program ini mensimulasikan sistem layanan streaming video sederhana yang mencakup pengelolaan video (film dan seri), watchlist, pemutaran video, pemberian rating, serta pencatatan riwayat tontonan secara real-time.

Program dirancang dengan prinsip **portabilitas**, **keamanan input**, dan **persistensi data**, sehingga dapat dijalankan pada berbagai sistem operasi dan terminal tanpa ketergantungan karakter Unicode atau library eksternal.

---

## 2. Tujuan dan Ruang Lingkup

Tujuan pembuatan program ini adalah untuk menerapkan dan mengintegrasikan beberapa konsep penting dalam pemrograman bahasa C, antara lain:

* Penggunaan struktur data (`struct`)
* Pengelolaan array statis
* Operasi file menggunakan file teks
* Validasi input dan penanganan kesalahan
* Modularisasi program melalui fungsi
* Pemanfaatan waktu sistem (real-time timestamp)

Ruang lingkup program dibatasi pada simulasi sistem streaming video berbasis teks dan tidak mencakup pemutaran media secara nyata.

---

## 3. Konsep Pemrograman yang Digunakan

Program ini menerapkan konsep-konsep berikut:

* Structured Programming
* Data Bentukan (`struct`)
* File Input/Output (Text File)
* Array dan indeks
* Validasi input pengguna
* Pengelolaan waktu dengan library `time.h`
* Modularisasi fungsi untuk meningkatkan keterbacaan kode

---

## 4. Konstanta dan Konfigurasi Program

Program menggunakan beberapa konstanta untuk membatasi kapasitas data dan menjaga stabilitas sistem:

| Konstanta          | Fungsi                                  |
| ------------------ | --------------------------------------- |
| `MAKS_VIDEO`       | Jumlah maksimum video                   |
| `MAKS_WATCHLIST`   | Jumlah maksimum watchlist               |
| `MAKS_ISI_WL`      | Jumlah maksimum video dalam satu watchlist |
| `MAKS_RIWAYAT`     | Jumlah maksimum riwayat tontonan        |
| `PJG_JUDUL`        | Panjang maksimum judul video            |
| `PJG_KATEGORI`     | Panjang maksimum kategori               |
| `PJG_NAMA_WL`      | Panjang maksimum nama watchlist         |
| `PJG_WAKTU`        | Panjang teks waktu pada riwayat         |

Penggunaan konstanta bertujuan untuk mencegah kesalahan akses memori dan memastikan program berjalan dengan aman.

---

## 5. Struktur Data

### 5.1 Struct Video

Digunakan untuk menyimpan informasi video, meliputi judul, kategori, jenis (film atau seri), durasi, rating, dan jumlah pemberi rating.

### 5.2 Struct Watchlist

Digunakan untuk mengelompokkan video dalam satu daftar watchlist berdasarkan indeks video pada data utama.

### 5.3 Struct Riwayat

Digunakan untuk mencatat riwayat tontonan video beserta waktu menontonnya secara real-time.

---

## 6. Manajemen Data dan File

Program menggunakan **tiga file teks** sebagai media penyimpanan data (pemisah antarkolom berupa karakter `|`):

| Nama File       | Keterangan                 |
| --------------- | -------------------------- |
| `video.txt`     | Menyimpan data video       |
| `watchlist.txt` | Menyimpan data watchlist   |
| `riwayat.txt`   | Menyimpan riwayat tontonan |

Proses penyimpanan dan pembacaan data dilakukan melalui fungsi `simpanData()` dan `muatData()` sehingga data tetap tersedia meskipun program dihentikan. File dibuat otomatis oleh program dan tidak perlu disiapkan terlebih dahulu.

---

## 7. Validasi Input dan Penanganan Kesalahan

Program dilengkapi dengan berbagai validasi, antara lain:

* Pemeriksaan input numerik dengan rentang yang diizinkan
* Validasi batas nilai rating (0.0–10.0)
* Pencegahan data video duplikat
* Pencegahan nama watchlist yang sama
* Pencegahan video ganda dalam satu watchlist
* Pembacaan input dengan `fgets` agar tidak mudah rusak oleh input tidak valid
* Pengamanan indeks array agar tidak keluar batas

Validasi ini bertujuan untuk meningkatkan keandalan dan keamanan program.

---

## 8. Fitur Program

### 8.1 Manajemen Video

* Menambahkan video (film atau seri) ke dalam database
* Menampilkan seluruh video beserta kategori dan rating
* Mencari video berdasarkan judul atau kategori
* Memberikan rating pada video yang sudah ditonton

### 8.2 Watchlist

* Membuat watchlist baru
* Menambahkan video ke watchlist
* Menampilkan isi watchlist
* Mengedit nama watchlist
* Menghapus video dari watchlist
* Menghapus watchlist

### 8.3 Pemutaran Video

* Memutar video dari watchlist dengan animasi buffering dan progress bar
* Menampilkan informasi video yang sedang diputar
* Menghentikan pemutaran video beserta waktu tonton simulasi

### 8.4 Riwayat Tontonan

* Menyimpan riwayat video yang ditonton
* Menampilkan waktu menonton secara real-time
* Mengelola batas maksimum data riwayat

---

## 9. Alur Kerja Program

1. Program dijalankan
2. Data dibaca dari file penyimpanan
3. Jika data kosong, program menginisialisasi data awal
4. Menu utama ditampilkan
5. Pengguna memilih menu
6. Program memproses input
7. Data disimpan secara otomatis
8. Program dapat dihentikan dengan aman

Cara kompilasi dan menjalankan program:

```
gcc netflix_sim.c -o netflix_sim
./netflix_sim
```

---

## 10. Menu Utama

```
1.  Tambah Video
2.  Lihat Semua Video
3.  Cari Video
4.  Buat Watchlist
5.  Tambah Video ke Watchlist
6.  Lihat Watchlist
7.  Kelola Watchlist
8.  Putar dari Watchlist
9.  Hentikan Pemutaran
10. Riwayat Tontonan
11. Beri Rating
0.  Keluar
```

---

## 11. Library yang Digunakan

| Library    | Fungsi              |
| ---------- | ------------------- |
| `stdio.h`  | Input dan output    |
| `string.h` | Manipulasi string   |
| `stdlib.h` | Fungsi sistem       |
| `ctype.h`  | Pengolahan karakter |
| `time.h`   | Waktu dan timestamp |

---

## 12. Penyusun

Program **Simulasi Netflix** ini disusun sebagai **tugas kelompok** oleh:

**DISUSUN OLEH:**

1. **ANDIKA ORLANDO ASMARA YORMIN DAFA**
   (21114022610007)

2. **BRYANT HIZKIA LUMBAN BATU**
   (21114022610011)

3. **HASNA KHOIROTUS SANI**
   (21114022610019)

4. **RIFKY DANU PRAMUDITO**
   (21114022610043)

5. **ULLY NUR AULIA**
   (21114022610047)

---

## 13. Penutup

Program ini merupakan implementasi aplikasi berbasis console yang mengintegrasikan berbagai konsep fundamental dalam pemrograman bahasa C, khususnya pengelolaan data terstruktur, file teks, serta validasi input. Dokumentasi ini disusun untuk memberikan gambaran menyeluruh mengenai cara kerja dan struktur program.

---
