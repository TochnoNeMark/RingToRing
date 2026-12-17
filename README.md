# Ring to Ring

Учебная игра НИУ ВШЭ на **Unreal Engine 5.8.2** для Windows x64. Игрок отражает пули, находит ключ и проходит семь боевых зон до золотой двери.

## Сборка и запуск

- **Из исходников.** Установите Git LFS, Visual Studio 2022 с инструментами C++ для Unreal Engine и Windows SDK. Клонируйте репозиторий в папку с путём без кириллицы и выполните `git lfs pull`. Откройте `UnrealFinal.uproject` и соберите модули, если редактор предложит это сделать. На карте `L_MainMenu` нажмите **Play → Начать игру**.
- **Из готовой сборки.** Распакуйте отдельный архив `RingToRing-Win64-Shipping.zip` целиком и запустите `RingToRing/UnrealFinal.exe`. Редактор не требуется.

Боевая логика написана на [C++](Source/UnrealFinal), поведение врагов собрано в Blueprint с навигацией по NavMesh. Интерфейс использует UMG и Slate. Параметры персонажа, пуль и противников хранятся в [таблицах данных](Content/GameplayData). В сборку входят главное меню `L_MainMenu` и игровой уровень `L_RingToRing`.

## Нейросети

| Модель | Применение |
| --- | --- |
| OpenAI Codex (на первом этапе GPT‑6.2) | Программирование, интеграция моделей и звуков, анимации, проверки и документация |
| Claude (Anthropic) | Создание модели Джес в Blender на основе Quinn |
| Nano Banana (Google) | Концепты Джес и изображение занавеса |

[Подборка промтов автора](Prompts.md)

## Сторонние ассеты

| Ассет и его использование | Автор | Лицензия |
| --- | --- | --- |
| Шаблон Third Person, [Manny и Quinn](SourceArt/CharacterKit), скелет, материалы, текстуры, анимации движения и [геометрия прототипа](Content/LevelPrototyping). Quinn послужила основой Джес | Epic Games | [Unreal Engine EULA, § 5(b)](https://www.unrealengine.com/eula/unreal) |
| [KayKit Skeletons 1.0](https://github.com/KayKit-Game-Assets/KayKit-Character-Pack-Skeletons-1.0) — `Skeleton_Rogue` и `Skeleton_Warrior`, общая текстура, Idle, Walking_A, Running_A и Walking_Backwards. Изменены масштаб и цвета экипировки | Kay Lousberg | [CC0 1.0](SourceArt/KayKitSkeletons/LICENSE.txt) |
| [Jester Mask](https://sketchfab.com/3d-models/jester-mask-2dc12a92c99f47ea993906c016f3586c) — рисунок с превью перенесён на [новую сетку маски](SourceArt/Jes/Mask) | David Wigforss (`dwigfor`) | [CC BY-NC 4.0][nc] · только некоммерческое использование |
| [Silent Shadows](https://peritune.com/blog/2023/10/09/silent_shadows/) — меню | PeriTune / Sei Mutsuki (むつき醒) | [CC BY 4.0][by] |
| [Frolicsome Carnival](https://peritune.com/blog/2023/09/04/frolicsome_carnival/) — игровой уровень | PeriTune / Sei Mutsuki (むつき醒) | [CC BY 4.0][by] |
| [clown laugh](https://freesound.org/people/scotcampbell/sounds/263708/) — смех Джес | scotcampbell | [CC0 1.0][cc0] |
| [Small Metal Clasp](https://freesound.org/people/_sinny_/sounds/822397/) — щелчок турели | `_sinny_` | [CC0 1.0][cc0] |
| [Box with Metal Latches Hit 2](https://freesound.org/people/suspensiondigital/sounds/389705/) — удар в звуке турели | suspensiondigital | [CC0 1.0][cc0] |
| [Creature Monster Alien Vocal FX 040](https://freesound.org/people/CVLTIV8R/sounds/803929/) — атака Mouth | CVLTIV8R | [CC0 1.0][cc0] |
| [swing 25](https://freesound.org/people/qubodup/sounds/60012/) — взмах при парировании | qubodup | [CC0 1.0][cc0] |
| [Metal Plate Hit 1](https://freesound.org/people/loganzsound/sounds/784152/) — успешное отражение | loganzsound | [CC0 1.0][cc0] |
| [Switch.Big.Power.wav](https://freesound.org/people/jessepash/sounds/139970/) — гибель врага и выключение прожектора | jessepash | [CC0 1.0][cc0] |
| Arial Black — надписи на изображениях вывесок | The Monotype Corporation | [Лицензия Windows на шрифты](https://learn.microsoft.com/en-us/typography/fonts/font-faq) |
| Roboto, Droid Sans Fallback и Droid Sans Mono — шрифты интерфейса Unreal Engine | Google / Android Open Source Project | [Apache 2.0](https://www.apache.org/licenses/LICENSE-2.0) |
| Noto Naskh Arabic UI и Noto Sans Thai — резервные шрифты Unreal Engine | Google / Noto | [SIL OFL 1.1](https://openfontlicense.org/open-font-license-official-text/) |

Оба трека [PeriTune](https://peritune.com/about/) выпущены в 2023 году. Для игры авторские циклы переведены из OGG в WAV 48 кГц, громкость снижена на 1,5 дБ. [Подробности монтажа музыки и эффектов](SourceArt/Audio/README.md).

[cc0]: https://creativecommons.org/publicdomain/zero/1.0/deed.ru
[by]: https://creativecommons.org/licenses/by/4.0/deed.ru
[nc]: https://creativecommons.org/licenses/by-nc/4.0/deed.ru
