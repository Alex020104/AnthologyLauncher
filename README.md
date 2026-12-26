<p align="center">
  <img src="https://raw.githubusercontent.com/Alex020104/AnthologyLauncher/main/docs/launcher/anthology.png" width="114" alt="Эмблема Anthology">
</p>

<h1 align="center">A.N.T.H.O.L.O.G.Y</h1>
<p align="center"><strong>Лаунчер для S.T.A.L.K.E.R. Anomaly</strong><br>
Запуск игры, обновления, моды и сохранения в одном окне.</p>

<p align="center">
  <a href="#start">Первый запуск</a>　·　
  <a href="#updates">Обновления и восстановление</a>　·　
  <a href="#library">Библиотека</a>　·　
  <a href="https://github.com/Alex020104/AnthologyLauncher/issues">Сообщить об ошибке</a>
</p>

---

## Файлы сборки · 2.2.8

| Раздел | Папки |
| :-- | :-- |
| **[Игра](https://github.com/Alex020104/AnthologyLauncher/tree/game/Anomaly%201.5.3%20%E2%80%94%20Anthology)** | [bin](https://github.com/Alex020104/AnthologyLauncher/tree/game/Anomaly%201.5.3%20%E2%80%94%20Anthology/bin) · [db](https://github.com/Alex020104/AnthologyLauncher/tree/game/Anomaly%201.5.3%20%E2%80%94%20Anthology/db) · [gamedata](https://github.com/Alex020104/AnthologyLauncher/tree/game/Anomaly%201.5.3%20%E2%80%94%20Anthology/gamedata) · [appdata](https://github.com/Alex020104/AnthologyLauncher/tree/game/Anomaly%201.5.3%20%E2%80%94%20Anthology/appdata) |
| **[Mod Organizer 2](https://github.com/Alex020104/AnthologyLauncher/tree/game/Modpack%201.5.3%20%E2%80%94%20Anthology)** | [Моды](https://github.com/Alex020104/AnthologyLauncher/tree/game/Modpack%201.5.3%20%E2%80%94%20Anthology/mods) · [Профили](https://github.com/Alex020104/AnthologyLauncher/tree/game/Modpack%201.5.3%20%E2%80%94%20Anthology/profiles) · [Плагины](https://github.com/Alex020104/AnthologyLauncher/tree/game/Modpack%201.5.3%20%E2%80%94%20Anthology/plugins) · [Переводы](https://github.com/Alex020104/AnthologyLauncher/tree/game/Modpack%201.5.3%20%E2%80%94%20Anthology/translations) |

В папках доступны файлы размером до 1 МиБ. Для крупных файлов указаны имена, размеры и контрольные суммы SHA-256. Для установки и обновления используйте лаунчер.

<a id="start"></a>
## Первый запуск

1. Откройте **AnomalyLauncher.exe** в папке установленной Anthology.
2. Если лаунчер не нашёл сборку, укажите папку игры и папку **Mod Organizer 2** в настройках.
3. Выберите профиль на главной странице и нажмите **«Играть с модпаком»**. Для запуска без модпака выберите **«Играть в оригинал»**.

> Для обновления установленной сборки используйте раздел **«Обновление игры»**. Архив **Code → Download ZIP** содержит файлы репозитория и не устанавливает игру.

<a id="updates"></a>
## Обновления и восстановление

| Задача | Что делать в лаунчере |
| --- | --- |
| Обновить сборку | Закройте игру и MO2. Откройте «Обновление игры», проверьте список изменений и нажмите «Скачать и установить». |
| Восстановить повреждённый файл | Нажмите «Проверить». Лаунчер сверит файлы со списком выпуска и предложит восстановить расхождения. |
| Сменить источник | В списке «Ресурс» выберите доступное зеркало и сохраните выбор. |
| Вернуться к предыдущей версии | Если сохранена резервная копия, нажмите «Откатить» и выберите нужную точку. |

Общий канал хранит [подписанный манифест](https://github.com/Alex020104/AnthologyLauncher/blob/addons-unified-library/modern-v2/manifest.json) и [историю выпусков](https://github.com/Alex020104/AnthologyLauncher/blob/addons-unified-library/modern-v2/history.json). Лаунчер проверяет подпись выпуска и контрольные суммы загруженных файлов.

<a id="library"></a>
## Внутри лаунчера

**Моды и профили** помогают выбрать состав сборки. В **«Сохранениях»** можно управлять прохождениями, а в **«Тестировании»** отдельно доступны тестовые версии.

В **«Новостях»**, **«Об игре»** и **«Обновлениях»** работает поиск по тексту. Откройте публикацию, чтобы посмотреть иллюстрации и видео прямо в описании.

<details>
<summary>Посмотреть новости и поиск в лаунчере</summary>

![Экран новостей Anthology с поиском по публикации](https://raw.githubusercontent.com/Alex020104/AnthologyLauncher/main/docs/launcher/news.png)

</details>

## Если что-то пошло не так

В [сообщении об ошибке](https://github.com/Alex020104/AnthologyLauncher/issues/new) укажите версии лаунчера и сборки, операционную систему, действие перед сбоем и текст ошибки. Для проблем с загрузкой добавьте название зеркала и относительный путь к файлу. Скрывайте личные данные на скриншотах и в логах.
