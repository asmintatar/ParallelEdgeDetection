# OpenMP uygulaması ve performans analizi

## 1. OpenMP çalışma mantığı

OpenMP, paylaşımlı bellekli bir makinede aynı süreç içindeki thread'lerle
paralel döngüler çalıştırır. `parallel for` bölgesine girildiğinde fork-join
modeliyle thread ekibi oluşturulur; döngü iterasyonları thread'lere dağıtılır
ve bölge sonunda ekip birleştirilir. Görüntü matrisleri thread'ler arasında
paylaşılır. Her aşamada bir thread yalnızca kendisine atanan çıktı satırlarını
yazar; bu nedenle satır döngülerinde yazma çakışması oluşmaz.

Pipeline sırasıyla BGR görüntüyü grayscale'e dönüştürür, grayscale üzerinde
Sobel büyüklüğünü hesaplar ve 100 eşiğiyle ikili görüntü üretir. OpenCV yalnızca
görüntüyü yükleme/kaydetme ve `cv::Mat` veri yapıları için kullanılır; algoritma
hesapları C++ döngüleriyle yapılır.

## 2. Aşamalar ve OpenMP yönergeleri

Grayscale aşamasında dış döngü satırlar üzerindedir. Her thread satır
işaretçilerini kendi iterasyonunda alır ve bağımsız pikseller yazar:

```cpp
// Renkli pikseller bağımsızdır; satırları thread'lere bölerek çakışmasız yazar.
#pragma omp parallel for schedule(runtime)
for (int row = 0; row < input.rows; ++row) {
    const cv::Vec3b* source = input.ptr<cv::Vec3b>(row);
    unsigned char* destination = gray.ptr<unsigned char>(row);
    // BGR -> gray aritmetiği
}
```

Grayscale hesabı seri referansla aynıdır: `0.299 * R + 0.587 * G + 0.114 * B`,
`double` aritmetiği, `std::lround` ve ardından `cv::saturate_cast<uchar>`.
Çıktı `CV_8UC1` tipindedir.

Sobel aşamasında giriş ve çıkış matrisleri ayrıdır. Çıkış
`cv::Mat::zeros(..., CV_8UC1)` ile başlatıldığı için dış sınırlar sıfır kalır;
yalnızca `row = 1..rows-2` ve `column = 1..cols-2` pikselleri hesaplanır.
Her iç satır yalnızca bir thread tarafından yazılır:

```cpp
// Her iterasyon ayrı bir iç satır yazar; sıfır matris dış sınırları korur.
#pragma omp parallel for schedule(runtime)
for (int row = 1; row < gray.rows - 1; ++row) {
    unsigned char* destination = magnitude.ptr<unsigned char>(row);
    // gx, gy ve kaynak işaretçileri döngü içinde yerel tanımlanır.
}
```

`Gx` ve `Gy` kernel'leri serial sürümdekiyle aynıdır. Gradyan
`sqrt(double(gx) * gx + double(gy) * gy)` ile bulunur, `std::lround` ile
yuvarlanır ve 0-255 aralığına kırpılır.

Threshold aşaması bütün satırları işler. Piksel değeri 100 veya üstüyse 255,
değilse 0 yazılır; beyaz piksel sayısı reduction ile toplanır:

```cpp
// Satırlar ayrı yazılır; reduction thread'lerin yerel beyaz sayılarını birleştirir.
#pragma omp parallel for schedule(runtime) reduction(+ : whitePixels)
for (int row = 0; row < magnitude.rows; ++row) {
    const unsigned char* source = magnitude.ptr<unsigned char>(row);
    unsigned char* destination = binary.ptr<unsigned char>(row);
    // Eşikleme ve yerel whitePixels toplamı
}
```

Üç aşamanın da satır döngüsü `schedule(runtime)` kullanır. Thread sayısı
`omp_set_num_threads` ile ayarlanır ve her deneyden önce
`omp_get_max_threads` ile istenen değerle aynı olduğu doğrulanır.

## 3. Reduction

Threshold içindeki her piksel bağımsız işlenirken her thread kendi yerel beyaz
piksel toplamını tutar. `reduction(+ : whitePixels)` paralel bölge sonunda bu
yerel toplamları toplar ve toplam beyaz piksel sayısını verir. Sayaç
`long long` türündedir.

`critical`, her sayaç artışını tek bir thread'in sırayla yapmasına neden olup
yoğun kilit çekişmesi oluşturabilir. `atomic` tek bir artışı atomik yapar ama
her beyaz piksel için senkronizasyon maliyeti doğurur. Reduction, piksel başına
kilit/atomik işlem yerine thread başına yerel toplama ve bölge sonunda bir
birleştirme yapar; bu nedenle bu toplam için daha uygundur.

## 4. Schedule yöntemleri

Schedule seçimi çalışma anında `omp_set_schedule(kind, chunk)` ile yapılır;
döngüler `schedule(runtime)` kullandığı için aynı çalıştırılabilir dosya
`static`, `dynamic` ve `guided` seçeneklerini destekler.

- **static:** Satır iterasyonları önceden thread'lere dağıtılır. Satır başına
  iş benzer olduğunda dağıtım maliyeti düşüktür.
- **dynamic:** Thread'ler tamamladıkları işten sonra yeni chunk alır. Dengesiz
  iş yüküne uyum sağlar; dağıtım/senkronizasyon maliyeti olabilir.
- **guided:** Kalan iterasyonlar azaldıkça chunk büyüklüğünü küçülterek dağıtır;
  iş yükü dengesini ve dağıtım maliyetini dengelemeyi amaçlar.

Bu deneylerde bütün kombinasyonlarda `chunk=0` kullanıldı; bu değer
`omp_set_schedule` çağrısına verildi ve OpenMP runtime'ın varsayılan
chunk davranışından yararlanıldı. Chunk için ayrı CSV sütunu eklenmedi; değeri
her kombinasyonun başlangıcında terminale yazdırıldı. Gerçek testler 1, 2, 4 ve
8 thread; her schedule ve thread kombinasyonu için beş ölçümlü tekrar ile
yapıldı. Her kombinasyondan önceki bir ısınma çalıştırması CSV'ye eklenmedi.

## 5. Performans ölçümleri

CSV şeması `serial_timings.csv` ile aynıdır:

`implementation,workers,schedule,repetition,input,width,height,grayscale_ms,sobel_ms,threshold_ms,total_ms,white_pixels`

Ölçümler `outputs/openmp_timings.csv` dosyasına yazıldı. Dosya okuma/yazma
süreleri pipeline sürelerine dahil değildir. Tablolardaki aşama ve toplam
süreler beş ölçümün aritmetik ortalamasıdır. Speedup, aynı schedule'ın 1-thread
ortalama süresine bölünerek; efficiency ise `speedup / thread sayısı * 100`
olarak hesaplanmıştır. Aşama tablolarında aynı formül ilgili aşama süresine
uygulanır. Süreler ms, speedup kat, efficiency yüzde cinsindendir.

### Static schedule

| Thread sayısı | Toplam süre (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 580.056 | 1.000 | 100.0 |
| 2 | 294.066 | 1.973 | 98.6 |
| 4 | 154.792 | 3.747 | 93.7 |
| 8 | 132.422 | 4.380 | 54.8 |

| Thread sayısı | Grayscale (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 77.441 | 1.000 | 100.0 |
| 2 | 39.770 | 1.947 | 97.4 |
| 4 | 20.637 | 3.753 | 93.8 |
| 8 | 17.990 | 4.305 | 53.8 |

| Thread sayısı | Sobel (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 488.781 | 1.000 | 100.0 |
| 2 | 247.272 | 1.977 | 98.8 |
| 4 | 130.471 | 3.746 | 93.7 |
| 8 | 111.191 | 4.396 | 54.9 |

| Thread sayısı | Threshold (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 13.833 | 1.000 | 100.0 |
| 2 | 7.024 | 1.969 | 98.5 |
| 4 | 3.684 | 3.755 | 93.9 |
| 8 | 3.240 | 4.270 | 53.4 |

### Dynamic schedule

| Thread sayısı | Toplam süre (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 587.447 | 1.000 | 100.0 |
| 2 | 294.026 | 1.998 | 99.9 |
| 4 | 153.394 | 3.830 | 95.7 |
| 8 | 120.092 | 4.892 | 61.1 |

| Thread sayısı | Grayscale (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 77.399 | 1.000 | 100.0 |
| 2 | 40.075 | 1.931 | 96.6 |
| 4 | 20.781 | 3.724 | 93.1 |
| 8 | 15.817 | 4.893 | 61.2 |

| Thread sayısı | Sobel (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 496.406 | 1.000 | 100.0 |
| 2 | 246.882 | 2.011 | 100.5 |
| 4 | 128.859 | 3.852 | 96.3 |
| 8 | 101.301 | 4.900 | 61.3 |

| Thread sayısı | Threshold (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 13.642 | 1.000 | 100.0 |
| 2 | 7.068 | 1.930 | 96.5 |
| 4 | 3.753 | 3.634 | 90.9 |
| 8 | 2.973 | 4.588 | 57.3 |

### Guided schedule

| Thread sayısı | Toplam süre (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 575.548 | 1.000 | 100.0 |
| 2 | 293.438 | 1.961 | 98.1 |
| 4 | 152.260 | 3.780 | 94.5 |
| 8 | 119.841 | 4.803 | 60.0 |

| Thread sayısı | Grayscale (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 78.089 | 1.000 | 100.0 |
| 2 | 39.675 | 1.968 | 98.4 |
| 4 | 20.592 | 3.792 | 94.8 |
| 8 | 15.730 | 4.964 | 62.1 |

| Thread sayısı | Sobel (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 483.791 | 1.000 | 100.0 |
| 2 | 246.787 | 1.960 | 98.0 |
| 4 | 128.016 | 3.779 | 94.5 |
| 8 | 101.232 | 4.779 | 59.7 |

| Thread sayısı | Threshold (ms) | Speedup | Efficiency (%) |
|---:|---:|---:|---:|
| 1 | 13.667 | 1.000 | 100.0 |
| 2 | 6.976 | 1.959 | 98.0 |
| 4 | 3.650 | 3.744 | 93.6 |
| 8 | 2.878 | 4.748 | 59.4 |

## 6. Seri sürüme göre hızlanma

Seri sürüm bu analiz için aynı Mac'te, aynı giriş görüntüsü ve OpenCV
kurulumuyla, `-O2` seviyesinde beş kez ölçüldü. Seri ortalama toplam pipeline
süresi `578.514 ms` oldu. Aşağıdaki oranlar
`T_serial / T_openmp,p` formülüyle hesaplanmıştır; bunlar önceki
`serial_analysis.md` içindeki farklı UCRT64 ortamında alınmış ön ölçümler değil,
aynı-host karşılaştırmasıdır.

| Schedule | Thread sayısı | OpenMP toplamı (ms) | Seri/OpenMP speedup |
|---|---:|---:|---:|
| static | 1 | 580.056 | 0.997 |
| static | 2 | 294.066 | 1.967 |
| static | 4 | 154.792 | 3.737 |
| static | 8 | 132.422 | 4.369 |
| dynamic | 1 | 587.447 | 0.985 |
| dynamic | 2 | 294.026 | 1.968 |
| dynamic | 4 | 153.394 | 3.771 |
| dynamic | 8 | 120.092 | 4.817 |
| guided | 1 | 575.548 | 1.005 |
| guided | 2 | 293.438 | 1.972 |
| guided | 4 | 152.260 | 3.800 |
| guided | 8 | 119.841 | 4.827 |

## 7. Tartışma ve doğrulama

Bu ölçümlerde en uzun aşama Sobel'dir: seri ölçümde ortalama `487.442 ms`,
pipeline toplamının yaklaşık %84.2'si. Her iç piksel için dokuz komşu örnek,
iki kernel birikimi, karekök ve yuvarlama hesaplanması Sobel'i hesaplama
yoğun (compute-bound olma eğiliminde) yapar. Threshold ise her pikseli okur,
tek eşik karşılaştırması yapar ve çıktı yazar; bu nedenle daha çok bellek
bant genişliğine (memory-bound olma eğiliminde) dayanır. Bu sınıflandırmalar
algoritmanın beklenen davranışını açıklar; burada ölçülen süreler yukarıdaki
tablolardaki gerçek sonuçlardır.

Thread sayısı 4'ten 8'e çıktığında toplam speedup artmaya devam etmiş, ancak
efficiency düşmüştür. 8 thread'deki en yüksek toplam speedup guided için
`4.803x`, dynamic için `4.892x` olmuştur; 8 kata doğrusal ölçeklenme
gözlenmemiştir. Fork-join/schedule yönetimi, matris bellek erişimleri ve
bellek bant genişliği artan thread sayısında kazancı sınırlar. Amdahl yasasına
göre paralelleştirilemeyen ve paralel çalışırken ek maliyet getiren bölümler,
thread sayısı artırıldıkça toplam hızlanmayı sınırlar. En iyi schedule ve
thread sayısı yalnızca bu girdi ve deney ortamı için gözlenen sonuç olarak
yorumlanmalıdır.

**Deney ortamı:** Apple M1; macOS 27.2; sistem tarafından bildirilen
8 fiziksel ve 8 mantıksal CPU; Apple Clang 21.0.0; C++17; `-O2`; CMake 4.5.1;
Ninja 1.13.2; OpenCV 5.1.0; Homebrew libomp 23.1.7. Girdi
`outputs/serial_test_4k.png` (3840×2160), her kombinasyonda beş ölçüm ve
bir kaydedilmeyen ısınma çalıştırmasıdır.

**Platform notu:** Apple Clang, ilk standart CMake yapılandırmasında OpenMP
bayraklarını kendiliğinden bulamadı. Mac derlemesi Homebrew `libomp` için
`OpenMP_CXX_FLAGS`, `OpenMP_CXX_LIB_NAMES` ve `OpenMP_omp_LIBRARY` verilerek
başarılı oldu. Bu Mac derlemesi MinGW/UCRT64 Windows derlemesinin yerine
geçmez; Windows yapılandırması ayrıca doğrulanmalıdır.

**Doğrulama:** Program her warm-up ve ölçüm çıktısını 1-thread referansıyla
karşılaştırdı; bütün kombinasyonlarda görüntü farkı sıfır ve beyaz piksel
sayısı `123132` oldu. Kullanıcı tarafından çalıştırılan
`analysis/compare_outputs.py` karşılaştırması da seri/OpenMP için sıfır farklı
piksel, aynı `3840×2160` boyut ve aynı beyaz piksel sayısını doğruladı.

**Entegrasyon notu:** OpenMP hedefi `common/image_utils.cpp` ile derlenecek
şekilde `CMakeLists.txt` güncellendi. Bu CMake dosyası Asmin'in sorumluluğunda;
develop PR açıklamasında bu değişikliği özellikle belirtin.
