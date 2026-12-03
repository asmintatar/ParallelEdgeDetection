\# ParallelEdgeDetection



\## Proje Amacı

4K görüntüler üzerinde seri, OpenMP ve MPI yöntemleriyle

kenar tespiti ve paralel performans analizi gerçekleştirmek.



\## Algoritmalar

\- Preprocess: Grayscale

\- Process: Sobel Convolution (3x3)

\- Postprocess: Thresholding



\## Ekip ve Görev Dağılımı

\- Asmin: MPI, CMake ve proje entegrasyonu

\- Nurşen: OpenMP ve performans analizi

\- Zemzem: Serial, testler, grafikler ve raporlama



\## Teknolojiler

\- C++17

\- OpenCV

\- OpenMP

\- MS-MPI

\- MinGW64

\- CMake



\## GitHub Branch Yapısı

\- main: Teslime hazır sürüm

\- develop: Ortak geliştirme

\- feature/mpi: Asmin

\- feature/openmp: Nurşen

\- feature/serial: Zemzem



\## Performans Testleri

\- 4K görüntü: 3840x2160

\- Thread sayıları: 1, 2, 4, 8

\- Process sayıları: 1, 2, 4, 8

\- Schedule: static, dynamic, guided

\- Speedup ve verimlilik analizi



\## Proje Durumu

Geliştirme aşamasında.



