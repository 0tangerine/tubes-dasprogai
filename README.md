# tubes-dasprogai

## Program peminjaman alat laboratorium

Program C ini membaca data transaksi dari `data_peminjaman.csv`, menampilkan
seluruh data, mencari riwayat dengan linear search, dan menambahkan peminjaman
baru ke CSV. Kolom `tgl_kembali` berisi `-` untuk peminjaman yang belum
dikembalikan.

```sh
gcc -std=c11 -Wall -Wextra -pedantic main.c -o peminjaman
./peminjaman
```

File CSV lain dapat dipilih sebagai argumen, misalnya `./peminjaman alat.csv`.
Jika file belum ada, program akan membuat CSV kosong dengan header yang sesuai.
Status terkini suatu barang ditentukan dari baris transaksi terakhir untuk
kode barang tersebut. Jumlah barang yang belum dikembalikan menghitung setiap
kode barang aktif satu kali.
