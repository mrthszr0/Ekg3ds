#pragma once

#include "ecg_models.hpp"

#include <array>
#include <cstddef>

namespace ekg3ds {

enum class AtlasGroup : uint8_t {
    EcgBasics   = 0,
    Anatomy     = 1,
    Circulation = 2,
    Drugs       = 3
};

enum class AtlasVisual : uint8_t {
    EcgSingle     = 0,
    Ecg12Lead     = 1,
    ActionPot     = 2,
    WiggersCycle  = 3,
    BpWave        = 4
};

struct AtlasTopic {
    AtlasGroup  group;
    const char* badge;
    const char* title;
    const char* subtitle;
    AtlasVisual visual;
    uint16_t    demo_pattern_id;
    uint8_t     point_count;
    const char* points[6];
};

inline constexpr size_t kAtlasTopicCount = 22;

inline constexpr std::array<AtlasTopic, kAtlasTopicCount> kAtlasTopics = {{
    // ==================== A. EKG & MEKANİZMA (10 Modül) ====================
    {
        AtlasGroup::EcgBasics, "FAZ 0-4", "Aksiyon Potansiyeli & İyon Kanalları", "QRS, ST ve T dalgalarının hücresel temeli",
        AtlasVisual::ActionPot, 1, 6,
        {
            "Faz 0 (Hızlı Depolarizasyon): Voltaj kapılı Na+ kanalları açılır -> QRS kompleksi!",
            "Faz 1 (Erken Repolarizasyon): Na+ kapanır, geçici Ito K+ dışa çıkar -> J noktası.",
            "Faz 2 (Plato): L-tipi Ca++ girişi = K+ çıkışı -> İzoelektrik ST segmenti ve kasılma.",
            "Faz 3 (Hızlı Repolarizasyon): Ca++ kapanır, IKr/IKs K+ çıkışı artar -> T dalgası!",
            "Faz 4 (İstirahat): K+ (IK1) ve Na+/K+-ATPaz membranı -90 mV'ta tutar.",
            "Pacemaker (SA/AV): Hızlı Na+ yoktur; Faz 4 If (funny) akımı + Faz 0 Ca++ ile ateşler."
        }
    },
    {
        AtlasGroup::EcgBasics, "İLETİ", "İleti Sistemi & Otomatisite Hiyerarşisi", "SA düğümden Purkinje liflerine fizyolojik hızlar",
        AtlasVisual::EcgSingle, 1, 5,
        {
            "SA Düğümü (60-100/dk): Birincil pil (Sağ atriyum üst duvarı, %60 RCA besler).",
            "AV Düğümü (40-60/dk): Fizyolojik gecikme (~100 ms) ile ventrikül dolumunu sağlar -> PR.",
            "His Demeti -> Sağ Dal + Sol Dal (Anterior & Posterior Fasikül) -> Purkinje (20-40/dk).",
            "Overdrive Süpresyonu: En hızlı odak alttakileri baskılar; üstteki durursa alttaki devralır.",
            "İnfranodal (Purkinje) kaçış ritmi yavaştır (<40/dk), geniş QRS'lidir ve güvenilmezdir!"
        }
    },
    {
        AtlasGroup::EcgBasics, "VEKTÖR", "Dipol, Vektör & Einthoven Mantığı", "Pozitif ve negatif dalgalar neden oluşur?",
        AtlasVisual::Ecg12Lead, 1, 5,
        {
            "Depolarizasyon elektroda DOĞRU geliyorsa POZİTİF (yukarı), uzaklaşıyorsa NEGATİF çizilir.",
            "Einthoven Yasası: DII = DI + DIII; kalbin ana vektörü sola-aşağı (+60°) yönelir.",
            "aVR sağ omuzdan (-150°) baktığı için normal sinüste P, QRS ve T her zaman NEGATİFTİR!",
            "Prekordiyal R Progresyonu: V1'de rS (küçük R, derin S) -> V3-V4 geçiş (R=S) -> V5-V6 qR.",
            "Septal depolarizasyon soldan sağa başlar: V1'de küçük r, V5-V6'da fizyolojik küçük q."
        }
    },
    {
        AtlasGroup::EcgBasics, "ARİTMİ", "Aritmi Mekanizmaları (3 Temel Yol)", "Artmış Otomatisite · Tetiklenmiş · Re-entry",
        AtlasVisual::EcgSingle, 13, 5,
        {
            "1. Artmış Otomatisite: Sempatik/iskemi/hipokalemi ile Faz 4 eğimi dikleşir (ST, MAT, AIVR).",
            "2. Tetiklenmiş Aktivite — EAD (Faz 2-3): Uzun QT'de gelişir -> Torsades de Pointes!",
            "   Tetiklenmiş Aktivite — DAD (Faz 4): Hücre içi Ca++ yükü -> Digoksin toksisitesi VES/AT.",
            "3. Re-entry (En Sık!): 2 farklı yol + tek yönlü blok + yavaş iletim bölgesi gerekir.",
            "Re-entry Örnekleri: AVNRT, AVRT (WPW), Atriyal Flatter ve skar çevresi Monomorfik VT."
        }
    },
    {
        AtlasGroup::EcgBasics, "ADIM 1-7", "7 Adımda Sistematik EKG Okuma", "Hiçbir kritik bulguyu kaçırmayan klinik akış",
        AtlasVisual::EcgSingle, 1, 5,
        {
            "1. Kalibrasyon & Kalite: 25 mm/sn, 10 mm/mV ve aVR negatifliği (kol kablosu ters mi?).",
            "2. Hız ve Ritim: 60-100/dk mı? Düzenli mi? Her QRS öncesi P, her P sonrası QRS var mı?",
            "3. Aks: DI (+) ve aVF (+) ise Normal Aks (-30° ile +90° arası).",
            "4. Aralıklar: PR (120-200 ms), QRS (<120 ms), QTc (<450 ms E / <460 ms K).",
            "5. Morfoloji & ST-T: Patolojik Q, LVH/RVH, ST elevasyon/depresyon, T/U ve eski EKG kıyası!"
        }
    },
    {
        AtlasGroup::EcgBasics, "KAĞIT", "Kağıt, Ölçüm ve Hız Hesaplama", "0.04 sn · 0.1 mV · 300 kuralı · 6 sn kuralı",
        AtlasVisual::EcgSingle, 1, 5,
        {
            "Yatay (Süre — 25 mm/sn): 1 küçük kare (1 mm) = 0.04 sn (40 ms); 1 büyük kare = 0.20 sn.",
            "Dikey (Voltaj — 10 mm/mV): 1 küçük kare = 0.1 mV; 1 büyük kare = 0.5 mV; 10 mm = 1 mV.",
            "Düzenli Ritim Hızı: 300 / R-R arası büyük kare (1=300, 2=150, 3=100, 4=75, 5=60, 6=50).",
            "Düzensiz Ritim (AF): 6 saniyedeki (30 büyük kare) QRS sayısını 10 ile çarp.",
            "50 mm/sn hızda her kare yarım süredir (20 ms) -> hızı hesaplarken ikiye böl!"
        }
    },
    {
        AtlasGroup::EcgBasics, "ARALIK", "Dalgalar ve Normal Sınır Değerler", "P · PR · QRS · ST · T · QTc · U",
        AtlasVisual::EcgSingle, 52, 6,
        {
            "P Dalgası: <120 ms, yükseklik <2.5 mm (DII). Geniş/M=LAE; Sivri >2.5mm=RAE.",
            "PR Aralığı: 120-200 ms (3-5 kk). <120 ms = WPW/Kavşak; >200 ms = 1. derece AV blok.",
            "QRS Süresi: <120 ms (<3 kk). ≥120 ms = RBBB, LBBB, WPW, hiperkalemi, TCA veya VT.",
            "Patolojik Q: Süre ≥40 ms (1 kk) veya R'nin >%25'i (eski/akut transmural nekroz).",
            "ST Segmenti: J noktasında izoelektrik (PR bazal hattı referanstır); T genelde QRS ile aynı yönlü.",
            "QTc (Bazett): <450 ms (E), <460 ms (K). >500 ms = yüksek Torsades de Pointes riski!"
        }
    },
    {
        AtlasGroup::EcgBasics, "KORONER", "12 Derivasyon & Koroner Duvar Haritası", "Hangi derivasyon hangi damara bakar?",
        AtlasVisual::Ecg12Lead, 35, 5,
        {
            "Septal (V1-V2) & Anterior (V3-V4) -> LAD (Sol Ön İnen Arter). Resiprokal: II-III-aVF.",
            "İnferior (II, III, aVF) -> RCA (%80) veya LCx (%20). Resiprokal: DI ve aVL!",
            "Lateral (I, aVL, V5, V6) -> LCx / Diagonal dal. Resiprokal: DIII ve aVF.",
            "Posteriyor (V7-V9 ST↑) -> V1-V3'te ayna görüntü (ST↓ + yüksek R + dik T) verir!",
            "Sağ Ventrikül (V4R ST↑) -> İnferior STEMI + DIII>DII + V1 ST↑ varsa mutlaka V4R çek!"
        }
    },
    {
        AtlasGroup::EcgBasics, "İSKEMİ", "İskemi, Hasar ve Nekroz Fizyolojisi", "ST elevasyonu ve Q dalgası nasıl evrimleşir?",
        AtlasVisual::Ecg12Lead, 34, 6,
        {
            "Subendokardiyal İskemi (Kısmi tıkanma): Yaralanma vektörü içe (aVR'ye) döner -> ST depresyonu.",
            "Transmural Hasar (Tam tıkanma): K-ATP açılır, diyastolik bazal hat çöker -> ST elevasyonu!",
            "Dakikalar: Dev geniş tabanlı Hiperakut T dalgaları -> ardından konveks ST elevasyonu.",
            "Saatler (6-24 sa): Patolojik Q dalgası gelişir, R yüksekliği azalır, T negatifleşmeye başlar.",
            "Günler-Haftalar: ST izoelektrik hatta döner, derin simetrik T negatifliği ve kalıcı Q kalır.",
            "Haftalar sonra ST↑ hâlâ sürüyorsa Sol Ventrikül Anevrizması düşün!"
        }
    },
    {
        AtlasGroup::EcgBasics, "ACİL!", "Kırmızı Bayraklar & STEMI Eşdeğerleri", "Atlanmaması gereken hayat kurtarıcı paternler",
        AtlasVisual::Ecg12Lead, 40, 6,
        {
            "STEMI Eşdeğerleri: Posteriyor MI, Wellens (LAD), de Winter T, Sgarbossa (LBBB+MI), aVR↑.",
            "Geniş QRS Taşikardi: Aksi kanıtlanana kadar VT kabul et (AF+WPW ise AV bloker YASAK!).",
            "Hiperkalemi: Sivri T -> PR/QRS uzama -> Sine-Wave (Önce IV Ca Glukonat!).",
            "TCA Toksisitesi: Sinüs taş. + QRS >100 ms + aVR R >3 mm -> IV NaHCO3!",
            "Mobitz II / Tam AV Blok -> Atropine güvenme, pacemaker hazırla.",
            "Torsades de Pointes -> IV MgSO4 2g; Kaba/İnce VF -> Derhal KPR + Defibrilasyon!"
        }
    },

    // ==================== B. ANATOMİ & KALP DÖNGÜSÜ (6 Modül) ====================
    {
        AtlasGroup::Anatomy, "WİGGERS", "Canlı Kalp Döngüsü (Wiggers Diyagramı)", "EKG · LV/Aort Basıncı · S1/S2 kapak sesleri",
        AtlasVisual::WiggersCycle, 1, 6,
        {
            "1. Atriyal Sistol (P dalgası): Ventrikül dolumunun son %20'sini ('atrial kick') tamamlar.",
            "2. İzovolümetrik Kasılma (QRS): LV basıncı LA'yı geçer -> Mitral kapanır = S1 ('LUB')!",
            "3. Ejeksiyon Fazı (ST): LV basıncı >80 mmHg -> Aort kapağı açılır, kan aortaya atılır (~120 mmHg).",
            "4. İzovolümetrik Gevşeme (T sonu): LV düşer -> Aort kapağı kapanır = S2 ('DUB') + Dikrotik Çentik!",
            "5. Hızlı & Yavaş Dolum (Diyastol): LV < LA olunca Mitral açılır; diyastol sistolden uzundur.",
            "S3 (hızlı dolumda volüm yükü/KKY); S4 (sert LV'ye atriyal kasılma/LVH — AF'de duyulmaz!)."
        }
    },
    {
        AtlasGroup::Anatomy, "ANATOMİ", "Kalp Odacıkları, Kapaklar & Odaklar", "Kan akışı, kapak sırası ve oskültasyon",
        AtlasVisual::WiggersCycle, 1, 5,
        {
            "Akış: VKS/VKİ -> Sağ Atriyum -> Triküspit -> Sağ Ventrikül -> Pulmoner Kapak -> Akciğer.",
            "Akciğer -> 4 Pulmoner Ven -> Sol Atriyum -> Mitral Kapak -> Sol Ventrikül -> Aort -> Sistemik.",
            "Oskültasyon Odakları: Aort (Sağ 2. İKA), Pulmoner (Sol 2. İKA), Triküspit (Sol 4-5), Mitral (Apeks 5. İKA).",
            "Sol ventrikül duvarı sağ ventrikülden ~3 kat kalındır (yüksek sistemik basınç: 120 vs 25 mmHg).",
            "Sağ kalp üfürümleri inspiryumda artar (Carvallo işareti — venöz dönüş arttığı için)."
        }
    },
    {
        AtlasGroup::Anatomy, "KORONER", "Koroner Arter Anatomisi & Dominans", "Miyokardın kanlanması ve diyastolik dolum",
        AtlasVisual::Ecg12Lead, 35, 5,
        {
            "Sol Ana Koroner (LMCA) -> LAD (Anterior + Septum + Apeks) ve LCx (Lateral + bazen Posteriyor).",
            "Sağ Koroner Arter (RCA) -> Sağ Ventrikül + İnferior duvar (%80 sağ dominant PDA dalı).",
            "İleti Sistemi Kanlanması: SA düğüm %60 RCA / %40 LCx; AV düğüm %90 RCA! (İnf MI'da AV blok sık!).",
            "Sol ventrikül koroner perfüzyonu başlıca DİYASTOLDE gerçekleşir (sistolde damarlar sıkışır).",
            "Taşikardi diyastolü kısalttığı için iskemik kalpte koroner perfüzyonu hızla bozar!"
        }
    },
    {
        AtlasGroup::Anatomy, "STARLİNG", "Frank-Starling, Önyük & Ardyük", "Atım hacmini (SV) belirleyen 3 temel mekanizma",
        AtlasVisual::BpWave, 1, 5,
        {
            "Önyük (Preload): Diyastol sonu duvar gerilimi (EDV). Venöz dönüş artarsa lifler uzar -> SV artar!",
            "Frank-Starling Yasası: Belirli bir sınıra kadar daha fazla dolum = daha güçlü kasılma (akciğer ödemi sınırı!).",
            "Ardyük (Afterload): LV'nin kanı atarken yendiği direnç (SVR / Aort basıncı). Ardyük artarsa SV düşer.",
            "Kontraktilite (İnotropi): Önyükten bağımsız kasılma gücü (Sempatik/Ca++ artırır; iskemi/asidoz azaltır).",
            "Laplace Yasası (Duvar Stresi = P×r / 2h): Kalp büyüdükçe (r↑) O2 ihtiyacı artar; LVH (h↑) telafi eder."
        }
    },
    {
        AtlasGroup::Anatomy, "DEBİ", "Kardiyak Debi (CO), EF & Nabız Basıncı", "Temel hemodinamik denklemler",
        AtlasVisual::BpWave, 1, 5,
        {
            "Kardiyak Debi: CO = HR × SV (Normal: 72 × 70 mL ~ 5.0 L/dk). Kardiyak İndeks = CO / BSA (2.5-4.0).",
            "Atım Hacmi: SV = EDV (~120 mL) - ESV (~50 mL) = ~70 mL.",
            "Ejeksiyon Fraksiyonu: EF = (SV / EDV) × 100 (Normal ≥%55; HFrEF ≤%40).",
            "Nabız Basıncı: PP = SBP - DBP (Normal 30-50 mmHg). Geniş PP = Aort Yetmezliği, sert damar, tirotoksikoz.",
            "Dar PP (<25 mmHg): Hipovolemi, tamponad, ağır aort darlığı veya kardiyojenik şok işaretidir!"
        }
    },
    {
        AtlasGroup::Anatomy, "PERİKARD", "Perikard, Duvar Katmanları & Venöz Dönüş", "Endokard · Miyokard · Epikard · Tamponad",
        AtlasVisual::EcgSingle, 72, 5,
        {
            "İçten dışa: Endokard (subendokard iskemiye en duyarlı!) -> Miyokard -> Epikard -> Perikard.",
            "Subendokardiyal bölge en yüksek duvar basıncına maruz kaldığı için iskemiden ilk etkilenir.",
            "Perikard esnek değildir: Hızlı biriken 150-200 mL sıvı bile kalbin dolumunu bozar -> Tamponad!",
            "Beck Triadı (Tamponad): Hipotansiyon + Boyun ven dolgunluğu (JVD) + Derinden gelen kalp sesleri.",
            "Venöz Dönüş: İskelet kası pompası, solunum negatif göğüs basıncı ve venöz tonusla sağlanır."
        }
    },

    // ==================== C. DOLAŞIM & TANSİYON (6 Modül) ====================
    {
        AtlasGroup::Circulation, "BP=CO×SVR", "Kan Basıncı Fizyolojisi & Poiseuille", "Tansiyonu ve akımı yöneten fizik yasaları",
        AtlasVisual::BpWave, 1, 5,
        {
            "Temel Denklem: MAP = (CO × SVR) + CVP. Organ perfüzyonu için hedef MAP ≥65 mmHg!",
            "Ortalama Arter Basıncı: MAP ~ DBP + 1/3 (SBP - DBP). (120/80 -> MAP ~ 93 mmHg).",
            "Poiseuille Yasası: Damar direnci R ~ (8 × viskozite × L) / (pi × r^4) -> Yarıçapın 4. kuvveti!",
            "Arteriyol yarıçapı %50 daralırsa direnç 16 KAT artar! SVR'nin ana kontrol noktası arteriyollerdir.",
            "Büyük arterler (Aort) elastik 'Windkessel' etkisiyle diyastolde de kesintisiz kan akımı sağlar."
        }
    },
    {
        AtlasGroup::Circulation, "NÖRAL", "Hızlı Düzenleme: Baroreseptör & Otonom", "Saniyeler içinde tansiyonu dengeleyen refleksler",
        AtlasVisual::BpWave, 1, 5,
        {
            "Baroreseptörler (Karotis sinüsü CN IX, Aort arkı CN X): Gerilime duyarlıdır; beyin sapı NTS'ye gider.",
            "Tansiyon düşerse: Baroreseptör ateşi azalır -> Sempatik↑ (HR↑, inotropi↑, SVR↑) + Vagal↓.",
            "Tansiyon çıkarsa: Baroreseptör ateşi artar -> Vagal↑ (HR↓) + Sempatik↓ (vazodilatasyon).",
            "Periferik Kemoreseptörler: PaO2 <60 mmHg, pH↓, PaCO2↑ durumlarında solunum ve sempatiği uyarır.",
            "Cushing Refleksi (KİBAS): Hipertansiyon + Bradikardi + Düzensiz solunum (beyin herniasyon alarmı!)."
        }
    },
    {
        AtlasGroup::Circulation, "HORMON", "Hormonal & Lokal Düzenleme (RAAS / NO)", "Saatler-günler süren volüm ve damar tonusu kontrolü",
        AtlasVisual::BpWave, 1, 6,
        {
            "RAAS: Böbrek perfüzyonu düşerse Renin -> Ang-I -> (ACE) -> Ang-II (güçlü vazokonstriksiyon!).",
            "Ang-II -> Adrenal korteksten Aldosteron -> Toplayıcı kanalda Na+/su tutulumu, K+/H+ atılımı.",
            "ADH (Vazopresin): Yüksek ozmolalite veya ağır hipovolemide V2 (su tutulumu) + V1 (vazokonstriksiyon).",
            "ANP / BNP: Atriyum/ventrikül gerilince salınır -> Natriürez, vazodilatasyon, RAAS inhibisyonu!",
            "Endotel Dengesi: Nitrik Oksit (NO) & Prostasiklin (vazodilatasyon) vs Endotelin-1 (vazokonstriksiyon).",
            "Lokal Otoregülasyon: Beyin/kalp/böbrek metabolitleri (adenozin, CO2, H+, K+) damarları lokal genişletir."
        }
    },
    {
        AtlasGroup::Circulation, "MİKRO", "Starling Kapiller Kuvvetleri & Ödem", "Damar içi ve interstisyel sıvı dengesi",
        AtlasVisual::BpWave, 1, 5,
        {
            "Filtrasyon (Dışa iten): Kapiller hidrostatik basınç (Pc) + İnterstisyel onkotik basınç (pi-i).",
            "Reabsorpsiyon (İçe çeken): Plazma onkotik basıncı (pi-c, başlıca Albümin) + İnterstisyel Pc.",
            "Fazla süzülen sıvıyı lenfatik sistem dolaşıma geri döndürür.",
            "Ödem Nedenleri: 1) Pc↑ (KKY, venöz tıkanıklık), 2) Albümin↓ (nefrotik, siroz), 3) Geçirgenlik↑ (sepsis).",
            "Sol KKY -> Pulmoner kapiller basınç (PCWP) >18-25 mmHg -> Akut Akciğer Ödemi!"
        }
    },
    {
        AtlasGroup::Circulation, "TANSİYON", "Hipertansiyon Evreleri & HT Acilleri", "Sınıflandırma, hedef organ ve acil yönetim",
        AtlasVisual::BpWave, 1, 6,
        {
            "Normal <120/80 · Yüksek 120-129/<80 · Evre 1: 130-139/80-89 · Evre 2: ≥140/90 mmHg.",
            "Hipertansif Acil (Emergency): ≥180/120 + Akut Hedef Organ Hasarı (İnme, ACS, Akciğer ödemi, Diseksiyon).",
            "Hipertansif İvedi (Urgency): ≥180/120 ama organ hasarı YOK -> Oral tedaviyle 24-48 saatte yavaş düşür.",
            "Acilde Hedef: İlk 1 saatte MAP'i en fazla %20-25 düşür (ani düşüş beyin/böbrek iskemisi yapar!).",
            "İstisna — Aort Diseksiyonu: İlk 20 dk'da HR <60 ve SBP <120 mmHg hedefle (Önce IV Beta-Bloker!).",
            "İlk Basamak Kronik HT: ACEi/ARB, KKB (Amlodipin), Tiyazid diüretik (ek hastalığa göre seç)."
        }
    },
    {
        AtlasGroup::Circulation, "4 ŞOK", "4 Şok Tipi Hemodinamik Karşılaştırma", "CO · SVR · Önyük (CVP/PCWP) ile anında ayrım",
        AtlasVisual::BpWave, 3, 5,
        {
            "1. Hipovolemik Şok (Kanama/dehidratasyon): Önyük↓↓ · CO↓↓ · SVR↑↑ (Soğuk-soluk ekstremite). Tedavi: Sıvı/Kan.",
            "2. Kardiyojenik Şok (Geniş MI/kapak): Önyük↑↑ (Akciğer ödemi!) · CO↓↓ · SVR↑↑. Tedavi: İnotrop + Reperfüzyon.",
            "3. Distribütif Şok (Sepsis/Anafilaksi/Nörojenik): Önyük↓ · CO↑ (erken) · SVR↓↓ (Sıcak!). Tedavi: Sıvı + Noradrenalin.",
            "4. Obstrüktif Şok (Tamponad/Masif PE/Tansiyon Pnömotoraks): Önyük(CVP)↑↑ · CO↓↓ · SVR↑↑. Tedavi: Mekanik çözüm!",
            "Altın Kural: Şok = Doku hipoperfüzyonu (Laktat↑, idrar <0.5 mL/kg/sa, bilinç bulanıklığı) — tansiyon başlangıçta normal olabilir!"
        }
    }
}};

struct DrugCard {
    const char* name;
    const char* cls;
    const char* target;
    const char* ecg_effect;
    const char* hemo_effect;
    const char* warning;
    LabDrug     lab_link;
};

inline constexpr size_t kDrugCount = 16;

inline constexpr std::array<DrugCard, kDrugCount> kDrugCards = {{
    {
        "Beta-Bloker (Metoprolol / Esmolol)", "Sınıf II · Beta-1 Blokeri",
        "SA & AV düğümde Beta-1 reseptör blokajı -> cAMP ve Ca++ girişi azalır.",
        "Hız↓, PR uzar; SVT/AF'de ventrikül hızını kontrol eder.",
        "Kontraktilite↓, CO↓, Renin↓ -> Kan basıncı ve miyokard O2 tüketimi düşer.",
        "Dekompanse KKY, kardiyojenik şok, 2./3. derece AV blok ve ağır astımda kaçın!",
        LabDrug::BetaBlocker
    },
    {
        "Verapamil / Diltiazem", "Sınıf IV · Non-DHP KKB",
        "AV/SA düğümde L-tipi Ca++ kanallarını bloke eder.",
        "PR belirgin uzar, AV iletim yavaşlar; AF/Flatter hız kontrolü ve SVT.",
        "Hafif arteriyoler vazodilatasyon (SVR↓) + negatif inotropi (BP düşer).",
        "HFrEF (düşük EF), AV blok ve AF+WPW'de KONTRENDİKE (VF tetikler)!",
        LabDrug::Verapamil
    },
    {
        "Adenozin (IV Hızlı Bolus)", "Endojen Pürin Nükleozid",
        "A1 reseptörü -> IK-ACh (K+ çıkışı) açılır + cAMP↓ -> AV düğüm hiperpolarize.",
        "6-10 sn geçici tam AV blok -> AVNRT/AVRT'yi kırar, Flatterde F dalgasını açar.",
        "Kısa süreli vazodilatasyon, kızarma, göğüs sıkışması (yarı ömür <10 sn).",
        "Ağır astım/bronkospazm ve düzensiz geniş QRS'te (AF+WPW) VERME!",
        LabDrug::Adenosine
    },
    {
        "Amiodaron", "Sınıf III (Çok Kanallı)",
        "Başlıca IKr K+ kanal blokajı (+ hafif Na+, Beta ve Ca++ blokajı).",
        "Faz 3 uzar -> QTc belirgin uzar, hız↓, PR↑ (düşük TdP oranı ama takip et!).",
        "IV yüklemede vazodilatasyon/hipotansiyon yapabilir; EF'si düşük hastada güvenlidir.",
        "Uzun vadede tiroid, akciğer fibrozisi, KCFT ve kornea toksisitesi izle.",
        LabDrug::Amiodarone
    },
    {
        "Lidokain", "Sınıf Ib · Na+ Kanal Blokeri",
        "İskemik/depolarize ventrikül miyositinde hızlı Na+ kanallarını bloke eder.",
        "QRS'i neredeyse değiştirmez, AP süresini (QT) hafif kısaltır; VT/VF'de 2. seçenek.",
        "Minimal hemodinamik etki (kan basıncını ve kontraktiliteyi belirgin düşürmez).",
        "Yüksek dozda SSS toksisitesi (ağız çevresi uyuşma, kulak çınlaması, nöbet).",
        LabDrug::None
    },
    {
        "Flekainid / Propafenon", "Sınıf Ic · Güçlü Na+ Blokeri",
        "Açık hızlı Na+ kanallarına güçlü bağlanır -> Faz 0 hızı belirgin düşer.",
        "QRS belirgin genişler! Yapısal normal kalpte paroksismal AF ('pill-in-the-pocket').",
        "Hafif negatif inotropi.",
        "KAH / geçirilmiş MI / yapısal kalp hastalığında KONTRENDİKE (CAST mortalitesi)!",
        LabDrug::Flecainide
    },
    {
        "Digoksin", "Kardiyak Glikozid",
        "Na+/K+-ATPaz inhibisyonu (inotrofik) + santral vagal tonus artışı.",
        "Hız↓, PR↑, kepçe (Dali) ST çökmesi, kısa QT. Toksisitede: VES/Bigemine/Bloklu AT.",
        "Hafif pozitif inotropi (SV↑); tansiyonu düşürmeden AF hızını kontrol eder.",
        "Hipokalemi, hipomagnezemi ve böbrek yetmezliğinde hızla toksik olur! WPW'de YASAK.",
        LabDrug::Digoxin
    },
    {
        "Atropin", "Antimuskarinik (M2 Blokeri)",
        "SA ve AV düğüm üzerindeki parasempatik (vagal) freni kaldırır.",
        "Sinüs hızı artar, PR kısalır; semptomatik sinüs bradikardisi ve Mobitz I'de ilk ilaç.",
        "Kalp hızı artışı üzerinden CO ve kan basıncını yükseltir.",
        "İnfranodal blokta (Mobitz II / geniş QRS Tam Blok) ETKİSİZDİR -> Pacing geciktirme!",
        LabDrug::Atropine
    },
    {
        "Adrenalin (Epinefrin)", "Alfa + Beta-1/2 Agonist",
        "Düşük dozda Beta-1/2 (hız/inotropi); yüksek dozda Alfa-1 (vazokonstriksiyon).",
        "Sinüs hızı↑, ektopi/VES ve miyokard O2 tüketimi artar; kardiyak arrest temel ilacı.",
        "CO↑, SVR↑ -> Anafilaksi ve kardiyak arrestte yaşam kurtarıcı MAP artışı.",
        "Taşiaritmi, miyokard iskemisi ve ağır hipertansiyon riski.",
        LabDrug::Epinephrine
    },
    {
        "Noradrenalin (Norepinefrin)", "Güçlü Alfa-1 > Beta-1",
        "Periferik arteriyollerde güçlü Alfa-1 vazokonstriksiyon + hafif Beta-1 destek.",
        "Refleks baroreseptör nedeniyle kalp hızını fazla artırmaz (adrenalinden az aritmojenik).",
        "SVR↑↑ ve MAP↑↑ — Septik ve vazoplejik şokta İLK SEÇENEK vazopressör!",
        "Önce hipovolemiyi sıvıyla düzelt; ekstravazasyonda doku nekrozu riski (santral yol).",
        LabDrug::None
    },
    {
        "Nitrogliserin (Nitrat)", "Nitrik Oksit (NO) Donörü",
        "Damar düz kasında cGMP artışı -> Başlıca venodilatasyon + koroner dilatasyon.",
        "İskemik ST değişikliklerini geriletebilir; refleks sinüs taşikardisi yapabilir.",
        "Önyük (Preload)↓↓ -> LV duvar gerilimi, O2 ihtiyacı ve akciğer ödemi hızla azalır.",
        "Sağ Ventrikül MI, hipotansiyon (<90) ve son 24-48 saatte PDE-5 (sildenafil) alımında YASAK!",
        LabDrug::None
    },
    {
        "ACEi / ARB (Ramipril / Valsartan)", "RAAS İnhibitörü",
        "Ang-II oluşumunu (ACEi) veya AT1 reseptörünü (ARB) bloke eder.",
        "Doğrudan EKG dalgasını değiştirmez; ancak K+ yükseltebilir (hiperkalemiye dikkat!).",
        "Ardyük (SVR)↓ + Aldosteron↓ -> Tansiyon düşer, KKY ve post-MI remodeling'i önler.",
        "Gebelik, bilateral renal arter stenozu, anjiyoödem (ACEi) ve K+ >5.5'te KONTRENDİKE!",
        LabDrug::None
    },
    {
        "Furosemid / Tiyazid Diüretik", "Loop / Distal Tübül",
        "Na-K-2Cl (Loop) veya Na-Cl (Tiyazid) kotransporter blokajı -> Natriürez.",
        "K+ ve Mg++ kaybına yol açar -> Hipokalemi (düz T + U dalgası) ve QT uzaması!",
        "Plazma hacmi ve önyük (Preload)↓ -> Akut akciğer ödemi ve HT tedavisi.",
        "Elektrolitleri (K+/Mg++) sık kontrol et; hipovolemi ve böbrek fonksiyonunu izle.",
        LabDrug::None
    },
    {
        "IV Magnezyum Sülfat", "Membran Stabilizatörü",
        "L-tipi Ca++ kanallarını ve Faz 2-3 erken ard-depolarizasyonları (EAD) baskılar.",
        "QT süresini kısaltmasa bile Torsades de Pointes'i durduran BİRİNCİL ilaçtır (2g IV)!",
        "Yüksek dozda hafif vazodilatasyon ve derin tendon refleks kaybı.",
        "Ağır böbrek yetmezliğinde birikebilir; DTR ve solunum depresyonunu izle.",
        LabDrug::MgSO4
    },
    {
        "IV Kalsiyum Glukonat %10", "Kardiyak Membran Koruyucu",
        "Miyosit eşik potansiyelini yukarı çekerek hiperkalemide uyarılabilirliği normalleştirir.",
        "Hiperkalemide geniş QRS ve Sine-Wave'i 1-3 dakikada daraltır (K+ düzeyini DÜŞÜRMEZ!).",
        "Hafif pozitif inotropi; hipokalsemik hipotansiyonda basınç toparlar.",
        "Etki süresi 30-60 dk'dır — mutlaka insülin+dekstroz / diyaliz ile K+'yı düşür!",
        LabDrug::CaGluconate
    },
    {
        "TCA Dozaşımı -> IV NaHCO3", "Toksikoloji · Na+ Blokeri",
        "TCA hızlı Na+ kanallarını bloke eder; IV NaHCO3 pH'ı artırıp Na+ yükleyerek bunu çözer.",
        "Sinüs taş. + QRS >100 ms + aVR R >3 mm -> NaHCO3 ile QRS hızla daralır!",
        "Alfa-1 blokajı nedeniyle ağır vazodilatasyon ve dirençli hipotansiyon gelişir.",
        "Sınıf Ia/Ic antiaritmikler (prokainamid vb.) KESİNLİKLE VERİLMEZ!",
        LabDrug::TcaTox
    }
}};

struct LeadWallInfo {
    LeadId      lead;
    const char* wall_tr;
    const char* artery_tr;
    const char* reciprocal_tr;
    uint16_t    sample_mi_id;
};

inline constexpr std::array<LeadWallInfo, 12> kLeadWallMap = {{
    { LeadId::I,   "Yüksek Lateral",     "LCx / LAD Diagonal",  "DIII, aVF",       60 },
    { LeadId::II,  "İnferior Duvar",     "RCA (%80) / LCx",     "DI, aVL",         35 },
    { LeadId::III, "İnferior (Sağ)",     "RCA (DIII > DII!)",   "DI, aVL",         35 },
    { LeadId::aVR, "Bazal Septum / LMCA","Sol Ana (LMCA)",      "Yaygın ST↓",      38 },
    { LeadId::aVL, "Yüksek Lateral",     "LAD D1 / LCx OM1",    "DIII, aVF",       60 },
    { LeadId::aVF, "İnferior Duvar",     "RCA (%80) / LCx",     "DI, aVL",         35 },
    { LeadId::V1,  "Septal / Sağ Vent.", "LAD Septal / RCA",    "Posteriyor ST↓",  61 },
    { LeadId::V2,  "Anteroseptal",       "Proksimal LAD",       "Posteriyor (V7-9)",34 },
    { LeadId::V3,  "Anterior Duvar",     "LAD",                 "DII, DIII, aVF",  34 },
    { LeadId::V4,  "Anterior / Apeks",   "LAD",                 "DII, DIII, aVF",  34 },
    { LeadId::V5,  "Apikolateral",       "LCx / Distal LAD",    "DIII, aVF",       36 },
    { LeadId::V6,  "Lateral Duvar",      "LCx",                 "DIII, aVF",       36 }
}};

struct DecisionNode {
    const char* question;
    int         yes_next;
    int         no_next;
};

struct DecisionResult {
    const char* title;
    const char* summary;
    uint16_t    pattern_id;
};

struct DecisionTree {
    const char*    name;
    int            node_count;
    DecisionNode   nodes[4];
    DecisionResult results[5];
};

inline constexpr size_t kDecisionTreeCount = 4;

inline constexpr std::array<DecisionTree, kDecisionTreeCount> kDecisionTrees = {{
    {
        "Taşikardi (>100/dk)", 4,
        {
            {"QRS Geniş mi (≥120 ms / ≥3 küçük kare)?", 1, 2},
            {"Ritim düzenli mi?", -1, -2},
            {"Ritim düzenli mi?", 3, -3},
            {"Her QRS öncesi net sinüs P var mı?", -4, -5}
        },
        {
            {"Monomorfik VT (Aksi kanıtlanana kadar!)", "Anstabil -> Şok; Stabil -> Amiodaron/Kardiyoversiyon.", 18},
            {"AF + WPW veya Polimorfik VT / Torsades!", "Düzensiz geniş QRS: AV bloker YASAK! MgSO4 / Şok.", 56},
            {"Atriyal Fibrilasyon (RVR) veya MAT", "P yok -> AF; ≥3 farklı P -> MAT (KOAH!).", 7},
            {"Sinüs Taşikardisi (Altta yatan neden ara)", "Ateş, hipovolemi, ağrı, anemi, PE veya sepsis araştır.", 3},
            {"AVNRT / SVT veya 2:1 Atriyal Flatter (~150)", "Valsalva -> IV Adenozin 6 mg (F dalgasını açar!).", 13}
        }
    },
    {
        "Bradikardi (<60/dk)", 4,
        {
            {"Her P dalgası QRS'e iletiliyor mu (1:1)?", 1, 2},
            {"Sinüs P dalgası (DII pozitif) var mı?", -1, -2},
            {"P ve QRS tamamen bağımsız (disosiye) mi?", -3, 3},
            {"İletilen vurularda PR aralığı giderek uzuyor mu?", -4, -5}
        },
        {
            {"Sinüs Bradikardisi", "Sporcuda normal; semptomatikse Atropin / ilaç kes.", 2},
            {"Kavşak Kaçış Ritmi (40-60/dk)", "SA düğüm baskılanmış -> ilaç, hiperkalemi, iskemi ara.", 11},
            {"3. Derece (Tam) AV Blok — ACİL!", "Transkutanöz pacing -> Kalıcı pacemaker hazırlığı!", 28},
            {"2. Derece Mobitz I (Wenckebach)", "AV düğüm bloğu; genelde benign/geçici, semptomatikte Atropin.", 25},
            {"2. Derece Mobitz II veya 2:1 Blok — ACİL!", "İnfranodal blok -> Atropin etkisiz, pacemaker hazırla!", 26}
        }
    },
    {
        "ST Elevasyonu", 4,
        {
            {"ST↑ belirli bir koroner bölgeye mi uyuyor?", 1, 2},
            {"Resiprokal ST↓ veya konveks şekil var mı?", -1, -2},
            {"Yaygın konkav ST↑ + PR depresyonu var mı?", -3, 3},
            {"V1-V2'de kubbeli ST↑ + negatif T var mı?", -4, -5}
        },
        {
            {"Akut STEMI (Ant / İnf / Lat) — ACİL!", "Derhal Primer PKG aktivasyonu! İnf'de V4R kontrol et.", 34},
            {"LBBB/LVH veya Anevrizma (Sgarbossa bak!)", "Eski EKG ile kıyasla; konkordan ST↑ = Sgarbossa MI!", 62},
            {"Akut Perikardit", "aVR'de PR↑ ve ST↓ tipik; NSAİİ + Kolşisin (antikoagülan yok).", 41},
            {"Brugada Sendromu Tip 1 — KRİTİK!", "Ani ölüm (VF) riski -> Ateşi düşür, kardiyoloji/ICD.", 46},
            {"Benign Erken Repolarizasyon", "J noktası çentikli, PR↓ yok, seri EKG'de stabil.", 64}
        }
    },
    {
        "Geniş QRS (≥120 ms)", 4,
        {
            {"Kalp hızı >100/dk (Taşikardi) mi?", -1, 1},
            {"QRS önünde dikey pacemaker spike var mı?", -2, 2},
            {"Kısa PR (<120 ms) + Delta dalgası var mı?", -3, 3},
            {"V1'de rSR' (M şekli / tavşan kulağı) var mı?", -4, -5}
        },
        {
            {"VT (veya TCA / Hiperkalemi / AF+WPW)", "Sivri T -> Ca Glukonat; aVR R>3mm -> NaHCO3; Nabızsız -> Şok!", 18},
            {"Ventriküler / Çift Odacıklı Pacemaker", "Her spike sonrası QRS (Capture) ve Sensing kontrol et.", 47},
            {"WPW Sendromu (Pre-eksitasyon)", "Kent aksesuar yolu; AF gelişirse AV bloker KONTRENDİKE!", 33},
            {"Sağ Dal Bloğu (RBBB)", "DI ve V5-V6'da geniş S; sol aks ekliyse Bifasiküler Blok.", 29},
            {"Sol Dal Bloğu (LBBB) veya Hiperkalemi", "Yeni LBBB + ağrıda Sgarbossa bak; K+ düzeyini dışla!", 30}
        }
    }
}};

} // namespace ekg3ds
