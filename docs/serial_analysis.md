# Seri uygulama ve analiz

## Algoritmalar

Seri program üç ayrı aşama uygular. Renkli görüntü, OpenCV ile 8 bitlik ve
üç kanallı BGR matrisine okunur. Grayscale aşaması
`0.299 R + 0.587 G + 0.114 B` formülünü uygular, en yakın tam sayıya yuvarlar
ve sonucu 8 bit tek kanallı matrise yazar. Sobel aşamasında standart C++
döngüleriyle, iç pikseller için belirtilen 3x3 Gx ve Gy kernel'leri uygulanır.
`sqrt(Gx*Gx + Gy*Gy)` sonucu yuvarlanıp 0–255 aralığına kırpılır. Dış sınır
pikselleri sıfır kalır. Son aşama, 100 ve üzerindeki gradyanları 255, diğer
değerleri 0 yapar ve beyaz piksel sayısını hesaplar. Giriş ve çıkış matrisleri
ayrı tutulur. OpenCV, görüntü okuma/kaydetme ve matris saklama içindir; algoritma
aşamalarında hazır görüntü işleme fonksiyonları kullanılmaz.

## Programın işleyişi ve veri yapısı

Programı depo kök dizininden çalıştırın. Varsayılan olarak
`images/geo-dist.png` okunur, `outputs/serial_output.png` yazılır ve ham süreler
`outputs/serial_timings.csv` dosyasına kaydedilir. `--input`, `--output` ve
`--timings` seçenekleriyle yollar değiştirilebilir. Girdi olarak JPEG
(`.jpg`/`.jpeg`) ve PNG kabul edilir. Girdi dosyasının çözümlenebilmesi ve boş
olmaması, matris boyutlarının pozitif olması gerekir. Çıktı uzantısı `.png`
olmalıdır; çıktı klasörü yoksa oluşturulur.

Seri hedefi, OpenMP/MPI hedeflerini kapatarak bağımsız yapılandırılabilir:

```text
cmake -S . -B build/serial -G Ninja -DCMAKE_CXX_COMPILER:FILEPATH=C:/msys64/ucrt64/bin/g++.exe -DOpenCV_DIR:PATH=C:/msys64/ucrt64/lib/cmake/opencv5 -DBUILD_OPENMP:BOOL=OFF -DBUILD_MPI:BOOL=OFF
cmake --build build/serial --target serial
build/serial/serial.exe --self-test
```

Bu seri-only yapılandırma UCRT64 G++ 16.2.0 ve aynı UCRT64 ortamındaki OpenCV
5.0.0 ile derlenip doğrulanmıştır. Derleyici, OpenCV yolu ve kapalı OpenMP/MPI
seçenekleri `build/serial/CMakeCache.txt` içinde saklanır; sonraki derlemeler
`cmake --build build/serial --target serial` ile yapılabilir. User PATH'e
`C:/msys64/ucrt64/bin` eklendi; yeni terminallerde/VS Code oturumlarında
görünmesi için terminali veya VS Code'u yeniden başlatın. CMake seçeneklerinin
varsayılanları `ON` olduğundan normal yapılandırma mevcut tüm hedefleri
oluşturmaya devam eder.

`--repetitions` en az beş olmalıdır. Her tekrar için grayscale, Sobel,
threshold ve tüm bellek-içi pipeline süreleri `std::chrono::steady_clock` ile
ölçülür. Dosyanın okunması ve çıktının kodlanıp diske yazılması pipeline
süresine dahil değildir. Her tekrarın ham aşama/toplam süreleri, girdi yolu,
görüntü boyutları ve beyaz piksel sayısı CSV'ye yazılır; ekrana süre
ortalamaları basılır. CSV şeması grafik aracının beklediği şemayla aynıdır.

## Doğrulama

Derlenen seri programın `--self-test` seçeneği dosya gerektirmeden şu
kontrolleri çalıştırır: temel renklerin grayscale değerleri, Sobel yuvarlaması
ve eşik sınırındaki gradyan, sıfır dış sınırlar, 100 değerinin eşik dahilinde
olması, beyaz piksel sayısı, siyah/beyaz ve 2x2 görüntüler, gradyan kırpma,
JPEG/PNG okuma-yazma ve hatalı yol/uzantı. 4K girdi oluşturmak için
`python analysis/create_test_image.py` çalıştırılabilir. Bu dosya deterministik,
sentetik bir BGR test görüntüsüdür; gerçek fotoğraf değildir.

OpenMP/MPI çıktıları oluştuğunda piksel bazında karşılaştırma şu araçla yapılır:

```text
python analysis/compare_outputs.py --serial outputs/serial_output.png --openmp outputs/openmp_output.png --mpi outputs/mpi_output.png
```

Araç farklı piksellerin toplamını ve koordinatlarını raporlar. Çok sayıda
fark varsa koordinat çıktısı varsayılan olarak 50 konumla sınırlıdır; sınır
`--max-locations` ile değiştirilebilir. MPI parça dağılımını ve parça
sınırlarını incelemek için satır sayılarını, örneğin
`--mpi-row-counts 2,2,1` biçiminde verin. Sayıların toplamı görüntü yüksekliği
olmalıdır. Verilmeyen paralel çıktı "test edilmedi" olarak raporlanır; başarılı
sayılmaz.

## Performans yöntemi ve mevcut sonuçlar

Ölçümler UCRT64 G++ 16.2.0 (`-O2`), OpenCV 5.0.0 ve sentetik 3840x2160 test
girdisiyle alındı. Her deney beş kez çalıştırıldı. Dosya okuma/yazma aşama ve
pipeline sürelerine dahil değildir. Ham ölçümler
`outputs/serial_timings.csv` dosyasındadır; oluşturulan seri referans
`outputs/serial_output.png` dosyasındadır. Ölçülen ortalamalar:

| Aşama | Ortalama (ms) | Ham tekrarlar (ms) |
|---|---:|---|
| Grayscale | 36.006 | 33.855, 34.136, 37.385, 35.382, 39.273 |
| Sobel | 95.466 | 98.576, 91.176, 96.261, 97.900, 93.417 |
| Threshold | 4.705 | 5.064, 3.747, 4.048, 4.519, 6.149 |
| Toplam pipeline | 136.177 | 137.494, 129.059, 137.694, 137.801, 138.838 |

Çıktı 3840x2160 boyutundadır, yalnızca 0/255 değerleri içerir, dış sınırları
sıfırdır ve 123132 beyaz piksel içerir. Bağımsız NumPy uygulamasıyla piksel
bazında karşılaştırmada sıfır fark bulundu.

MSYS2'de kullanılan paketler UCRT64 GCC, CMake, Ninja ve OpenCV paketleridir.
OpenMP çalışma zamanı/başlıkları ile MS-MPI çalışma zamanı ve x64 SDK
başlık/kütüphaneleri de sistemde bulunmaktadır; bu seri-only derlemede MPI
kullanılmadı. UCRT64 GCC, MinGW-w64/GCC `x86_64-w64-mingw32` hedefidir; `mingw64`
adlı MSYS2 profilinden farklı UCRT ABI kullanır. OpenCV aynı UCRT64 MSYS2
deposundan alındığı için C++ derleyici/kütüphane ABI'si eşleşir.

Ölçümler tamamlandığında en az beş tekrarın aritmetik ortalaması kullanılmalı
ve aynı makine, girdi ve optimizasyon düzeyi korunmalıdır. OpenMP hızlanması
`T_openmp,1 / T_openmp,p`, MPI hızlanması `T_mpi,1 / T_mpi,p`, verimlilik
`hızlanma / p * 100` ile hesaplanır. Seri programa göre hızlanma ayrıca
`T_serial,1 / T_parallel,p` olarak raporlanır. Süreler farklı makinelerden veya
farklı girdilerden geldiyse kontrollü bir karşılaştırma olarak sunulmamalıdır.

`analysis/plot_results.py`, `outputs/serial_timings.csv`,
`outputs/openmp_timings.csv` ve `outputs/mpi_timings.csv` dosyalarından
grafikleri üretir. Eksik CSV'ler adlarıyla bildirilir; bunlara dayalı birleşik
grafikler oluşturulmaz. Serial ölçümleri mevcut, ancak OpenMP ve MPI ölçümleri
henüz yok; bu nedenle birleşik grafikler ve paralel karşılaştırmalar
beklemededir.

## Paralel referans ve ortak rapor taslağı

`outputs/serial_output.png`, iki paralel uygulama için hedef piksel-bazlı
referanstır. Görüntü boyutları ve beyaz piksel sayısı da eşleşmelidir. MPI
doğrulaması eşit bölünmeyen satır dağılımlarını ve parça sınırlarını içermelidir.
OpenMP ve MPI çıktıları mevcut olmadığı için bu kontroller henüz yapılmamıştır.

Birleştirilmiş rapor için önerilen içerik:

1. **Algoritmalar:** Grayscale, Sobel kernelleri, threshold ve seri/OpenMP/MPI
   gerçekleştirimleri.
2. **Deney ortamı:** Makine, derleyici/sürüm, OpenCV, CMake, MPI çalışma ortamı,
   optimizasyon bayrakları, girdi görüntüsü ve çalışan sayıları.
3. **Doğruluk:** Seri birim testleri, görüntü boyutları, piksel karşılaştırması,
   beyaz piksel sayısı ve MPI parça sınırları.
4. **Performans:** Ham CSV verileri, ortalamalar, pipeline aşamaları, toplam
   süreler, hızlanma, verimlilik ve OpenMP schedule karşılaştırmaları.
5. **Sonuç:** Yalnızca tamamlanmış ölçümlerin desteklediği gözlemler.
6. **Dizin yapısı:** Kaynak, ortak yardımcılar, analiz araçları, test girdileri
   ve üretilen çıktılar.

Nihai paralel karşılaştırma ve sonuç bölümü, OpenMP/MPI kodları, ölçüm dosyaları
ve doğrulanmış çıktıları hazır olduğunda tamamlanmalıdır.
