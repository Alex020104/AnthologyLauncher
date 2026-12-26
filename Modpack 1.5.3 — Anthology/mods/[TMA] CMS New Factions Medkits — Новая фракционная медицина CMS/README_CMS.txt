Новые фракционные CMS

Требования: Anomaly 1.5.3 + Modded Exes (DLTX), FDDA/FDDA Redone для анимаций.
Лечение частей тела: установленная BHS Reworked. Без BHS действуют обычные эффекты предмета.
CMS-аддоны независимы друг от друга и от New Factions Medkits; могут работать вместе.
Иконки заново отрендерены из моделей в Blender; атласы DDS RGBA32 без сжатия с потерями.
Обычные фракционные аптечки имеют наклон по образцу ui_icon_equipment; CMS — объёмный ракурс с видимой эмблемой.
Размер каждого CMS в инвентаре: 2x1 клетки (область иконки 100x50 пикселей).
Исходные модели и текстуры сохранены. Новые CMS используют отдельные секции.
Доли BHS считаются от maxhp без округления. Временное здоровье сначала заполняется,
затем заданная постоянная доля переводится из временного здоровья в постоянное.

Секции для спавнера:
cms_monolith: CMS «Монолит»
cms_sin: CMS «Грех»
cms_isg: CMS ИИГ
cms_duty: CMS «Долг»
cms_freedom: CMS «Свобода»
cms_merc: CMS наёмников
cms_military: CMS военных
cms_csky: CMS «Чистое небо»
cms_ecolog: CMS учёных

Распространение: дополнительные позиции у торговцев и фракционный лут с NPC.
Исходные аптечки не заменяются. Новые торговые запасы появятся при обновлении ассортимента.
Лут применяется к новым спискам добычи; ранее сгенерированные предметы не подменяются.
Цены, количество применений и обычные эффекты взяты из соответствующих аптечек сборки.
Специальные скриптовые побочные эффекты facmeds_effect_* не перенесены.
Проверка в игре: спавн, применение каждого CMS, завершение анимации, сохранение/загрузка.

Оригинал CMS: Lassie / EFT Medical - CMS KIT Animation
https://www.moddb.com/mods/stalker-anomaly/addons/eft-medical-cms-kit-animation
Модели и анимации: Escape from Tarkov; адаптация: Lassie.
Стили фракций и исходные иконки: установленный New Factions Medkits.

Постоянное лечение головы: обычный/армейский 0; научный/учёных 1/2;
Монолит/Грех/ИИГ 100%; Долг/Свобода/наёмники/военные/Чистое небо 0.
Временное лечение головы: обычный/армейский 1/3; все остальные CMS 100%.

Проверено локально: Lua 5.1, XML/LTX, ресурсы, 432 проверки на реальной функции BHS.
Проверки запуска игры, анимации в игре и сохранения/загрузки требуют ручного прогона.

Новые модели: gamedata/meshes/dynamics/tma_cms_factions (HUD, world и LOD).
Новые цветовые DDS: gamedata/textures/item/tma_cms_factions, 2048x2048 с mip-уровнями.
Бампы и анимации исходные, их содержимое не менялось.
Текстуры созданы встроенным imagegen по CMS UV-атласу и стилям New Factions Medkits.
Промпты сохранены в source_assets/texture_prompts.json; иконки — рендеры Blender 5.1.

Распространение CMS через DLTX обновлено 11.10.2026:
Торговые тиры, количество и вероятность наличия скопированы с соответствующих аптечек активного профиля Anthology.
Лут с NPC: 80% вероятности соответствующей обычной аптечки для той же группировки и ранга.
Для Свободы сохранён тир 3; CMS Греха использует существующего торговца trade_greh, тир 1.
Новые запасы появятся при обновлении ассортимента торговцев; уже сгенерированный лут не изменяется.

cms_csky:
  trade_csky_spore: supplies_1, supplies_2, supplies_3, supplies_4, supplies_5

cms_duty:
  trade_duty: supplies_4, supplies_5

cms_ecolog:
  trade_ecolog_hermann: supplies_1, supplies_2, supplies_3, supplies_4, supplies_5
  trade_ecolog_sakharov: supplies_1, supplies_2, supplies_3, supplies_4, supplies_5

cms_isg:
  trade_isg: supplies_1, supplies_2, supplies_3, supplies_4, supplies_5
  trade_isg_light: supplies_1, supplies_2, supplies_3
  trade_isg_mission: supplies_1, supplies_2, supplies_3, supplies_4, supplies_5

cms_merc:
  trade_mercenary: supplies_4, supplies_5
  trade_mercenary_meeker: supplies_1, supplies_2

cms_military:
  trade_military_esc: supplies_1, supplies_2, supplies_3, supplies_4, supplies_5

cms_monolith:
  trade_monolith: supplies_1, supplies_2, supplies_3, supplies_4, supplies_5
  trade_monolith_basic: supplies_1, supplies_2, supplies_3, supplies_4

cms_freedom:
  trade_freedom: supplies_3, supplies_4, supplies_5

cms_sin:
  trade_greh: supplies_1, supplies_2, supplies_3, supplies_4

Проверено: установленные DLTX каждого CMS-аддона отдельно и вместе; DDS с точным сохранением RGBA.
Повторная проверка BHS: 4011 утверждений на обработчике BHS Reworked, 13 исходных регистраций и 12 CMS.
