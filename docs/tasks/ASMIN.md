\# ASMIN - MPI ve Proje Entegrasyonu



\## Çalışma Alanı



Branch: feature/mpi



Sorumlu dosyalar:

\- mpi/main.cpp

\- CMakeLists.txt

\- docs/mpi\_analysis.md



\## Başlamadan Önce



\- README.md dosyasını oku.

\- docs/PROJECT\_SPEC.md dosyasını oku.

\- docs/AI\_REHBER.md dosyasını oku.

\- Hocanın başlangıç kodunu incele.



\## TASK-01: Geliştirme Ortamı



\- MinGW64 kurulumunu kontrol et.

\- OpenCV ve CMake kurulumunu kontrol et.

\- MS-MPI Runtime ve SDK kurulumunu yap.

\- MPI örnek programını çalıştır.

\- mpiexec komutunu doğrula.



\## TASK-02: MPI Veri Dağıtımı



\- MPI\_Init ile ortamı başlat.

\- Rank ve process sayısını belirle.

\- Görüntüyü yalnızca Rank 0 üzerinde yükle.

\- Görüntü boyutlarını MPI\_Bcast ile dağıt.

\- Görüntüyü satır bazlı parçalara böl.

\- MPI\_Scatter veya MPI\_Scatterv ile dağıt.



\## TASK-03: Preprocess



\- Grayscale algoritmasını gerçekleştir.

\- Her process kendi görüntü parçasını işlesin.

\- PROJECT\_SPEC.md matematiksel kurallarına uy.



\## TASK-04: Process



\- 3x3 Sobel algoritmasını gerçekleştir.

\- Gx ve Gy kernel hesaplamalarını yap.

\- Halo Exchange yöntemini uygula.

\- MPI\_Sendrecv ile komşu sınır satırlarını paylaş.

\- Görüntünün dış sınırlarını doğru yönet.

\- Process sınırlarında görüntü hatası oluşmasını önle.



\## TASK-05: Postprocess



\- Thresholding algoritmasını gerçekleştir.

\- Eşik değeri 100 olacaktır.

\- Yerel beyaz piksel sayısını hesapla.

\- MPI\_Reduce ile toplam piksel sayısını hesapla.



\## TASK-06: Sonuçların Birleştirilmesi



\- MPI\_Gather veya MPI\_Gatherv kullan.

\- Rank 0 üzerinde sonuç görüntüsünü oluştur.

\- Sonucu outputs/mpi\_output.png olarak kaydet.

\- MPI\_Finalize ile ortamı kapat.



\## TASK-07: Performans Ölçümleri



MPI\_Wtime kullanarak ölçüm yap.



Ölçülecek süreler:

\- Preprocess

\- Process

\- Postprocess

\- İletişim maliyeti

\- Toplam pipeline



Process sayıları:

\- 1

\- 2

\- 4

\- 8



Her deney en az 5 kez yapılacaktır.

Toplam MPI süresi gerekli iletişimi içermelidir.

Process süreleri toplanmamalı, uygun maksimum

süre MPI\_Reduce ile belirlenmelidir.



\## TASK-08: Doğrulama



\- Serial çıktı ile piksel bazında karşılaştır.

\- Beyaz piksel sayısını karşılaştır.

\- Farklı process sayılarını test et.

\- Eşit bölünmeyen görüntü boyutlarını test et.

\- Halo Exchange doğruluğunu kontrol et.



\## TASK-09: Proje Entegrasyonu



\- CMake yapılandırmasını yönet.

\- GitHub branch yapısını yönet.

\- Pull Request kontrollerini gerçekleştir.

\- Üç sürümün birlikte derlenmesini sağla.

\- Performans testlerinin ortak bilgisayarda

&#x20; yapılmasını organize et.



\## TASK-10: Rapor



docs/mpi\_analysis.md dosyasında:



\- MPI algoritma açıklaması

\- Veri dağıtım yöntemi

\- Kullanılan MPI fonksiyonları

\- Halo Exchange açıklaması

\- İletişim maliyeti

\- Speedup sonuçları

\- Ölçeklenebilirlik değerlendirmesi



\## Tamamlanma Kriterleri



\- \[ ] MPI ortamı çalışıyor.

\- \[ ] Üç pipeline aşaması çalışıyor.

\- \[ ] Halo Exchange çalışıyor.

\- \[ ] Serial ile aynı çıktı üretiliyor.

\- \[ ] 1, 2, 4, 8 process testleri tamamlandı.

\- \[ ] Performans ölçümleri tamamlandı.

\- \[ ] MPI rapor bölümü hazırlandı.

\- \[ ] Pull Request açıldı.



