# UlpanIR: главный сегмент и блоки лендинга (для Base44)

Дата: 29.11.2026. Методика — AJTBD / Next Move Theory (Замесин), по канону
`/Users/dontsov/CODE/Next-Move-Theory-Canon-and-Skills` (communication.md, consideration-activators.md,
segmentation.md, behaviour-change.md §8, §10). Предыдущий разбор — `ajtbd_segments.md` (по памяти).

> ⚠️ **Все числа — гипотезы, сгенерированные LLM, с путём проверки.** Проверить до решений с деньгами.
> ⚠️ **Весь текст сгенерирован LLM и может содержать ошибки.** Для дорогих решений нужны интервью и замеры.
> ⚠️ **Статус ценности — гипотеза.** Пульта в железе ещё нет, интервью не было. Лендинг ниже — **тест спроса**
> (лист ожидания), а не масштабирование доказанной ценности. Места, где нужен замер или решение владельца,
> помечены `[ЗАМЕРИТЬ]` / `[РЕШИТЬ]` — до публикации их заполнить или убрать.

Решения владельца (29.11.2026): цель лендинга — лист ожидания Kickstarter; английский, глобально;
настройка кодов — вручную на странице; учитель сам не настраивает — просит ученика или студента.
Решения 29.11.2026, второй круг: цена $40, early-bird $30, гарантия возврата; бренды на лендинге — «работает»;
настройка — 1 минута, проектор выбирается из списка на странице настройки (списка пока нет — его надо
добавить на страницу); кнопка B — на выбор, в том числе для второго устройства в классе.

---

## 1. Кому нужен брелок — карта сегментов

Сегменты сгруппированы по одной и той же основной работе и критериям успеха, а не по профессии.

| Сегмент | Основная работа | Деньги / доступность | Вердикт |
|---|---|---|---|
| **S1. Преподаватель в классе, где пульт не его** (школа, вуз, ульпан, языковая школа, замены) | включить проектор сразу, как вошёл, не ища пульт | платит сам $20–30; группы учителей в соцсетях; Kickstarter им не родной | ✅ **фокус** |
| S2. Школьный айтишник / AV | чтобы учителя включали сами и пульты не пропадали | £800/год на пульты в одной школе; закупка по карте или процедуре | ⚠️ позже — «пакет на кафедру» из S1 |
| S3. Мейкеры, умный дом | дискретные коды вкл/выкл в кармане без хаба | уже делают это руками (Home Assistant, Hackaday) | ⚠️ ранние бэкеры Kickstarter, не герой лендинга |
| S4. Моторизованный экран, домашний кинотеатр | поднять / опустить экран | замена пульта Elite $67–97 | ❌ Elite и Da-Lite — не NEC |
| S5. Хозяева Airbnb, ТВ | пульт не пропадает у гостей | запасной пульт < $8 | ❌ дешёвая замена |
| S6. Пожилые | ТВ без путаницы | нужен другой корпус и протоколы | ❌ не наш продукт |

### Фокус: S1 — преподаватель в классе, где пульт не его

**Портрет.** Преподаватель приходит в класс за пару минут до начала. Проектор висит под потолком,
пульта на месте нет: его унесли в соседний кабинет, заперли или он сломан. Преподаватель встаёт на стул,
ищет кнопку на корпусе или звонит в IT, а группа ждёт.

Причинные признаки (по ним же квалифицируем лиды в форме):
- **Ведёт занятия в комнате с потолочным проектором, пульт от которого общий, потерян или заперт.** Это
  и есть триггер: проблема повторяется каждое занятие.
- **Ходит по разным аудиториям или работает в чужих классах** (вуз, ульпан, языковая школа, замены).
  Пульт кабинета никогда не «его». Личный пульт на ключах решает задачу сразу для всех комнат с одной моделью.
- **Проектор — Epson, BenQ, Optoma, Acer, ViewSonic, NEC, Hitachi/Maxell, Casio, Canon, InFocus или
  Vivitek.** Только тогда мы можем выполнить работу: у Sony и Panasonic не NEC.
- **Рядом есть ученик или коллега, который настроит пульт за пару минут.** Это снимает главный барьер,
  ручной ввод кода.

**Основная работа (Core Job).** Когда я вхожу в класс за 2–5 минут до занятия, а пульта нет на месте,
хочу включить проектор с первого нажатия и не просить никого о помощи. Критерии успеха: одно нажатие,
не встаю на стул, никому не звоню, пульт всегда при мне. Цель — начать вовремя и не терять внимание группы.

**Большая работа (Big Job).** Провести занятие по плану и выглядеть перед группой уверенно, а не беспомощно.

**Знакомость работы — класс 1.** Включать проектор пультом все умеют, новое только одно: пульт личный и
висит на ключах. Поэтому текст начинается с основной работы и её критериев, а большая работа его
подкрепляет (behaviour-change §10).

**Оценка по пяти факторам**

| Фактор | Оценка | Почему |
|---|---|---|
| Заметная добавленная ценность | средняя–сильная | одно нажатие вместо поиска пульта, стула, звонка в IT |
| Спрос, который можем создать | средняя | группы учителей в соцсетях и учительские блогеры; Kickstarter учителям не родной |
| Маржа на штуку | средняя | цена $40 (early-bird $30) при ориентире замены пульта $13–80; себестоимость `[ЗАМЕРИТЬ]` |
| Размер × готовность сменить | слабая–средняя | SAM ≈ 0,5 млн комнат (≈ $10 млн) в США, Англии и Израиле; рынок проекторов в школах падает (−46 % по стоимости к 2029 году) |
| Барьер (закон / невозможная технология) | пройден | |

**Вердикт: NARROW.** Сегмент реальный, но небольшой и сокращается. Брать его на тест спроса, а не
закладывать на него большие продажи. Голоса самих учителей в источниках почти нет: жалобы на пропажу
пультов пишут айтишники. Поэтому риск №1 — что учитель готов платить сам.

### Главные риски и самая дешёвая проверка

1. **Учитель сам заплатит $30–40 за личный пульт** — это выше обычной замены ($13–35) → реклама на
   учительские группы, ведущая на этот лендинг; порог успеха `[РЕШИТЬ]`, например ≥ 5 % посетителей
   оставили email и бренд проектора.
2. **Коды из открытой базы работают на реальных проекторах** → проверить 5 брендов (Epson, BenQ,
   Optoma, Acer, ViewSonic) в школе или ульпане до Kickstarter. Сейчас коды взяты только из базы Flipper-IRDB.
3. **Ученик настроит пульт за 1 минуту без подсказок** → дать трём ученикам или студентам брелок и
   ссылку, засечь время. Предпосылка: на странице настройки есть выбор проектора из списка.

---

## 2. Однострочник (везде одинаковый)

**UlpanIR is a keychain remote that turns your classroom projector on and off with one press — so you never hunt
for the room remote again.**

---

## 3. Блоки лендинга — готовый текст (английский)

Порядок блоков — канонический: лендинг ведёт посетителя от «это моя ситуация» до первого шага
(communication.md §8). Под каждым блоком курсивом — зачем он нужен; это не публикуется.

### Блок 1. Hero

**Headline:** Your own projector remote. On your keys.

**Subheadline:** UlpanIR is a two-button keychain remote that turns the classroom projector on and off with one
press. No hunting for the room remote, no standing on a chair, no calling IT while the class waits.

**CTA button:** Join the waitlist
**Under the button:** $30 early-bird instead of $40 on Kickstarter launch day. One email, no spam.

**Visual:** a hand with a keyring pressing the button; behind it, a projector screen already lit up in front of a class.

*Однострочник + большая работа («класс ждёт»). Картинка показывает результат (состояние B), а не плату.*

### Блок 2. What it does for you

**Heading:** Start every lesson on time

- **Turn the projector on the moment you walk in.** One press on your keys, from the doorway.
- **Turn it off when you leave.** Press twice, just like the original remote, so the lamp doesn't burn all afternoon.
- **Second button — your choice.** Blank the screen while you explain, freeze the slide, switch input, or run
  another infrared device in the room. A student sets it once.

*Основные работы вместе с большой работой, которой они служат.*

### Блок 3. Sound familiar?

**Heading:** The remote is never where you need it

- You walk in two minutes before class. The remote is gone: another room, a locked drawer, a student's pocket.
- You teach in different rooms every day, and none of them has a remote that's yours.
- You end up on a chair, searching the bottom of a ceiling projector for the power button.
- Or you call IT and wait, while 30 people watch you wait.

*Посетитель узнаёт свою ситуацию и триггер. Формулировки взяты из жалоб: «go missing», «disappear into
other rooms», «a stick for the on button».*

### Блок 4. What changes — in numbers

**Heading:** What you get

| | Before | With UlpanIR |
|---|---|---|
| Turning the projector on | find the remote, or climb, or call IT | **1 press** on your keys |
| Rooms covered | one remote per room, shared by everyone | **every room with the same projector brand** — Epson uses one power code across 16+ models |
| Setup | — | **once, 1 minute**: pick your projector from a list in a web page; no app, no account, no Wi-Fi |
| Price | replacement remote that gets lost again | **$40**, early-bird **$30**; full refund if it doesn't work with your projector |
| Battery | AAA pair in a remote that walks away | **standard CR2032 coin cell**; the remote draws no power between presses `[ЗАМЕРИТЬ срок службы]` |
| Size | full-size remote | **keychain size** `[ЗАМЕРИТЬ мм]` |

*Ценность в конкретных критериях, без прилагательных. Пока чисел нет, оставить пометки и не публиковать.*

### Блок 5. How it works

**Heading:** Set up once. Use every day.

1. **Ask any student.** They open the UlpanIR setup page in Chrome or Edge on a computer and hold both buttons on
   the remote for 4 seconds.
2. **They pick your projector from the list.** Brand, then model.
3. **Save.** One minute, done. Button A turns your projector on, button B does what you chose.

**Small print:** Setup works in Chrome and Edge (Windows, macOS, Android, Linux). Not in Safari or on iPhone —
use any laptop for those two minutes.

*Возможности здесь — доказательство, а не главное сообщение. «Ask any student» снимает страх «я не разберусь»
(решение владельца). Ограничение Safari названо сразу: это реальный барьер, скрывать его нельзя.
Шаг 2 требует списка «бренд → модель → код» на странице настройки — сейчас коды вводятся вручную.
Без списка обещание «1 минута» не выполняется (communication.md §9).*

### Блок 6. Will it work with my projector? (интерактивный блок)

**Heading:** Check your projector in 5 seconds

**Control:** выпадающий список брендов → результат.

| Brand | Result shown to visitor |
|---|---|
| Epson | ✅ Works. One code covers most Epson projectors (EB-, PowerLite, Home Cinema series). |
| BenQ | ✅ Works. Separate ON and OFF codes, so no double press. |
| Optoma | ✅ Works. Optoma has 2–3 code variants; your student can test each in one click. |
| Acer | ✅ Works. 2 code variants. |
| ViewSonic | ✅ Works. The code depends on the series. |
| NEC | ✅ Works. Separate ON and STANDBY codes. |
| Hitachi / Maxell, Casio, Canon, InFocus, Vivitek, Promethean, Dell | ✅ Works (code from public databases). |
| Sony, Panasonic, Sharp, Samsung | ❌ Not yet: these use a different infrared signal. |
| Other / not sure | Tell us the model below and we'll check it for you. |

**Under the result:** Want us to confirm your exact model? Leave your email and the model on the sticker.

*Это вкус момента «ага» прямо на лендинге и одновременно лид-магнит для работы, предшествующей покупке
(«подойдёт ли мне?»). Источник кодов — Flipper-IRDB (лицензия CC0). Решение владельца: пока писать
«работает». На железе коды не проверены — риск закрывает гарантия возврата.*

### Блок 7. Why the usual fixes don't work

**Heading:** Schools have tried everything

- **Engraving room numbers, gluing remotes to blocks of wood, locking them to the wall.** They still go missing.
- **A universal remote.** 40 buttons, a code-search ritual, and Epson doesn't certify any third-party universal remote.
- **A phone app.** iPhones have no infrared, so you need an extra dongle.
- **A wall control panel.** Great, but it costs hundreds per room and needs an installer.

**The difference:** a remote on *your* keys doesn't belong to the room, so nobody walks off with it.

*Отключает текущее решение на реальных проблемах. Пятый компонент активаторов выбора. Источники в конце.*

### Блок 8. "What if…?"

**Heading:** Questions teachers ask

- **"I'm not techy."** You don't have to be. Any student can set it up in one minute, once: pick your projector
  from a list.
- **"What if it doesn't work with my projector?"** Check above before you buy. And if it still doesn't work,
  we'll refund you in full within 30 days.
- **"Won't it get lost like the others?"** It lives on your keys, not on the desk. When schools gave each teacher
  a personal remote, people looked after them.
- **"Can students mess with it?"** It's in your pocket. To change its codes you need the remote in hand and
  4 seconds of holding both buttons.
- **"Does it need Wi-Fi, an app or an account?"** No. The remote talks only to the projector. The setup page is
  used once and then closed.
- **"Why do I press twice to switch off?"** Most projectors ask for a second press to confirm. Same as the
  original remote. (BenQ and NEC have a direct OFF code, so one press is enough.)
- **"What about the battery?"** A standard CR2032 from any shop. `[ЗАМЕРИТЬ: срок службы]`

*Каждый страх назван и показан как предотвращённый или неважный. Страхи о самой задаче (не включится)
отделены от страхов о нашем решении (настройка, батарейка).*

### Блок 9. The result

**Heading:** The bell rings. You're already teaching.

You walk in, press once on your keys, and the screen is warming up before your bag hits the chair. The first slide is
on the wall while the class is still settling. Nobody saw you climb on a chair, and nobody had to call IT.

**Founder story:** "In my Hebrew class, the teacher switched the projector on by poking its button with a stick.
Every lesson. As an engineer, it physically hurt to watch. So I built a remote that lives on her keys."

*Напоминание о большой работе и конкретная история: она сразу несёт ценность, снимает страх и отключает
старый способ (consideration-activators §6).*

### Блок 10. Join the waitlist (CTA)

**Heading:** Be first when UlpanIR launches on Kickstarter

**Form:**
- Email (required)
- I am a… Teacher / Lecturer / School IT / Other (required)
- Projector brand (required) · model from the sticker (optional)
- [ ] I'd want a pack for my department (3–5 remotes)

**Button:** Join the waitlist
**Under the button:** $30 early-bird price instead of $40 on launch day. Full refund if it doesn't work
with your projector. We'll also check your projector model.

**After submit:** "You're on the list. Know a colleague who keeps losing the remote? Send them this page."

*Названный продукт и первый шаг ценой в один email. Поля «роль» и «бренд» — это причинные признаки
сегмента: они сразу отделяют S1 от S2 и показывают, поддерживается ли проектор. Галочка «пакет на
кафедру» — дешёвая проверка спроса S2. Экран после отправки запускает сарафан между коллегами.*

### Блок 11. FAQ (короткий)

- **When does it ship?** `[РЕШИТЬ]` We'll announce the date on Kickstarter launch day.
- **How many buttons?** Two: A (usually power on) and B — your choice: power off, blank, freeze, input, or another
  infrared device in the room.
- **How much?** $40. Early-bird on Kickstarter: $30.
- **What if it doesn't work?** Full refund within 30 days.
- **Does it work in every room?** In every room with a projector that uses the same code — usually the whole
  building, because schools tend to buy one brand.
- **Is it open source?** Yes — firmware and setup page are on GitHub. `[РЕШИТЬ: упоминать ли]`

Кнопка CTA повторяется на каждом экране: после блоков 1, 4, 6 и 9.

---

## 4. Промпт для Base44

Вставить в чат нового приложения Base44:

```
Build a one-page marketing landing for "UlpanIR" — a two-button keychain infrared remote that turns a classroom
projector on and off. Audience: teachers and lecturers. Language: English. Goal: collect a Kickstarter waitlist.

Style: clean, friendly, classroom feel; large readable type; mobile-first; one accent color; sticky
"Join the waitlist" button on mobile. No login for visitors.

Sections in this exact order, with the exact copy I paste below:
1 Hero, 2 What it does, 3 Sound familiar, 4 What you get (before/after table), 5 How it works (3 steps),
6 "Check your projector" interactive block, 7 Why the usual fixes don't work, 8 Questions teachers ask (accordion),
9 The result + founder quote, 10 Waitlist form, 11 FAQ (accordion). Repeat the CTA button after sections 1, 4, 6, 9.

Section 6: a dropdown of brands. Store brands in an entity "ProjectorBrand" (name, status: works | not_yet | unknown,
message). On select, show the message with a ✅ or ❌ icon, then a link "Confirm my exact model" that scrolls to the form
and pre-fills the brand.

Section 10: entity "WaitlistSignup" (email required, role: Teacher|Lecturer|School IT|Other required,
projector_brand required, projector_model optional, department_pack boolean, created_at). Validate email.
After submit show: "You're on the list. Know a colleague who keeps losing the remote? Send them this page." with a
copy-link button. Add basic analytics events: cta_click, brand_checked (with brand), signup.

Footer: link "Setup page" → https://dontsovcmc.github.io/UlpanIR/ , link to GitHub repo.
SEO: title "UlpanIR — your own projector remote, on your keys"; meta description = the hero subheadline.
```

Затем вставить текст блоков из раздела 3 без курсивных пояснений и строк с `[ЗАМЕРИТЬ]` / `[РЕШИТЬ]`.

---

## 5. Реклама и каналы (стартовый набор для теста)

| Формула | Текст |
|---|---|
| Основная работа ради большой | Start class on time — turn the projector on from your keys. |
| Работа + ценность | One press. Projector on. No room remote needed. |
| Триггер → работа | Remote missing again? Put your own on your keys. |
| Ориентирующая работа | Does your classroom projector work with a keychain remote? Check in 5 seconds. |
| Результат (состояние B) | Bell rings. Slide's already up. |
| Микро-работа | Pick your projector brand → see if it works. |
| Проблема текущего способа → работа | Tired of standing on a chair to find the power button? |

| Канал | Момент | Первый шаг | Метрика |
|---|---|---|---|
| Учительские группы в Facebook и r/Teachers, r/ESL_Teachers | начало семестра, «пульт опять пропал» | проверка бренда на лендинге | % email из визитов |
| Учительские блогеры TikTok / Instagram (classroom hacks) | ролик «как я включаю проектор» | ссылка на лендинг | переходы, email |
| Ульпаны и языковые школы Израиля (свой ульпан — первый) | живой показ в классе | брелок в руки преподавателю | сколько попросили себе |
| Мейкеры: Hackaday, форум Home Assistant | пост о проекте с открытым кодом | лист ожидания | ранние бэкеры |
| Школьные айтишники: EduGeek, r/k12sysadmin | после волны пропаж | «пакет на кафедру» | галочки department pack |

**Сарафан.** Ученик, который настраивал пульт, и коллеги в учительской видят его в деле. После
регистрации — экран «пришлите коллеге». На Kickstarter — уровень «3 пульта для кафедры».

---

## Источники

- Жалобы школьных IT на пропажу пультов: [EduGeek 179564](https://www.edugeek.net/forums/topic/179564-how-to-prevent-the-loss-of-projector-remotes-from-classrooms/),
  [EduGeek 174889](https://www.edugeek.net/forums/topic/174889-projector-remotes-going-missing-from-room/),
  [EduGeek 199362](https://www.edugeek.net/forums/how-do-you-do/199362-how-prevent-loss-projector-remotes-classrooms.html),
  [EduGeek 62742](https://www.edugeek.net/forums/av-multimedia-related/62742-projector-remote-control-security.html)
  (цитаты получены из выдачи поисковика: сайт отдал 403, открыть вручную до публикации).
- Epson не сертифицирует универсальные пульты: [Epson FAQ](https://epson.com/faq/SPT_V11H335120~faq-150425).
- Выключение двойным нажатием: [Epson](https://files.support.epson.com/docid/cpd5/cpd59747/source/basic_use/tasks/projector_turn_off_blue_power_light.html),
  [BenQ](https://www.manualslib.com/manual/1040667/Benq-Mh741.html?page=44), [Optoma](https://www.manualslib.com/manual/2913865/Optoma-Zu920t.html?page=26).
- Коды по брендам: [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) (CC0-1.0), сверка Epson —
  [probonopd/irdb](https://github.com/probonopd/irdb).
- Цены замены: [Target, Anderic](https://www.target.com/p/anderic-substitute-for-epson-150015001-projector-remote-control-rr3720/-/A-1012346618),
  [CDW, Epson](https://cdw.com/product/epson-remote-control/5458614), [plus.parts, Optoma BR-3079N](https://plus.parts/en/optoma-x341-br-3079n-br3079n-remote-control-pprem091/),
  [Extron MLC Plus 50](https://www.northamber.com/audio-visual/connectivity-control/control-solutions/extron-mlc-plus-50-black-white).
- Рынок: [Futuresource 2025 — проекция −46 % к 2029](https://futuresource-consulting.com/the-source/industry-pulse/education-display-market-holds-steady-as-led-growth-offsets-global-sector-strain),
  [NCES — учителя США](https://nces.ed.gov/fastfacts/display.asp?id=372), [DfE — Англия](https://explore-education-statistics.service.gov.uk/find-statistics/school-workforce-in-england/2024),
  [Globes — Израиль](https://en.globes.co.il/en/article-1001520272), [TCF Q1 2026 — Kickstarter](https://www.tcf.team/blog/q1-2026-crowdfunding-report).
- Аналоги: [iRBeacon](https://indiegogo.com/at/irb), [Silicon Chip IR keyfob](https://www.siliconchip.com.au/Issue/PE/2026/January/NFC+Programmable+IR+Remote+Control+Keyfob),
  [DonorsChoose — учителя собирают на пульты для презентаций](https://donorschoose.org/project/empowering-engagement-wireless-clickers/9215005).
