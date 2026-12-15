/*
 * ============================================================
 *  SIMULASI NETFLIX  -  Program streaming video berbasis teks
 * ============================================================
 *  Fitur wajib:
 *    - Tambah video (film / seri)
 *    - Buat watchlist dan isi dengan video
 *    - Tampilkan semua video (kategori, durasi, rating)
 *    - Putar video dari watchlist (simulasi) + info video
 *    - Hentikan pemutaran
 *    - Kelola watchlist (ubah nama, hapus video, hapus watchlist)
 *  Fitur bonus:
 *    - Riwayat tontonan (dengan waktu nyata)
 *    - Cari video berdasarkan judul / kategori
 *    - Beri rating pada video yang SUDAH ditonton
 *  Tambahan kreatif:
 *    - Animasi "buffering" dan progress bar saat memutar
 *    - Waktu tonton simulasi (1 detik nyata = 1 menit video)
 *    - Data tersimpan otomatis di file teks (video.txt,
 *      watchlist.txt, riwayat.txt)
 *
 *  Kompilasi:  gcc netflix_sim.c -o netflix_sim
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ---------- Batas kapasitas data ---------- */
#define MAKS_VIDEO        200
#define MAKS_WATCHLIST    30
#define MAKS_ISI_WL       50
#define MAKS_RIWAYAT      100

#define PJG_JUDUL         60
#define PJG_KATEGORI      24
#define PJG_NAMA_WL       32
#define PJG_WAKTU         20

/* ---------- Nama file penyimpanan ---------- */
#define BERKAS_VIDEO      "video.txt"
#define BERKAS_WATCHLIST  "watchlist.txt"
#define BERKAS_RIWAYAT    "riwayat.txt"

/* ============================================================
 *  STRUKTUR DATA
 * ============================================================ */

/* Satu video (film atau seri) */
typedef struct {
    char  judul[PJG_JUDUL];
    char  kategori[PJG_KATEGORI];
    int   jenis;          /* 1 = Film, 2 = Seri               */
    int   durasi;         /* menit (untuk seri: per episode)  */
    float rating;         /* rata-rata rating 0.0 - 10.0      */
    int   jumlahRating;   /* banyaknya penilai                */
} Video;

/* Satu daftar tontonan; menyimpan INDEKS video di array global */
typedef struct {
    char nama[PJG_NAMA_WL];
    int  jumlah;
    int  isi[MAKS_ISI_WL];
} Watchlist;

/* Satu catatan riwayat tontonan */
typedef struct {
    int  idxVideo;
    char waktu[PJG_WAKTU];
} Riwayat;

/* ---------- Data global program ---------- */
static Video     daftarVideo[MAKS_VIDEO];
static int       jumlahVideo = 0;

static Watchlist daftarWL[MAKS_WATCHLIST];
static int       jumlahWL = 0;

static Riwayat   daftarRiwayat[MAKS_RIWAYAT];
static int       jumlahRiwayat = 0;

static int       sedangDiputar = -1;   /* -1 = tidak ada yang diputar */
static time_t    waktuMulaiPutar = 0;  /* untuk hitung waktu tonton    */

/* ---------- Prototipe ---------- */
static void simpanData(void);
static void beriRatingVideo(int idx);

/* ============================================================
 *  FUNGSI BANTU (layar, input, waktu, teks)
 * ============================================================ */

/* Membersihkan layar terminal */
static void bersihkanLayar(void) {
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

/* Menunggu pengguna menekan ENTER */
static void tekanEnter(void) {
    char sisa[256];
    printf("\nTekan ENTER untuk melanjutkan...");
    fflush(stdout);
    if (fgets(sisa, sizeof sisa, stdin) == NULL) {
        simpanData();
        exit(0);
    }
}

/* Membuang spasi di awal dan akhir string */
static void pangkas(char *s) {
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    size_t awal = 0;
    while (s[awal] && isspace((unsigned char)s[awal])) awal++;
    if (awal > 0) memmove(s, s + awal, strlen(s + awal) + 1);
}

/* Membaca satu baris teks dengan aman (tanpa scanf).
 * Karakter '|' diganti '-' karena dipakai sebagai pemisah di file. */
static void bacaBaris(const char *prompt, char *hasil, size_t ukuran) {
    char tmp[256];
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(tmp, sizeof tmp, stdin) == NULL) {   /* input habis (EOF) */
        simpanData();
        printf("\n[!] Input berakhir. Data sudah disimpan.\n");
        exit(0);
    }
    if (strchr(tmp, '\n') == NULL) {               /* baris terlalu panjang */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    tmp[strcspn(tmp, "\r\n")] = '\0';
    for (char *p = tmp; *p; p++) if (*p == '|') *p = '-';
    pangkas(tmp);

    strncpy(hasil, tmp, ukuran - 1);
    hasil[ukuran - 1] = '\0';
}

/* Membaca bilangan bulat dalam rentang [min, maks]; mengulang sampai valid */
static int bacaAngka(const char *prompt, int min, int maks) {
    char buf[64], *akhir;
    for (;;) {
        bacaBaris(prompt, buf, sizeof buf);
        long v = strtol(buf, &akhir, 10);
        if (buf[0] != '\0' && *akhir == '\0' && v >= min && v <= maks)
            return (int)v;
        printf("[!] Masukkan angka antara %d sampai %d.\n", min, maks);
    }
}

/* Membaca bilangan desimal dalam rentang [min, maks] (koma boleh dipakai) */
static float bacaDesimal(const char *prompt, float min, float maks) {
    char buf[64], *akhir;
    for (;;) {
        bacaBaris(prompt, buf, sizeof buf);
        for (char *p = buf; *p; p++) if (*p == ',') *p = '.';
        double v = strtod(buf, &akhir);
        if (buf[0] != '\0' && *akhir == '\0' && v >= min && v <= maks)
            return (float)v;
        printf("[!] Masukkan angka %.1f sampai %.1f.\n", min, maks);
    }
}

/* Membaca teks yang tidak boleh kosong */
static void bacaTeksWajib(const char *prompt, char *hasil, size_t ukuran) {
    for (;;) {
        bacaBaris(prompt, hasil, ukuran);
        if (hasil[0] != '\0') return;
        printf("[!] Isian tidak boleh kosong.\n");
    }
}

/* Salin src ke dst dalam huruf kecil (untuk pencarian tanpa peduli kapital) */
static void keHurufKecil(char *dst, const char *src, size_t ukuran) {
    size_t i = 0;
    for (; src[i] && i < ukuran - 1; i++)
        dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

/* Mengambil tanggal & jam saat ini, format: DD-MM-YYYY HH:MM */
static void waktuSekarang(char *buf) {
    time_t t = time(NULL);
    strftime(buf, PJG_WAKTU, "%d-%m-%Y %H:%M", localtime(&t));
}

/* Jeda sederhana (milidetik) tanpa library tambahan */
static void tunda(int ms) {
    clock_t batas = clock() + (clock_t)((double)ms * CLOCKS_PER_SEC / 1000.0);
    while (clock() < batas) { }
}

/* Judul halaman bergaya kotak */
static void judulHalaman(const char *teks) {
    int lebar = 52, pjg = (int)strlen(teks);
    int kiri = (lebar - 2 - pjg) / 2;
    printf("\n====================================================\n");
    printf("|%*s%s%*s|\n", kiri, "", teks, lebar - 2 - pjg - kiri, "");
    printf("====================================================\n\n");
}

/* Cari indeks video dengan judul tertentu (tanpa peduli kapital); -1 jika tidak ada */
static int cariIndeksJudul(const char *judul) {
    char a[PJG_JUDUL], b[PJG_JUDUL];
    keHurufKecil(a, judul, sizeof a);
    for (int i = 0; i < jumlahVideo; i++) {
        keHurufKecil(b, daftarVideo[i].judul, sizeof b);
        if (strcmp(a, b) == 0) return i;
    }
    return -1;
}

/* Apakah video ini pernah ditonton (ada di riwayat)? */
static int pernahDitonton(int idx) {
    for (int i = 0; i < jumlahRiwayat; i++)
        if (daftarRiwayat[i].idxVideo == idx) return 1;
    return 0;
}

/* ============================================================
 *  PENYIMPANAN & PEMUATAN DATA (file teks, pemisah '|')
 * ============================================================ */

/* Menyimpan seluruh data ke tiga file teks */
static void simpanData(void) {
    FILE *f = fopen(BERKAS_VIDEO, "w");
    if (f) {
        fprintf(f, "%d\n", jumlahVideo);
        for (int i = 0; i < jumlahVideo; i++) {
            Video *v = &daftarVideo[i];
            fprintf(f, "%s|%s|%d|%d|%.2f|%d\n", v->judul, v->kategori,
                    v->jenis, v->durasi, v->rating, v->jumlahRating);
        }
        fclose(f);
    } else {
        printf("[!] Gagal menyimpan %s\n", BERKAS_VIDEO);
    }

    f = fopen(BERKAS_WATCHLIST, "w");
    if (f) {
        for (int i = 0; i < jumlahWL; i++) {
            fprintf(f, "%s|", daftarWL[i].nama);
            for (int j = 0; j < daftarWL[i].jumlah; j++)
                fprintf(f, "%s%d", j ? " " : "", daftarWL[i].isi[j]);
            fprintf(f, "\n");
        }
        fclose(f);
    }

    f = fopen(BERKAS_RIWAYAT, "w");
    if (f) {
        for (int i = 0; i < jumlahRiwayat; i++)
            fprintf(f, "%d|%s\n", daftarRiwayat[i].idxVideo, daftarRiwayat[i].waktu);
        fclose(f);
    }
}

/* Memecah baris menjadi bagian-bagian berdasarkan '|' */
static int pecahBaris(char *baris, char *bagian[], int maks) {
    int n = 0;
    bagian[n++] = baris;
    for (char *p = baris; *p && n < maks; p++) {
        if (*p == '|') { *p = '\0'; bagian[n++] = p + 1; }
    }
    return n;
}

/* Memuat data dari file (jika ada) */
static void muatData(void) {
    char baris[512];
    char *bagian[8];
    FILE *f = fopen(BERKAS_VIDEO, "r");

    if (f) {
        if (fgets(baris, sizeof baris, f)) {          /* baris pertama = jumlah, abaikan */
            while (jumlahVideo < MAKS_VIDEO && fgets(baris, sizeof baris, f)) {
                baris[strcspn(baris, "\r\n")] = '\0';
                if (pecahBaris(baris, bagian, 8) != 6) continue;
                Video *v = &daftarVideo[jumlahVideo];
                strncpy(v->judul, bagian[0], PJG_JUDUL - 1);
                strncpy(v->kategori, bagian[1], PJG_KATEGORI - 1);
                v->jenis        = atoi(bagian[2]) == 2 ? 2 : 1;
                v->durasi       = atoi(bagian[3]);
                v->rating       = (float)atof(bagian[4]);
                v->jumlahRating = atoi(bagian[5]);
                jumlahVideo++;
            }
        }
        fclose(f);
    }

    f = fopen(BERKAS_WATCHLIST, "r");
    if (f) {
        while (jumlahWL < MAKS_WATCHLIST && fgets(baris, sizeof baris, f)) {
            baris[strcspn(baris, "\r\n")] = '\0';
            if (pecahBaris(baris, bagian, 2) != 2) continue;
            Watchlist *w = &daftarWL[jumlahWL];
            memset(w, 0, sizeof *w);
            strncpy(w->nama, bagian[0], PJG_NAMA_WL - 1);
            char *p = bagian[1], *akhir;
            while (*p && w->jumlah < MAKS_ISI_WL) {
                long idx = strtol(p, &akhir, 10);
                if (akhir == p) break;
                if (idx >= 0 && idx < jumlahVideo) w->isi[w->jumlah++] = (int)idx;
                p = akhir;
            }
            jumlahWL++;
        }
        fclose(f);
    }

    f = fopen(BERKAS_RIWAYAT, "r");
    if (f) {
        while (jumlahRiwayat < MAKS_RIWAYAT && fgets(baris, sizeof baris, f)) {
            baris[strcspn(baris, "\r\n")] = '\0';
            if (pecahBaris(baris, bagian, 2) != 2) continue;
            int idx = atoi(bagian[0]);
            if (idx < 0 || idx >= jumlahVideo) continue;
            daftarRiwayat[jumlahRiwayat].idxVideo = idx;
            strncpy(daftarRiwayat[jumlahRiwayat].waktu, bagian[1], PJG_WAKTU - 1);
            jumlahRiwayat++;
        }
        fclose(f);
    }
}

/* Mengisi katalog awal bila belum ada data sama sekali */
static void isiDataAwal(void) {
    const struct { const char *j, *k; int jenis, durasi; float r; int n; } awal[] = {
        {"Stranger Things", "Sci-Fi",    2, 50,  8.7f, 100},
        {"Breaking Bad",    "Crime",     2, 47,  9.5f, 250},
        {"The Crown",       "Drama",     2, 58,  8.6f,  80},
        {"Inception",       "Sci-Fi",    1, 148, 8.8f, 300},
        {"Your Name",       "Animasi",   1, 106, 8.4f, 150},
        {"Laskar Pelangi",  "Drama",     1, 124, 7.8f,  90},
    };
    jumlahVideo = (int)(sizeof awal / sizeof awal[0]);
    for (int i = 0; i < jumlahVideo; i++) {
        strcpy(daftarVideo[i].judul, awal[i].j);
        strcpy(daftarVideo[i].kategori, awal[i].k);
        daftarVideo[i].jenis = awal[i].jenis;
        daftarVideo[i].durasi = awal[i].durasi;
        daftarVideo[i].rating = awal[i].r;
        daftarVideo[i].jumlahRating = awal[i].n;
    }
    simpanData();
}

/* ============================================================
 *  FITUR VIDEO
 * ============================================================ */

/* Mencetak satu baris tabel untuk video ke-idx */
static void cetakBarisVideo(int idx, int nomor) {
    Video *v = &daftarVideo[idx];
    char rt[16];
    if (v->jumlahRating == 0) strcpy(rt, "belum ada");
    else snprintf(rt, sizeof rt, "%.1f (%d)", v->rating, v->jumlahRating);
    printf("%-4d %-30.30s %-6s %-12.12s %4d mnt  %s\n", nomor, v->judul,
           v->jenis == 2 ? "Seri" : "Film", v->kategori, v->durasi, rt);
}

static void cetakKepalaTabel(void) {
    printf("%-4s %-30s %-6s %-12s %8s  %s\n", "No", "Judul", "Jenis",
           "Kategori", "Durasi", "Rating");
    printf("--------------------------------------------------------------------------------\n");
}

/* Menambahkan video (film / seri) baru ke katalog */
static void tambahVideo(void) {
    judulHalaman("TAMBAH VIDEO BARU");
    if (jumlahVideo >= MAKS_VIDEO) {
        printf("[!] Katalog penuh (maks %d video).\n", MAKS_VIDEO);
        return;
    }

    Video baru;
    bacaTeksWajib("Judul            : ", baru.judul, sizeof baru.judul);
    if (cariIndeksJudul(baru.judul) != -1) {
        printf("[!] Video dengan judul tersebut sudah ada.\n");
        return;
    }
    bacaTeksWajib("Kategori         : ", baru.kategori, sizeof baru.kategori);
    baru.jenis  = bacaAngka("Jenis (1=Film, 2=Seri): ", 1, 2);
    baru.durasi = bacaAngka("Durasi (menit, per episode untuk seri): ", 1, 1000);
    baru.rating = 0.0f;
    baru.jumlahRating = 0;

    daftarVideo[jumlahVideo++] = baru;
    simpanData();
    printf("\n[OK] \"%s\" berhasil ditambahkan ke katalog.\n", baru.judul);
}

/* Menampilkan seluruh video beserta detailnya */
static void tampilSemuaVideo(void) {
    judulHalaman("KATALOG VIDEO");
    if (jumlahVideo == 0) { printf("[!] Katalog masih kosong.\n"); return; }
    cetakKepalaTabel();
    for (int i = 0; i < jumlahVideo; i++) cetakBarisVideo(i, i + 1);
    printf("\nTotal: %d video\n", jumlahVideo);
}

/* Mencari video berdasarkan judul atau kategori (sebagian kata pun bisa) */
static void cariVideo(void) {
    judulHalaman("CARI VIDEO");
    int mode = bacaAngka("Cari berdasarkan (1=Judul, 2=Kategori): ", 1, 2);
    char kata[PJG_JUDUL], kataKecil[PJG_JUDUL], target[PJG_JUDUL];
    bacaTeksWajib("Kata kunci: ", kata, sizeof kata);
    keHurufKecil(kataKecil, kata, sizeof kataKecil);

    int ketemu = 0;
    for (int i = 0; i < jumlahVideo; i++) {
        keHurufKecil(target, mode == 1 ? daftarVideo[i].judul : daftarVideo[i].kategori,
                     sizeof target);
        if (strstr(target, kataKecil)) {
            if (ketemu == 0) { printf("\n"); cetakKepalaTabel(); }
            cetakBarisVideo(i, i + 1);
            ketemu++;
        }
    }
    if (ketemu == 0) printf("\n[!] Tidak ada video yang cocok dengan \"%s\".\n", kata);
    else printf("\nDitemukan %d video.\n", ketemu);
}

/* Memberi rating 0-10 pada video; rata-rata dihitung ulang */
static void beriRatingVideo(int idx) {
    Video *v = &daftarVideo[idx];
    if (v->jumlahRating == 0) printf("\nRating \"%s\" saat ini: belum ada\n", v->judul);
    else printf("\nRating \"%s\" saat ini: %.1f (%d penilai)\n", v->judul, v->rating, v->jumlahRating);

    float nilai = bacaDesimal("Rating Anda (0.0 - 10.0): ", 0.0f, 10.0f);
    float total = v->rating * (float)v->jumlahRating + nilai;
    v->jumlahRating++;
    v->rating = total / (float)v->jumlahRating;
    simpanData();
    printf("[OK] Terima kasih! Rating baru: %.1f\n", v->rating);
}

/* Menu beri rating: hanya untuk video yang sudah pernah ditonton */
static void menuBeriRating(void) {
    judulHalaman("BERI RATING");
    int daftar[MAKS_VIDEO], n = 0;
    for (int i = 0; i < jumlahVideo; i++)
        if (pernahDitonton(i)) daftar[n++] = i;

    if (n == 0) {
        printf("[!] Belum ada video yang ditonton. Tonton dulu, baru beri rating.\n");
        return;
    }
    printf("Video yang pernah Anda tonton:\n\n");
    cetakKepalaTabel();
    for (int i = 0; i < n; i++) cetakBarisVideo(daftar[i], i + 1);

    int pilih = bacaAngka("\nPilih nomor video (0 = batal): ", 0, n);
    if (pilih == 0) return;
    beriRatingVideo(daftar[pilih - 1]);
}

/* ============================================================
 *  FITUR WATCHLIST
 * ============================================================ */

/* Membuat watchlist baru (nama harus unik) */
static void buatWatchlist(void) {
    judulHalaman("BUAT WATCHLIST");
    if (jumlahWL >= MAKS_WATCHLIST) {
        printf("[!] Jumlah watchlist sudah maksimum (%d).\n", MAKS_WATCHLIST);
        return;
    }
    char nama[PJG_NAMA_WL], a[PJG_NAMA_WL], b[PJG_NAMA_WL];
    bacaTeksWajib("Nama watchlist: ", nama, sizeof nama);
    keHurufKecil(a, nama, sizeof a);
    for (int i = 0; i < jumlahWL; i++) {
        keHurufKecil(b, daftarWL[i].nama, sizeof b);
        if (strcmp(a, b) == 0) {
            printf("[!] Nama watchlist sudah dipakai.\n");
            return;
        }
    }
    memset(&daftarWL[jumlahWL], 0, sizeof(Watchlist));
    strcpy(daftarWL[jumlahWL].nama, nama);
    jumlahWL++;
    simpanData();
    printf("\n[OK] Watchlist \"%s\" berhasil dibuat.\n", nama);
}

/* Mencetak isi satu watchlist */
static void cetakIsiWatchlist(int w) {
    Watchlist *wl = &daftarWL[w];
    if (wl->jumlah == 0) { printf("    (kosong)\n"); return; }
    for (int j = 0; j < wl->jumlah; j++) {
        Video *v = &daftarVideo[wl->isi[j]];
        printf("    %d. %-28.28s [%s | %s | %d mnt]\n", j + 1, v->judul,
               v->jenis == 2 ? "Seri" : "Film", v->kategori, v->durasi);
    }
}

/* Menampilkan semua watchlist beserta isinya */
static void tampilWatchlist(void) {
    judulHalaman("DAFTAR WATCHLIST");
    if (jumlahWL == 0) { printf("[!] Belum ada watchlist.\n"); return; }
    for (int i = 0; i < jumlahWL; i++) {
        printf("%d. %s (%d video)\n", i + 1, daftarWL[i].nama, daftarWL[i].jumlah);
        cetakIsiWatchlist(i);
        printf("\n");
    }
}

/* Meminta pengguna memilih watchlist; mengembalikan indeks atau -1 bila batal */
static int pilihWatchlist(void) {
    if (jumlahWL == 0) { printf("[!] Belum ada watchlist. Buat dulu lewat menu.\n"); return -1; }
    for (int i = 0; i < jumlahWL; i++)
        printf("%d. %s (%d video)\n", i + 1, daftarWL[i].nama, daftarWL[i].jumlah);
    int p = bacaAngka("\nPilih watchlist (0 = batal): ", 0, jumlahWL);
    return p == 0 ? -1 : p - 1;
}

/* Menambahkan video dari katalog ke watchlist */
static void tambahKeWatchlist(void) {
    judulHalaman("TAMBAH VIDEO KE WATCHLIST");
    if (jumlahVideo == 0) { printf("[!] Katalog kosong.\n"); return; }
    int w = pilihWatchlist();
    if (w < 0) return;
    Watchlist *wl = &daftarWL[w];
    if (wl->jumlah >= MAKS_ISI_WL) { printf("[!] Watchlist penuh.\n"); return; }

    printf("\n");
    cetakKepalaTabel();
    for (int i = 0; i < jumlahVideo; i++) cetakBarisVideo(i, i + 1);

    int p = bacaAngka("\nPilih nomor video (0 = batal): ", 0, jumlahVideo);
    if (p == 0) return;
    int idx = p - 1;
    for (int j = 0; j < wl->jumlah; j++) {
        if (wl->isi[j] == idx) {
            printf("[!] Video itu sudah ada di watchlist \"%s\".\n", wl->nama);
            return;
        }
    }
    wl->isi[wl->jumlah++] = idx;
    simpanData();
    printf("[OK] \"%s\" ditambahkan ke \"%s\".\n", daftarVideo[idx].judul, wl->nama);
}

/* Mengganti nama watchlist */
static void ubahNamaWatchlist(int w) {
    char nama[PJG_NAMA_WL], a[PJG_NAMA_WL], b[PJG_NAMA_WL];
    bacaTeksWajib("Nama baru: ", nama, sizeof nama);
    keHurufKecil(a, nama, sizeof a);
    for (int i = 0; i < jumlahWL; i++) {
        keHurufKecil(b, daftarWL[i].nama, sizeof b);
        if (i != w && strcmp(a, b) == 0) {
            printf("[!] Nama itu sudah dipakai watchlist lain.\n");
            return;
        }
    }
    strcpy(daftarWL[w].nama, nama);
    simpanData();
    printf("[OK] Nama watchlist diubah menjadi \"%s\".\n", nama);
}

/* Menghapus satu video dari watchlist (video tetap ada di katalog) */
static void hapusVideoDariWL(int w) {
    Watchlist *wl = &daftarWL[w];
    if (wl->jumlah == 0) { printf("[!] Watchlist ini kosong.\n"); return; }
    cetakIsiWatchlist(w);
    int p = bacaAngka("\nHapus nomor (0 = batal): ", 0, wl->jumlah);
    if (p == 0) return;
    printf("[OK] \"%s\" dihapus dari watchlist.\n", daftarVideo[wl->isi[p - 1]].judul);
    for (int j = p - 1; j < wl->jumlah - 1; j++) wl->isi[j] = wl->isi[j + 1];
    wl->jumlah--;
    simpanData();
}

/* Menghapus seluruh watchlist; mengembalikan 1 bila benar-benar dihapus */
static int hapusWatchlist(int w) {
    char jawab[8];
    printf("Yakin menghapus watchlist \"%s\"? ", daftarWL[w].nama);
    bacaBaris("(y/n): ", jawab, sizeof jawab);
    if (tolower((unsigned char)jawab[0]) != 'y') {
        printf("[i] Dibatalkan.\n");
        return 0;
    }
    for (int i = w; i < jumlahWL - 1; i++) daftarWL[i] = daftarWL[i + 1];
    jumlahWL--;
    simpanData();
    printf("[OK] Watchlist dihapus.\n");
    return 1;
}

/* Menu kelola watchlist: edit nama, hapus video, hapus watchlist */
static void kelolaWatchlist(void) {
    judulHalaman("KELOLA WATCHLIST");
    int w = pilihWatchlist();
    if (w < 0) return;

    for (;;) {
        printf("\n--- Watchlist: %s ---\n", daftarWL[w].nama);
        cetakIsiWatchlist(w);
        printf("\n1. Ubah nama watchlist\n2. Hapus video dari watchlist\n");
        printf("3. Hapus watchlist\n0. Kembali\n");
        int p = bacaAngka("Pilihan: ", 0, 3);
        if (p == 0) return;
        if (p == 1) ubahNamaWatchlist(w);
        else if (p == 2) hapusVideoDariWL(w);
        else if (hapusWatchlist(w)) return;
    }
}

/* ============================================================
 *  PEMUTARAN VIDEO (SIMULASI)
 * ============================================================ */

/* Mencatat video ke riwayat dengan waktu nyata */
static void catatRiwayat(int idx) {
    if (jumlahRiwayat >= MAKS_RIWAYAT) {           /* buang catatan paling lama */
        for (int i = 0; i < MAKS_RIWAYAT - 1; i++) daftarRiwayat[i] = daftarRiwayat[i + 1];
        jumlahRiwayat = MAKS_RIWAYAT - 1;
    }
    daftarRiwayat[jumlahRiwayat].idxVideo = idx;
    waktuSekarang(daftarRiwayat[jumlahRiwayat].waktu);
    jumlahRiwayat++;
}

/* Memulai pemutaran: animasi buffering, progress bar, lalu info video */
static void mulaiPutar(int idx) {
    Video *v = &daftarVideo[idx];
    sedangDiputar = idx;
    waktuMulaiPutar = time(NULL);
    catatRiwayat(idx);
    simpanData();

    bersihkanLayar();
    judulHalaman("SEDANG MEMUTAR");

    printf("Buffering ");
    for (int i = 0; i < 3; i++) { printf("."); fflush(stdout); tunda(300); }
    printf(" siap!\n\n[");
    for (int i = 0; i < 30; i++) { printf("#"); fflush(stdout); tunda(30); }
    printf("] 100%%\n\n");

    printf("Judul    : %s\n", v->judul);
    printf("Jenis    : %s\n", v->jenis == 2 ? "Seri" : "Film");
    printf("Kategori : %s\n", v->kategori);
    printf("Durasi   : %d menit%s\n", v->durasi, v->jenis == 2 ? " / episode" : "");
    if (v->jumlahRating == 0) printf("Rating   : belum ada\n");
    else printf("Rating   : %.1f dari 10 (%d penilai)\n", v->rating, v->jumlahRating);

    printf("\n[PLAY] Video sedang diputar...\n");
    printf("Pilih menu \"Hentikan Pemutaran\" untuk berhenti.\n");
}

/* Memilih video dari watchlist lalu memutarnya */
static void putarDariWatchlist(void) {
    judulHalaman("PUTAR DARI WATCHLIST");
    int w = pilihWatchlist();
    if (w < 0) return;
    Watchlist *wl = &daftarWL[w];
    if (wl->jumlah == 0) { printf("[!] Watchlist ini masih kosong.\n"); return; }

    printf("\nIsi \"%s\":\n", wl->nama);
    cetakIsiWatchlist(w);
    int p = bacaAngka("\nPilih nomor video (0 = batal): ", 0, wl->jumlah);
    if (p == 0) return;

    if (sedangDiputar != -1)
        printf("[i] Pemutaran \"%s\" dialihkan.\n", daftarVideo[sedangDiputar].judul);
    mulaiPutar(wl->isi[p - 1]);
}

/* Menghentikan pemutaran; menampilkan waktu tonton simulasi (1 detik = 1 menit) */
static void hentikanPemutaran(void) {
    judulHalaman("HENTIKAN PEMUTARAN");
    if (sedangDiputar == -1) {
        printf("[!] Tidak ada video yang sedang diputar.\n");
        return;
    }
    int idx = sedangDiputar;
    Video *v = &daftarVideo[idx];
    int menit = (int)difftime(time(NULL), waktuMulaiPutar);
    if (menit > v->durasi) menit = v->durasi;

    printf("[STOP] \"%s\" dihentikan.\n", v->judul);
    printf("Waktu tonton (simulasi): %d dari %d menit (%d%%)\n",
           menit, v->durasi, menit * 100 / v->durasi);
    sedangDiputar = -1;

    char jawab[8];
    bacaBaris("\nBeri rating video ini sekarang? (y/n): ", jawab, sizeof jawab);
    if (tolower((unsigned char)jawab[0]) == 'y') beriRatingVideo(idx);
}

/* ============================================================
 *  RIWAYAT TONTONAN
 * ============================================================ */

/* Menampilkan riwayat dari yang terbaru */
static void tampilRiwayat(void) {
    judulHalaman("RIWAYAT TONTONAN");
    if (jumlahRiwayat == 0) { printf("[!] Belum ada riwayat tontonan.\n"); return; }
    printf("%-4s %-30s %-12s %s\n", "No", "Judul", "Kategori", "Waktu");
    printf("--------------------------------------------------------------------\n");
    for (int i = jumlahRiwayat - 1, no = 1; i >= 0; i--, no++) {
        Video *v = &daftarVideo[daftarRiwayat[i].idxVideo];
        printf("%-4d %-30.30s %-12.12s %s\n", no, v->judul, v->kategori,
               daftarRiwayat[i].waktu);
    }
    printf("\nTotal: %d tontonan (maks %d tersimpan)\n", jumlahRiwayat, MAKS_RIWAYAT);
}

/* ============================================================
 *  MENU UTAMA
 * ============================================================ */

static void tampilMenu(void) {
    printf("\n====================================================\n");
    printf("|                    N E T F L I X                 |\n");
    printf("|               Simulasi Streaming Video           |\n");
    printf("====================================================\n");
    if (sedangDiputar != -1)
        printf(" >> Sedang diputar: %s\n", daftarVideo[sedangDiputar].judul);
    else
        printf(" >> Tidak ada video yang diputar\n");
    printf("----------------------------------------------------\n");
    printf("  1. Tambah Video\n");
    printf("  2. Lihat Semua Video\n");
    printf("  3. Cari Video\n");
    printf("  4. Buat Watchlist\n");
    printf("  5. Tambah Video ke Watchlist\n");
    printf("  6. Lihat Watchlist\n");
    printf("  7. Kelola Watchlist (edit / hapus)\n");
    printf("  8. Putar dari Watchlist\n");
    printf("  9. Hentikan Pemutaran\n");
    printf(" 10. Riwayat Tontonan\n");
    printf(" 11. Beri Rating\n");
    printf("  0. Keluar\n");
    printf("----------------------------------------------------\n");
}

int main(void) {
    muatData();
    if (jumlahVideo == 0) isiDataAwal();

    int pilihan;
    do {
        bersihkanLayar();
        tampilMenu();
        pilihan = bacaAngka("Pilihan Anda: ", 0, 11);

        if (pilihan != 0 && pilihan != 8) bersihkanLayar();  /* menu 8 membersihkan sendiri */
        switch (pilihan) {
            case 1:  tambahVideo();        break;
            case 2:  tampilSemuaVideo();   break;
            case 3:  cariVideo();          break;
            case 4:  buatWatchlist();      break;
            case 5:  tambahKeWatchlist();  break;
            case 6:  tampilWatchlist();    break;
            case 7:  kelolaWatchlist();    break;
            case 8:  putarDariWatchlist(); break;
            case 9:  hentikanPemutaran();  break;
            case 10: tampilRiwayat();      break;
            case 11: menuBeriRating();     break;
            default: break;
        }
        if (pilihan != 0) tekanEnter();
    } while (pilihan != 0);

    simpanData();
    printf("\nTerima kasih telah menonton! Data sudah disimpan.\n");
    return 0;
}
