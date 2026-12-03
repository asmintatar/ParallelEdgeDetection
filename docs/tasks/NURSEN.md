\# NURSEN - OpenMP Geliştirme



\## Çalışma Alanı



Branch: feature/openmp



Sorumlu dosyalar:

\- openmp/main.cpp

\- docs/openmp\_analysis.md



\## Başlamadan Önce



\- README.md dosyasını oku.

\- docs/PROJECT\_SPEC.md dosyasını oku.

\- docs/AI\_REHBER.md dosyasını oku.

\- Hocanın 6. ve 7. hafta ders notlarını incele.

\- Hocanın başlangıç kodunu incele.



\## TASK-01: Geliştirme Ortamı



\- MinGW64 kurulumunu kontrol et.

\- OpenCV ve CMake kurulumunu kontrol et.

\- OpenMP desteğini doğrula.

\- omp.h kütüphanesini test et.

\- Thread sayısını kontrol edebilen örnek kod yaz.



\## TASK-02: Preprocess



\- Grayscale algoritmasını gerçekleştir.

\- parallel for ile görüntü satırlarını dağıt.

\- Her piksel bağımsız hesaplanmalıdır.

\- PROJECT\_SPEC.md kurallarına uy.



\## TASK-03: Process



\- 3x3 Sobel algoritmasını gerçekleştir.

\- Gx ve Gy kernel hesaplamalarını yap.

\- Dış sınır piksellerini doğru yönet.

\- Hesaplamaları parallel for ile paralelleştir.

\- Thread'lere özel yerel değişkenler kullan.

\- Giriş ve çıkış matrislerini ayrı tut.

\- Race condition oluşmasını engelle.



\## TASK-04: Postprocess



\- Thresholding algoritmasını gerçekleştir.

\- Eşik değeri 100 olacaktır.

\- parallel for kullan.

\- reduction ile toplam beyaz piksel sayısını hesapla.



\## TASK-05: Schedule Yöntemleri



Aşağıdaki yöntemleri gerçekleştir:



\- schedule(static)

\- schedule(dynamic)

\- schedule(guided)



Gerekirse schedule(runtime) ve omp\_set\_schedule

kullanarak çalışma anında seçim yapılmasını sağla.



Kullanılan chunk size değerlerini raporla.



\## TASK-06: Performans Ölçümleri



omp\_get\_wtime kullan.



Ölçülecek süreler:

\- Preprocess

\- Process

\- Postprocess

\- Toplam pipeline



Thread sayıları:

\- 1

\- 2

\- 4

\- 8



Her schedule türü için bütün thread sayılarını test et.

Her deney en az 5 kez tekrarlanmalıdır.



\## TASK-07: Çıktı ve Doğrulama



\- outputs/openmp\_output.png dosyasını oluştur.

\- Serial çıktı ile piksel bazında karşılaştır.

\- Beyaz piksel sayısını karşılaştır.

\- Farklı thread sayılarında sonuç değişmemelidir.

\- Farklı schedule türlerinde sonuç değişmemelidir.



\## TASK-08: Performans Analizi



\- Static, dynamic ve guided sonuçlarını karşılaştır.

\- Thread sayısına göre hızlanmayı incele.

\- Speedup hesapla.

\- Efficiency hesapla.

\- Thread yönetim maliyetini değerlendir.

\- Hangi aşamanın daha fazla hızlandığını incele.



\## TASK-09: Rapor



docs/openmp\_analysis.md dosyasında:



\- OpenMP çalışma mantığı

\- Kullanılan pragma yönergeleri

\- Reduction açıklaması

\- Schedule yöntemleri

\- Performans tabloları

\- Speedup sonuçları

\- Ölçeklenebilirlik değerlendirmesi



\## Tamamlanma Kriterleri



\- \[ ] OpenMP ortamı çalışıyor.

\- \[ ] Paralel Grayscale tamamlandı.

\- \[ ] Paralel Sobel tamamlandı.

\- \[ ] Paralel Thresholding tamamlandı.

\- \[ ] Reduction çalışıyor.

\- \[ ] Üç schedule yöntemi test edildi.

\- \[ ] 1, 2, 4, 8 thread testleri tamamlandı.

\- \[ ] Serial ile aynı çıktı üretiliyor.

\- \[ ] OpenMP rapor bölümü hazırlandı.

\- \[ ] Pull Request açıldı.



