# KZ Space Reverb — Custom VST3 Plugin (JUCE + C++17)

بلجن **Reverb** ستيريو احترافي (VST3 + Standalone) مصمم للعمل مباشرة داخل **FL Studio** وبقية برامج الهندسة الصوتية على Windows.

## المميزات والمحرك الصوتي (DSP)
- **Pre-Delay (0–200 ms):** لفصل الصوت الأصلي (الغناء أو الغيتار) عن ذيل الصدى.
- **Decay (0–100%):** مصفوفة من 16 فلتر Comb (8 لكل قناة) + Input/Output Allpass Diffusers لذيل صدى ناعم وغني.
- **Damping (0–100%):** تنعيم الترددات العليا داخل الصدى ليعطي طابعاً دافئاً وداكناً.
- **Low Cut (20–1000 Hz) & High Cut (1–20 kHz):** فلاتر Biquad داخلية على صوت الريفيرب (Wet) لتنظيف الباص ومنع التضارب مع الـ 808 والـ Kick.
- **Width (0–100%):** تحكم كامل في اتساع الستيريو (من Mono إلى Stereo واسع).
- **Mix (0–100%):** مزج ناعم بدون طقطقة (Parameter Smoothing).
- **5 إعدادات جاهزة (Factory Presets):** `Dark Trap Hall`, `Vocal Plate`, `Wide Atmospheric Pad`, `Guitar Arp Space`, `Tight Studio Room`.

---

## طريقة التحويل إلى ملف `.vst3` جاهز لـ FL Studio

### الطريقة الأولى: البناء السحابي بدون تثبيت أي برامج (GitHub Actions — الأسرع)
1. أنشئ مستودعاً (Repository) جديداً على **GitHub** وارفع ملفات هذا المجلد (بما فيها مجلد `.github`).
2. ادخل إلى تبويب **Actions** داخل المستودع، وشغّل Workflow باسم **Build Windows VST3**.
3. بعد ~3 دقائق ستجد ملف **`KZ-Space-Reverb-Windows-VST3`** جاهزاً للتحميل من قسم **Artifacts** ويحتوي على `KZ Space Reverb.vst3` ونسخة `KZ Space Reverb.exe`.

### الطريقة الثانية: البناء المحلي على Windows
1. تأكد من تثبيت **CMake** و **Visual Studio 2022** (مع حزمة *Desktop development with C++*) و **Git**.
2. فك ضغط المشروع وشغّل الملف **`build_windows.bat`** بالضغط المزدوج.
3. سيقوم السكربت تلقائياً بتحميل JUCE وبناء ملف البلجن داخل:
   `build\KZSpaceReverb_artefacts\Release\VST3\KZ Space Reverb.vst3`

---

## التثبيت والتشغيل في FL Studio
1. انسخ المجلد **`KZ Space Reverb.vst3`** إلى المسار:
   `C:\Program Files\Common Files\VST3\`
2. افتح **FL Studio** ثم اذهب إلى:
   `Options -> Manage Plugins -> Find installed plugins`
3. ابحث عن **`KZ Space Reverb`** وفعّل النجمة بجانبه لاستخدامه مباشرة على أي قناة في الـ Mixer.
