# EKG3DS v2.0 — Nintendo 3DS İnteraktif EKG, Dolaşım, Tansiyon ve İlaç Konsolu

Nintendo 3DS için sıfırdan tasarlanmış, sade ve profesyonel **60 FPS 12-Derivasyon EKG Monitörü, Kardiyoloji/Dolaşım Atlası, Çoklu Durum & İlaç Kombinasyon Labı, Tansiyon Simülatörü ve Quiz** uygulaması.

---

## v2.0 Özellikleri

* **8 Klinik Tema + Bağımsız Kareli Kâğıt Izgarası (`Izg`):**
  * Temalar: *Yoğun Bakım (Fosfor Yeşili), Pembe EKG, Turuncu Termal (GE MAC), Yeşil Kağıt (Nihon Kohden), Kateter Lab (Camgöbeği), Klinik Beyaz, Krem Okuma, Gece Nöbeti*.
  * Üst çubuktan tek dokunuşla her temada değiştirilebilir ızgara: **`1+5mm Tam Kareli`** · **`5mm Büyük Kare`** · **`Düz Monitör`**.
* **2 Boyutlu Stylus EKG Pergeli (`Y`):** `Yatay` (`ms / küçük kare / nabız`), `Dikey` (`mm / mV` — ST elevasyonu, Q derinliği, P/R voltajı) ve `Çift 2D` ölçüm.
* **1. `Atlas` (4 Alt Başlık — Mekanizmadan Kliniğe):**
  * **EKG (10 Modül):** Aksiyon Potansiyeli (Faz 0–4 canlı eşzamanlı), İleti Sistemi, Dipol/Einthoven, 3 Aritmi Mekanizması, 7 Adım Okuma, Kâğıt/Hız, Aralıklar, Koroner Harita, İskemi/Nekroz Fizyolojisi, Kırmızı Bayraklar.
  * **Anatomi (6 Modül):** Canlı 60 FPS **Wiggers Diyagramı** (EKG + LV/Aort Basıncı + S1/S2), Odacıklar/Kapaklar, Koroner Dominans, Frank-Starling/Önyük/Ardyük, Debi/EF/PP, Perikard/Tamponad.
  * **Dolaşım (6 Modül):** $BP = CO \times SVR$ & Poiseuille, Baroreseptör/Otonom, RAAS/ADH/ANP/NO, Starling Kapiller & Ödem, Hipertansiyon Evreleri & Acilleri, 4 Şok Tipi.
  * **İlaçlar (16 Temel İlaç):** Beta-Bloker, Verapamil, Adenozin, Amiodaron, Lidokain, Flekainid, Digoksin, Atropin, Adrenalin, Noradrenalin, Nitrat, ACEi/ARB, Diüretik, IV MgSO4, IV Ca Glukonat, TCA/NaHCO3 (*Hedef · EKG · Tansiyon · Uyarı* + `Lab'da Dene`).
* **2. `Kütüphane` (72 Klinik EKG + `Kıyasla` Ayırıcı Tanı):**
  * 9 kategoride tüm ritimler, bloklar, STEMI/eşdeğerleri (Sgarbossa, Wellens, de Winter, Yüksek Lateral, RV MI, Takotsubo), elektrolit/toksikoloji (Hiper/Hipokalemi, Hiper/Hipokalsemi, TCA, Osborn), odacık büyümeleri, pacemaker & artefaktlar.
  * Her EKG'de 2 sekmeli Cep Kartı (**`Klinik`** \| **`Mekanizma`**), `12-Der` ve **8 Klasik Çiftte Yan Yana Canlı Kıyaslama** (*VT vs. SVT, STEMI vs. Perikardit, Mobitz I vs. II* vb.).
* **3. `Canlı Lab` (Çoklu Durum + Tansiyon + Hızlı Araçlar):**
  * **EKG + İlaç Labı:** `Ritim + Ek Patoloji + İlaç + K+ + ST` kombinasyonlarını canlı birleştir, üst ekranda hizalı **Aksiyon Potansiyeli + EKG** izle ve tehlikeli etkileşim uyarılarını gör.
  * **Tansiyon Labı:** 7 senaryo (*Normal, HT Kriz, 4 Şok Tipi, RV MI*) + 4 parametre + 6 ilaç ile canlı **Arteriyel Basınç Dalgası**, `SBP/DBP`, `MAP`, `CO`, `SVR`.
  * **Araçlar:** Etkileşimli **12-Der Duvar Haritası**, **360° Aks Çarkı**, **QTc Hesaplayıcı** ve **4 Algoritmalı Karar Pusulası**.
* **4. `Quiz` (Sade & Odaklı):** `Tümü / Ritim / 12-Der` filtresiyle **Pratik (10 Soru)** ve **Acil Nöbet (90 sn · 3 Can)**.

---

## Codespaces Tek Komutla GitHub Derleme (`.3dsx` & `.cia`)

```bash
unzip -oq EKG3DS-v2.0-Final.zip -d _tmp_ekg && \
cp -a _tmp_ekg/EKG3DS/. . && \
rm -rf _tmp_ekg EKG3DS-v2.0-Final.zip scripts/__pycache__ && \
make test && make test-clean && \
git add -A && \
git commit -m "EKG3DS v2.0" && \
git push
```

GitHub **Actions** tamamlanınca **Artifacts → `EKG3DS-v2.0-Final`** içinden `EKG3DS.cia` (FBI ile kur) veya `EKG3DS.3dsx` dosyasını indir.
