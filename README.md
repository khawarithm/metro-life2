# METRO LIFE (versi C++ / Android)

Port native C++ dari game kurir ojol METRO LIFE. Berjalan sebagai **NativeActivity** (tanpa kode Java) memakai **OpenGL ES 3.0**.
Semua grafik dibuat secara prosedural dari kode (tanpa aset gambar/model), jadi APK sangat kecil.

## Cara membangun APK lewat GitHub Actions
1. Buat repositori GitHub baru, lalu unggah **seluruh isi folder ini** (termasuk `.github/`).
2. Buka tab **Actions** pada repositori. Workflow **Build APK** berjalan otomatis setiap `push`, atau jalankan manual lewat *Run workflow*.
3. Setelah selesai, buka run tersebut, bagian **Artifacts**, unduh `metro-life-apk`, lalu pasang `app-debug.apk` di HP Android (izinkan instalasi dari sumber tidak dikenal).

Workflow terdiri dari dua tahap:
- `host-test`: mengompilasi logika game dengan g++ dan menjalankan simulasi sesi penuh tanpa layar (berkendara, order, bengkel, arena, balapan, simpan/muat, uji stres input acak). Jika gagal, APK tidak dibangun.
- `apk`: memasang JDK 17, Android SDK, NDK 26.1 dan CMake 3.22, lalu `gradle assembleDebug` (ABI `arm64-v8a` dan `armeabi-v7a`).

Membangun lokal: Android Studio (buka folder ini) atau `gradle assembleDebug` dengan SDK/NDK terpasang.
Uji logika lokal: perintah g++ pada `.github/workflows/android.yml` (tahap `host-test`).

## Kontrol
- **Joystick** (separuh kiri layar, sentuh di mana saja): jalan kaki / saat naik motor: **atas = gas, bawah = rem, kiri/kanan = belok**.
- **Geser separuh kanan layar**: putar kamera.
- **NAIK/TURUN**: naik atau turun motor (dekati motor dulu). **LARI**: lari saat jalan kaki.
- **AKSI** (muncul di dekat tempat): warung (makan/minum), SPBU (isi bensin), rumah (tidur), Bengkel Mamat Racing, gerbang Arena Drag, panitia, keluar arena.
- **HP**: terima order makanan / penumpang, batalkan, upgrade aplikasi.

## Fitur (semua sistem utama versi JS sudah dipindahkan)
- **Kota** 25x20 chunk (48 m), 5 zona (inti, perumahan, industri, kumuh, pantai), laut, **sungai** (lot dalam berair, jalan di tepi tetap bisa dilalui), bangunan, pohon, lampu, tabrakan; warung / resto / SPBU, rumah, rumah sakit, **lapas**, **penjual gelap**
- **Vario Kurir** (skuter hijau ojol + box + dudukan HP), fisika `drive()` yang sama (gigi, bensin, pengali modif), siklus siang-malam, **hujan** (visibilitas turun, bayaran +15%)
- Kebutuhan hidup (lapar, haus, ngantuk, bensin), pingsan ke rumah sakit, tidur di rumah, makan/minum di warung, isi bensin di SPBU
- **Order kurir** makanan dan penumpang (jarak, batas waktu, bonus cepat, combo, malam, upgrade aplikasi)
- **NPC pejalan** di sekitar pemain; **dialog**; **6 jenis side quest** (antar pelajar, belikan makan siang, belanjaan ibu, bensin tukang, antar turis ke taman, cari kucing hilang)
- **Senjata** (tinju, pemukul, pisau, pistol + peluru) dibeli di penjual gelap; menyerang warga menambah *heat* dan **buronan**
- **Polisi** mengejar (mobil polisi berlampu), **penangkapan**: denda + **penjara** beberapa hari (pistol disita bila heat tinggi), **mencuri mobil** parkir, **begal** malam hari (merampok uang, bisa dilumpuhkan untuk mengambilnya kembali)
- **3 easter egg** (air mancur, kucing oren, kerbau) + UFO malam hari
- **Peta penuh + GPS** (ketuk peta untuk memasang tujuan; beam, jarak, dan panah di HUD)
- **Dealer motor** (Vario Kurir, Motor Matic, Motor Sport) dengan modif per motor
- **Bengkel Mamat Racing**: 6 body kit, rangka, pelek (mag / racing / jari-jari), knalpot, bore up + tune, **warna per bagian, tekstur bodi (garis balap, kotak catur, api), 10 stiker piksel**, underglow, perkiraan waktu 201 m
- **Arena Drag Metro** (teleport), lintasan 201 m, 4 lajur, 3 bot dari 6 karakter, pohon lampu start, peringkat, hadiah $1000 / $300 / $150, statistik
- **Suara mesin dan knalpot sintetis** (AAudio, 6 karakter knalpot, letupan, bot ikut bersuara, tombol SUARA di HP)
- Simpan / muat otomatis (uang, motor, modif, stiker, senjata, easter egg, statistik balapan)

## Perbedaan dari versi JS (yang masih disederhanakan atau belum ada)
Bodi motor tanpa bevel (tepi tajam); tekstur dan stiker berupa dekal piksel (tanpa teks bebas dan tanpa gambar bitmap); dialog NPC berupa kalimat tetap;
aplikasi Payment (BPJS, denda tilang kecepatan) belum ada; polisi hanya satu mobil pengejar; sungai tidak bisa direnangi (diblokir); tidak ada interior mall/rumah yang bisa dimasuki; hanya satu mobil curian aktif; suara belum mencakup mobil/ambient.
Minimum Android **8.0 (API 26)** karena AAudio.

## Struktur
```
app/src/main/cpp/
  core.h/.cpp      matematika, generator mesh prosedural (kotak, silinder, bola, torus, ekstrusi profil, pipa)
  gfx.h/.cpp       renderer GLES3 (cahaya + kabut) dan batch 2D untuk UI dan teks
  font.cpp         font bitmap 5x7 (dibuat otomatis)
  catalog.h        data modifikasi, harga, efek, bot, hadiah (setel angka di sini)
  bike.h/.cpp      pembangun model motor
  world.h/.cpp     kota, chunk, tabrakan, bengkel, gerbang, arena
  game.h/.cpp      fisika, kebutuhan, order, arena, balapan, input sentuh
  game_ui.cpp      HUD, panel, bengkel, peta, dealer
  ext.cpp          NPC, polisi, penjara, quest, cuaca, easter egg, suara
  audio.h/.cpp     synth mesin + knalpot; audio_android.cpp = backend AAudio
  main_android.cpp NativeActivity + EGL
tests/             uji host (header GLES tiruan), pemeriksa sintaks Android
```
