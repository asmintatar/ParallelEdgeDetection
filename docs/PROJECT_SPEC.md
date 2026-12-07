\# ParallelEdgeDetection - Proje Teknik Şartnamesi



\## 1. Proje Amacı



3840x2160 çözünürlükteki görüntüler üzerinde üç aşamalı

görüntü işleme pipeline'ının Serial, OpenMP ve MPI

yöntemleriyle gerçekleştirilmesi ve performans analizi.



\## 2. Ortak Algoritmalar



\### Preprocess - Grayscale



Gray = 0.299\*R + 0.587\*G + 0.114\*B



\- Giriş: 3 kanallı BGR görüntü (OpenCV).

\- Çıkış: 8 bit, tek kanallı görüntü.

\- Sonuç en yakın tam sayıya yuvarlanacaktır.



\### Process - Sobel Convolution



Gx kernel:



\-1  0  1

\-2  0  2

\-1  0  1



Gy kernel:



\-1 -2 -1

&#x20;0  0  0

&#x20;1  2  1



Gradient = sqrt(Gx\*Gx + Gy\*Gy)



\- Kernel boyutu: 3x3.

\- Gradient en yakın tam sayıya yuvarlanacaktır.

\- Sonuç 0-255 aralığına kırpılacaktır.

\- Görüntünün dış sınır pikselleri 0 olacaktır.

\- Giriş ve çıkış matrisleri ayrı tutulacaktır.



\### Postprocess - Thresholding



Threshold = 100



Gradient >= Threshold ise piksel = 255.

Aksi durumda piksel = 0.



Beyaz piksel sayısı ayrıca hesaplanacaktır.



\## 3. Teknik Standartlar



\- Programlama dili: C++17

\- Derleyici: MinGW64

\- Derleme sistemi: CMake

\- Görüntü kütüphanesi: OpenCV

\- MPI ortamı: MS-MPI

\- Giriş formatı: JPEG veya PNG

\- Çıkış formatı: PNG

\- Minimum test çözünürlüğü: 3840x2160

\- Derleyici optimizasyonu: -O2



OpenCV hazır cvtColor, Sobel, filter2D ve threshold

fonksiyonları ana algoritmalarda kullanılmayacaktır.



Algoritmalar C++ döngüleri ile gerçekleştirilecektir.



\## 4. Serial Gereksinimleri



\- Standart for döngüleri.

\- Tek thread.

\- MPI ve OpenMP bağımlılığı olmayacaktır.

\- Paralel sürümler için referans çıktı oluşturacaktır.



\## 5. OpenMP Gereksinimleri



\- parallel for

\- schedule(static)

\- schedule(dynamic)

\- schedule(guided)

\- reduction

\- Thread sayıları: 1, 2, 4, 8



Kenar piksel sayısı reduction ile hesaplanacaktır.



\## 6. MPI Gereksinimleri



\- MPI\_Init

\- MPI\_Bcast

\- MPI\_Scatter / MPI\_Scatterv

\- MPI\_Gather / MPI\_Gatherv

\- MPI\_Sendrecv

\- MPI\_Reduce

\- MPI\_Finalize



Process sayıları: 1, 2, 4, 8.



Sobel işlemi için komşu sınır satırları

Halo Exchange yöntemi ile paylaşılacaktır.



\## 7. Performans Ölçümleri



Aşağıdaki süreler milisaniye olarak ölçülecektir:



\- Preprocess süresi

\- Process süresi

\- Postprocess süresi

\- Toplam pipeline süresi

\- MPI iletişim maliyeti



Dosya okuma ve kaydetme süreleri pipeline

süresine dahil edilmeyecektir.



MPI toplam pipeline süresine gerekli veri

dağıtımı, iletişim ve birleştirme dahil edilecektir.



Her deney en az 5 kez tekrarlanacaktır.

Ölçümlerin ortalaması raporlanacaktır.



Speedup = T1 / Tp

Efficiency = Speedup / p \* 100



OpenMP ve MPI kendi tek çalışanlı süreleriyle

karşılaştırılacaktır. Seri sürüme göre hızlanma

ayrıca raporlanacaktır.



\## 8. Doğrulama Testleri



\- Üç sürüm aynı giriş görüntüsünü kullanmalıdır.

\- Görüntü boyutları aynı olmalıdır.

\- Sonuç görüntüleri piksel bazında eşit olmalıdır.

\- Beyaz piksel sayıları eşit olmalıdır.

\- MPI parça sınırlarında görüntü hatası olmamalıdır.

\- Performans testleri aynı bilgisayarda yapılmalıdır.



\## 9. Çıktılar



outputs/serial\_output.png

outputs/openmp\_output.png

outputs/mpi\_output.png



\## 10. Görev Dağılımı



Asmin: MPI ve proje entegrasyonu.

Nurşen: OpenMP ve schedule analizi.

Zemzem: Serial, doğrulama, grafikler ve rapor düzeni.



Her ekip üyesi kendi geliştirdiği bölümün

teknik açıklamasından ve testlerinden sorumludur.

## 11. Serial Geliştirme Durumu — Zemzem

Güncelleme tarihi: 07.12.2026

Çalışma branch'i: `feature/serial`

### 11.1. Tamamlanan Çalışmalar

- Grayscale algoritması C++ döngüleriyle gerçekleştirildi.
- 3x3 Sobel Convolution algoritması gerçekleştirildi.
- Thresholding işlemi eşik değeri 100 olacak şekilde uygulandı.
- Görüntü sınır pikselleri sıfırlandı.
- Beyaz kenar piksel sayısı hesaplandı.
- JPEG ve PNG görüntü okuma desteği sağlandı.
- PNG çıktı oluşturma işlemi gerçekleştirildi.
- Ortak görüntü okuma ve kaydetme fonksiyonları hazırlandı.
- 3840x2160 çözünürlükte test görüntüsü oluşturuldu.
- Her pipeline aşaması için ayrı süre ölçümü gerçekleştirildi.
- Beş tekrarlı seri performans deneyi yapıldı.
- CSV formatında performans kayıtları oluşturuldu.
- Seri referans görüntüsü oluşturuldu.
- Piksel bazlı karşılaştırma ve performans grafik araçları hazırlandı.
- Seri uygulamanın teknik açıklamaları `docs/serial_analysis.md` dosyasına eklendi.

### 11.2. Doğrulama Sonuçları

- C++ derleme: Başarılı.
- Seri fonksiyonel testler: Başarılı.
- JPEG/PNG okuma ve yazma testleri: Başarılı.
- Python analiz testleri: 6/6 başarılı.
- Görüntü çözünürlüğü: 3840x2160.
- Toplam piksel sayısı: 8.294.400.
- Beyaz kenar piksel sayısı: 123.132.
- Bağımsız referans hesaplamasıyla farklı piksel sayısı: 0.

### 11.3. Serial Ön Performans Sonuçları

Beş tekrar sonucunda elde edilen ortalama süreler:

| Aşama | Ortalama süre (ms) |
|---|---:|
| Preprocess — Grayscale | 36.006 |
| Process — Sobel | 95.466 |
| Postprocess — Threshold | 4.705 |
| Total Pipeline | 136.177 |

Sobel aşaması toplam pipeline süresinin yaklaşık %70,1'ini oluşturmaktadır.

Bu ölçümler seri ön deney sonuçlarıdır. Nihai Serial, OpenMP ve MPI performans deneyleri aynı bilgisayarda, aynı giriş görüntüsüyle ve aynı optimizasyon seviyesiyle yeniden gerçekleştirilecektir.

### 11.4. Ekip Tarafından Kullanılacak Dosyalar

- `outputs/serial_test_4k.png`: Ortak test görüntüsü.
- `outputs/serial_output.png`: Seri referans sonuç görüntüsü.
- `outputs/serial_timings.csv`: Ham seri performans ölçümleri.
- `common/image_utils.h`: Ortak görüntü yardımcı fonksiyonlarının tanımları.
- `common/image_utils.cpp`: Ortak görüntü yardımcı fonksiyonlarının uygulaması.
- `analysis/compare_outputs.py`: Piksel bazlı çıktı karşılaştırma aracı.
- `analysis/plot_results.py`: Performans grafikleri oluşturma aracı.
- `analysis/create_test_image.py`: Test görüntüsü oluşturma aracı.
- `docs/serial_analysis.md`: Seri uygulama ve deney açıklamaları.

### 11.5. Entegrasyon Notları

OpenMP ve MPI geliştiricileri ortak test görüntüsünü ve teknik şartnamede belirtilen algoritma parametrelerini kullanmalıdır.

Paralel sürümlerin referans görüntüyle piksel bazında eşleşmesi ve aynı beyaz piksel sayısını üretmesi beklenmektedir.

CMake yapılandırmasına bağımsız seri derlemeyi destekleyen BUILD_OPENMP ve BUILD_MPI seçenekleri eklenmiştir. Her iki seçenek varsayılan olarak ON durumundadır. Değişiklikler entegrasyon öncesinde Asmin tarafından değerlendirilmelidir.

Seri geliştirme ortamında MSYS2 UCRT64 GCC 16.2.0 kullanılmıştır. Teknik şartnamede belirtilen MinGW64 profiliyle uyumluluk ekip tarafından netleştirilecektir.

## 12. Entegrasyon Sonrasında Tamamlanacak Çalışmalar

- [ ] OpenMP referans çıktı doğrulaması.
- [ ] MPI referans çıktı doğrulaması.
- [ ] MPI Halo Exchange sınır kontrolleri.
- [ ] Aynı bilgisayarda ortak performans deneyleri.
- [ ] OpenMP schedule karşılaştırmaları.
- [ ] MPI iletişim maliyeti analizi.
- [ ] Speedup ve efficiency hesaplamaları.
- [ ] Serial, OpenMP ve MPI karşılaştırma grafikleri.
- [ ] Nihai proje raporunun hazırlanması.
- [ ] Proje sunumu ve demo hazırlığı.
- [ ] Pull Request ve entegrasyon kontrolleri.

Bu görevler ilgili paralel sürümler tamamlandıktan sonra gerçekleştirilecektir.

