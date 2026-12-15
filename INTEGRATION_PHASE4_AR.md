# دمج Smart Lighting مع مشروع SafeStep الكامل

هذا الملف يوضح نقل منطق Phase 4 إلى الكود الرئيسي بعد اختبار الجزء منفردًا.

## القرار المهم أولًا: مالك واحد للطرف D11

الكود الرئيسي فيه بالفعل دالة `lightUpdate()` بتكتب على `D11` بـ `analogWrite` كل 250 ms. لو ضفنا دالة Phase 4 جنبها، الاتنين هيكتبوا على نفس الطرف في كل لفة، وآخر واحد بيكتب هو اللي يكسب، وحدود Phase 4 مش هيكون ليها أي تأثير.

فالقرار: **Phase 4 بيحل محل `lightUpdate()`، مش يقف جنبها.** الطرف `D11` يبقى له مالك واحد فقط هو `updateSmartLighting()`. امسح جسم `lightUpdate()` القديم أو خليه ينادي `updateSmartLighting()`، ومتناديش الاتنين في `loop()`.

## 1) التعريفات أعلى الكود الرئيسي

```cpp
#include <Wire.h>
#include <BH1750.h>

const byte LAMP_LED_PIN = 11;
const float LAMP_ON_LUX = 35.0;
const float LAMP_OFF_LUX = 50.0;
const unsigned long SENSOR_READ_INTERVAL_MS = 500;

BH1750 lightMeter;
float lux = 0.0;              // feeds the LIGHT line on the OLED
bool luxValid = false;        // feeds the LIGHT line on the OLED
bool night = false;           // lamp state
unsigned long lastSensorReadMs = 0;
```

الأسماء `lux` و`luxValid` و`night` هي نفس الأسماء اللي الشاشة بتقراها، فسيبها كما هي عشان سطر `LIGHT` يفضل شغال من غير أي تعديل في كود الشاشة.

## 2) أضف هذه التهيئة إلى setup() الرئيسي

```cpp
pinMode(LAMP_LED_PIN, OUTPUT);
digitalWrite(LAMP_LED_PIN, LOW);

// Wire.begin() مرة واحدة في المشروع كله. لو الشاشة بتبدأ الناقل، متكررهاش.
Wire.begin();

// begin() كسطر مستقل بدون تخزين قيمة الإرجاع، للتوافق مع نسخ المكتبة المختلفة.
lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
```

## 3) الدالة التي تحل محل lightUpdate()

```cpp
void updateSmartLighting(uint32_t now) {
  if (now - lastSensorReadMs < SENSOR_READ_INTERVAL_MS) return;
  lastSensorReadMs = now;

  float measured = lightMeter.readLightLevel();

  // قراءة سالبة أو خارج المدى = مفيش قراءة صالحة. الحالة الآمنة: المصباح شغال.
  if (measured < 0.0 || measured > 100000.0) {
    luxValid = false;
    night = true;
  } else {
    lux = measured;
    luxValid = true;

    // Hysteresis: تشغيل عند 35 لوكس أو أقل، إطفاء عند 50 لوكس أو أكثر.
    if (!night && lux <= LAMP_ON_LUX) night = true;
    if (night && lux >= LAMP_OFF_LUX) night = false;
  }

  digitalWrite(LAMP_LED_PIN, night ? HIGH : LOW);
}
```

## 4) الاستدعاء في loop() الرئيسي

```cpp
void loop() {
  uint32_t now = millis();
  updateSmartLighting(now);   // بدل lightUpdate(now) القديمة، مش معاها

  // بقية وظائف SafeStep: إشارات المرور، الزرار، الحساس، الشاشة، البازر.
}
```

## 5) اللي بيتغير فعليًا عند الدمج

- **حدود التشغيل:** الكود الرئيسي كان بيشتغل تحت 40 لوكس ويقفل فوق 80. Phase 4 بيشتغل عند 35 أو أقل ويقفل عند 50 أو أكثر. لو الفريق عايز يحتفظ بـ 40/80، غيّر `LAMP_ON_LUX` و`LAMP_OFF_LUX` وبس.
- **الحالة الآمنة:** الكود الرئيسي كان بيسيب المصباح مطفأ لو الحساس مش موجود. Phase 4 بيشغّله. ده تغيير مقصود ومحتاج حد يقول للدكتور سببه: معبر مظلم أسوأ من معبر منوّر دايمًا.
- **سطر السيريال:** الكود الرئيسي بيطبع `lux=` مع بيانات المسافة؛ الجزء ده بيطبع سطر حالة كل ثانية، وسطر `ERROR` عند العطل. لو مش عايز السطرين، امسح بلوك الطباعة من `updateSmartLighting()`.
- **الشاشة:** محتاجة `lux` و`luxValid` و`night` بس، وكلهم موجودين بالأسماء نفسها، فسطر `LIGHT` هيفضل شغال. عند العطل هيعرض `LIGHT --` وده صح.
- **PWM:** الكود القديم كان `analogWrite(...,255/0)`، يعني تشغيل/إطفاء كامل. `digitalWrite` هنا بيعمل نفس الحاجة بالظبط.

## 6) نقاط للفريق

- **D11 للمصباح فقط.** مش للـ SCL ولا لأي حاجة تانية.
- توصيل الحساس: **SDA → A4**، **SCL → A5**، **ADDR → GND** (يثبّت العنوان 0x23).
- الشاشة والحساس على نفس الناقل، وعنوان كل واحد مختلف (0x3C و0x23).
- متضفش `Wire.begin()` ولا تعريف `BH1750` مرتين.
- متنقلش `setup()` و`loop()` من الملف المستقل؛ انقل التعريفات والتهيئة والدالة بس.
