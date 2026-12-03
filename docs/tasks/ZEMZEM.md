\# ZEMZEM - Serial, Test ve Raporlama



\## Çalışma Alanı



Branch: feature/serial



Sorumlu dosyalar:

\- serial/main.cpp

\- common/image\_utils.h

\- common/image\_utils.cpp

\- analysis/plot\_results.py

\- docs/serial\_analysis.md

\- Proje raporu



\## Başlamadan Önce



\- README.md dosyasını oku.

\- docs/PROJECT\_SPEC.md dosyasını oku.

\- docs/AI\_REHBER.md dosyasını oku.

\- Hocanın başlangıç kodunu incele.



\## TASK-01: Geliştirme Ortamı



\- MinGW64 kurulumunu kontrol et.

\- CMake kurulumunu kontrol et.

\- OpenCV kurulumunu kontrol et.

\- Görüntü okuma ve kaydetme işlemlerini test et.



\## TASK-02: Görüntü Yönetimi



\- JPEG ve PNG görüntü yükleme işlemini gerçekleştir.

\- Dosya okuma hatalarını kontrol et.

\- Görüntü boyutlarını kontrol et.

\- 3840x2160 çözünürlükte test görüntüsü hazırla.

\- Ortak görüntü yardımcı fonksiyonlarını geliştir.



\## TASK-03: Preprocess



\- Grayscale algoritmasını gerçekleştir.

\- Standart C++ for döngüleri kullan.

\- PROJECT\_SPEC.md matematiksel kurallarına uy.

\- OpenCV hazır cvtColor fonksiyonunu kullanma.



\## TASK-04: Process



\- 3x3 Sobel algoritmasını gerçekleştir.

\- Gx ve Gy kernel matrislerini kullan.

\- Gradient büyüklüğünü hesapla.

\- Yuvarlama ve kırpma işlemlerini uygula.

\- Görüntünün dış sınırlarını 0 yap.

\- OpenCV hazır Sobel fonksiyonunu kullanma.



\## TASK-05: Postprocess



\- Thresholding algoritmasını gerçekleştir.

\- Eşik değeri 100 olacaktır.

\- Binary çıktı görüntüsü oluştur.

\- Beyaz piksel sayısını hesapla.

\- OpenCV hazır threshold fonksiyonunu kullanma.



\## TASK-06: Serial Performans Ölçümü



std::chrono::steady\_clock kullan.



Ölçülecek süreler:

\- Preprocess

\- Process

\- Postprocess

\- Toplam pipeline



Her deney en az 5 kez tekrarlanmalıdır.



Serial sürümde OpenMP ve MPI kullanılmayacaktır.



\## TASK-07: Referans Çıktı



\- outputs/serial\_output.png dosyasını oluştur.

\- Serial çıktıyı doğrula.

\- Küçük test matrisleri ile algoritmayı kontrol et.

\- Paralel sürümlerin karşılaştırılması için

&#x20; güvenilir referans çıktı oluştur.



\## TASK-08: Doğrulama Testleri



Serial, OpenMP ve MPI çıktıları için:



\- Görüntü boyutu kontrolü

\- Piksel bazında eşitlik kontrolü

\- Beyaz piksel sayısı kontrolü

\- Siyah görüntü testi

\- Beyaz görüntü testi

\- Küçük görüntü testi

\- 4K görüntü testi

\- Geçersiz dosya yolu testi

\- Eşit bölünmeyen görüntü boyutu testi



\## TASK-09: Grafikler



Gerçek deney sonuçlarını kullanarak:



\- Serial vs OpenMP vs MPI süre grafiği

\- OpenMP Speedup grafiği

\- MPI Speedup grafiği

\- OpenMP Efficiency grafiği

\- MPI Efficiency grafiği

\- Pipeline aşamaları süre karşılaştırması

\- Schedule yöntemleri karşılaştırması



Python ve Matplotlib kullanılabilir.



\## TASK-10: Raporlama



docs/serial\_analysis.md dosyasını hazırla.



Final raporunda aşağıdaki bölümleri birleştir:



A. Algoritma açıklamaları

B. Deney ortamı

C. Performans sonuçları

D. Sonuç ve değerlendirme

E. Dizin yapısı



Asmin ve Nurşen'in hazırladığı teknik rapor

bölümlerini ortak rapora ekle.



\## Tamamlanma Kriterleri



\- \[ ] OpenCV ortamı çalışıyor.

\- \[ ] Serial Grayscale tamamlandı.

\- \[ ] Serial Sobel tamamlandı.

\- \[ ] Serial Thresholding tamamlandı.

\- \[ ] 4K referans çıktı oluşturuldu.

\- \[ ] Serial performans testleri tamamlandı.

\- \[ ] Paralel çıktı doğrulama testleri tamamlandı.

\- \[ ] Performans grafikleri hazırlandı.

\- \[ ] Proje raporu düzenlendi.

\- \[ ] Pull Request açıldı.



