# Mage vs Zombies

Unreal Engine 5.8. Мини-игра «Маг против зомби» на шаблоне Third Person: C++ персонаж, два заклинания, Behavior Tree зомби, кровавая ночь среди готических руин в духе затмения Берсерка.

Стартовая карта: `Content/Maps/Lvl_Ruins`.

## Сделано

- **Герой.** C++ `AMageVsZombiesCharacter` (наследник `ACharacter`). Блюпринт `BP_ThirdPersonCharacter` наследует его, меш `Hero`, AnimBP `ABP_Hero`. Передвижение через blend space `BS_Hero_Move`: **только бег** вперёд / назад / влево / вправо (`HeroHero_Running`, `RunBack`, `RunLeft`, `RunRight`) плюс idle. Прыжок: `HeroHero_Jump`. Скорость мага `MaxWalkSpeed = 500`. Смерть: `HeroHero_Death`, ввод отключается, на экране `R - again`. Победа: когда убиты все зомби на уровне (`Zombies: n/n`), таймер останавливается, текст `Win! R - again`. Клавиша `R` в обоих случаях перезапускает уровень.
- **Enhanced Input.** В `IMC_Default`: `IA_Fireball` → **Q**, `IA_Frost` → **E**. Мышь крутит камеру (`IA_Look` / `IA_MouseLook`), на заклинания не назначена. Поля `FireballAction` и `FrostAction` стоят в Class Defaults `BP_ThirdPersonCharacter`.
- **Фаербол.** Анимация `HeroHero_SpellCast`, выпуск по AnimNotify `Release Mage Spell`. C++ `AMageSpellEffect`: летящая сфера-коллизия; прямой удар убивает сразу; splash несмертельный и падает с дистанцией (`1 − dist2D / BlastRadius`). Визуал: Niagara `NFire_01` в полёте, `NFire_Exp_01` при ударе. Звуки: `Content/Spells/fire_cast_01`, `fire_impact_01`.
- **Лёд.** Анимация `HeroHero_SpellBurst`, тот же Notify. Область вокруг мага: HP не снимает, только `Freeze` и сброс бега; после оттаивания зомби идёт шагом. Визуал: `WinterLight/Effects/NS_WinterFrostNova`. Звук: `ice_cast_01`.
- **Здоровье.** `UMageHealthComponent` у мага и зомби. HP мага слева жёлтым текстом (`AddOnScreenDebugMessage`). Над зомби жёлтая цифра через `TextRender`. Смерть один раз, анимация падения доигрывает.
- **Счёт.** Слева: `Time` (пока маг жив) и `Zombies: убито/всего` (знаменатель — число `AZombieCharacter` на уровне в BeginPlay). Очко только за реальную смерть (прямой фаербол).
- **Зомби.** C`AZombieCharacter` +++++ `AZombieAIController`++. Меш FBX.++ `BP_Zombie`++,++ `BB_Zombie`++,++ `BT_Zombie`++,++ `ABP_Zombie`++,++ `BS_Zombie_Speed` ++(Idle / Walk / Running по скорости). Преследование в C++: шаг → рёв → бег; stagger от взрыва; freeze от льда; смерть. BT: сервис `Update Zombie Target` + Melee / Move To / Wait.
- **Рёв.** В `RoarRadius` играет `ZombieZombie_Roar` со звуком `08__Roar`, затем бег. После льда мгновенный повторный рёв в том же пузыре подавлен; вышел из радиуса и зашёл снова — рычит снова.
- **Удар.** `ZombieZombie_HitRight` + Notify State `Zombie Melee Window` на сокете `RightHand` (урон `HitDamage = 25`).
- **Уровень.** `Lvl_Ruins`: кровавая ночь среди готических руин в духе затмения Берсерка — ландшафт с `IM_GrassMat_Inst1`, красный камень `Ancient_Ruins`, бордовый направленный свет, диск кровавой луны (`Content/Material/M_BloodMoon`), факелы M5 (`Torch_mesh` + `NTorchfire_BP` + Point Light без теней), NavMesh Dynamic, расставленные `BP_Zombie`.

## Управление

| Клавиша | Действие |
| --- | --- |
| W A S D | бег (анимации в четыре стороны) |
| Мышь | поворот камеры |
| Space | прыжок |
| Q | фаербол |
| E | лёд вокруг мага |
| R | после смерти или победы — начать уровень заново |

## Где искать логику

| Что | Путь |
| --- | --- |
| Герой C++ | `Source/MageVsZombies/MageVsZombiesCharacter.h/.cpp` |
| Заклинание | `Source/MageVsZombies/Combat/MageSpellEffect.h/.cpp` |
| HP | `Source/MageVsZombies/Combat/MageHealthComponent.h/.cpp` |
| Зомби C++ | `Source/MageVsZombies/Zombies/ZombieCharacter.h/.cpp` |
| BT задачи / сервис | `Source/MageVsZombies/Zombies/ZombieBehavior.h/.cpp` |
| Notify выпуска заклинания | `Source/MageVsZombies/Combat/AnimNotify_ReleaseMageSpell.*` |
| Notify окна удара | `Source/MageVsZombies/Zombies/AnimNotifyState_ZombieMelee.*` |
| BP / анимации зомби | `Content/Characters/Zombie/` |
| Меш, ABP, blend space, анимации героя | `Content/Characters/Hero/` |
| Звуки заклинаний | `Content/Spells/` |
| Карта | `Content/Maps/Lvl_Ruins` |
| Game Mode | `Content/ThirdPerson/Blueprints/BP_ThirdPersonGameMode` |

## Параметры мага (Class Defaults `BP_ThirdPersonCharacter`)

| Параметр | По умолчанию | Назначение |
| --- | --- | --- |
| `BlastRadius` | 500 см | радиус splash фаербола (не дальность полёта) |
| `MaxSplashDamage` | 45 | максимум splash в центре; прямой удар всё равно убивает |
| `FrostRadius` | 450 см | радиус льда вокруг мага |
| `FreezeDuration` | 1.5 с | сколько зомби стоит после льда |
| Max Walk Speed | 500 | скорость передвижения мага (в Character Movement; анимация — бег) |

## Параметры зомби (Class Defaults / инстанс `BP_Zombie`)

| Параметр           | По умолчанию            | Назначение                                    |
| ------------------ | ----------------------- | --------------------------------------------- |
| `DetectionRadius`  | 1800 см                 | с какого расстояния начинает идти             |
| `RoarRadius`       | 500 см                  | рёв и переход на бег                          |
| `AttackRange`      | 130 см                  | дистанция удара лапой                         |
| `RunSpeed`         | 560                     | скорость после рёва / после stagger от взрыва |
| Max Walk Speed     | 70                      | шаг до рёва                                   |
| `Attack Animation` | `ZombieZombie_HitRight` | удар                                          |
| `Roar Animation`   | `ZombieZombie_Roar`     | рёв (из C++ конструктора)                     |
| `Death Animation`  | `ZombieZombie_FallBack` | падение                                       |
| `Behavior Tree`    | `BT_Zombie`             | дерево                                        |
| `HitDamage`        | 25                      | урон одного попадания лапой                   |

В `BS_Zombie_Speed`: Idle `0`, Walk `150` (Rate Scale ~2), Running `380` (Rate Scale ~1.75).

## Дерево поведения

`BT_Zombie` (приоритет слева направо):

1. **Zombie Melee Attack** — если `InMeleeRange`.
2. **Move To** — если задан `TargetActor` (шаг или бег задаёт C++ через `MaxWalkSpeed`).
3. **Wait** — иначе.

Сервис `Update Zombie Target` пишет `TargetActor` и `InMeleeRange`. Пока идёт рёв / freeze / stagger, цель сбрасывается, BT сидит на Wait.

## Как запускать

1. Открыть `MageVsZombies.uproject` в UE 5.8.
2. Должна открыться `Lvl_Ruins` (Game Default Map / Editor Startup Map).
3. Play. После смерти или зачистки всех зомби — `R`.

## Ассеты

| Что                                                           | Источник                                   |
| ------------------------------------------------------------- | ------------------------------------------ |
| Герой: меш, idle, бег на 4 стороны, прыжок, два каста, смерть | FBX с Яндекс.Диска задания                 |
| Зомби: меш, idle / walk / run, удар, рёв, падение             | FBX с Яндекс.Диска задания                 |
| Красные руины                                                 | Fab — Ancient Ruins                        |
| Пол                                                           | GrassMat (`IM_GrassMat_Inst1`)             |
| Факелы / огонь фаербола                                       | M5 VFX Vol2                                |
| Frost Nova                                                    | Fab — Light Sampler / Winter Light         |
| Рык зомби                                                     | VoiceBosch — Zombies & Ghouls (`08__Roar`) |
| Звуки заклинаний                                              | Willosuna — Magic Spells SFX Lite          |
