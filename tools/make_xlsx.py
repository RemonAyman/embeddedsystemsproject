from openpyxl import Workbook
from openpyxl.styles import Font, PatternFill, Alignment, Border, Side
from openpyxl.utils import get_column_letter

MK = "https://makerselectronics.com/product/"
rows = [
# (category, part, role, qty, unit price, shop, link)
("التحكم", "ATmega32 Development Board (FARESPCB, FB-0600)", "البوردة الرئيسية: ATmega32A بكريستالة 16MHz، وCH340G للـ USB والـ Serial، وRTC DS3231 ببطارية (I2C)، وEEPROM 24C08 (I2C) لتسجيل الأحداث، و3 LEDs، وزرار Reset، وزرار على PB4، وهيدر ICSP. بتلغي الشريحة والسوكت والكريستالة وموديول الـ RTC وبوردة المايكرو", 1, 500, "FARES PCB", "https://fares-pcb.com/product/atmega32-development-board/"),
("التحكم", "USBasp (Type B) AVR Programmer", "برمجة المايكرو من اللابتوب. فيه فيشة 6 رجل بتدخل في هيدر ICSP اللي على البوردة على طول، ومعاه كابل 6 رجل. السعر ده لما تضيفه كـ option في صفحة البوردة (لوحده بـ 160)", 1, 140, "FARES PCB", "https://fares-pcb.com/product/atmega32-development-board/"),
("التحكم", "USB Cable Type B (30 cm)", "كابل الـ USBasp (مش جاي معاه). بيتضاف كـ option في صفحة البوردة", 1, 15, "FARES PCB", "https://fares-pcb.com/product/atmega32-development-board/"),
("الحساسات", "MQ-5 Gas Sensor Module", "حساس Analog 1 (ADC): يكشف تسريب الغاز في المطبخ", 1, 60, "Makers Electronics", MK + "mq-5-gas-sensor-module/"),
("الحساسات", "LDR GL5537 (2 قطع)", "حساس Analog 2 (ADC): يحس بالضوء عشان إضاءة الجنينة تشتغل بالليل", 1, 5, "Makers Electronics", MK + "gl5537-photoresistor-sensor-ldr/"),
("الحساسات", "Soil Moisture Sensor", "حساس Analog 3 (ADC): يقيس رطوبة التربة عشان يقرر إمتى يري", 1, 40, "Makers Electronics", MK + "soil-moisture-sensor/"),
("الحساسات", "HC-SR505 Mini PIR Motion Sensor", "حساس Digital 1 (INT0): يكشف الحركة في الكوريدور، ويبقى إنذار سرقة في Away mode (بدل SR501 اللي خلصان)", 1, 60, "Makers Electronics", MK + "hc-sr505-mini-pir-motion-sensor-module/"),
("الحساسات", "Water Leakage Detector 5C-05", "حساس Digital 2 (INT1): يكشف تسريب المية في الحمام", 1, 110, "Makers Electronics", MK + "water-leakage-detector-sensor-5c-05/"),
("الحساسات", "Metal Push Button 16mm", "مدخل Digital (INT2): تبديل Home/Away وإسكات الإنذار", 1, 10, "Makers Electronics", MK + "metal-momentary-push-button-2-p-16mm/"),
("الاتصال", "HC-06 Bluetooth Module", "بروتوكول UART: مراقبة البيت والتحكم فيه من الموبايل", 1, 185, "Makers Electronics", MK + "hc-06-bluetooth-module/"),
("الاتصال", "CR2032 Coin Cell", "بطارية الـ DS3231 اللي على البوردة (لو مش جاية معاها)", 1, 8.5, "Makers Electronics", MK + "coin-cell-battery-cr2032-3v-lithium/"),
("العرض والمؤشرات", "LCD 2x16 + I2C Module", "عرض القراءات والحالة والتحذيرات (على نفس I2C bus)", 1, 110, "Makers Electronics", MK + "character-lcd-green-2x16-with-serial-interface-iic-i2c-module/"),
("العرض والمؤشرات", "LED 5mm (أخضر، أحمر، أزرق، أصفر، و11 أبيض)", "5 مؤشرات حالة (OK, GAS, H2O, PUMP, AWAY)، و2 لمبة كوريدور، و4 أعمدة إنارة، والباقي احتياطي", 15, 0.5, "Makers Electronics", MK + "round-led-5mm-2pin/"),
("العرض والمؤشرات", "Buzzer SFM-20B (Active 3–24V)", "إنذار صوتي للغاز والمية والسرقة", 1, 25, "Makers Electronics", MK + "sfm-20b-piezo-buzzer-alarm-3-24vdc-95db-23x12mm/"),
("Actuators", "Submersible Water Pump 5V", "Actuator: طلمبة الري من الخزان للزرع", 1, 45, "Makers Electronics", MK + "horizontal-submersible-water-pump-5v/"),
("Actuators", "SG90 Micro Servo", "Actuator: واحد يقفل محبس الغاز والتاني يقفل محبس المية (PWM من Timer1)", 2, 75, "Makers Electronics", MK + "sg90-micro-servo-180-degree/"),
("Actuators", "PVC Tube 6mm (متر)", "خرطوم الري من الطلمبة لحوض الزرع", 2, 20, "Future Electronics", "https://store.fut-electronics.com/products/pvc-tube-8mm-internal-diameter"),
("الـ Drivers", "IRLZ44Z Logic-Level MOSFET", "سويتش للأحمال: الطلمبة، ولمبة الكوريدور، وإضاءة الجنينة (PWM)", 3, 30, "Makers Electronics", MK + "irlz44z-n-channel-mosfet/"),
("الـ Drivers", "1N4007 Diode", "Flyback diode بيحمي الـ MOSFET من موتور الطلمبة", 2, 0.5, "Makers Electronics", MK + "1n4007-diode-1a-1-1v1a-1kv-do-41/"),
("الـ Drivers", "BC547 NPN Transistor", "تشغيل البازر من رجل المايكرو", 3, 0.75, "Makers Electronics", MK + "bc547-bjt-npn-transistor-45v-100ma-t/"),
("الـ Drivers", "Resistor Kit (600 قطعة)", "مقاومات الـ LEDs، والـ pull-ups، ومقسم الـ LDR، و1MΩ لحساس التسريب", 1, 95, "Makers Electronics", MK + "metal-resistor-pack-30-kinds-600/"),
("الطاقة", "Adapter 5V 2A (5.5×2.5)", "تغذية المشروع كله على 5V", 1, 60, "Makers Electronics", MK + "adapter-5v-2a-with-single-jack-5-5x2/"),
("الطاقة", "DC Jack Female + سلك", "مدخل الكهربا للبوردة (اتأكد إنه يدخل في فيشة 5.5×2.5)", 1, 6, "Makers Electronics", MK + "dc-jack-female-power-connecto/"),
("الطاقة", "Rocker Switch 17×11.6mm", "مفتاح تشغيل وإطفاء", 1, 3.75, "Makers Electronics", MK + "rocker-switch-spdt-2-position-on-off/"),
("الطاقة", "Polyester Capacitor 100nF 100V", "فلترة الضوضاء جنب الموديولات والحساسات، ومكثف حساس التسريب (بدل الـ Ceramic اللي خلصان)", 6, 1, "Makers Electronics", MK + "polyester-capacitor-100nf-100v-2/"),
("الطاقة", "Electrolytic Capacitor 470µF 25V", "تثبيت الجهد وقت حركة السيرفوهات وتشغيل الطلمبة", 3, 2, "Makers Electronics", MK + "aishi-capacitor-470uf-25v-10x13mm/"),
("التوصيل والتركيب", "Vero Board FR-4", "بوردة الـ drivers (الـ MOSFETs والبازر والتوصيلات)", 1, 22, "Makers Electronics", MK + "pcb-prototype-board-vero-board-fr-8/"),
("التوصيل والتركيب", "Pin Headers Male 40", "رجول على بوردة الـ drivers، والموديولات تتوصل بيها بأسلاك F-F (الفيميل هيدرز خلصانة فاتشالت)", 2, 6, "Makers Electronics", MK + "pin-headers-male-2-54mm-40-pin-straight-black-21mm/"),
("التوصيل والتركيب", "Terminal Block 2 Pin", "توصيل الكهربا والطلمبة والأحمال بمسمار", 4, 8.5, "Makers Electronics", MK + "terminal-block-2-pin-kf128-2-54mm/"),
("التوصيل والتركيب", "Jumper Wire 30cm F-F", "توصيل الموديولات والحساسات", 40, 0.9, "Makers Electronics", MK + "jumper-wire-30-cm-female-to-female-pin/"),
("التوصيل والتركيب", "Jumper Wire 20cm M-F", "توصيل الموديولات بالبوردة", 20, 0.75, "Makers Electronics", MK + "jumper-wire-20-cm-male-to-female-pin/"),
("التوصيل والتركيب", "Silicone Wire AWG-22 (متر)", "الأسلاك الطويلة من الحساسات للبوردة", 3, 30, "Makers Electronics", MK + "flexible-tinned-copper-silicone-wire-awg-22-1m/"),
("التوصيل والتركيب", "M3 Screw + Nut (10 قطع)", "تثبيت البوردات", 2, 6, "Makers Electronics", MK + "m3-screw-with-nut-set-10pcs/"),
("التوصيل والتركيب", "Nylon Standoff 12mm (10 قطع)", "رفع البوردات عن القاعدة", 1, 12, "Makers Electronics", MK + "nylon-standoff-pcb-spacer-12mmx3mm10/"),
]

F = "Arial"
wb = Workbook()
ws = wb.active
ws.title = "المكونات"
ws.sheet_view.rightToLeft = True
thin = Side(style="thin", color="BFBFBF")
B = Border(left=thin, right=thin, top=thin, bottom=thin)
head_fill = PatternFill("solid", fgColor="1F4E78")
band = PatternFill("solid", fgColor="F2F6FA")

ws["A1"] = "تكلفة مكونات مشروع البيت الذكي (ATmega32)"
ws["A1"].font = Font(name=F, size=16, bold=True, color="1F4E78")
ws["A2"] = "الأسعار من مواقع المحلات يوم 20 نوفمبر 2026، بالجنيه المصري ومن غير الشحن. تكلفة المجسم (MDF وأكريليك وليزر) مش محسوبة."
ws["A2"].font = Font(name=F, size=10, italic=True, color="595959")

hdr = ["#", "القسم", "المكون", "وظيفته في المشروع", "الكمية", "سعر الوحدة (ج.م)", "الإجمالي (ج.م)", "المحل", "اللينك"]
HR = 4
for c, h in enumerate(hdr, 1):
    cell = ws.cell(HR, c, h)
    cell.font = Font(name=F, bold=True, color="FFFFFF")
    cell.fill = head_fill
    cell.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True)
    cell.border = B

r0 = HR + 1
for i, (cat, name, role, q, p, shop, url) in enumerate(rows):
    r = r0 + i
    vals = [i + 1, cat, name, role, q, p, f"=E{r}*F{r}", shop, "افتح اللينك"]
    for c, v in enumerate(vals, 1):
        cell = ws.cell(r, c, v)
        cell.font = Font(name=F, size=10)
        cell.border = B
        cell.alignment = Alignment(vertical="center", wrap_text=(c in (3, 4)),
                                   horizontal="center" if c in (1, 5) else None)
        if i % 2:
            cell.fill = band
    ws.cell(r, 5).font = Font(name=F, size=10, color="0000FF")
    ws.cell(r, 6).font = Font(name=F, size=10, color="0000FF")
    ws.cell(r, 6).number_format = "#,##0.00"
    ws.cell(r, 7).number_format = "#,##0.00"
    lk = ws.cell(r, 9)
    if url: lk.hyperlink = url
    else: lk.value = "—"
    lk.font = Font(name=F, size=10, color="0563C1", underline="single")

rl = r0 + len(rows) - 1
tr = rl + 1
ws.cell(tr, 3, "الإجمالي")
ws.cell(tr, 7, f"=SUM(G{r0}:G{rl})")
ws.cell(tr, 7).number_format = "#,##0.00"
for c in range(1, 10):
    ws.cell(tr, c).fill = PatternFill("solid", fgColor="DDEBF7")
    ws.cell(tr, c).border = B
    ws.cell(tr, c).font = Font(name=F, bold=True, size=11)

s = tr + 2
ws.cell(s, 3, "الإجمالي حسب المحل").font = Font(name=F, bold=True, size=12, color="1F4E78")
ws.cell(s, 5, "عدد الأصناف").font = Font(name=F, bold=True, size=10)
ws.cell(s, 7, "الإجمالي (ج.م)").font = Font(name=F, bold=True, size=10)
for j, shop in enumerate(["FARES PCB", "Makers Electronics", "Future Electronics"]):
    rr = s + 1 + j
    ws.cell(rr, 3, shop).font = Font(name=F, size=10)
    ws.cell(rr, 5, f"=COUNTIF($H${r0}:$H${rl},C{rr})").font = Font(name=F, size=10)
    ws.cell(rr, 5).alignment = Alignment(horizontal="center")
    ws.cell(rr, 7, f"=SUMIF($H${r0}:$H${rl},C{rr},$G${r0}:$G${rl})").font = Font(name=F, size=10)
    ws.cell(rr, 7).number_format = "#,##0.00"

n = s + 5
ws.cell(n, 3, "ملاحظات").font = Font(name=F, bold=True, size=12, color="1F4E78")
notes = [
    "الأرقام الزرقا (الكمية والسعر) بتتعدل، والإجماليات بتتحسب لوحدها.",
    "حساس التسريب 5C-05: وصّله على INT1 بـ pull-up خارجي 1MΩ ومكثف 100nF للأرض.",
    "الـ adapter 5.5×2.5 والفيشة الفيميل 5.5×2.1: جرّبهم مع بعض في المحل.",
    "البروتوكولين المطلوبين: UART (HC-06) و I2C (DS3231 + EEPROM اللي على البوردة + الـ LCD).",
    "البوردة رجول PD0/PD1 متوصلة بشريحة الـ USB: افصل الـ HC-06 وأنت بتستخدم الـ USB Serial.",
    "البوردة شغالة بكريستالة 16MHz: UBRR = 103 لـ 9600 baud، وOCR0 = 249 لـ 1ms، وICR1 = 39999 للسيرفو، وTWBR = 72 لـ I2C 100kHz.",
    "الـ EEPROM اللي على البوردة (24C08) بيخلي تسجيل آخر الأحداث سهل، وهو جهاز I2C تالت على نفس الـ bus.",
]
for k, t in enumerate(notes):
    ws.cell(n + 1 + k, 3, "• " + t).font = Font(name=F, size=10)

widths = [5, 18, 34, 58, 8, 14, 14, 20, 14]
for c, w in enumerate(widths, 1):
    ws.column_dimensions[get_column_letter(c)].width = w
ws.row_dimensions[HR].height = 30
ws.freeze_panes = f"A{r0}"
ws.auto_filter.ref = f"A{HR}:I{rl}"
ws.page_setup.orientation = "landscape"
ws.sheet_properties.pageSetUpPr.fitToPage = True
ws.page_setup.fitToWidth = 1
ws.page_setup.fitToHeight = 0

out = r"C:\Users\hakim\Desktop\smart-home-model\تكلفة_المكونات.xlsx"
wb.calculation.fullCalcOnLoad = True
wb.save(out)
print("saved", len(rows), "rows")
