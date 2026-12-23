#pragma once

#include "ecg_models.hpp"

#include <array>
#include <cstddef>
#include <vector>

namespace ekg3ds {

inline constexpr size_t kCatalogSize = 72;

inline constexpr std::array<EcgPattern, kCatalogSize> kEcgCatalog = {{
    // ==================== 1. SİNÜS RİTİMLERİ (IDs 1..6) ====================
    {
        1, "NSR", "Normal Sinüs Ritmi", EcgCategory::Sinus, Urgency::Info, false,
        72, 160, 88, 390, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız 60-100/dk, düzenli, her QRS öncesi pozitif P (DII).",
        "PR 120-200 ms, QRS <120 ms, aVR tamamen negatif.",
        "Normal referans. Her EKG'yi önce kalibrasyonla doğrula.",
        "SA düğümde Faz 4 If (funny) akımı ile düzenli otomatik uyarı.",
        "Fizyolojik normal kalp elektrofizyolojisi.",
        "Sinüs aritmisi, 1. derece AV blok, düşük hızda kavşak ritmi.",
        {2, 4, 24}
    },
    {
        2, "SB", "Sinüs Bradikardisi", EcgCategory::Sinus, Urgency::Caution, false,
        46, 170, 88, 420, 55, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız <60/dk, düzenli sinüs P dalgaları, 1:1 iletim.",
        "R-R aralığı >5 büyük kare; PR ve QRS normal.",
        "Sporcularda normal; semptomatikse Atropin / neden araştır.",
        "Artmış vagal (ACh/IK-ACh) tonus veya SA düğüm Faz 4 eğim azalması.",
        "Sporcu, uyku, beta-bloker, KKB, hipotiroidi, inferior MI, KİBAS.",
        "Kavşak kaçış ritmi, 2:1 AV blok, Tam AV blok.",
        {1, 11, 28}
    },
    {
        3, "ST", "Sinüs Taşikardisi", EcgCategory::Sinus, Urgency::Caution, false,
        132, 140, 84, 330, 65, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız >100/dk, düzenli, her QRS öncesi sinüs P dalgası.",
        "R-R <3 büyük kare; P dalgası T'ye yaklaşır.",
        "Primer aritmi değil: ateş, anemi, ağrı, hipovolemi, PE ara.",
        "Sempatik katekolamin artışı -> SA düğümde Faz 4 depolarizasyon hızlanır.",
        "Ateş, hipovolemi, ağrı, anksiyete, anemi, PE, sepsis, hipertiroidi.",
        "2:1 Atriyal flatter (150/dk!), AVNRT/SVT, Atriyal taşikardi.",
        {13, 8, 1}
    },
    {
        4, "SA", "Sinüs Aritmisi", EcgCategory::Sinus, Urgency::Info, false,
        68, 160, 86, 395, 58, RhythmMode::SinusArrhythmia, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Aynı morfolojide P dalgaları, solunumla değişen R-R.",
        "İnspiryumda hızlanır, ekspiryumda yavaşlar (>120 ms fark).",
        "Gençlerde fizyolojik varyant; tedavi gerektirmez.",
        "Solunuma bağlı vagal tonus dalgalanması (Bainbridge/baroreseptör).",
        "Çocuk ve genç erişkinlerde sağlıklı otonom yanıt.",
        "Atriyal fibrilasyon, MAT, sık AES, SA çıkış bloğu.",
        {1, 6, 10}
    },
    {
        5, "SP", "Sinüs Duraklaması (Arrest)", EcgCategory::Sinus, Urgency::Critical, false,
        62, 160, 88, 400, 60, RhythmMode::SinusPause, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Beklenen P-QRS-T kompleksi düşer, uzun izoelektrik duraklama.",
        "Duraklama normal P-P aralığının tam katı değildir.",
        "Senkop veya >3 sn duraklamada Hasta Sinüs / pil değerlendir.",
        "SA düğümde impuls oluşumunun geçici olarak tamamen durması.",
        "Hasta sinüs sendromu, fibrozis, digoksin/beta-bloker, iskemi.",
        "SA çıkış bloğu (tam katı!), bloke AES, Mobitz II.",
        {53, 26, 2}
    },
    {
        53, "SAB", "SA Çıkış Bloğu (Tip II)", EcgCategory::Sinus, Urgency::Caution, false,
        66, 160, 88, 395, 60, RhythmMode::SaExitBlock, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Tam bir P-QRS-T döngüsü atlar; duraklama tam 2×P-P katıdır!",
        "SA düğüm içten çalışmaya devam eder, ritim fazı kaymaz.",
        "Semptomatikse AV/SA baskılayan ilaçları kes; pil değerlendir.",
        "SA düğümde impuls oluşur ama perinodal dokudan atriyuma iletilemez.",
        "Yaşlanma fibrozisi, yüksek vagal tonus, antiaritmik ilaçlar, MI.",
        "Sinüs arresti (tam katı değil), 2. derece AV blok (P vardır!).",
        {5, 26, 25}
    },

    // ==================== 2. ATRİYAL ARİTMİLER (IDs 6..10, 55..57) ====================
    {
        6, "AF", "Atriyal Fibrilasyon (AF)", EcgCategory::Atrial, Urgency::Caution, false,
        92, 0, 86, 370, 55, RhythmMode::Afib, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::FWave,
        "P dalgası yok, düzensiz f dalgaları, düzensiz R-R.",
        "İzoelektrik hat titreşimli; QRS genellikle dar.",
        "CHA2DS2-VASc ile antikoagülasyon + hız/ritim kontrolü.",
        "Pulmoner ven odakları + atriyumda çoklu kaotik mikro-reentry.",
        "HT, KAH, kapak hastalığı, KKY, hipertiroidi, alkol, uyku apnesi.",
        "MAT (≥3 P var), değişken bloklu Atriyal Flatter, sinüs aritmisi.",
        {8, 9, 4}
    },
    {
        7, "AF-H", "Hızlı Yanıtlı AF (RVR)", EcgCategory::Atrial, Urgency::Critical, false,
        148, 0, 86, 320, 60, RhythmMode::Afib, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::FWave,
        "Hız >110/dk, P yok, tamamen düzensiz dar QRS.",
        "Çok hızlıda düzenli sanılabilir; R-R pergel ile ölç!",
        "Anstabilse senkronize kardiyoversiyon; stabilse hız kontrolü.",
        "Hızlı atriyal uyarıların AV düğümden yüksek oranda ventriküle geçişi.",
        "Sepsis, hipovolemi, tirotoksikoz, akut KKY, ilaç uyumsuzluğu.",
        "AVNRT/SVT (düzenli), 2:1 Flatter (düzenli ~150), MAT.",
        {13, 8, 3}
    },
    {
        8, "AFL", "Atriyal Flatter (4:1 / 2:1)", EcgCategory::Atrial, Urgency::Caution, false,
        75, 0, 86, 380, 60, RhythmMode::Aflutter4to1, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::FWave,
        "Atriyal hız ~300/dk, DII-III-aVF'de testere dişi F dalgaları.",
        "2:1 blokta hız ~150/dk! Vagal manevra F dalgasını açar.",
        "Antikoagülasyon AF gibidir; hız kontrolü veya istmus ablasyonu.",
        "Sağ atriyumda triküspit anülüs-kavotriküspit istmus makro-reentry.",
        "KOAH, kor pulmonale, KAH, kalp cerrahisi sonrası, kapak hastalığı.",
        "Sinüs taşikardisi (150/dk), AVNRT, Atriyal fibrilasyon.",
        {6, 13, 3}
    },
    {
        9, "MAT", "Multifokal Atriyal Taşikardi", EcgCategory::Atrial, Urgency::Caution, false,
        122, 150, 86, 350, 75, RhythmMode::Mat, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Hız >100/dk, aynı derivasyonda ≥3 farklı P morfolojisi.",
        "Değişken PR ve düzensiz R-R; AF ile sık karışır!",
        "KOAH alevlenmesi tipiktir; altta yatan hipoksi/Mg++ düzelt.",
        "Atriyumda birden fazla ektopik odakta artmış otomatiste/DAD.",
        "Ağır KOAH, hipoksi, teofilin toksisitesi, hipomagnezemi, sepsis.",
        "Atriyal fibrilasyon (P yok!), sık polimorfik AES.",
        {6, 7, 10}
    },
    {
        10, "PAC", "Atriyal Erken Vuru (AES)", EcgCategory::Atrial, Urgency::Info, false,
        74, 155, 86, 385, 58, RhythmMode::Pac, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Erken gelen farklı şekilli P' + dar QRS kompleksi.",
        "Tam olmayan (non-kompansatuar) duraklama izlenir.",
        "Kafein, stres, uykusuzlukta sık; genelde benigndir.",
        "SA dışı atriyal ektopik odağın erken ateşlenmesi (SA düğümü resetler).",
        "Kafein, stres, uykusuzluk, elektrolit dengesizliği, atriyal gerilim.",
        "VES (geniş QRS, P yok), sinüs aritmisi, bloke AES.",
        {14, 4, 6}
    },
    {
        55, "ATB", "Bloklu Atriyal Taşikardi", EcgCategory::Atrial, Urgency::Critical, false,
        90, 175, 86, 370, 58, RhythmMode::AtrialTachBlocked, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Atriyal hız 150-240/dk, izoelektrik hatlı P' + 2:1 AV blok.",
        "Flatterden farkı: P' dalgaları arasında düz izoelektrik hat vardır.",
        "KLASİK DİGOKSİN TOKSİSİTESİ bulgusu! İlacı kes, K+ ve Digoksin bak.",
        "Ektopik atriyal odakta DAD/otomatisite artışı + vagal AV düğüm bloğu.",
        "Digoksin toksisitesi (en klasik!), hipokalemi, yapısal kalp hastalığı.",
        "Atriyal flatter (testere dişi, izoelektrik hat yok), 2:1 AV blok.",
        {8, 27, 45}
    },
    {
        56, "AFW", "WPW + Atriyal Fibrilasyon", EcgCategory::Atrial, Urgency::Critical, false,
        185, 0, 150, 300, 30, RhythmMode::AfibWpw, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "ÇOK HIZLI (>180/dk), DÜZENSİZ ve değişken genişlikli QRS!",
        "Geniş ve düzensiz taşikardi = AF + WPW alarmı (VF'ye dönebilir!).",
        "AV BLOKLAYICI (Adenozin/Verapamil/Digoksin) YASAK! Şok veya Prokainamid.",
        "Kaotik AF uyarıları AV'yi pas geçip Kent yolundan doğrudan ventriküle iner.",
        "WPW sendromunda gelişen atriyal fibrilasyon (ani ölüm mekanizması).",
        "Polimorfik VT / Torsades, AF + dal bloğu (sabit genişlikte QRS).",
        {19, 18, 33}
    },
    {
        57, "ASH", "Ashman Fenomeni (AF + Aberan)", EcgCategory::Atrial, Urgency::Info, false,
        96, 0, 88, 370, 58, RhythmMode::Ashman, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::V1, WaveHighlight::QRSComplex,
        "AF içinde uzun R-R sonrası gelen kısa atımda geniş RBBB benzeri QRS.",
        "'Uzun-Kısa' döngü kuralı: duraklama sonrası tek geniş atım VES değildir!",
        "Benign aberan iletimdir; yanlışlıkla VES sanıp antiaritmik verme.",
        "Uzun döngü sağ dalın refrakter süresini uzatır; erken atım sağ dala takılır.",
        "Atriyal fibrilasyon ve ani R-R değişiklikleri.",
        "Ventriküler erken vuru (VES — sabit kupling, kompansatuar duraklama).",
        {14, 6, 29}
    },

    // ==================== 3. KAVŞAK & SVT (IDs 11..13, 54) ====================
    {
        11, "JUNC", "Kavşak Kaçış Ritmi", EcgCategory::Junctional, Urgency::Caution, false,
        48, 0, 88, 410, 60, RhythmMode::JunctionalEscape, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Düzenli 40-60/dk dar QRS; sinüs P dalgası yok/retrograd.",
        "SA düğüm sustuğunda AV kavşak yedek pil olarak devreye girer.",
        "İlaç (beta-bloker/digoksin), iskemi veya hiperkalemi araştır.",
        "SA düğüm baskılanınca AV kavşak (40-60/dk) sekonder pacemaker olur.",
        "Hasta sinüs, beta-bloker/KKB/digoksin, hiperkalemi, inferior MI.",
        "Sinüs bradikardisi (P var), Tam AV blok, İdiyoventriküler ritim.",
        {2, 28, 12}
    },
    {
        12, "AJR", "Hızlanmış Kavşak Ritmi", EcgCategory::Junctional, Urgency::Caution, false,
        78, 110, 88, 380, 60, RhythmMode::JunctionalAccel, mflag(MorphFlag::InvertedP), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Düzenli 60-100/dk dar QRS; DII'de negatif retrograd P.",
        "PR <120 ms veya P dalgası QRS içinde gizli olabilir.",
        "Dijital toksisitesi, inferior MI veya post-op dönemde görülür.",
        "AV kavşakta artmış otomatiste hızı 60-100/dk'ya çıkarır.",
        "Digoksin toksisitesi, inferior MI, kardiyak cerrahi, miyokardit.",
        "Normal sinüs ritmi (pozitif P), düşük atriyal ritim.",
        {11, 1, 13}
    },
    {
        13, "SVT", "AVNRT / Paroksismal SVT", EcgCategory::Junctional, Urgency::Critical, false,
        176, 0, 84, 290, 62, RhythmMode::Avnrt, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Çok düzenli 150-220/dk dar QRS; P dalgası gizli/pseudo-S.",
        "Ani başlar, ani biter; V1'de pseudo-R' ipucu verebilir.",
        "Stabil: Valsalva -> IV Adenozin 6 mg. Anstabil: Kardiyoversiyon.",
        "AV düğüm içinde Hızlı + Yavaş çift yolak arası mikro-reentry.",
        "Çoğu zaman yapısal olarak normal kalp; kafein, stres tetikler.",
        "2:1 Atriyal Flatter (~150/dk), Sinüs taşikardisi, AVRT.",
        {54, 8, 3}
    },
    {
        54, "AVRT", "AVRT (Ortodromik SVT)", EcgCategory::Junctional, Urgency::Critical, false,
        186, 0, 86, 285, 58, RhythmMode::Avrt, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Çok düzenli dar QRS taşikardi; QRS ardında retrograd RP >70 ms.",
        "ST segmentinde küçük ters P' dalgası ve elektrik alternans görülebilir.",
        "Ortodromik dar QRS'te Adenozin etkili; sinüste WPW kontrol et!",
        "AV düğümden aşağı, aksesuar yoldan yukarı dönen makro-reentry halkası.",
        "WPW veya gizli aksesuar yolak (genç erişkinler).",
        "AVNRT (P' gizli, RP <70 ms), Atriyal taşikardi, 2:1 Flatter.",
        {13, 33, 8}
    },

    // ==================== 4. VENTRİKÜLER ARİTMİLER (IDs 14..23, 58) ====================
    {
        14, "PVC", "Ventriküler Erken Vuru (VES)", EcgCategory::Ventricular, Urgency::Caution, false,
        74, 160, 88, 390, 60, RhythmMode::PvcSingle, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Erken gelen P'siz, geniş (>120 ms) ve diskordan T'li QRS.",
        "Genellikle tam kompansatuar duraklama (2×R-R) takip eder.",
        "İzole VES benign olabilir; sık/semptomatikte K+, Mg++, iskemi bak.",
        "Ventriküler miyokardda erken ektopik odak (hücreden hücreye yavaş yayılım).",
        "İskemi, hipokalemi, hipomagnezemi, KKY, katekolaminler, kafein.",
        "Aberan iletimli AES (Ashman — öncesi P' olabilir), interpole VES.",
        {10, 15, 57}
    },
    {
        15, "BIG", "Ventriküler Bigemine", EcgCategory::Ventricular, Urgency::Caution, false,
        72, 160, 88, 390, 60, RhythmMode::PvcBigeminy, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Her normal sinüs atımını bir geniş VES takip eder (1:1).",
        "Nabız defisiti yaratabilir; ekrandaki hız bilek nabzından fazladır.",
        "Elektrolit, iskemi, digoksin toksisitesi ve katekolamin sorgula.",
        "Her sinüs atımının tetiklediği (DAD/reentry) sabit kuplingli VES.",
        "Dijital toksisitesi, akut MI, hipokalemi, yapısal kalp hastalığı.",
        "Ventriküler trigemine, atriyal bigemine + dal bloğu.",
        {16, 14, 17}
    },
    {
        16, "TRI", "Ventriküler Trigemine", EcgCategory::Ventricular, Urgency::Caution, false,
        74, 160, 88, 390, 60, RhythmMode::PvcTrigeminy, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Her iki normal sinüs atımından sonra bir geniş VES (2:1).",
        "Düzenli üçlü gruplar halinde geniş ve dar kompleksler.",
        "Altta yatan yapısal kalp hastalığı ve elektrolitleri değerlendir.",
        "Tekrarlayan ventriküler ektopi (2:1 sinüs-VES oranı).",
        "Elektrolit bozukluğu, miyokard iskemisi, sempatik aktivasyon.",
        "Ventriküler bigemine, multifokal VES.",
        {15, 14, 10}
    },
    {
        17, "CPL", "VES Çiftli (Couplet)", EcgCategory::Ventricular, Urgency::Critical, false,
        76, 160, 88, 390, 60, RhythmMode::PvcCouplet, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Ardışık 2 geniş ventriküler erken vuru (≥3 ise NSVT!).",
        "Ventriküler iritabilite göstergesi; R-on-T açısından riskli.",
        "Yakın monitörizasyon, K+ >4.0 ve Mg++ >2.0 hedefle, iskemi ara.",
        "Ventriküler miyokardda ardışık iki reentry/tetiklenmiş ateşleme.",
        "Akut koroner sendrom, ağır KKY, hipokalemi/hipomagnezemi.",
        "Non-sustained VT (≥3 ardışık VES), izole VES.",
        {14, 18, 58}
    },
    {
        58, "RONT", "R-on-T Fenomeni (Malign VES)", EcgCategory::Ventricular, Urgency::Critical, false,
        76, 160, 88, 440, 60, RhythmMode::RonT, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::TWave,
        "Erken gelen VES, önceki atımın T dalgası tepesine düşer!",
        "T dalgasının inen kolu ventrikülün en kırılgan (vulnerable) dönemidir.",
        "ACİL: Polimorfik VT / VF tetikleyicisi! Defibrilatörü hazır tut, K+/Mg++ ver.",
        "Rölatif refrakter dönemde gelen uyarı heterojen repolarizasyonla VF başlatır.",
        "Akut MI, uzun QT sendromu, ağır hipokalemi, asenkron pacing.",
        "Sıradan geç VES, Torsades de Pointes başlangıcı.",
        {19, 17, 14}
    },
    {
        18, "VT", "Monomorfik Ventriküler Taşikardi", EcgCategory::Ventricular, Urgency::Critical, false,
        174, 0, 156, 300, -70, RhythmMode::VtMono, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Hız >100/dk, düzenli, tek tip geniş QRS (>140 ms).",
        "AV disosiyasyon, yakalama/füzyon vurusu ve konkordans VT lehine.",
        "Nabızsız -> Defibrilasyon! Nabızlı anstabil -> Kardiyoversiyon.",
        "Eski MI skarı çevresinde yavaş iletimli makro-reentry halkası.",
        "Geçirilmiş MI skarı (en sık), KMP, kanalopatiler, elektrolitler.",
        "SVT + Aberan iletim (Brugada 4 adım!), hiperkalemi, AF+WPW.",
        {19, 13, 30}
    },
    {
        19, "TdP", "Torsades de Pointes", EcgCategory::Ventricular, Urgency::Critical, false,
        205, 0, 148, 520, 0, RhythmMode::Torsades, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "İzoelektrik eksen etrafında dönen polimorfik VT (uzun QT).",
        "QRS genlikleri sinüzoidal şekilde büyüyüp küçülür (burgu).",
        "ACİL: IV Magnezyum Sülfat 2 g! Anstabilse defibrilasyon.",
        "Uzamış repolarizasyonda (IKr blokajı) Faz 2/3 EAD tetiklenmiş aktivite.",
        "QT uzatan ilaçlar (Sınıf Ia/III, makrolid, haloperidol), düşük K+/Mg++.",
        "Monomorfik VT, kaba VF, AF+WPW.",
        {18, 20, 52}
    },
    {
        20, "VF-C", "Ventriküler Fibrilasyon (Kaba)", EcgCategory::Ventricular, Urgency::Critical, false,
        0, 0, 0, 0, 0, RhythmMode::VfibCoarse, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "P, QRS veya T yok; tamamen kaotik, yüksek genlikli salınım.",
        "Efektif kardiyak debi SIFIR! Önce hastayı/nabzı doğrula.",
        "ACİL: Derhal KPR + Defibrilasyon (Bifazik 200 J)!",
        "Ventrikülde çoklu kaotik spiral dalgalar; mekanik kasılma tamamen durur.",
        "Akut MI (en sık), ağır elektrolit bozukluğu, Brugada/LQTS, elektrik çarpması.",
        "Gevşek kablo artefaktı (hasta konuşur!), Torsades, ince VF.",
        {21, 19, 48}
    },
    {
        21, "VF-F", "Ventriküler Fibrilasyon (İnce)", EcgCategory::Ventricular, Urgency::Critical, false,
        0, 0, 0, 0, 0, RhythmMode::VfibFine, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Düşük amplitüdlü (<2 mm) kaotik ventriküler dalgalanma.",
        "Asistoli ile karışabilir — genliği artırıp başka derivasyona bak!",
        "ACİL: Şoklanabilir ritim — KPR + Defibrilasyon!",
        "Uzamış VF'de ATP tükenmesiyle elektriksel genliğin giderek küçülmesi.",
        "Gecikmiş kardiyak arrest, derin hipoksi ve asidoz.",
        "Asistoli (şoklanmaz!), gevşek kablo artefaktı.",
        {23, 20, 48}
    },
    {
        22, "AIVR", "İdiyoventriküler Ritim (AIVR)", EcgCategory::Ventricular, Urgency::Caution, false,
        74, 0, 148, 390, -50, RhythmMode::Aivr, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Düzenli 50-110/dk, P'siz geniş QRS (yavaş VT görünümü).",
        "STEMI sonrası başarılı reperfüzyonun klasik işaretidir.",
        "Genelde benign ve kendini sınırlar; antiaritmik VERME!",
        "Purkinje liflerinde artmış otomatiste hızı sinüsü geçer (50-110/dk).",
        "STEMI sonrası reperfüzyon (PKG/trombolitik), digoksin, kokain.",
        "Monomorfik VT (>110/dk), Tam AV blok kaçış ritmi (<45/dk).",
        {18, 11, 28}
    },
    {
        23, "ASY", "Asistoli (Düz Çizgi)", EcgCategory::Ventricular, Urgency::Critical, false,
        0, 0, 0, 0, 0, RhythmMode::Asystole, mflag(MorphFlag::AbsentP), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Hiçbir elektriksel aktivite yok (düz/hafif dalgalı çizgi).",
        "Kablo kopması, düşük kazanç ve ince VF'yi mutlaka dışla!",
        "ŞOKLANMAZ! Yüksek kalite KPR + IV Adrenalin + 5H/5T.",
        "Tüm kalp pacemaker odaklarının elektriksel aktivitesinin durması.",
        "5H (Hipoksi, Hipovolemi, H+, Hipo/Hiper-K, Hipotermi) & 5T (PE, Tamponad...).",
        "İnce VF, elektrot çıkması, P-dalgası asistolisi.",
        {21, 5, 28}
    },

    // ==================== 5. AV İLETİ BLOKLARI (IDs 24..28) ====================
    {
        24, "AV1", "1. Derece AV Blok", EcgCategory::AvBlocks, Urgency::Info, false,
        68, 260, 88, 395, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "Sabit ama uzamış PR aralığı (>200 ms / >1 büyük kare).",
        "Her P dalgasını bir QRS takip eder; atım düşmesi yoktur.",
        "Çoğu zaman benign; AV yavaşlatıcı ilaçları gözden geçir.",
        "AV düğümde Ca++ bağımlı iletim hızının yavaşlaması (iletim kesilmez).",
        "Yüksek vagal tonus, beta-bloker, Verapamil, digoksin, inferior MI, Lyme.",
        "Normal sinüs ritmi, Mobitz I (PR sabit değil!).",
        {25, 1, 26}
    },
    {
        25, "MOB1", "2. Derece Mobitz I (Wenckebach)", EcgCategory::AvBlocks, Urgency::Caution, false,
        64, 210, 88, 395, 60, RhythmMode::Mobitz1, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "PR giderek uzar, ardından tek bir P iletilmez (QRS düşer).",
        "Grup vuru paterni; blok genelde AV düğüm düzeyindedir.",
        "İnferior MI'da sık ve genelde geçici; semptomatikse Atropin.",
        "AV düğümün dekremental (yorgunluk gösteren) iletim özelliği.",
        "İnferior MI, digoksin/beta-bloker/KKB, sporcular, miyokardit.",
        "Mobitz II (PR tamamen sabit!), bloke AES, sinüs duraklaması.",
        {26, 24, 27}
    },
    {
        26, "MOB2", "2. Derece Mobitz II AV Blok", EcgCategory::AvBlocks, Urgency::Critical, false,
        52, 165, 118, 405, 45, RhythmMode::Mobitz2, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "İletilen vurularda PR tamamen SABİT; aniden QRS düşer.",
        "İnfranodal (His-Purkinje) blok; tam bloğa ilerleme riski yüksek!",
        "ACİL: Transkutanöz/kalıcı pacemaker hazırlığı yap (Atropin etkisiz).",
        "His-Purkinje sisteminde 'ya hep ya hiç' tipinde yapısal iletim kesilmesi.",
        "Anterior MI (septal nekroz), Lenegre-Lev fibrozisi, aort kapak cerrahisi.",
        "Mobitz I (PR uzar), 2:1 AV blok, Tam AV blok.",
        {25, 27, 28}
    },
    {
        27, "AV21", "2:1 AV Blok", EcgCategory::AvBlocks, Urgency::Critical, false,
        42, 175, 102, 415, 55, RhythmMode::AvBlock2to1, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PRInterval,
        "Her 2 P dalgasına karşılık yalnızca 1 QRS iletilir.",
        "Tek şeritte Mobitz I/II ayrılmaz; geniş QRS infranodal lehine.",
        "Hız çok düşükse geçici pacing ve yakın takip gerekir.",
        "Her ikinci atriyal uyarının AV düğüm veya His demetinde bloke olması.",
        "İskemi, iletim sistemi fibrozisi, AV bloklayıcı ilaç toksisitesi.",
        "Sinüs bradikardisi (gizli P'yi T içinde ara!), Tam AV blok, bloklu AT.",
        {28, 26, 2}
    },
    {
        28, "AV3", "3. Derece (Tam) AV Blok", EcgCategory::AvBlocks, Urgency::Critical, false,
        36, 0, 134, 430, 35, RhythmMode::CompleteBlock, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "Tam AV disosiyasyon: P-P düzenli, R-R düzenli ama bağımsız!",
        "Atriyal hız (~75/dk) ventriküler kaçış hızından (~36/dk) yüksektir.",
        "ACİL: Transkutanöz pacing -> Kalıcı pacemaker (İnferior MI/Lyme ara).",
        "Atriyumdan ventriküle iletim sıfır; alt kaçış odağı ventrikülü sürer.",
        "Akut MI, dejeneratif fibrozis, hiperkalemi, Lyme, digoksin/beta-bloker.",
        "2:1 AV blok, Mobitz II, izoritmik AV disosiyasyon, kavşak ritmi.",
        {27, 26, 11}
    },

    // ==================== 6. DAL BLOKLARI & WPW (IDs 29..33, 59) ====================
    {
        29, "RBBB", "Sağ Dal Bloğu (RBBB)", EcgCategory::BundleBlocks, Urgency::Caution, true,
        74, 160, 136, 400, 65, RhythmMode::Regular, mflag(MorphFlag::Rbbb), StProfile::None,
        LeadId::V1, WaveHighlight::QRSComplex,
        "QRS ≥120 ms, V1'de rSR' (M şekli / tavşan kulağı).",
        "DI ve V5-V6'da geniş, yayvan S dalgası; V1-V3'te T negatif.",
        "Yeni RBBB + göğüs ağrısı veya dispnede proksimal LAD / PE düşün.",
        "Sol ventrikül normal uyarılır, sağ ventrikül geç miyosit yayılımıyla uyarılır.",
        "KAH, PE, kor pulmonale, ASD, fibrozis (izole olarak normalde de görülebilir).",
        "Brugada Tip 1 (kubbeli ST↑), RVH, posteriyor MI, WPW.",
        {30, 59, 46}
    },
    {
        30, "LBBB", "Sol Dal Bloğu (LBBB)", EcgCategory::BundleBlocks, Urgency::Critical, true,
        74, 165, 146, 415, -20, RhythmMode::Regular, mflag(MorphFlag::Lbbb), StProfile::None,
        LeadId::V6, WaveHighlight::QRSComplex,
        "QRS ≥120 ms, DI-aVL-V5-V6'da geniş çentikli R, Q yok.",
        "V1'de derin geniş QS/rS; ST-T her zaman QRS'e zıt (diskordan).",
        "Göğüs ağrısında Sgarbossa kriterlerine bak (konkordan ST↑!).",
        "Septum sağdan sola geç uyarılır -> sol ventrikül gecikmeli depolarize olur.",
        "KAH, HT, aort darlığı, dilate KMP (her zaman yapısal hastalık araştır!).",
        "Ventriküler pacemaker (spike var!), LVH, WPW, Sgarbossa pozitif MI.",
        {29, 62, 47}
    },
    {
        31, "LAFB", "Sol Anterior Hemiblok (LAFB)", EcgCategory::BundleBlocks, Urgency::Info, true,
        72, 160, 102, 390, -55, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::aVF, WaveHighlight::QRSComplex,
        "Belirgin sol aks (-45° ile -90°), QRS <120 ms.",
        "DI-aVL'de qR, DII-DIII-aVF'de derin S'li rS paterni.",
        "RBBB ile birleşirse Bifasiküler Blok olur; senkopta dikkat.",
        "Sol anterior fasikül tıkanınca uyarı posteriordan gelip yukarı-sola döner.",
        "Hipertansiyon, KAH, yaşlanma fibrozisi, aort kapak hastalığı.",
        "Eski inferior MI (DII-III-aVF'de Q var), LBBB, LVH.",
        {32, 59, 42}
    },
    {
        32, "LPFB", "Sol Posterior Hemiblok (LPFB)", EcgCategory::BundleBlocks, Urgency::Caution, true,
        74, 160, 104, 390, 118, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::I, WaveHighlight::QRSComplex,
        "Sağ aks sapması (>+90°), DI-aVL'de rS, DII-III-aVF'de qR.",
        "Nadir; tanı için RVH ve lateral MI mutlaka dışlanmalıdır.",
        "RBBB ile birlikteyse trifasiküler blok riski çok yüksektir.",
        "Çift kanlanan kalın posterior fasikülde blok -> uyarı aşağı-sağa yönelir.",
        "Yaygın KAH, ağır iletim sistemi hastalığı (nadiren izoledir).",
        "RVH, Pulmoner emboli, lateral MI, kol kablosu ters bağlama.",
        {31, 70, 50}
    },
    {
        59, "BIF", "Bifasiküler Blok (RBBB + LAFB)", EcgCategory::BundleBlocks, Urgency::Caution, true,
        70, 175, 138, 405, -60, RhythmMode::Regular, mflag(MorphFlag::Rbbb), StProfile::None,
        LeadId::V1, WaveHighlight::QRSComplex,
        "RBBB (V1 rSR', QRS ≥120 ms) + Sol Aks Sapması (LAFB: <-45°).",
        "3 ana fasikülden 2'si bloke; tüm yük tek posterior fasikülde!",
        "PR >200 ms eklenirse trifasiküler risk -> senkopta kalıcı pil düşün.",
        "Sağ dal + sol anterior fasikülün aynı anda iletim bloğu.",
        "KAH (proksimal LAD), dejeneratif fibrozis, aort darlığı.",
        "İzole RBBB (normal aks), LBBB, Tam AV blok.",
        {29, 31, 30}
    },
    {
        33, "WPW", "WPW Sendromu (Pre-eksitasyon)", EcgCategory::BundleBlocks, Urgency::Critical, true,
        76, 102, 130, 395, 45, RhythmMode::Regular, mflag(MorphFlag::WpwDelta), StProfile::None,
        LeadId::V4, WaveHighlight::DeltaWave,
        "Kısa PR (<120 ms) + QRS başlangıcında eğimli Delta dalgası.",
        "Geniş QRS (>110 ms); inferiorda psödo-Q dalgası ile MI'ı taklit eder!",
        "AF + WPW'de AV bloklayıcı (Adenozin/Verapamil/Digoksin) KONTRENDİKE!",
        "Kent aksesuar demeti AV düğümü pas geçerek ventrikülü erken uyarır.",
        "Konjenital aksesuar yolak, Ebstein anomalisi, HKMP.",
        "LBBB, eski inferior MI (psödo-Q), LVH, AF+WPW.",
        {56, 30, 54}
    },

    // ==================== 7. İSKEMİ & İNFARKTÜS (IDs 34..42, 60..64) ====================
    {
        34, "ANT", "Anterior STEMI (LAD)", EcgCategory::Ischemia, Urgency::Critical, true,
        88, 160, 94, 390, 50, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Anterior,
        LeadId::V3, WaveHighlight::STSegment,
        "V1-V4'te konveks ST elevasyonu (≥2 mm erkek, ≥1.5 mm kadın).",
        "Geniş anterior tutulumda DI-aVL yükselir, DII-III-aVF çöker.",
        "ACİL: Derhal primer PKG (kateter lab) aktivasyonu!",
        "Transmural iskemide K-ATP açılır; diyastolik/sistolik yaralanma akımı ST↑ yapar.",
        "Sol ön inen koroner arter (LAD) akut trombotik tıkanması.",
        "Akut perikardit, Brugada, erken repolarizasyon, LV anevrizması, Takotsubo.",
        {35, 63, 41}
    },
    {
        35, "INF", "İnferior STEMI (RCA)", EcgCategory::Ischemia, Urgency::Critical, true,
        62, 175, 92, 400, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Inferior,
        LeadId::II, WaveHighlight::STSegment,
        "DII, DIII, aVF'de ST elevasyonu + DI ve aVL'de resiprokal ST↓.",
        "DIII > DII elevasyonu RCA'yı düşündürür; Sağ EKG (V4R) çek!",
        "ACİL: Reperfüzyon! Sağ ventrikül MI'da nitrat verme, sıvı ver.",
        "İnferior duvarda transmural yaralanma akımı aşağı (+90/+120°) yönelir.",
        "Sağ koroner arter (%80 RCA) veya dominant LCx tıkanması.",
        "Akut perikardit (aVL çökmez!), sağ ventrikül MI, eski inferior MI.",
        {61, 34, 41}
    },
    {
        36, "LAT", "Lateral STEMI (LCx)", EcgCategory::Ischemia, Urgency::Critical, true,
        84, 160, 92, 390, 35, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Lateral,
        LeadId::V5, WaveHighlight::STSegment,
        "DI, aVL, V5, V6'da ST elevasyonu; DIII-aVF'de resiprokal ST↓.",
        "Lateral duvar LCx veya diagonal dal tarafından beslenir.",
        "ACİL: Primer PKG; posteriyor tutulum (V7-V9) açısından kontrol et.",
        "Sol lateral duvar transmural yaralanma vektörü sola-yukarı yönelir.",
        "Sol sirkumfleks (LCx) veya LAD 1. diagonal dal oklüzyonu.",
        "Yüksek lateral STEMI, LVH + strain, erken repolarizasyon.",
        {60, 34, 51}
    },
    {
        60, "HLAT", "Yüksek Lateral STEMI (DI-aVL)", EcgCategory::Ischemia, Urgency::Critical, true,
        82, 160, 90, 390, 20, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::HighLateral,
        LeadId::aVL, WaveHighlight::STSegment,
        "Sadece DI ve aVL'de ST↑ + DIII ve aVF'de belirgin resiprokal ST↓!",
        "aVL küçük voltajlı olduğu için 'gözden en kolay kaçan' STEMI'dir!",
        "ACİL: South African Flag paterni! Primer PKG için aktive et.",
        "1. diagonal dal (D1) veya yüksek obtus marjinal dalın fokal oklüzyonu.",
        "LAD D1 veya LCx OM1 dal tıkanması.",
        "İnferior iskemi (tersine aVL↑ primerdir!), LBBB, LVH.",
        {36, 35, 38}
    },
    {
        61, "RVMI", "Sağ Ventrikül MI (İnf + V1↑)", EcgCategory::Ischemia, Urgency::Critical, true,
        56, 185, 92, 405, 65, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::RightVentricular,
        LeadId::V1, WaveHighlight::STSegment,
        "İnferior STEMI (DIII > DII ST↑) + V1'de ST↑ (ve V4R'da ≥1 mm ST↑)!",
        "Hipotansiyon + boyun ven dolgunluğu + temiz akciğer = RV MI triadı.",
        "NİTRAT VE MORFİN KONTRENDİKE (önyükü çökertir)! IV SF yükle + PKG.",
        "Proksimal RCA tıkanması sağ ventrikül dolumunu ve sol önyükü bozar.",
        "Proksimal RCA oklüzyonu (inferior MI'ların %30-40'ında eşlik eder).",
        "İzole inferior STEMI, anteroseptal STEMI, Pulmoner emboli.",
        {35, 34, 50}
    },
    {
        37, "POST", "Posteriyor MI (Ayna Görüntü)", EcgCategory::Ischemia, Urgency::Critical, true,
        82, 160, 92, 390, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Posterior,
        LeadId::V2, WaveHighlight::STSegment,
        "V1-V3'te horizontal ST depresyonu + yüksek geniş R + dik T.",
        "Posteriyor duvarın ayna görüntüsüdür; V7-V9'da ST↑ doğrular!",
        "ACİL STEMI eşdeğeri: Yalnızca NSTEMI sanma, reperfüzyon planla.",
        "Arka duvar ST↑ ve Q dalgası, ön göğüste (V1-V3) ters ayna (ST↓ + R) verir.",
        "LCx veya dominant RCA posterolateral dal tıkanması.",
        "Subendokardiyal iskemi/NSTEMI, RVH, RBBB.",
        {38, 34, 39}
    },
    {
        38, "NSTE", "Subendokardiyal İskemi / NSTEMI", EcgCategory::Ischemia, Urgency::Critical, true,
        94, 160, 90, 385, 55, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::SubendoIschemia,
        LeadId::V5, WaveHighlight::STSegment,
        "Yaygın horizontal/downsloping ST çökmesi + aVR'de ST↑.",
        "aVR elevasyonu + yaygın ST↓: Sol Ana Koroner (LMCA) uyarısı!",
        "ACİL: Seri troponin, antiiskemik/antitrombotik, erken anjiyo.",
        "Subendokardiyal iskemi yaralanma vektörünü kaviteye (aVR'ye doğru) çevirir.",
        "Sol ana koroner darlığı, 3 damar hastalığı, ağır anemi/hipotansiyon.",
        "Posteriyor MI, LVH strain, digoksin etkisi, hipokalemi.",
        {37, 51, 45}
    },
    {
        39, "WEL", "Wellens Sendromu (Kritik LAD)", EcgCategory::Ischemia, Urgency::Critical, true,
        70, 160, 90, 415, 55, RhythmMode::Regular, mflag(MorphFlag::WellensB), StProfile::WellensV2V3,
        LeadId::V2, WaveHighlight::TWave,
        "V2-V3'te derin simetrik T negatifliği (Tip B) veya bifazik T (Tip A).",
        "Ağrı geçtikten sonra görünür; patolojik Q yok, R kaybı yok.",
        "KRİTİK: EFOR TESTİ YASAK! Proksimal LAD darlığı -> Erken anjiyo.",
        "Kritik LAD darlığında geçici reperfüzyon sonrası miyokard ödemi/repolarizasyon.",
        "Yüksek dereceli proksimal LAD stenozu (%75'i haftalar içinde geniş anterior MI!).",
        "PE (V1-V3 T↓), HKMP, serebral T dalgası (SAK), Takotsubo.",
        {34, 40, 63}
    },
    {
        40, "dWIN", "de Winter T Paterni (LAD)", EcgCategory::Ischemia, Urgency::Critical, true,
        86, 160, 90, 380, 55, RhythmMode::Regular, mflag(MorphFlag::DeWinter), StProfile::DeWinterV2V4,
        LeadId::V3, WaveHighlight::STSegment,
        "V1-V4'te J noktasında 1-3 mm yukarı eğimli ST↓ + dev simetrik T.",
        "Klasik ST elevasyonu yoktur ama proksimal LAD tam tıkalıdır!",
        "ACİL STEMI eşdeğeri: Derhal kateter laboratuvarını aktive et.",
        "Subendokardiyal AP kısalması + K-ATP aktivasyonuyla dev hiperakut T.",
        "Akut proksimal LAD tam oklüzyonu (anterior MI'ların ~%2'si).",
        "Hiperkalemi sivri T (yaygın!), subendokardiyal iskemi, Wellens.",
        {34, 43, 39}
    },
    {
        62, "SGAR", "Sgarbossa Pozitif (LBBB + MI)", EcgCategory::Ischemia, Urgency::Critical, true,
        84, 165, 148, 415, -20, RhythmMode::Regular, mflag(MorphFlag::Lbbb) | mflag(MorphFlag::SgarbossaMi), StProfile::Anterior,
        LeadId::V5, WaveHighlight::STSegment,
        "LBBB'de QRS ile AYNI YÖNLÜ (konkordan) ≥1 mm ST↑ (V5-V6/DI)!",
        "Normal LBBB'de ST-T her zaman zıt yöndedir; konkordans = AKUT MI!",
        "ACİL STEMI eşdeğeri (Smith modifiye Sgarbossa: ST/S >%25) -> Primer PKG!",
        "LBBB üzerine binen akut transmural yaralanma akımı normal diskordansı bozar.",
        "Altta LBBB veya RV pacemaker bulunan hastada akut koroner oklüzyon.",
        "Komplike olmayan LBBB, ventriküler pacemaker ritmi.",
        {30, 34, 47}
    },
    {
        63, "TAKO", "Takotsubo Kardiyomiyopatisi", EcgCategory::Ischemia, Urgency::Critical, true,
        92, 155, 90, 465, 55, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::Takotsubo,
        LeadId::V3, WaveHighlight::TWave,
        "V2-V6'da anterior ST↑ veya yaygın derin T negatifliği + uzun QTc.",
        "V1 genelde korunur; resiprokal ST↓ yok/minimal, troponin orantısız düşük.",
        "Anjiyografi ile koroner tıkanıklık dışlanmadan STEMI'den ayırt edilemez!",
        "Aşırı katekolamin deşarjına bağlı apikal miyokardiyal 'stunning' (balonlaşma).",
        "Ağır emosyonel/fiziksel stres (kırık kalp sendromu), postmenopozal kadınlar.",
        "Anterior STEMI, Wellens sendromu, akut miyokardit, serebral T.",
        {34, 39, 41}
    },
    {
        41, "PERI", "Akut Perikardit", EcgCategory::Ischemia, Urgency::Caution, true,
        96, 155, 88, 370, 60, RhythmMode::Regular, mflag(MorphFlag::Pericarditis), StProfile::Pericarditis,
        LeadId::II, WaveHighlight::STSegment,
        "Yaygın konkav (gülen yüz) ST↑ + PR depresyonu (aVR'de PR↑, ST↓).",
        "Tek bir koroner bölgeye uymaz; resiprokal ST↓ yoktur (aVR hariç).",
        "Öne eğilince azalan ağrı; NSAİİ + Kolşisin (antikoagülan verme!).",
        "Perikard inflamasyonu tüm epikardiyal yüzeyde yüzeyel yaralanma akımı yaratır.",
        "Viral enfeksiyon, idiyopatik, üremi, otoimmün, post-MI (Dressler).",
        "Anterior/İnferior STEMI (konveks, resiprokal var), Erken repolarizasyon.",
        {64, 34, 35}
    },
    {
        64, "BER", "Benign Erken Repolarizasyon", EcgCategory::Ischemia, Urgency::Info, true,
        62, 160, 88, 395, 60, RhythmMode::Regular, mflag(MorphFlag::EarlyRepol), StProfile::EarlyRepol,
        LeadId::V4, WaveHighlight::STSegment,
        "V2-V5'te J noktasında balık oltası çentik + konkav ST↑ + dik T.",
        "ST/T oranı V6'da <0.25; PR depresyonu yok, seri EKG'de değişmez.",
        "Genç sağlıklı erkek/sporcularda sık normal varyant; perikarditle karıştırma.",
        "Epikardiyal Faz 1 Ito potasyum akımındaki bölgesel fark -> J noktası yükselir.",
        "Genç, sağlıklı bireyler ve yüksek vagal tonuslu sporcular.",
        "Akut perikardit (PR↓, ST/T >0.25), Anterior STEMI.",
        {41, 34, 1}
    },
    {
        42, "OLDQ", "Eski Q Dalgalı MI (İnferior)", EcgCategory::Ischemia, Urgency::Info, true,
        70, 165, 94, 395, 25, RhythmMode::Regular, mflag(MorphFlag::OldQWave), StProfile::None,
        LeadId::III, WaveHighlight::QRSComplex,
        "DII-DIII-aVF'de derin/geniş patolojik Q (>40 ms, >%25 R).",
        "ST izoelektrik hatta dönmüş; geçirilmiş transmural skar.",
        "Önceki EKG ile karşılaştır; yeni göğüs ağrısında seri takip.",
        "Elektriksel ölü fibrotik skar penceresinden karşı duvarın vektörü negatif görünür.",
        "Geçirilmiş transmural miyokard infarktüsü.",
        "Akut inferior STEMI, WPW psödo-Q, HKMP septal Q.",
        {35, 31, 33}
    },

    // ==================== 8. ELEKTROLİT & İLAÇ (IDs 43..45, 49, 65..67) ====================
    {
        43, "HYPK", "Hiperkalemi (Orta-Ağır)", EcgCategory::Electrolyte, Urgency::Critical, false,
        58, 230, 134, 380, 50, RhythmMode::Regular, mflag(MorphFlag::PeakedT), StProfile::None,
        LeadId::V3, WaveHighlight::TWave,
        "Dar tabanlı sivri çadır T -> düzleşen P, uzayan PR, geniş QRS.",
        "K+ >7.5 mEq/L olunca 'Sine-Wave' ve VF/Asistoli gelişir!",
        "ACİL: IV Kalsiyum Glukonat (membran koru) + İnsülin/Dekstroz!",
        "Yüksek K+ istirahat potansiyelini (-90 -> -70 mV) azaltır -> Na+ kanalları inaktive!",
        "ABY/KBY, ACEi/ARB + spironolakton, rabdomiyoliz, asidoz, DKA.",
        "de Winter / hiperakut MI T dalgası (geniş tabanlı!), LBBB, VT.",
        {40, 34, 44}
    },
    {
        44, "LOK", "Hipokalemi (U Dalgası)", EcgCategory::Electrolyte, Urgency::Caution, false,
        76, 165, 88, 470, 60, RhythmMode::Regular, mflag(MorphFlag::HypoKUWave), StProfile::None,
        LeadId::V3, WaveHighlight::UWave,
        "ST çökmesi, düzleşmiş T ve T ardında belirgin pozitif U dalgası.",
        "T+U birleşerek psödo-uzun QT yapar; Torsades riski artar.",
        "Potasyum + eşlik eden Magnezyum replasmanı yap.",
        "Düşük K+ IKr akımını azaltır, Faz 3 repolarizasyonu uzatır ve Purkinje U'su büyür.",
        "Loop/tiyazid diüretikler, kusma/ishal, insülin, beta-2 agonist, alkaloz.",
        "Uzun QT sendromu, subendokardiyal iskemi, digoksin etkisi.",
        {52, 19, 45}
    },
    {
        65, "HICA", "Hiperkalsemi (Kısa QT)", EcgCategory::Electrolyte, Urgency::Caution, false,
        70, 165, 88, 305, 60, RhythmMode::Regular, mflag(MorphFlag::HyperCaShort), StProfile::None,
        LeadId::II, WaveHighlight::QTInterval,
        "ST segmenti neredeyse yok; T dalgası QRS'in hemen ardından başlar!",
        "QTc <350 ms; ağır hiperkalsemide Osborn benzeri J dalgası çıkabilir.",
        "IV SF hidrasyonu + altta yatan malignite / hiperparatiroidi araştır.",
        "Yüksek Ca++ Faz 2 plato süresini dramatik biçimde kısaltır.",
        "Hiperparatiroidizm, malignite kemik metastazı/PTHrP, D vit toksisitesi.",
        "Digoksin etkisi (kepçe ST), konjenital kısa QT sendromu.",
        {66, 45, 1}
    },
    {
        66, "LOCA", "Hipokalsemi (Uzun ST / QT)", EcgCategory::Electrolyte, Urgency::Caution, false,
        72, 160, 88, 505, 60, RhythmMode::Regular, mflag(MorphFlag::HypoCaLongSt), StProfile::None,
        LeadId::II, WaveHighlight::QTInterval,
        "Düz izoelektrik ST segmentinin uzamasına bağlı uzun QTc (>480 ms).",
        "T dalgası morfolojisi normal kalır; uzayan kısım ST segmentidir!",
        "Semptomatikse (tetani/QT>500) IV Kalsiyum Glukonat + Mg++ kontrolü.",
        "Düşük Ca++ L-tipi Ca++ kanallarının kapanmasını geciktirir -> Faz 2 uzar.",
        "Post-tiroidektomi hipoparatiroidi, KBY, akut pankreatit, masif transfüzyon.",
        "Hipokalemi (U dalgası var), konjenital/ilaca bağlı Uzun QT.",
        {65, 52, 44}
    },
    {
        45, "DIG", "Digoksin Etkisi (Kepçe ST)", EcgCategory::Electrolyte, Urgency::Info, false,
        62, 190, 88, 330, 55, RhythmMode::Regular, mflag(MorphFlag::DigoxinScoop), StProfile::None,
        LeadId::V5, WaveHighlight::STSegment,
        "Aşağı sarkan kepçe (Salvador Dali bıyığı) ST çökmesi + kısa QT.",
        "Tek başına toksisite değil, ilacı kullandığının göstergesidir.",
        "Toksisitede: VES, kavşak ritmi, bloklu AT ve bradikardi gelişir.",
        "Na+/K+ ATPaz inhibisyonu -> hücre içi Ca++ artar -> Faz 2/3 kısalır.",
        "Terapötik digoksin kullanımı (AF hız kontrolü / KKY).",
        "Subendokardiyal iskemi, LVH strain, hipokalemi.",
        {38, 55, 44}
    },
    {
        67, "TCA", "TCA Toksisitesi (Na+ Kanal Blok)", EcgCategory::Electrolyte, Urgency::Critical, true,
        126, 185, 142, 465, 115, RhythmMode::Regular, mflag(MorphFlag::TcaTox), StProfile::None,
        LeadId::aVR, WaveHighlight::QRSComplex,
        "Sinüs taşikardisi + QRS >100 ms + aVR'de terminal R >3 mm + sağ aks!",
        "QRS >100 ms = nöbet riski; QRS >160 ms = malign ventriküler aritmi!",
        "ACİL: IV Sodyum Bikarbonat (NaHCO3) bolusu! (Kan pH 7.50-7.55 hedefle).",
        "Hızlı Na+ kanal blokajı (Faz 0 yavaşlar -> geniş QRS) + antikolinerjik etki.",
        "Trisiklik antidepresan (amitriptilin vb.) veya Sınıf Ia/Ic aşırı dozu.",
        "Hiperkalemi, Brugada, VT, kokain toksisitesi.",
        {43, 46, 18}
    },
    {
        49, "OSB", "Hipotermi (Osborn J Dalgası)", EcgCategory::Electrolyte, Urgency::Critical, false,
        44, 195, 118, 455, 55, RhythmMode::Regular, mflag(MorphFlag::OsbornJ), StProfile::None,
        LeadId::V4, WaveHighlight::QRSComplex,
        "QRS-ST birleşiminde pozitif deve hörgücü (Osborn J dalgası).",
        "Bradikardi, uzamış PR/QRS/QT ve kas titreme artefaktı eşlik eder.",
        "Vücut ısısı <32°C bulgusu! Isıtma protokolü + VF riskine dikkat.",
        "Soğukta epikardiyal Ito çentiği belirginleşir ve tüm iyon kanalları yavaşlar.",
        "Ağır hipotermi (<32°C); nadiren ağır hiperkalsemi veya SAK.",
        "Benign erken repolarizasyon, Brugada, RBBB.",
        {64, 46, 2}
    },

    // ==================== 9. ÖZEL SENDROM, BÜYÜME & PACEMAKER (IDs 46..52, 68..72) ====================
    {
        46, "BRUG", "Brugada Sendromu (Tip 1)", EcgCategory::Special, Urgency::Critical, true,
        72, 165, 108, 390, 60, RhythmMode::Regular, mflag(MorphFlag::Brugada1), StProfile::BrugadaV1V2,
        LeadId::V1, WaveHighlight::STSegment,
        "V1-V2'de ≥2 mm kubbeli (coved) ST↑ + negatif T dalgası.",
        "Ateş, sodyum kanal blokeri ve uyku sırasında belirginleşir.",
        "Ani kardiyak ölüm (VF) riski! Ateşi düşür, kardiyoloji/ICD.",
        "SCN5A Na+ kanal mutasyonu -> RV çıkış yolunda transmural voltaj farkı.",
        "Genetik kanalopati (ateş, alkol, Sınıf Ic ilaçlar tetikler).",
        "RBBB, Anterior STEMI, ARVC, erken repolarizasyon.",
        {29, 34, 41}
    },
    {
        50, "PE", "Pulmoner Emboli (S1Q3T3)", EcgCategory::Special, Urgency::Critical, true,
        118, 150, 96, 355, 108, RhythmMode::Regular, mflag(MorphFlag::S1Q3T3), StProfile::RvhStrain,
        LeadId::III, WaveHighlight::QRSComplex,
        "En sık sinüs taşikardisi; klasik S1Q3T3 + V1-V3 T negatifliği.",
        "DI'de derin S, DIII'te Q ve negatif T + sağ aks / sağ yüklenme.",
        "Dispne + taşikardide PE düşün (Wells / D-dimer / BT anjiyografi).",
        "Akut pulmoner arter basınç artışı -> ani sağ ventrikül gerilimi ve iskemisi.",
        "DVT, immobilizasyon, cerrahi, malignite, OKS/gebelik.",
        "Sinüs taşikardisi, İnferior MI, Wellens (V1-V3 T↓), RVH.",
        {3, 39, 70}
    },
    {
        51, "LVH", "Sol Ventrikül Hipertrofisi (LVH)", EcgCategory::Special, Urgency::Caution, true,
        72, 165, 104, 405, -15, RhythmMode::Regular, mflag(MorphFlag::Lvh), StProfile::LvhStrain,
        LeadId::V5, WaveHighlight::QRSComplex,
        "Sokolow-Lyon: S(V1) + R(V5/V6) ≥35 mm veya R(aVL) ≥11 mm.",
        "V5-V6'da yüksek voltaj R + asimetrik ST↓ ve T negatifliği (strain).",
        "Hipertansiyon, aort darlığı, HKMP araştır; EKO ile doğrula.",
        "Artmış sol ventrikül kas kütlesi sola-arkaya büyük depolarizasyon vektörü verir.",
        "Kronik hipertansiyon, aort darlığı, HKMP, aort yetmezliği.",
        "LBBB, Lateral STEMI / subendokardiyal iskemi, genç ince göğüs.",
        {30, 38, 70}
    },
    {
        70, "RVH", "Sağ Ventrikül Hipertrofisi (RVH)", EcgCategory::Special, Urgency::Caution, true,
        78, 160, 96, 390, 122, RhythmMode::Regular, mflag(MorphFlag::Rvh), StProfile::RvhStrain,
        LeadId::V1, WaveHighlight::QRSComplex,
        "Sağ aks (>+90°) + V1'de baskın R (R/S >1, R >7 mm) + V1-V3 ST↓/T↓.",
        "Normal V1 rS görünümü tersine döner; sıklıkla RAE (P-pulmonale) eşlik eder.",
        "Pulmoner hipertansiyon, KOAH veya konjenital kalp hastalığı araştır.",
        "Kalınlaşan sağ ventrikül vektörü öne ve sağa (V1'e doğru) çeker.",
        "Pulmoner HT, ağır KOAH (kor pulmonale), mitral darlığı, Fallot/ASD.",
        "Posteriyor MI (akut!), RBBB (geniş QRS), WPW, LPFB.",
        {37, 29, 50}
    },
    {
        68, "LAE", "Sol Atriyal Büyüme (P-Mitrale)", EcgCategory::Special, Urgency::Info, false,
        72, 175, 88, 390, 50, RhythmMode::Regular, mflag(MorphFlag::PMitrale), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "DII'de geniş (≥120 ms) çift tepeli M şeklinde P (P-Mitrale).",
        "V1'de derin ve geniş terminal negatif P defleksiyonu (>1×1 küçük kare).",
        "Mitral darlık/yetmezlik, hipertansiyon ve AF riski açısından değerlendir.",
        "Sol atriyum geç depolarize olur -> P dalgasının ikinci yarısı genişler.",
        "Mitral darlığı/yetmezliği, hipertansiyon, LVH, aort darlığı.",
        "Sağ atriyal büyüme (sivri P), interatriyal blok.",
        {69, 51, 1}
    },
    {
        69, "RAE", "Sağ Atriyal Büyüme (P-Pulmonale)", EcgCategory::Special, Urgency::Info, false,
        82, 160, 88, 385, 85, RhythmMode::Regular, mflag(MorphFlag::PPulmonale), StProfile::None,
        LeadId::II, WaveHighlight::PWave,
        "DII-DIII-aVF'de yüksek (>2.5 mm) ve sivri çadır P (P-Pulmonale).",
        "P süresi normal (<120 ms), ancak yüksekliği artmıştır; V1 başı pozitif.",
        "KOAH, pulmoner hipertansiyon ve sağ kalp yüklenmesi araştır.",
        "Sağ atriyum P dalgasının ilk yarısını oluşturur -> dikey amplitüd artar.",
        "KOAH (kor pulmonale), pulmoner HT, triküspit/pulmoner kapak darlığı.",
        "Sol atriyal büyüme (geniş çift tepeli P), hipokalemi.",
        {68, 70, 50}
    },
    {
        52, "LQTS", "Uzun QT Sendromu (LQTS)", EcgCategory::Special, Urgency::Critical, false,
        64, 160, 88, 520, 60, RhythmMode::Regular, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QTInterval,
        "QTc >450 ms (erkek) / >460 ms (kadın); >500 ms çok yüksek risk!",
        "T dalgası bitişi R-R mesafesinin yarısını geçiyorsa QT uzundur.",
        "Torsades de Pointes riski! QT uzatan ilaçları kes, K+/Mg++ düzelt.",
        "IKr/IKs potasyum kanal blokajı veya geç Na+ akımı -> Faz 3 uzar.",
        "İlaçlar (amiodaron, sotalol, makrolid, SSRI), düşük K+/Mg++/Ca++, genetik.",
        "Hipokalsemi (uzun ST), hipokalemi (T+U), Torsades de Pointes.",
        {19, 44, 66}
    },
    {
        47, "VVI", "Ventriküler Pacemaker (VVI)", EcgCategory::Special, Urgency::Info, true,
        70, 0, 152, 420, -60, RhythmMode::PacedVvi, mflag(MorphFlag::Lbbb), StProfile::None,
        LeadId::II, WaveHighlight::PacingSpike,
        "Her geniş QRS (LBBB paternli) hemen önünde keskin dikey spike.",
        "RV apeks uyarıldığı için LBBB morfolojisi ve sol aks oluşur.",
        "Capture (spike sonrası QRS var mı?) ve Sensing kontrolü yap.",
        "Sağ ventrikül apeksine verilen yapay uyarı hücreden hücreye sola yayılır.",
        "Kalıcı/geçici VVI pacemaker (genellikle kronik AF + yavaş yanıt).",
        "LBBB (spike yok), DDD pacemaker (çift spike), capture kaybı.",
        {71, 30, 28}
    },
    {
        71, "DDD", "Çift Odacıklı Pace / Capture Kaybı", EcgCategory::Special, Urgency::Critical, true,
        68, 165, 148, 415, -55, RhythmMode::PacedLossCapture, mflag(MorphFlag::Lbbb), StProfile::None,
        LeadId::II, WaveHighlight::PacingSpike,
        "Atriyal+ventriküler spike; arada QRS oluşturmayan boş spike (Capture Kaybı)!",
        "Spike var ama arkasından QRS gelmiyorsa pil miyokardı uyaramıyordur.",
        "ACİL: Pil çıkış voltajını artır, kablo yerini, K+ ve iskemiyi kontrol et!",
        "Eşik yükselmesi (iskemi, hiperkalemi, fibrozis) veya elektrot yerinden çıkması.",
        "Lead yer değişimi, miyokard infarktüsü, ağır hiperkalemi, pil bitmesi.",
        "Normal DDD pacing, undersensing, oversensing.",
        {47, 28, 30}
    },
    {
        72, "ALT", "Elektriksel Alternans (Tamponad)", EcgCategory::Special, Urgency::Critical, true,
        122, 150, 86, 340, 60, RhythmMode::ElecAlternans, mflag(MorphFlag::LowVoltage), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Sinüs taşikardisi + düşük voltaj + atımdan atıma büyüyüp küçülen QRS!",
        "Büyük-küçük-büyük QRS + düşük voltaj = Masif Perikardiyal Efüzyon!",
        "ACİL: Beck triadı ara, yatakbaşı EKO -> Acil Perikardiyosentez!",
        "Sıvı dolu perikard kesesinde kalbin her atımda ileri-geri salınması (swinging heart).",
        "Kardiyak tamponad, malign/üremik/hemorajik masif perikardiyal efüzyon.",
        "Ventriküler bigemine, normal düşük voltaj (KOAH/obezite/mikzödem).",
        {3, 41, 15}
    },
    {
        48, "ART", "Gevşek Kablo Artefaktı (Sahte VF)", EcgCategory::Special, Urgency::Caution, false,
        72, 160, 88, 390, 60, RhythmMode::LooseLeadArtifact, mflag(MorphFlag::None), StProfile::None,
        LeadId::II, WaveHighlight::QRSComplex,
        "Kaotik zemin içinde düzenli gerçek QRS tepecikleri seçilir!",
        "Hasta konuşuyor ve nabzı düzenli — monitör aldatmacası!",
        "Bir gözün ekranda, tüm duyuların hastada olsun! Kabloyu kontrol et.",
        "Titreme (Parkinson), gevşek elektrot veya hareketle oluşan mekanik parazit.",
        "Diş fırçalama, titreme, gevşek kablo, Parkinson tremoru.",
        "Ventriküler fibrilasyon (nabız yok!), Torsades, kaba AF.",
        {20, 21, 19}
    }
}};

struct ComparePair {
    const char* title;
    uint16_t    id_a;
    uint16_t    id_b;
    LeadId      lead;
    const char* diff[3];
};

inline constexpr size_t kComparePairCount = 8;

inline constexpr std::array<ComparePair, kComparePairCount> kComparePairs = {{
    {
        "VT vs. SVT (AVNRT)", 18, 13, LeadId::II,
        {
            "QRS Genişliği: VT >140 ms geniş ve tuhaf; SVT <120 ms dar.",
            "AV Disosiyasyon / Yakalama Vurusu yalnızca VT'de görülür.",
            "Kural: Şüpheli geniş QRS taşikardiyi aksi kanıtlanana kadar VT kabul et!"
        }
    },
    {
        "Anterior STEMI vs. Akut Perikardit", 34, 41, LeadId::V3,
        {
            "ST Şekli: STEMI konveks (mezar taşı); Perikardit konkav (gülen yüz).",
            "Dağılım: STEMI bölgesel (V1-V4) + resiprokal ST↓; Perikardit yaygın + PR↓.",
            "aVR: Perikarditte aVR'de PR↑ ve ST↓ tipiktir."
        }
    },
    {
        "Perikardit vs. Erken Repolarizasyon", 41, 64, LeadId::V4,
        {
            "PR Depresyonu: Perikarditte belirgindir; Erken Repol'da yoktur.",
            "J Noktası: Erken Repol'da balık oltası çentik + V6 ST/T oranı <0.25.",
            "Klinik: Erken Repol sabit, ağrısız genç bireyde; Perikardit dinamiktir."
        }
    },
    {
        "Mobitz I vs. Mobitz II AV Blok", 25, 26, LeadId::II,
        {
            "PR Aralığı: Mobitz I'de giderek uzar; Mobitz II'de tamamen SABİT!",
            "Yerleşim: Mobitz I AV düğüm (genelde benign); Mobitz II infranodal (ACİL!).",
            "Yönetim: Mobitz II yüksek Tam Blok riski nedeniyle pacemaker gerektirir."
        }
    },
    {
        "Atriyal Flatter vs. Sinüs Taşikardisi", 8, 3, LeadId::II,
        {
            "Zemin: Flatterde 300/dk sürekli testere dişi F; Sinüste izoelektrik hatlı P.",
            "Hız İpucu: Düzenli 150/dk dar QRS görürsen önce 2:1 Flatter düşün!",
            "Manevra: Vagal manevra/Adenozin Flatterde gizli F dalgalarını ortaya çıkarır."
        }
    },
    {
        "Hiperkalemi T vs. de Winter T", 43, 40, LeadId::V3,
        {
            "ST Segmenti: de Winter'da J noktasında 1-3 mm yukarı eğimli ST↓ vardır.",
            "Dağılım: Hiperkalemi yaygındır (+PR/QRS uzar); de Winter V1-V4 odaklıdır.",
            "Acil Tedavi: Hiperkalemi -> IV Ca Glukonat; de Winter -> Primer PKG!"
        }
    },
    {
        "RBBB vs. Brugada Sendromu Tip 1", 29, 46, LeadId::V1,
        {
            "V1-V2: RBBB'de net rSR' + normal ST; Brugada'da ≥2 mm kubbeli (coved) ST↑.",
            "Lateral (I, V5-V6): RBBB'de geniş yayvan S dalgası vardır; Brugada'da yok.",
            "Risk: Brugada ani kardiyak ölüm (VF) sendromudur; ateşi mutlaka düşür!"
        }
    },
    {
        "Atriyal Fibrilasyon vs. MAT", 6, 9, LeadId::II,
        {
            "P Dalgası: AF'de hiç P dalgası yoktur; MAT'ta ≥3 farklı şekilli net P vardır.",
            "Ritim: İkisi de düzensizdir; MAT özellikle KOAH alevlenmesinde görülür.",
            "Tedavi: MAT'ta kardiyoversiyon işe yaramaz — hipoksi ve Mg++ düzeltilir."
        }
    }
}};

inline const EcgPattern& get_pattern_by_index(size_t idx) noexcept {
    return kEcgCatalog[idx < kCatalogSize ? idx : 0u];
}

inline const EcgPattern* find_pattern_by_id(uint16_t id) noexcept {
    for (const auto& p : kEcgCatalog) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

inline int find_pattern_index(uint16_t id) noexcept {
    for (size_t i = 0; i < kCatalogSize; ++i) {
        if (kEcgCatalog[i].id == id) return static_cast<int>(i);
    }
    return 0;
}

inline std::vector<size_t> patterns_in_category(int cat_filter) {
    std::vector<size_t> out;
    for (size_t i = 0; i < kCatalogSize; ++i) {
        if (cat_filter < 0 || static_cast<int>(kEcgCatalog[i].category) == cat_filter) {
            out.push_back(i);
        }
    }
    return out;
}

} // namespace ekg3ds
