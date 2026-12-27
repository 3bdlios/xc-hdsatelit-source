# تقرير إصلاحات XC على HD Satelit 0.8.0 لجهاز XCONN X-CYBER

نقل غير رسمي لـ HD Satelit 0.8.0 (التحديث 6، `v0.8.0-s4`) إلى جهاز XCONN X-CYBER (Amlogic S905X3، `MACHINE=xcyber`)
على تعريفات XC. كل التعديلات محصورة في هذا الجهاز: داخل `#ifdef GTX_DVB_AV` في كود C++، أو `machine=xcyber` في ملف
الجهاز، أو بشرط قرص إقلاع XC في بايثون و`menu.xml`. الأجهزة الثانية تنبني وتشتغل مثل قبل.

- كود enigma2 المعدّل: `enigma2/` (فرع `xc-gtx`، آخر commit `4938892`)
- نفس التعديلات كباتشات: `patches/enigma2/` (30 باتش فوق `v0.8.0-s4`)
- تعديلات طبقة HD Satelit: `patches/meta-local.diff`
- التفاصيل بالإنجليزي ملف بملف: `CHANGES.md`

---

## 1. الصورة والصوت (أكبر جزء)

| المشكلة | السبب | الإصلاح | الملفات |
|---|---|---|---|
| القنوات بدون صورة ولا صوت | إنجما HDS مكتوبة لأجهزة Dream (كود 2011)، وديكودر Amlogic يحتاج إدخال إطارات من الـdemux | نقلنا `videoswdemux` و`avsync_core` من enigma2-bh: الديكودر الرئيسي ياخذ الفيديو من tap للـTS، والتزامن من النواة بوضع PCR master | `lib/dvb/videoswdemux.*`، `lib/dvb/avsync_core.*` (جديدة) |
| الديكودر يفتح `video0` | الديكودر 0 على هذا الجهاز إدخال إطارات | الديكودر 0 بدون `video0`، خصائص الصورة تنقرى من sysfs، الإيقاف بـ`AMSTREAM_IOC_VPAUSE`، والـPCR على الديكودر 0 بس | `lib/dvb/decoder.*` |
| نافذة معاينة القناة في القائمة مكانها غلط | ما في `/proc/stb/vmpeg/0/dst_*` | النافذة على `/sys/class/video/axis` بإحداثيات دقة HDMI | `lib/gui/evideo.cpp` |
| تغيير الدقة ووضع التبديل ما يشتغل | ما في `/proc/stb/video/videomode` | الدقة عبر `xc-hdmimode`، ووضع التبديل (شاشة سودا أو آخر صورة) عبر `blackout_policy` | `Components/VideoOutput.py` |

## 2. مستوى الصوت والكتم

- **المشكلة:** مستوى الصوت ما يستجيب.
- **السبب:** HDS ترسل `AUDIO_SET_MIXER`، لكن خدمة الصوت في الجهاز (dreamaudiod) تطبّق تحكم ALSA اسمه `Master`.
- **الإصلاح:** `volume.cpp` صار يكتب `Master` مباشرة عبر `SNDRV_CTL_IOCTL_ELEM_WRITE` بدون libasound. الكتم يكتم مخارج
  HDMI وSPDIF. مقاس على الجهاز: 100 تعطي 255، و50 تعطي 224.

## 3. التايم شفت (3 أسباب جذرية)

| المشكلة | السبب | الإصلاح |
|---|---|---|
| بداية التايم شفت تاخذ ~30 ثانية | القراءة الـblocking على PAT بس تمسك قفل الفلتر ~26 ثانية | الـPIDs تنضاف قبل بدء خيط القراءة (`demux.cpp`) |
| التايم شفت يخلص في ثانية ويرجع للمباشر | الـDVR في الذاكرة يقبل الملف بسرعة الذاكرة فيوصل نهايته فورًا | الملف ينضخ بسرعته الحقيقية حسب الـPCR (`dvb.cpp`، paceByPcr من BH) |
| الترجيع يوصل البداية فورًا | خطوات اللف بدون توقيت | كل خطوة تتوقت بالزمن اللي تغطيه (`getNextSourceSpan`) |

وزيادة على ذلك:
- الإيقاف والقفز على ديكودر الإطارات (`servicedvb.cpp`).
- التقديم والترجيع ×2 إلى ×8 بالقفز، مع trick mode (إطارات I فقط وتشغيل حر) في `decoder.cpp`.

## 4. القنوات المشفرة مع بلجنات الصوت

- **المشكلة:** لما بلجن صوت يرجّع صوت القناة، القناة المشفرة تفقد الصوت.
- **السبب:** فك التشفير فقد PID الصوت.
- **الإصلاح:** `reregisterCAService()` في `pmt.*` يعيد تسجيل القناة عند الأوسكام (`servicedvb.cpp`).

## 5. بلجنات الصوت (IPAudioPro وغيره)

- **المشكلة:** الراديو في IPAudioPro بدون صوت.
- **السبب:** البلجن يفتح جهاز ALSA رقم 0، وهو ما يوصل HDMI في هذا الجهاز.
- **الإصلاح:**
  - `tools/enigma2.sh.in` يحمّل `libxc-alsa-hdmi`.
  - المكتبة صار فيها رجوع إلى `dlopen("libasound.so.2")`. إنجما HDS ما تربط libasound، فكانت تطيح (كراش PC=0).

## 6. الريموت

زر التشغيل/الإيقاف المؤقت لريموتات XC (`rcmapper.cpp`، `data/keymap.xml`).

## 7. الإقلاع وحارس الموديل

- **المشكلة:** خطأ E290 عند الإقلاع، لأن حارس الموديل حق HDS يرفض الجهاز.
- **الإصلاح:**
  - ملف جهاز `hdsatelit-modele/xcyber` فيه `familie=broadcom`. هذا الفرع الوحيد اللي يقرأ `/proc/stb/info`، و`meson64` أو `model_id=xcyber` يعطي E290.
  - `enigma2.sh.in` يعبّي السلوت والنواة والأقسام والاسم والموديل للجهاز. الجهاز يقلع من USB أو SD بـ`root=UUID=`، والنواة في `kernel_part=`.
  - `xc-hds-identity` يخلي `/proc/stb/info/boxtype` و`model` تقرأ `xcyber`.

## 8. الملتي بوت والقوائم

- **المشكلة:** قائمة HDS ما تعرض مدخلات البلجنات اللي داخل الصورة.
- **الإصلاح:** في `data/menu.xml` أضفنا هذي المدخلات بشرط `SystemInfo["XCBootDrive"]`:
  - «Restart in another image» في الطاقة: أي سلوت أو أندرويد.
  - «XC boot options» في النظام.
  - «Multiboot (XC Image Installer)» في البرامج.
- شاشة الملتي بوت حق HDS (`HdsPornireMultipla`) تطلب نواة لكل سلوت، وسلوتات XC تشترك في نواة وحدة. لذلك أخفيناها على قرص XC.

## 9. تحديث البرامج من فيد XC

- **الوضع:** شاشة التحديث حق HDS تقرأ `stare.json` موقّع من سيرفرهم، وما فيه حزم XC.
- **الإصلاح:**
  - على قرص XC يصير عنوان الفيد `raw.githubusercontent.com/3bdlios/xc-images-hdsatelit/main/feed` بنفس ترتيبهم.
  - أضفنا مفتاح XC العام (`id d730d7f65a4b14d8`) لقائمة المفاتيح، في `HdsSemnatura.py` و`HdsActualizari.py`.
  - النشر بـ`tools/xc-hds-feed.py`. المفتاح الخاص مو في هذا المستودع.
- ترقيم النسخة `+git6003+` بعد `+git60+`، عشان opkg يشوف كل تحديث أحدث.
- مجرّب: البحث عن تحديثات يرد «la-zi».

## 10. طبقة HD Satelit (`meta-local`)

- `xc-dvbmediasink`: dvbmediasink على 146a09a، يدعم الجهاز، وعليه باتشات HDS. مشغل الأفلام يشغل mp4 وmkv وts بصورة وصوت، وفيديو المعايرة يشتغل.
- `aio-grab`: لقطة الشاشة للجهاز. حد معروف: إطارات 4K HEVC تطلع مشوهة.
- `wpewebkit`: المتصفح على aarch64 مثل arm (GStreamer وفيديو).
- `xc-oscam`: أوسكام وoscam-emu بإعدادات نظيفة، فيها الإيمو بس وبدون أي حساب. البرامج الجاهزة نفسها مو في المستودع.
- `enigma2-hdsatelit.bbappend`: `-DGTX_DVB_AV` وهيدرات نواة Amlogic.
- `hdsatelit-feed.bbappend`: عنوان الفيد التجريبي.

## 11. إصلاحات البناء (`conf/local.conf`)

- `BBMASK` لـ`enigma2.bbappend` و`aio-grab` حق طبقتنا، عشان ما يتعارضون مع HDS.
- `MACHINE_EXTRA_RDEPENDS:remove` لـquadpip وaddremote.
- `RDEPENDS:hdsatelit-base:remove kernel-module-tun`، لأنه مبني داخل النواة.
- `IMAGE_INSTALL` يضيف `xc-dreamaudiod` و`xc-hdmimode`.
- طبقة HDS لازم اسم مجلدها يبدأ بـ`meta-local`، بسبب BBMASK حقهم.

---

## المجرّب على الجهاز

- البث المباشر HD و4K (H.264/H.265) مع صوت متزامن.
- التبديل بين القنوات.
- مستوى الصوت.
- IPAudioPro.
- التايم شفت (مجرّب عبر الـAPI).
- مشغل الأفلام.
- التحديث من الفيد.
- الانتقال لسلوت ثاني من القائمة.

## الباقي ما انحل أو ما انجرّب

- **الترجيع في GStreamer على ملفات `.ts`:** tsdemux يقدّر الموضع غلط. التسجيلات العادية تفتح بمشغل DVB فما تتأثر.
- **TravelXP 4K المشفرة:** الـCW يوصل، لكن `CA_SET_DESCR_MODE` يرجع خطأ -25.
- **ما انجرّب:**
  - تأكيد المستخدم على الشاشة للتقديم والترجيع ×2..×8.
  - الإطفاء الكامل والإيقاظ بالريموت.
  - PiP.

## النسخ المنشورة

- **الصورة:** Release `hdsatelit-xcyber-20261212` في `3bdlios/xc-images` (مبنية من commit `2183d70`).
- **الفيد:** `3bdlios/xc-images-hdsatelit`.
