# Звуки Ring to Ring

В папке лежат WAV для повторного импорта в `/Game/Audio` (стерео, PCM 16 бит, 48 кГц).

## Музыка

Обе композиции написал [PeriTune / Sei Mutsuki (むつき醒)](https://peritune.com/about/). Релизы 2023 года доступны по [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.ru). Из авторских архивов взяты готовые циклы OGG. При переводе в WAV громкость уменьшена на 1,5 дБ для запаса по пиковому уровню. Длина, темп и порядок частей сохранены.

| Файл | Страница автора и исходный архив | Исходный файл | Volume |
| --- | --- | --- | ---: |
| `SW_SilentShadows.wav` | [Silent Shadows](https://peritune.com/blog/2023/10/09/silent_shadows/) · [ZIP](https://peritune.com/music/Peritune_Silent_Shadows.zip) | `Peritune_Silent_Shadows_loop.ogg` | 0,18 |
| `SW_FrolicsomeCarnival.wav` | [Frolicsome Carnival](https://peritune.com/blog/2023/09/04/frolicsome_carnival/) · [ZIP](https://peritune.com/music/PeriTune_Frolicsome_Carnival.zip) | `PeriTune_Frolicsome_Carnival_loop.ogg` | 0,10 |

У обеих записей включите **Looping**, для **Sound Group** выберите **Music**. Плавными переходами управляет [BackgroundMusicSubsystem](../../Source/UnrealFinal/BackgroundMusicSubsystem.cpp).

## Звуковые эффекты

Для монтажа эффектов использованы MP3-превью высокого качества с Freesound, которые автор игры прослушал и утвердил. Все семь исходных записей Freesound опубликованы под [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/deed.ru).

| Файл | Запись и автор | Монтаж |
| --- | --- | --- |
| `SW_ClownLaugh.wav` | [clown laugh](https://freesound.org/people/scotcampbell/sounds/263708/) — scotcampbell | Смех при входе Джес в усиленный режим. Сохранены все 5,81 с, уровень поднят на 9 дБ. |
| `SW_TurretAttack.wav` | [Small Metal Clasp](https://freesound.org/people/_sinny_/sounds/822397/) — `_sinny_`, [Box with Metal Latches Hit 2](https://freesound.org/people/suspensiondigital/sounds/389705/) — suspensiondigital | Щелчок защёлки и удар по коробке. У удара срезаны первые 38 мс, общая длина 0,25 с. |
| `SW_MouthAttack.wav` | [Creature Monster Alien Vocal FX 040](https://freesound.org/people/CVLTIV8R/sounds/803929/) — CVLTIV8R | Автор записи обработал свой голос. Взяты первые 5 с с плавным входом и затуханием. |
| `SW_Parry.wav` | [swing 25](https://freesound.org/people/qubodup/sounds/60012/) — qubodup | Взмах бамбуковой палочки. Уровень поднят на 1,5 дБ. |
| `SW_ParrySuccess.wav` | [Metal Plate Hit 1](https://freesound.org/people/loganzsound/sounds/784152/) — loganzsound | Удар по металлической пластине. В начале оставлено 110 мс тишины, чтобы звон совпадал со взмахом. |
| `SW_EnemyDeath.wav` | [Switch.Big.Power.wav](https://freesound.org/people/jessepash/sounds/139970/) — jessepash | Щелчок промышленного рубильника при гибели врага. Фрагмент с 1,31 до 2,43 с с плавным входом и затуханием. |
| `SW_DefeatStage.wav` | Щелчок из `SW_EnemyDeath.wav` (jessepash) и синтезированные звуки декораций | Дорожка из видеомакета поражения, 2,55 с. Сохранена начальная пауза. Щелчок прожектора слышен с 0,396 с, за ним идут шорох штор и два удара вывески на 1,99 и 2,41 с. |

Среди звуковых эффектов **Looping** включён только у `SW_MouthAttack`. Остановкой рёва управляет турель. У `SW_TurretAttack` в **Concurrency** включена локальная настройка громкости — **Volume Scale** равен 0,5, **Duck Time** равен 0 с.
