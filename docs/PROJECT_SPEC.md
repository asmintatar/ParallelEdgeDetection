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



