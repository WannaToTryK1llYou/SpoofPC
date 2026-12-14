# SpoofPC

HWID-спуфер для Windows 11 x64. Меняет идентификаторы железа, которые читают игры
и античиты, и чистит следы запуска инструментов.

Скачать готовую сборку: раздел **Releases** → `SpoofPC-<версия>.zip`.

## Как это работает

1. Собирает профиль: каждое новое значение сохраняет формат заводского (длина,
   допустимые символы, контрольные суммы), но не повторяет его.
2. Резолвит смещения ядра и сетевого стека по PDB прямо в памяти.
3. Делает один проход в ядре: правит SMBIOS в физической памяти, подменяет MAC
   в структурах NDIS, синхронизирует серийники дисков.
4. Правит реестр: ключи OS и WMI, MachineGuid, ComputerName, ProductId, GPU.
5. Чистит следы: ShimCache, BAM/DAM, MUICache, Amcache, Prefetch, журналы
   событий, кеш ARP и DNS.
6. Читает значения назад и сверяет несколько путей между собой. Если пути
   расходятся, прогон помечается как неуспешный.

Профиль шифруется и попадает в задачу планировщика. После ребута задача
применяет его снова (аргумент `--boot-apply`), без файлов на диске.

## Что подменяется

| Что | Где логика |
| --- | --- |
| BIOS, System, Baseboard, Chassis, CPU, DIMM | `src/smbios_table.hpp` |
| System UUID, OEM ID, семейство | `src/realistic_ids.hpp`, `src/sys_config.hpp` |
| MAC Ethernet, Wi-Fi, Bluetooth PAN | `src/network_full.hpp`, `vendor/fav/usermode/mac.cpp` |
| RAM: SMBIOS Type 17 и зеркало WMI | `src/ram_spoof.hpp` |
| Серийники томов | `src/volume_vbr.hpp` |
| Серийник диска и реестр `DEVICEMAP\Scsi` | `src/disk_serial.hpp`, `src/disk_reg_sync.hpp` |
| GPU, EDID монитора | `src/gpu_spoof.hpp`, `src/edid_spoof.hpp` |
| MachineGuid, ComputerName, ProductId | `vendor/fav/usermode/winid.cpp`, `src/sys_config.hpp` |
| Следы запуска и игры | `src/forensics_clean.hpp`, `src/enhancements.hpp`, `src/cleaner_parity.hpp` |

## Что нового в этой сборке

### Ядро и драйвер

- Свой фильтр диска `src/driver/disk_filter.c`. Собирается `cl.exe` в
  `build/StorFilter.sys`, кладётся в ресурсы через `tools/bin2h.cpp` и
  поднимается мануальным маппингом через `vendor/SinMapper`.
- Если WDK нет, `build.bat` берёт готовый `build/driver_blob_gen.h`. Поэтому
  сборка проходит на чистой машине с одним Visual Studio.
- Профиль в ядре: один проход правит SMBIOS, NDIS и серийники томов сразу, без
  второго прогона и без перезагрузки между шагами.

### Идентификаторы

- SMBIOS: правка таблицы в физической памяти, а не только ключей реестра.
  Значения читаются назад через WMI и сверяются.
- MAC: адрес пишется в структуру miniport по смещениям из PDB
  (`curr 0x464`, `perm 0x486`, `ethdb`, `ctx`), плюс `NetworkAddress` в реестре.
  Для Bluetooth PAN `NetworkAddress` не пишется: драйвер берёт адрес сам, а
  постоянный адрес изменить нельзя.
- RAM: Type 17, байтовые индексы строк, счётчик модулей считается только по
  модулям с ненулевым размером.
- Серийник диска: ответы `STORAGE_DEVICE_DESCRIPTOR`, DUID, VPD 0x80/0x83 и блок
  ATA IDENTIFY (0xEC). Контрольная сумма IDENTIFY пересчитывается.
- EDID: блок монитора переписывается с верной контрольной суммой.

### Надёжность

- `src/identity_coherence.hpp` — аудит: один и тот же ID читается разными
  путями, результат `PASS` или `FAIL` по каждому.
- `tools/verify_identity.cpp` — отдельный `VerifyIdentity.exe` для той же сверки
  без запуска GUI.
- `src/backup_restore.hpp` — точка восстановления: снимок ключей и значений
  до прогона, возврат по команде.
- `src/profile_store.hpp` — профиль шифруется ключом машины.
- Флаг `in_progress.flag` не даёт запустить второй прогон поверх незакрытого
  первого.

### Чистка

- `src/forensics_clean.hpp` — ShimCache, BAM/DAM, MUICache, Amcache, Prefetch,
  журналы событий, кеш ARP/DNS.
- `src/cleaner_parity.hpp` — сверка: что нашёл чистильщик и что убрал.
- `tools/SpoofCleaner.ps1` — отдельный скрипт чистки для ручного запуска.

### Сборка и релизы

- `build.bat` сам находит MSVC x64 и Windows SDK, собирает драйвер, приложение и
  верификатор. Один вход, без solution и без MSBuild.
- GitHub Actions собирает проект на каждый push в `main` и на теги `v*`.
  На тег workflow делает релиз и прикладывает zip: `SpoofPC.exe`,
  `VerifyIdentity.exe`, `SpoofCleaner.ps1`, README.

## Структура

```
build.bat                 сборка всего
src/main.cpp              GUI (ImGui, DirectX 11)
src/spoofer.cpp           порядок прогона: фазы 1-4
src/driver/disk_filter.c  ядерный фильтр диска
vendor/SinMapper          мануальный маппинг драйвера
vendor/fav/usermode       MAC, тома, WMI, TPM, журнал
vendor/imgui              интерфейс
vendor/sweeper            чистка реестра и WMI
tools/                    bin2h, verify_identity, SpoofCleaner.ps1
resources/                манифест, ресурсы, разборы EAC
build/                    результаты сборки и готовый образ драйвера
```

## Сборка локально

Нужны Visual Studio 2022 (Desktop development with C++) и Windows SDK 10.
WDK нужен только если пересобирать драйвер.

```
build.bat
```

Результат: `build\SpoofPC.exe` и `build\VerifyIdentity.exe`.

## Использование

1. Запустить `SpoofPC.exe` от администратора.
2. Закрыть игру, античит и Steam: спуфер чистит их файлы и сессии.
3. Нажать полный спуф и дождаться конца.
4. Перезагрузиться, если профиль должен применяться на старте.
5. Открыть игру только после проверки: смотреть лог и `VerifyIdentity.exe`.

Лог: `%LOCALAPPDATA%\SpoofPC\spoof_debug.log`.

## Ограничения

- Запись в boot-сектор системного тома из Windows запрещена (код 5). После
  прогона `vol C:` показывает новое значение, а сырой сектор — старое. Запись
  возможна только офлайн.
- `PermanentAddress` сетевой карты в WMI читается из железа, не из реестра.
- Bluetooth PAN: драйвер берёт адрес из `NetworkAddress`, постоянный адрес
  остаётся заводским.
- TPM и S.M.A.R.T. не подменяются.

## Только для своих машин

Инструмент меняет идентификаторы системы и ставит драйвер. Применять только на
своём компьютере и на своей ответственности.
