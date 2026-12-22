#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECORDS 1000
#define FIELD_SIZE 100
#define LINE_SIZE 1024

typedef struct {
    int id;
    char kode_barang[FIELD_SIZE];
    char nama_barang[FIELD_SIZE];
    char peminjam[FIELD_SIZE];
    char tgl_pinjam[FIELD_SIZE];
    char tgl_kembali[FIELD_SIZE];
} Peminjaman;

static void trimNewline(char *text) {
    text[strcspn(text, "\r\n")] = '\0';
}

static int parseCsvLine(const char *line, char fields[][FIELD_SIZE], int expected) {
    int field = 0;
    size_t length = 0;
    int quoted = 0;
    const char *cursor = line;

    memset(fields, 0, (size_t)expected * FIELD_SIZE);

    while (*cursor != '\0' && *cursor != '\n' && *cursor != '\r') {
        char character = *cursor++;

        if (quoted) {
            if (character == '"') {
                if (*cursor == '"') {
                    character = *cursor++;
                } else {
                    quoted = 0;
                    continue;
                }
            }
        } else if (character == ',' && field < expected - 1) {
            field++;
            length = 0;
            continue;
        } else if (character == '"' && length == 0) {
            quoted = 1;
            continue;
        }

        if (length + 1 >= FIELD_SIZE) {
            return 0;
        }
        fields[field][length++] = character;
    }

    return !quoted && field == expected - 1;
}

static int parseRecord(const char *line, Peminjaman *record) {
    char fields[6][FIELD_SIZE];
    char *end;
    long id;

    if (!parseCsvLine(line, fields, 6)) {
        return 0;
    }

    errno = 0;
    id = strtol(fields[0], &end, 10);
    if (errno != 0 || end == fields[0] || *end != '\0' ||
        id < 1 || id > 2147483647L) {
        return 0;
    }

    record->id = (int)id;
    strcpy(record->kode_barang, fields[1]);
    strcpy(record->nama_barang, fields[2]);
    strcpy(record->peminjam, fields[3]);
    strcpy(record->tgl_pinjam, fields[4]);
    strcpy(record->tgl_kembali, fields[5]);
    return 1;
}

static int createCsv(const char *filename) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        perror("Gagal membuat file CSV");
        return 0;
    }
    fputs("id,kode_barang,nama_barang,peminjam,tgl_pinjam,tgl_kembali\n", file);
    if (fclose(file) != 0) {
        perror("Gagal menutup file CSV");
        return 0;
    }
    return 1;
}

static int loadData(const char *filename, Peminjaman records[], int *count) {
    FILE *file = fopen(filename, "r");
    char line[LINE_SIZE];
    int lineNumber = 1;

    if (file == NULL) {
        if (!createCsv(filename)) {
            return 0;
        }
        file = fopen(filename, "r");
        if (file == NULL) {
            perror("Gagal membuka file CSV");
            return 0;
        }
    }

    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        fprintf(stderr, "File CSV tidak memiliki header.\n");
        return 0;
    }

    *count = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        Peminjaman record;
        lineNumber++;
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') {
            continue;
        }
        if (*count >= MAX_RECORDS) {
            fclose(file);
            fprintf(stderr, "Kapasitas maksimum %d data tercapai.\n", MAX_RECORDS);
            return 0;
        }
        if (!parseRecord(line, &record)) {
            fclose(file);
            fprintf(stderr, "Format CSV tidak valid pada baris %d.\n", lineNumber);
            return 0;
        }
        records[(*count)++] = record;
    }

    if (ferror(file)) {
        perror("Gagal membaca file CSV");
        fclose(file);
        return 0;
    }
    fclose(file);
    return 1;
}

static void printTable(const Peminjaman records[], int count) {
    int i;

    printf("\n%-5s | %-15s | %-25s | %-20s | %-12s | %-12s\n",
           "ID", "Kode Barang", "Nama Barang", "Peminjam",
           "Tgl Pinjam", "Tgl Kembali");
    puts("------+-----------------+---------------------------+----------------------+--------------+-------------");
    for (i = 0; i < count; i++) {
        printf("%-5d | %-15s | %-25s | %-20s | %-12s | %-12s\n",
               records[i].id, records[i].kode_barang, records[i].nama_barang,
               records[i].peminjam, records[i].tgl_pinjam,
               records[i].tgl_kembali);
    }
}

static int linearSearch(const Peminjaman records[], int count, const char *kode) {
    int i;
    int lastMatch = -1;
    int found = 0;

    printf("\nRiwayat peminjaman untuk kode barang %s:\n", kode);
    printf("%-20s | %-12s | %-12s\n", "Peminjam", "Tgl Pinjam", "Tgl Kembali");
    puts("----------------------+--------------+-------------");
    for (i = 0; i < count; i++) {
        if (strcmp(records[i].kode_barang, kode) == 0) {
            printf("%-20s | %-12s | %-12s\n", records[i].peminjam,
                   records[i].tgl_pinjam, records[i].tgl_kembali);
            lastMatch = i;
            found = 1;
        }
    }

    if (!found) {
        printf("Barang dengan kode %s tidak ditemukan.\n", kode);
    } else if (strcmp(records[lastMatch].tgl_kembali, "-") == 0) {
        printf("Status: sedang dipinjam oleh %s.\n", records[lastMatch].peminjam);
    } else {
        puts("Status: sudah dikembalikan.");
    }
    return lastMatch;
}

static int latestRecordIndex(const Peminjaman records[], int count, const char *kode) {
    int i;
    for (i = count - 1; i >= 0; i--) {
        if (strcmp(records[i].kode_barang, kode) == 0) {
            return i;
        }
    }
    return -1;
}

static int countUnreturned(const Peminjaman records[], int count) {
    int i;
    int total = 0;

    for (i = 0; i < count; i++) {
        int j;
        int alreadyCounted = 0;
        for (j = 0; j < i; j++) {
            if (strcmp(records[i].kode_barang, records[j].kode_barang) == 0) {
                alreadyCounted = 1;
                break;
            }
        }
        if (!alreadyCounted) {
            int latest = latestRecordIndex(records, count, records[i].kode_barang);
            if (latest >= 0 && strcmp(records[latest].tgl_kembali, "-") == 0) {
                total++;
            }
        }
    }
    return total;
}

static int writeCsvField(FILE *file, const char *value) {
    const char *cursor;
    int needsQuotes = strpbrk(value, ",\"\r\n") != NULL;

    if (needsQuotes && fputc('"', file) == EOF) {
        return 0;
    }
    for (cursor = value; *cursor != '\0'; cursor++) {
        if (*cursor == '"' && fputc('"', file) == EOF) {
            return 0;
        }
        if (fputc(*cursor, file) == EOF) {
            return 0;
        }
    }
    return !needsQuotes || fputc('"', file) != EOF;
}

static int appendRecord(const char *filename, const Peminjaman *record) {
    FILE *file = fopen(filename, "a");
    char id[16];
    const char *fields[] = {
        id, record->kode_barang, record->nama_barang, record->peminjam,
        record->tgl_pinjam, record->tgl_kembali
    };
    size_t i;
    int success = 1;

    if (file == NULL) {
        perror("Gagal membuka file CSV untuk ditambahkan");
        return 0;
    }
    snprintf(id, sizeof(id), "%d", record->id);
    for (i = 0; i < sizeof(fields) / sizeof(fields[0]); i++) {
        if ((i > 0 && fputc(',', file) == EOF) || !writeCsvField(file, fields[i])) {
            success = 0;
            break;
        }
    }
    if (success && fputc('\n', file) == EOF) {
        success = 0;
    }
    if (fclose(file) != 0) {
        success = 0;
    }
    if (!success) {
        perror("Gagal menyimpan data ke file CSV");
    }
    return success;
}

static int readInput(const char *prompt, char value[FIELD_SIZE]) {
    printf("%s", prompt);
    if (fgets(value, FIELD_SIZE, stdin) == NULL) {
        return 0;
    }
    if (strchr(value, '\n') == NULL && !feof(stdin)) {
        int character;
        while ((character = getchar()) != '\n' && character != EOF) {
        }
        fprintf(stderr, "Input terlalu panjang (maksimum %d karakter).\n", FIELD_SIZE - 1);
        return 0;
    }
    trimNewline(value);
    if (value[0] == '\0') {
        fprintf(stderr, "Input tidak boleh kosong.\n");
        return 0;
    }
    return 1;
}

static int addLoan(const char *filename, Peminjaman records[], int *count) {
    Peminjaman record = {0};
    int i;
    int maxId = 0;

    if (*count >= MAX_RECORDS) {
        fprintf(stderr, "Kapasitas maksimum %d data tercapai.\n", MAX_RECORDS);
        return 0;
    }
    for (i = 0; i < *count; i++) {
        if (records[i].id > maxId) {
            maxId = records[i].id;
        }
    }
    if (maxId == 2147483647) {
        fprintf(stderr, "ID tidak dapat ditambah lagi.\n");
        return 0;
    }
    record.id = maxId + 1;

    if (!readInput("Kode barang: ", record.kode_barang) ||
        !readInput("Nama barang: ", record.nama_barang) ||
        !readInput("Nama peminjam: ", record.peminjam) ||
        !readInput("Tanggal pinjam (YYYY-MM-DD): ", record.tgl_pinjam)) {
        return 0;
    }
    strcpy(record.tgl_kembali, "-");

    if (!appendRecord(filename, &record)) {
        return 0;
    }
    records[(*count)++] = record;
    printf("Data peminjaman berhasil disimpan dengan ID %d.\n", record.id);
    return 1;
}

int main(int argc, char *argv[]) {
    const char *filename = argc > 1 ? argv[1] : "data_peminjaman.csv";
    Peminjaman records[MAX_RECORDS];
    int count;
    int choice;
    char input[FIELD_SIZE];
    char kode[FIELD_SIZE];

    if (argc > 2) {
        fprintf(stderr, "Pemakaian: %s [file.csv]\n", argv[0]);
        return 1;
    }
    if (!loadData(filename, records, &count)) {
        return 1;
    }

    puts("=== Data Peminjaman Alat Laboratorium ===");
    printTable(records, count);
    printf("\nJumlah barang yang belum dikembalikan: %d\n",
           countUnreturned(records, count));

    for (;;) {
        puts("\nMenu:");
        puts("1. Cari riwayat barang");
        puts("2. Tambah peminjaman");
        puts("0. Keluar");
        printf("Pilihan: ");
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        trimNewline(input);
        choice = atoi(input);

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            if (readInput("Masukkan kode barang: ", kode)) {
                linearSearch(records, count, kode);
            }
        } else if (choice == 2) {
            if (addLoan(filename, records, &count)) {
                printTable(records, count);
                printf("\nJumlah barang yang belum dikembalikan: %d\n",
                       countUnreturned(records, count));
            }
        } else {
            puts("Pilihan tidak valid.");
        }
    }

    return 0;
}

