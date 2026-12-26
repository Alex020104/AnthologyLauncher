# Индекс сверки сюжетных источников

Автоматическая инвентаризация файлов, а не подтверждение прохождения в игре. Записи из разных источников могут перекрываться. Наследование LTX и порядок MO2 здесь не разворачиваются; аддон проверяет итоговые определения в запущенной игре.

Прочерк в последнем столбце означает только отсутствие дополнительных действий `on_init` в этом файле. Скриптовые сцены, таймеры, схема NPC и отдельные менеджеры могут требовать обработчика даже в таком случае.

| Источник | Файл заданий | Записей | Дополнительные действия `on_init` |
|---|---|---:|---|
| configs.xdb0 | `configs/misc/task/task_manager.ltx` | 39 | — |
| configs.xdb0 | `configs/misc/task/tm_agroprom.ltx` | 18 | — |
| configs.xdb0 | `configs/misc/task/tm_agroprom_underground.ltx` | 1 | — |
| configs.xdb0 | `configs/misc/task/tm_bar.ltx` | 27 | setup_companion_task, setup_top_10_task, spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_darkscape.ltx` | 3 | — |
| configs.xdb0 | `configs/misc/task/tm_darkvalley.ltx` | 23 | setup_companion_task, spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_deadcity.ltx` | 21 | setup_companion_task |
| configs.xdb0 | `configs/misc/task/tm_dynamic.ltx` | 68 | add_speaker_companion, setup_companion_task |
| configs.xdb0 | `configs/misc/task/tm_escape.ltx` | 36 | clear_smart_terrain, setup_companion_task |
| configs.xdb0 | `configs/misc/task/tm_garbage.ltx` | 3 | — |
| configs.xdb0 | `configs/misc/task/tm_jupiter.ltx` | 34 | pick_anomaly_scanner_field, setup_companion_task, spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_lostzone_hb.ltx` | 14 | add_task_companion, clear_smart_terrain, spawn_jupiter_documents |
| configs.xdb0 | `configs/misc/task/tm_lostzone_ll.ltx` | 26 | spawn_item_at_pos, spawn_monolith_shard, spawn_strelok_notes, spawn_x8_documents |
| configs.xdb0 | `configs/misc/task/tm_lostzone_ms.ltx` | 47 | clear_smart_terrain, create_special_task_squad, setup_companion_special_task, spawn_contact_lost_pda, spawn_stitch_decoder |
| configs.xdb0 | `configs/misc/task/tm_lostzone_oa.ltx` | 10 | clear_smart_terrain |
| configs.xdb0 | `configs/misc/task/tm_marsh.ltx` | 37 | give_actor, setup_companion_task, spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_military.ltx` | 23 | setup_companion_task, spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_mlr.ltx` | 6 | — |
| configs.xdb0 | `configs/misc/task/tm_pripyat2.ltx` | 38 | spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_radar.ltx` | 1 | — |
| configs.xdb0 | `configs/misc/task/tm_red_forest.ltx` | 13 | spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_rioc_common.ltx` | 4 | — |
| configs.xdb0 | `configs/misc/task/tm_sarcofag.ltx` | 2 | — |
| configs.xdb0 | `configs/misc/task/tm_truck.ltx` | 3 | — |
| configs.xdb0 | `configs/misc/task/tm_warfare.ltx` | 89 | give_actor, setup_companion_task |
| configs.xdb0 | `configs/misc/task/tm_warlab.ltx` | 2 | — |
| configs.xdb0 | `configs/misc/task/tm_yantar.ltx` | 17 | add_task_companion, pick_anomaly_scanner_field, spawn_item_at_pos |
| configs.xdb0 | `configs/misc/task/tm_zaton.ltx` | 22 | clear_smart_terrain, setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/task_manager.ltx` | 39 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_ah.ltx` | 81 | spawn_corpse, spawn_object |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_anomles_dynamic.ltx` | 3 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_anthology.ltx` | 10 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_anthology_dynamic.ltx` | 317 | pick_anomaly_scanner_field |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_attribute_dop_task.ltx` | 14 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_attribute_mod.ltx` | 60 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_attribute_mod_dynamic.ltx` | 30 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_az_radar_mod.ltx` | 74 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_az_radar_random.ltx` | 18 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_cop_jupiter.ltx` | 50 | clear_smart_terrain |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_cop_pripyat.ltx` | 13 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_cop_zaton.ltx` | 34 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_cs_yantar.ltx` | 9 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_cyti_dynamic.ltx` | 12 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_dead_city_lost_alpha.ltx` | 5 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_east bar_dynamic.ltx` | 12 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_east_cordon_dynamic.ltx` | 9 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_east_garbage_dynamic.ltx` | 9 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_escape_dynamic.ltx` | 15 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_marsh_dynamic.ltx` | 3 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_mlr_escape.ltx` | 1 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_mlr_monolith.ltx` | 7 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_mlr_pole.ltx` | 3 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_pa_black_valley.ltx` | 18 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_pa_black_valley_dynamic.ltx` | 4 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_pa_digger_stash.ltx` | 6 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_pa_escape.ltx` | 15 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_pa_perevalochnaya_baza.ltx` | 37 | spawn_object |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_pa_perevalochnaya_baza_dynamic.ltx` | 3 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_pa_stalker66.ltx` | 4 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_poselok_ug.ltx` | 6 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_predban_dynamic.ltx` | 8 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_redemption_storyline.ltx` | 6 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_rostok_factory_dynamic.ltx` | 7 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sad.ltx` | 33 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sad_dynamic.ltx` | 3 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_science_station_dynamic.ltx` | 9 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sgm.ltx` | 8 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sgm_extended.ltx` | 154 | clear_smart_terrain |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_agroprom.ltx` | 6 | clear_smart_terrain |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_bar.ltx` | 4 | clear_smart_terrain, spawn_object |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_darkvalley.ltx` | 3 | clear_smart_terrain |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_escape.ltx` | 12 | clear_smart_terrain, spawn_corpse, spawn_object |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_garbage.ltx` | 4 | clear_smart_terrain |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_garbage_dynamic.ltx` | 6 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_military.ltx` | 2 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_monolith_control.ltx` | 3 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_pripyat.ltx` | 1 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_radar.ltx` | 1 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_stancia.ltx` | 1 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_soc_yantar.ltx` | 6 | spawn_corpse |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_bar.ltx` | 22 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_bar_dynamic.ltx` | 4 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_city.ltx` | 4 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_cordon.ltx` | 38 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_cordon_dynamic.ltx` | 7 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_garbage.ltx` | 2 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_labx14.ltx` | 1 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_sp_labx5.ltx` | 6 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_spectrum.ltx` | 5 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_topi.ltx` | 76 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_topi_dynamic.ltx` | 14 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_wiz.ltx` | 31 | — |
| configs_anthology.xdb0 | `configs/misc/task/task_manager_anthology/tm_wiz_dynamic.ltx` | 12 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_agroprom.ltx` | 16 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_agroprom_dynamic.ltx` | 9 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_bar.ltx` | 14 | setup_top_10_task, spawn_item_at_pos |
| configs_anthology.xdb0 | `configs/misc/task/tm_bar_dynamic.ltx` | 13 | setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_darkscape.ltx` | 16 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_darkvalley.ltx` | 13 | spawn_item_at_pos |
| configs_anthology.xdb0 | `configs/misc/task/tm_darkvalley_dynamic.ltx` | 10 | setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_deadcity.ltx` | 9 | setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_deadcity_dynamic.ltx` | 12 | setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_dynamic.ltx` | 67 | add_speaker_companion, setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_escape.ltx` | 23 | clear_smart_terrain, setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_escape_dynamic.ltx` | 13 | setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_garbage_dynamic.ltx` | 3 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_hidden_threat.ltx` | 9 | clear_smart_terrain |
| configs_anthology.xdb0 | `configs/misc/task/tm_jupiter.ltx` | 27 | pick_anomaly_scanner_field, setup_companion_task, spawn_item_at_pos |
| configs_anthology.xdb0 | `configs/misc/task/tm_jupiter_dynamic.ltx` | 7 | setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_lostzone_dp.ltx` | 1 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_lostzone_hb.ltx` | 28 | add_task_companion, clear_smart_terrain, spawn_jupiter_documents |
| configs_anthology.xdb0 | `configs/misc/task/tm_lostzone_ll.ltx` | 26 | clear_smart_terrain, spawn_item_at_pos, spawn_monolith_shard, spawn_strelok_notes, spawn_x8_documents |
| configs_anthology.xdb0 | `configs/misc/task/tm_lostzone_ms.ltx` | 47 | clear_smart_terrain, create_special_task_squad, setup_companion_special_task, spawn_contact_lost_pda, spawn_stitch_decoder |
| configs_anthology.xdb0 | `configs/misc/task/tm_lostzone_oa.ltx` | 10 | clear_smart_terrain |
| configs_anthology.xdb0 | `configs/misc/task/tm_marsh.ltx` | 37 | setup_companion_task, spawn_item_at_pos |
| configs_anthology.xdb0 | `configs/misc/task/tm_marsh_dynamic.ltx` | 15 | give_actor, setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_military.ltx` | 9 | spawn_item_at_pos |
| configs_anthology.xdb0 | `configs/misc/task/tm_military_dynamic.ltx` | 28 | setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_pripyat2.ltx` | 20 | spawn_item_at_pos |
| configs_anthology.xdb0 | `configs/misc/task/tm_pripyat2_dynamic.ltx` | 18 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_rioc_common.ltx` | 4 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_sidorovich_anthology_hits.ltx` | 17 | — |
| configs_anthology.xdb0 | `configs/misc/task/tm_warfare.ltx` | 89 | give_actor, setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_yantar.ltx` | 9 | pick_anomaly_scanner_field, spawn_item_at_pos |
| configs_anthology.xdb0 | `configs/misc/task/tm_yantar_dynamic.ltx` | 8 | add_task_companion |
| configs_anthology.xdb0 | `configs/misc/task/tm_zaton.ltx` | 13 | clear_smart_terrain, setup_companion_task |
| configs_anthology.xdb0 | `configs/misc/task/tm_zaton_dynamic.ltx` | 9 | — |
| [GAM] Catspaw All Pack — Милспек ПДА с метками трупов | `configs/misc/task/tm_placeable_waypoints.ltx` | 1 | — |
| [QUE] Duty Expension — Квест с Анной в Баре 100 РЕНТГЕН | `configs/misc/task/tm_z_duty_girl.ltx` | 5 | — |
| [QUE] Duty Expension — Квест с Анной в Баре 100 РЕНТГЕН | `configs/misc/task/tm_z_duty_outpost.ltx` | 4 | — |
| [QUE] iTheon Quest Pack — Пак квестов от iTheon (Fixed) | `configs/misc/task/tm_new_tasks_addon.ltx` | 23 | baba_yaga_cleanup, big_game_cleanup, brain_game_cleanup, gambling_with_life_cleanup, hold_the_ground_cleanup, house_of_horrors_cleanup, no_step_back_cleanup, no_step_back_init, spawn_intercept_artifact_artifact, spawn_stash_and_quest_item, vengence_amplified_cleanup |
| [QUE] Passive Income — Пассивный доход | `configs/misc/task/tm_passive_income.ltx` | 16 | — |
| [QUE] STORYLINES 3.0.2 — Сюжетные линии Охотники за Артефактами, Последний Рассвет и Операция Монолит | `configs/misc/task/mod_task_manager_storylines_finale.ltx` | 1 | — |
| [QUE] STORYLINES 3.0.2 — Сюжетные линии Охотники за Артефактами, Последний Рассвет и Операция Монолит | `configs/misc/task/tm_ahsky.ltx` | 21 | — |
| [QUE] VAsgens Cozy Spots Scary Fairy ьTales — Квест Страшные Сказки в Тёмной Лощине | `configs/misc/task/mod_task_manager_vasgen_fairy.ltx` | 1 | — |
| [QUE] Western Goods — Западные товары и квест | `configs/misc/task/mod_task_manager_western_goods.ltx` | 9 | act_1_task_1_init, act_1_task_2_init, act_1_task_3_init, act_2_task_1_init, act_2_task_2_init, act_3_task_1_init, act_3_task_2_init, act_3_task_3_init, act_3_task_4_init |
