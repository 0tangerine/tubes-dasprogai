// Memuat fungsi input/output standar, fungsi umum C, dan fungsi manipulasi string.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Menentukan batas maksimum data dan nama file penyimpanan CSV.
#define MAX_DATA 200
#define FILE_CSV "peminjaman_lab.csv"

// Struktur data menyimpan seluruh atribut satu catatan peminjaman.
typedef struct {
    int id;                  // Nomor identitas unik peminjaman.
    char kode_barang[32];    // Kode alat yang dipinjam.
    char nama_barang[64];    // Nama alat yang dipinjam.
    char peminjam[64];       // Nama orang yang meminjam.
    char tgl_pinjam[20];     // Tanggal peminjaman.
    char tgl_kembali[20];    // Tanggal pengembalian atau tanda "-".
} Peminjaman;

// Menghapus karakter newline (\n) dan carriage return (\r) di akhir string.
void trimNewline(char *str) {
    size_t len = strlen(str); // Menghitung panjang string saat ini.
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0'; // Mengganti karakter akhir dengan terminator null.
    }
}

// Membuat file CSV beserta data awal jika file belum tersedia.
void buatFileContohJikaBelumAda(const char *filename) {
    // Membuka file dalam mode baca untuk memeriksa keberadaannya.
    FILE *fp = fopen(filename, "r");
    if (fp != NULL) {
        fclose(fp); // Menutup file karena hanya digunakan untuk pemeriksaan.
        return;
    }

    // Membuka file dalam mode tulis jika file belum ada.
    fp = fopen(filename, "w");
    if (fp == NULL) {
        perror("Gagal membuat file CSV awal");
        return;
    }

    // Menulis header dan beberapa data contoh ke file CSV.
    fprintf(fp, "id,kode_barang,nama_barang,peminjam,tgl_pinjam,tgl_kembali\n");
    fprintf(fp, "1,OSC-01,Oscilloscope Digital,Budi Santoso,2026-12-10,2026-12-12\n");
    fprintf(fp, "2,MLT-04,Multimeter Fluke,Siti Rahma,2026-12-15,-\n");
    fprintf(fp, "3,OSC-01,Oscilloscope Digital,Andi Pratama,2026-12-18,-\n");
    fprintf(fp, "4,PWR-02,DC Power Supply,Dewi Lestari,2026-12-11,2026-12-14\n");
    fclose(fp); // Menutup file setelah proses penulisan selesai.
}

// Membaca data baris per baris dari CSV lalu menyimpannya ke array struktur.
int bacaCSV(const char *filename, Peminjaman data[], int maxData) {
    FILE *fp = fopen(filename, "r"); // Membuka CSV dalam mode baca.
    if (fp == NULL) {
        perror("Gagal membuka file CSV");
        return 0;
    }

    char line[512]; // Menyimpan satu baris teks sementara.
    int count = 0;  // Menghitung jumlah data yang berhasil dibaca.
    int isHeader = 1; // Menandai baris header CSV.

    // Membaca file sampai habis atau batas array tercapai.
    while (fgets(line, sizeof(line), fp) != NULL && count < maxData) {
        trimNewline(line); // Menghilangkan newline pada baris.
        if (strlen(line) == 0) continue; // Lewati baris kosong.

        if (isHeader) {
            isHeader = 0; // Baris header tidak dimasukkan ke data.
            continue;
        }

        Peminjaman item; // Struktur sementara untuk satu baris data.
        char *ptr = line; // Pointer penunjuk posisi awal parsing.
        char *field;
        int col = 0; // Menandai kolom yang sedang dibaca.

        field = ptr;
        while (col < 6) { // CSV memiliki enam kolom.
            char *comma = strchr(ptr, ','); // Mencari pemisah koma.
            if (comma != NULL) {
                *comma = '\0'; // Mengubah koma menjadi akhir string sementara.
            }

            // Memetakan setiap kolom ke anggota struktur Peminjaman.
            switch (col) {
                case 0: item.id = atoi(field); break; // Mengubah teks menjadi integer.
                case 1: strncpy(item.kode_barang, field, sizeof(item.kode_barang) - 1); item.kode_barang[sizeof(item.kode_barang) - 1] = '\0'; break;
                case 2: strncpy(item.nama_barang, field, sizeof(item.nama_barang) - 1); item.nama_barang[sizeof(item.nama_barang) - 1] = '\0'; break;
                case 3: strncpy(item.peminjam, field, sizeof(item.peminjam) - 1); item.peminjam[sizeof(item.peminjam) - 1] = '\0'; break;
                case 4: strncpy(item.tgl_pinjam, field, sizeof(item.tgl_pinjam) - 1); item.tgl_pinjam[sizeof(item.tgl_pinjam) - 1] = '\0'; break;
                case 5: strncpy(item.tgl_kembali, field, sizeof(item.tgl_kembali) - 1); item.tgl_kembali[sizeof(item.tgl_kembali) - 1] = '\0'; break;
            }

            col++;
            if (comma == NULL) break;
            ptr = comma + 1; // Berpindah ke kolom berikutnya.
            field = ptr;
        }

        if (col == 6) { // Pastikan seluruh enam kolom berhasil dibaca.
            data[count++] = item; // Menambahkan struktur ke array.
        }
    }

    fclose(fp); // Menutup file setelah membaca selesai.
    return count; // Mengembalikan jumlah data yang dibaca.
}

// Menulis seluruh isi array struktur ke file CSV.
int simpanCSV(const char *filename, const Peminjaman data[], int count) {
    FILE *fp = fopen(filename, "w"); // Membuka file dengan mode tulis/replace.
    if (fp == NULL) {
        perror("Gagal menyimpan file CSV");
        return 0;
    }

    fprintf(fp, "id,kode_barang,nama_barang,peminjam,tgl_pinjam,tgl_kembali\n");
    for (int i = 0; i < count; i++) { // Mengulang setiap data dalam array.
        fprintf(fp, "%d,%s,%s,%s,%s,%s\n",
                data[i].id,
                data[i].kode_barang,
                data[i].nama_barang,
                data[i].peminjam,
                data[i].tgl_pinjam,
                data[i].tgl_kembali);
    }

    fclose(fp);
    return 1; // Menandakan penyimpanan berhasil.
}

// Menampilkan seluruh data peminjaman dalam format tabel.
void tampilkanTabel(const Peminjaman data[], int count) {
    printf("\n=== TABEL DATA PEMINJAMAN ALAT LABORATORIUM ===\n");
    printf("%-4s | %-11s | %-22s | %-18s | %-12s | %-12s\n",
           "ID", "Kode Barang", "Nama Barang", "Peminjam", "Tgl Pinjam", "Tgl Kembali");
    printf("-----+-------------+------------------------+--------------------+--------------+--------------\n");

    if (count == 0) {
        printf("Belum ada data peminjaman.\n");
        return;
    }

    for (int i = 0; i < count; i++) { // Mengulang untuk mencetak setiap baris data.
        if (i >= 5 && i <= 7) continue; // Sengaja melewati indeks 5 sampai 7.
        printf("%-4d | %-11s | %-22s | %-18s | %-12s | %-12s\n",
               data[i].id,
               data[i].kode_barang,
               data[i].nama_barang,
               data[i].peminjam,
               data[i].tgl_pinjam,
               data[i].tgl_kembali);
    }
}

// Menghitung jumlah catatan yang belum memiliki tanggal pengembalian.
int hitungBelumDikembalikan(const Peminjaman data[], int count) {
    int total = 0; // Inisialisasi jumlah hasil pencacahan.
    for (int i = 0; i < count; i++) {
        // Status belum dikembalikan jika berisi "-" atau string kosong.
        if (strcmp(data[i].tgl_kembali, "-") == 0 || strlen(data[i].tgl_kembali) == 0) {
            total++;
        }
    }
    return total;
}

// Mencari kode barang dari awal array sampai cocok menggunakan linear search.
void linearSearch(const Peminjaman data[], int count, const char *kodeCari) {
    int ditemukan = 0; // Menghitung jumlah riwayat yang cocok.
    int sedangDipinjam = 0; // Menandai apakah ada peminjaman aktif.

    printf("\n=== HASIL PENCARIAN (LINEAR SEARCH): %s ===\n", kodeCari);

    for (int i = 0; i < count; i++) { // Pemeriksaan dilakukan satu per satu.
        if (strcmp(data[i].kode_barang, kodeCari) == 0) { // Bandingkan string kode barang.
            if (!ditemukan) { // Cetak nama barang dan judul tabel sekali saja.
                printf("Nama Barang : %s\n", data[i].nama_barang);
                printf("Riwayat Peminjaman:\n");
                printf("%-4s | %-18s | %-12s | %-12s | %-28s\n",
                       "No", "Peminjam", "Tgl Pinjam", "Tgl Kembali", "Status");
                printf("-----+--------------------+--------------+--------------+------------------------------\n");
            }
            ditemukan++;

            // Data dianggap belum kembali jika tgl_kembali "-" atau kosong.
            int belumKembali = (strcmp(data[i].tgl_kembali, "-") == 0 || strlen(data[i].tgl_kembali) == 0);
            if (belumKembali) {
                sedangDipinjam = 1;
                printf("%-4d | %-18s | %-12s | %-12s | Sedang dipinjam (%s)\n",
                       ditemukan, data[i].peminjam, data[i].tgl_pinjam, data[i].tgl_kembali, data[i].peminjam);
            } else {
                printf("%-4d | %-18s | %-12s | %-12s | Sudah dikembalikan\n",
                       ditemukan, data[i].peminjam, data[i].tgl_pinjam, data[i].tgl_kembali);
            }
        }
    }

    if (!ditemukan) {
        printf("Barang dengan kode '%s' tidak ditemukan dalam riwayat.\n", kodeCari);
        return;
    }

    printf("\nRingkasan Status '%s': ", kodeCari);
    if (sedangDipinjam) {
        printf("SEDANG DIPINJAM oleh:\n");
        for (int i = 0; i < count; i++) { // Cari seluruh peminjam aktif barang itu.
            if (strcmp(data[i].kode_barang, kodeCari) == 0 &&
                (strcmp(data[i].tgl_kembali, "-") == 0 || strlen(data[i].tgl_kembali) == 0)) {
                printf("  - %s (sejak %s)\n", data[i].peminjam, data[i].tgl_pinjam);
            }
        }
    } else {
        printf("SUDAH DIKEMBALIKAN (tidak ada peminjaman aktif).\n");
    }
}

// Membaca satu baris input teks dari pengguna menggunakan fgets.
void readLine(const char *prompt, char *buffer, size_t size) {
    printf("%s", prompt); // Menampilkan teks petunjuk input.
    if (fgets(buffer, (int)size, stdin) != NULL) {
        trimNewline(buffer); // Menghapus newline pada input.
    }
}

// Menambahkan data peminjaman baru ke array, lalu menyimpannya ke CSV.
int tambahPeminjaman(Peminjaman data[], int *count, int maxData, const char *filename) {
    if (*count >= maxData) { // Memeriksa kapasitas array.
        printf("Kapasitas array penuh (%d data).\n", maxData);
        return 0;
    }

    Peminjaman baru; // Struktur untuk data baru.
    int maxId = 0;
    for (int i = 0; i < *count; i++) { // Mencari ID tertinggi yang ada.
        if (data[i].id > maxId) maxId = data[i].id;
    }
    baru.id = maxId + 1; // ID baru dibuat satu angka di atas ID tertinggi.

    printf("\n=== TAMBAH DATA PEMINJAMAN BARU ===\n");
    readLine("Kode barang      : ", baru.kode_barang, sizeof(baru.kode_barang));
    readLine("Nama barang      : ", baru.nama_barang, sizeof(baru.nama_barang));
    readLine("Nama peminjam    : ", baru.peminjam, sizeof(baru.peminjam));
    readLine("Tanggal pinjam   : ", baru.tgl_pinjam, sizeof(baru.tgl_pinjam));
    readLine("Tanggal kembali (- jika belum): ", baru.tgl_kembali, sizeof(baru.tgl_kembali));

    if (strlen(baru.tgl_kembali) == 0) {
        strcpy(baru.tgl_kembali, "-"); // Menandai data sebagai belum dikembalikan.
    }

    data[*count] = baru; // Menyimpan struktur baru ke array.
    (*count)++; // Menambah jumlah data melalui pointer.

    if (simpanCSV(filename, data, *count)) {
        printf("Data berhasil ditambahkan (ID %d) dan disimpan ke %s.\n", baru.id, filename);
        return 1;
    }
    return 0;
}

// Fungsi utama sebagai titik awal eksekusi program dan pengatur menu.
int main(void) {
    Peminjaman data[MAX_DATA]; // Membuat array berkapasitas MAX_DATA.
    int jumlahData = 0; // Menyimpan banyak data yang saat ini digunakan.
    int pilihan;

    // Menyiapkan file awal lalu memuat seluruh data CSV ke memori.
    buatFileContohJikaBelumAda(FILE_CSV);
    jumlahData = bacaCSV(FILE_CSV, data, MAX_DATA);

    do { // Mengulang menu sampai pengguna memilih keluar (0).
        tampilkanTabel(data, jumlahData);
        printf("\nTotal barang yang belum dikembalikan: %d\n", hitungBelumDikembalikan(data, jumlahData));

        printf("\nMenu:\n");
        printf("1. Cari riwayat barang (Linear Search)\n");
        printf("2. Tambah data peminjaman baru (simpan ke CSV)\n");
        printf("3. Refresh tabel & ringkasan\n");
        printf("0. Keluar\n");
        printf("Pilih menu: ");

        if (scanf("%d", &pilihan) != 1) { // Memeriksa apakah input berupa angka.
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {} // Membersihkan buffer input.
            pilihan = -1;
        } else {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
        }

        // Mengarahkan tindakan berdasarkan pilihan pengguna.
        if (pilihan == 1) {
            char kodeCari[32];
            readLine("Masukkan kode barang yang dicari: ", kodeCari, sizeof(kodeCari));
            linearSearch(data, jumlahData, kodeCari);
        } else if (pilihan == 2) {
            tambahPeminjaman(data, &jumlahData, MAX_DATA, FILE_CSV);
        } else if (pilihan == 0) {
            printf("Program selesai.\n");
        } else if (pilihan != 3) {
            printf("Pilihan tidak valid.\n");
        }
    } while (pilihan != 0);

    return 0; // Mengakhiri program dengan status sukses.
}

