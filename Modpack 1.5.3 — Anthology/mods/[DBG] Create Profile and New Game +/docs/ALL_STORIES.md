# Все обнаруженные сюжетные семейства — 0.4.0

Проверка исходников. Ни один сюжет здесь не помечен как пройденный после импорта. Числа считают записи из источников, включая перекрытия. Строки «Прочие задания» оставлены отдельно, чтобы ни один файл не потерялся за общим названием.

Связь с файлами сцен установлена по общим infoportions; общие файлы могут относиться к нескольким сюжетам. Связи, построенные только скриптами, требуют отдельного разбора. Полные пути, хеши, функции и места хранения состояния: `validation/all-story-audit.json`.

Для всех семейств: стандартные задачи и зависимости переносятся по правилам аддона. В 0.4.0 добавлены наблюдавшиеся `sr_idle` / `sr_timer`, их активный этап и прошедшее время. Остальные схемы, частные кеши и NPC-сцены автоматически не поддерживаются.

| Семейство | Записи задач | Связанные файлы логики | Файлы с таймерами | Другие схемы в связанных файлах |
|---|---:|---:|---:|---|
| Duty Expansion / Анна | 9 | 0 | 0 | — |
| Hidden Threat | 9 | 67 | 16 | `death`, `heli_soc_move`, `hit`, `meet`, `mob_home`, `ph_button`, `remark`, `sr_particle`, `sr_psy_antenna`, `walker` |
| LTTZ: DP | 1 | 3 | 2 | `sr_crow_spawner` |
| LTTZ: HB | 42 | 20 | 0 | — |
| Passive Income | 16 | 0 | 0 | — |
| Redemption | 6 | 6 | 1 | `beh`, `meet`, `wounded` |
| STORYLINES: Последний Рассвет / Операция Монолит | 22 | 3 | 0 | `beh`, `meet`, `walker` |
| Spectrum: процедурные задания | 5 | 0 | 0 | — |
| WTF / IGI | 0 | 0 | 0 | — |
| Western Goods | 9 | 0 | 0 | — |
| iTheon Quest Pack | 23 | 11 | 6 | `ph_button`, `ph_door`, `ph_idle`, `sr_psy_antenna` |
| Атрибут | 104 | 477 | 181 | `animpoint`, `companion`, `danger`, `death`, `heli_move`, `hit`, `meet`, `mob_death`, `mob_walker`, `move`, `ph_button`, `ph_door` … |
| Долина Шорохов / SAD | 36 | 99 | 48 | `animpoint`, `beh`, `combat`, `companion`, `danger`, `death`, `hit`, `meet`, `mob_home`, `mob_jump`, `mob_walker`, `patrol` … |
| Живая легенда | 52 | 60 | 14 | `animpoint`, `heli_soc_move`, `meet`, `mob_home`, `ph_button`, `sr_crow_spawner`, `sr_particle`, `sr_psy_antenna`, `walker` |
| Забытый отряд / WIZ | 43 | 47 | 17 | `animpoint`, `beh`, `combat`, `death`, `meet`, `mob_death`, `mob_home`, `ph_button`, `ph_door`, `ph_idle`, `remark`, `sr_cutscene` … |
| Задания SGM | 162 | 426 | 33 | `animpoint`, `danger`, `death`, `hit`, `meet`, `mob_home`, `mob_move`, `mob_walker`, `move`, `ph_idle`, `remark`, `sr_cutscene` … |
| Зов Припяти | 97 | 475 | 242 | `animpoint`, `beh`, `camper`, `combat`, `companion`, `danger`, `death`, `heli_cop_move`, `heli_move`, `hit`, `meet`, `mob_death` … |
| История на Радаре / AZ | 92 | 285 | 75 | `animpoint`, `camper`, `companion`, `death`, `heli_move`, `hit`, `meet`, `mob_death`, `mob_home`, `mob_walker`, `move`, `ph_button` … |
| Охотники за артефактами | 81 | 0 | 0 | — |
| Послесвечение | 20 | 16 | 7 | `animpoint`, `beh`, `camper`, `meet`, `smartcover`, `sr_crow_spawner`, `walker` |
| Пространственная Аномалия | 87 | 246 | 114 | `animpoint`, `beh`, `camper`, `death`, `hit`, `meet`, `mob_death`, `mob_home`, `mob_trade`, `mob_trader`, `mob_walker`, `move` … |
| Прочие задания: [DBG] Kristiano Fixes ALL IN ONE | 0 | 0 | 0 | — |
| Прочие задания: [QUE] Mugging Squads — Рандомные засады | 0 | 0 | 0 | — |
| Прочие задания: [QUE] QuickQK Task Status Tool Anthology — Принудительное завершение заданий от Kristiano | 0 | 0 | 0 | — |
| Прочие задания: [QUE] iTheon PDA Taskboard — Задания через ПДА | 0 | 0 | 0 | — |
| Прочие задания: task_manager | 78 | 0 | 0 | — |
| Прочие задания: tm_agroprom | 34 | 0 | 0 | — |
| Прочие задания: tm_agroprom_dynamic | 9 | 0 | 0 | — |
| Прочие задания: tm_agroprom_underground | 1 | 0 | 0 | — |
| Прочие задания: tm_anomles_dynamic | 3 | 0 | 0 | — |
| Прочие задания: tm_anthology | 10 | 0 | 0 | — |
| Прочие задания: tm_anthology_dynamic | 317 | 0 | 0 | — |
| Прочие задания: tm_bar | 41 | 2 | 0 | — |
| Прочие задания: tm_bar_dynamic | 13 | 0 | 0 | — |
| Прочие задания: tm_cyti_dynamic | 12 | 0 | 0 | — |
| Прочие задания: tm_darkscape | 19 | 0 | 0 | — |
| Прочие задания: tm_darkvalley | 36 | 3 | 1 | `beh`, `meet` |
| Прочие задания: tm_darkvalley_dynamic | 10 | 1 | 1 | `beh`, `meet` |
| Прочие задания: tm_dead_city_lost_alpha | 5 | 0 | 0 | — |
| Прочие задания: tm_deadcity | 30 | 1 | 1 | `beh`, `meet` |
| Прочие задания: tm_deadcity_dynamic | 12 | 0 | 0 | — |
| Прочие задания: tm_dynamic | 135 | 9 | 9 | `beh`, `meet` |
| Прочие задания: tm_east bar_dynamic | 12 | 0 | 0 | — |
| Прочие задания: tm_east_cordon_dynamic | 9 | 0 | 0 | — |
| Прочие задания: tm_east_garbage_dynamic | 9 | 0 | 0 | — |
| Прочие задания: tm_escape | 59 | 6 | 2 | `animpoint`, `beh`, `meet`, `ph_idle`, `sleeper` |
| Прочие задания: tm_escape_dynamic | 28 | 1 | 1 | `beh`, `meet` |
| Прочие задания: tm_garbage | 3 | 0 | 0 | — |
| Прочие задания: tm_garbage_dynamic | 3 | 0 | 0 | — |
| Прочие задания: tm_jupiter | 61 | 3 | 1 | `beh`, `meet` |
| Прочие задания: tm_jupiter_dynamic | 7 | 1 | 1 | `beh`, `meet` |
| Прочие задания: tm_marsh | 74 | 18 | 5 | `beh`, `meet`, `ph_code`, `ph_door`, `ph_idle`, `remark`, `sr_particle` |
| Прочие задания: tm_marsh_dynamic | 18 | 1 | 1 | `beh`, `meet` |
| Прочие задания: tm_military | 32 | 2 | 0 | — |
| Прочие задания: tm_military_dynamic | 28 | 0 | 0 | — |
| Прочие задания: tm_mlr | 6 | 2 | 0 | — |
| Прочие задания: tm_mlr_escape | 1 | 3 | 2 | — |
| Прочие задания: tm_mlr_monolith | 7 | 13 | 5 | `animpoint`, `meet`, `mob_death`, `ph_idle`, `remark`, `walker` |
| Прочие задания: tm_mlr_pole | 3 | 6 | 0 | `mob_death` |
| Прочие задания: tm_placeable_waypoints | 1 | 0 | 0 | — |
| Прочие задания: tm_poselok_ug | 6 | 0 | 0 | — |
| Прочие задания: tm_predban_dynamic | 8 | 0 | 0 | — |
| Прочие задания: tm_pripyat2 | 58 | 0 | 0 | — |
| Прочие задания: tm_pripyat2_dynamic | 18 | 0 | 0 | — |
| Прочие задания: tm_radar | 1 | 51 | 10 | `heli_soc_move`, `mob_home`, `ph_button`, `sr_particle`, `sr_psy_antenna` |
| Прочие задания: tm_red_forest | 13 | 2 | 0 | — |
| Прочие задания: tm_rioc_common | 8 | 0 | 0 | — |
| Прочие задания: tm_rostok_factory_dynamic | 7 | 0 | 0 | — |
| Прочие задания: tm_sarcofag | 2 | 44 | 26 | `ph_button`, `ph_idle`, `sr_particle`, `sr_psy_antenna` |
| Прочие задания: tm_science_station_dynamic | 9 | 0 | 0 | — |
| Прочие задания: tm_sidorovich_anthology_hits | 17 | 0 | 0 | — |
| Прочие задания: tm_truck | 3 | 0 | 0 | — |
| Прочие задания: tm_warfare | 178 | 1 | 1 | `beh`, `meet` |
| Прочие задания: tm_warlab | 2 | 40 | 29 | `mob_death`, `mob_home`, `ph_code`, `ph_door`, `sr_particle` |
| Прочие задания: tm_yantar | 26 | 13 | 6 | `ph_button`, `ph_door`, `ph_idle`, `sr_psy_antenna` |
| Прочие задания: tm_yantar_dynamic | 8 | 21 | 16 | `camper`, `meet`, `ph_button`, `ph_door`, `ph_idle`, `remark`, `sr_psy_antenna`, `walker` |
| Прочие задания: tm_zaton | 35 | 10 | 1 | `beh`, `meet` |
| Прочие задания: tm_zaton_dynamic | 9 | 1 | 0 | — |
| Путь во мгле | 84 | 271 | 85 | `animpoint`, `camper`, `death`, `hit`, `meet`, `mob_death`, `mob_home`, `mob_move`, `move`, `ph_car`, `ph_code`, `ph_door` … |
| Смерти вопреки. В паутине лжи | 90 | 173 | 33 | `animpoint`, `death`, `meet`, `mob_move`, `move`, `ph_code`, `ph_idle`, `remark`, `sr_particle`, `wounded` |
| Смертный грех | 94 | 97 | 22 | `animpoint`, `beh`, `heli_soc_move`, `meet`, `mob_home`, `ph_button`, `ph_code`, `ph_door`, `ph_idle`, `sr_crow_spawner`, `sr_particle`, `sr_psy_antenna` … |
| Страшные сказки | 1 | 0 | 0 | — |
| Тень Чернобыля | 49 | 123 | 41 | `animpoint`, `camper`, `danger`, `death`, `follower`, `heli_soc_move`, `hit`, `meet`, `mob_home`, `patrol`, `ph_button`, `ph_code` … |
| Чистое Небо | 9 | 27 | 13 | `camper`, `combat`, `death`, `meet`, `remark`, `walker`, `wounded` |

## Проверенные ограничения

- «Путь во мгле»: таймеры поиска тайника и спасения Борланда находятся в `gar_b1_main_quest_restr_1_logic.ltx`; механизм 0.4.0 сохраняет активный этап и остаток через возраст таймера. Засады и другие скриптовые спавнеры этим не покрываются.
- «Смерти вопреки»: `xr_effects_topi.script` сохраняет ID созданной аномалии в `quest_anomaly`; перенос старого ID запрещён, создание/перепривязка этого объекта пока не реализованы.
- SAD / «Атрибут»: сумма `sad_b2_util_money` хранится числом в actor pstor; добавлен отдельный перенос с проверкой наличия кода.
- Redemption: прочитаны `save_state/load_state` и потребители четырёх таймеров. Переносятся времена стадий 3/4/5 и агрессии, число сданных предметов 0–8; промежуточные очереди эффектов времени не копируются.
- SGM: просмотрены `sgm_variables`, `sgm_functions`, `sgm_dialogs`, `sgm_flags`, `sgm_queue`, `sgm_modules`. Переносятся шесть выбранных чисел, разрешение/срок вклада; таблицы callback-очередей, схем, мин и телепортов дают диагностику без копирования ID/функций.
- Сюжеты ТЧ, ЗП, ЧН, PA, SP, Attribute, AZ, SAD, SGM, Topi, WIZ, Redemption, Hidden Threat: расширен каталог авторских задач без `storyline=true`, с исключением повторяемых/динамических обработчиков. Это не разрешение повторно выполнять `on_init`.
- Western Goods, Duty Expansion, iTheon, Fairy и IGI: личные состояния, динамические объекты и нестандартные классы задач остаются в индивидуальной матрице ограничений.
- Объекты на ранее посещённых локациях можно перенести после того, как аддон наблюдал их состояние. Установка поверх старого сейва не извлекает схемы непрогруженных объектов из нативных пакетов.
- Отсутствующий/изменённый объект или конфиг даёт диагностический пропуск. `pending_scene` означает ожидание появления объекта онлайн, а не успешное восстановление.
