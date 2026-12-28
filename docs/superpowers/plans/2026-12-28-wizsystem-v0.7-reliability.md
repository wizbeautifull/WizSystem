# WizSystem v0.7 Reliability Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Подготовить проверяемый релиз v0.7 существующей оболочки, исправив уязвимые места файлового менеджера и вынеся логику таймера в тестируемые функции, затем провести приёмку шести модулей.

**Architecture:** Сохранить native C и существующую архитектуру. Проверять чистую логику host-тестами без 3DS SDK, UI — браузерным preview и реальной консолью, нативную сборку — devkitPro/CI. Не менять загрузчики и дизайн сверх проверенных исправлений.

**Tech Stack:** C11/gnu11, libctru, Citro2D/Citro3D, devkitPro, Make, HTML/CSS/JS preview, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-28-wizsystem-roadmap-design.md` (draft; владелец утверждает до реализации).

## Global Constraints
- Old Nintendo 3DS/2DS; обычное .3dsx в существующем Luma3DS Homebrew Launcher.
- Никаких записей NAND, патчей boot и замены HOME Menu в v0.7–v1.0.
- Запись пользовательских файлов только в sdmc:/WizSystem; существующая настройка внешнего вида остаётся в sdmc:/3ds/WizSystem/appearance.cfg.
- C (gnu11), libctru, Citro2D/Citro3D, devkitPro; без новых зависимостей без необходимости.
- Верхний экран 400×240, нижний 320×240; D-pad/ABXY и touch; сохранить DESIGN.md, оригинальные иконки и обе темы.
- Superpowers для процесса, Ponytail для простоты, Impeccable и UI Anti-Slop для UI; доказательства тестов обязательны.
- Не включать коммерческие ROM, ключи или proprietary SDK. Использовать установленные приложения и законно полученные пользователем файлы.

## Review Focus
- Traversal или похожий префикс: запрет записи за пределами workspace (Task 1).
- Уже существующий файл или отсутствующий источник: не уничтожать существующее содержимое (Task 1).
- Истечение таймера между кадрами и пауза: ноль без переполнения, точное продолжение (Task 2).
- Касания промежутков между ячейками, крайние позиции: не открывать случайный модуль (Task 3).
- Извлечение картриджа/отсутствие TWiLight/ошибка SD: явный отказ, возможность B/refresh, без ложного успешного запуска (Task 4).

## Порядок и файлы
1. `source/storage.h`, `source/storage.c`, `tests/storage.c`: чистые проверки путей и копирования.
2. `source/timing.h`, `tests/timing.c`, `source/main.c`, `Makefile`: арифметика таймера/секундомера, без зависимости от GPU.
3. `source/navigation.h`, `tests/navigation.c`, `source/main.c`, `design/preview.html`, `DESIGN.md`: проверка кнопок, UI и двух тем; менять только найденные дефекты.
4. `docs/testing/v0.7-checklist.md`, `README.md`: аппаратная матрица, релиз и честный статус; при дефекте сначала регрессия в соответствующем модуле.

---

### Task 1: Защита файлового менеджера

**Files:** Modify `source/storage.h`, `tests/storage.c`; проверить вызовы в `source/main.c` и реализацию `source/storage.c`.
**Interfaces:** сохраняются `bool in_workspace(const char *path)`, `bool safe_name(const char *name)`, `bool path_join(char *out,size_t cap,const char *base,const char *name)`, `bool copy_file_exclusive(const char *src,const char *dst)`.

- [ ] Добавить assertions в существующий host-тест:

```c
assert(in_workspace("sdmc:/WizSystem"));
assert(in_workspace("sdmc:/wizsystem/Nested"));
assert(!in_workspace("sdmc:/WizSystemBackup"));
assert(!in_workspace("sdmc:/WizSystem/../Nintendo 3DS"));
assert(!in_workspace("sdmc:/WizSystem/./test"));
assert(!in_workspace("sdmc:/WizSystem//test"));
assert(!in_workspace("sdmc:/WizSystem/Nested/.."));
assert(!in_workspace("sdmc:/WizSystem/dir\\..\\outside"));
assert(!path_join(p,sizeof(p),"sdmc:/WizSystem","x\\y"));
```
- [ ] Run `make test` — должен падать хотя бы новый traversal test на v0.6.
- [ ] Усилить `in_workspace`: регистронезависимый префикс, граница компонента, запрет . / .., пустых сегментов, обратной косой черты; не разрешать запись по непроверенному пути. Сделать `path_join` отвергающим backslash и colon. Проверить все mkdir/rename/unlink/copy из file_action; ограничения settings_save не менять.
- [ ] Дополнить тест копирования: повторная попытка сохранить другой источник поверх существующего файла возвращает false, а содержимое назначения неизменно; отсутствующий источник не создаёт назначение.
- [ ] Run `make test && make clean all` — оба exit 0. На реальном устройстве создать папку в workspace, копировать тестовый файл, переименовать; проверить B отменяет удаление и Y подтверждает.
- [ ] Commit: `git add source/storage.h source/storage.c source/main.c tests/storage.c && git commit -m "Harden SD workspace boundaries"` (add только реально изменённые файлы).

### Task 2: Таймер и секундомер с host-тестами

**Files:** Create `source/timing.h`, `tests/timing.c`; modify `source/main.c`, `Makefile`.
**Interfaces:** `uint64_t timer_ticks_remaining(uint64_t left, uint64_t started, uint64_t now, bool running)`, `unsigned timer_minutes_adjust(unsigned minutes, int delta)`, `uint64_t stopwatch_ticks_elapsed(uint64_t accumulated, uint64_t started, uint64_t now, bool running)`; static inline in timing.h, using stdint.h/stdbool.h. Existing state and key bindings stay in main.c.

- [ ] Add host test executable in Makefile target `test`, create timing test with:
```c
assert(timer_ticks_remaining(100,50,80,true)==70);
assert(timer_ticks_remaining(100,50,150,true)==0);
assert(timer_ticks_remaining(100,50,151,true)==0);
assert(timer_ticks_remaining(100,50,200,false)==100);
assert(timer_minutes_adjust(1,-1)==1);
assert(timer_minutes_adjust(60,1)==60);
assert(timer_minutes_adjust(5,1)==6);
assert(stopwatch_ticks_elapsed(30,100,120,true)==50);
assert(stopwatch_ticks_elapsed(50,120,200,false)==50);
assert(stopwatch_ticks_elapsed(50,200,215,true)==65);
```
- [ ] Run `make test` — новый тест не компилируется до реализации.
- [ ] Реализовать три функции, заменить арифметику в timer_remaining, timer_adjust и elapsed_text/toggle_stopwatch без изменения поведения текущих controls.
- [ ] Run `make test && make clean all` — exit 0. Preview и аппаратный сценарий: 5 минут по умолчанию, 1 и 60 границы, старт→пауза→продолжение, сброс, истечение до нуля, переключение секундомер/таймер без сброса чужого состояния.
- [ ] Commit: `git add source/timing.h source/main.c tests/timing.c Makefile && git commit -m "Test timer and stopwatch tick arithmetic"`.

### Task 3: Проверка навигации и визуального контракта

**Files:** `tests/navigation.c`, `source/navigation.h`, `source/main.c`, `design/preview.html`; использовать `DESIGN.md`, менять его только если согласованное правило уточнилось.
**Interfaces:** existing Navigation, nav_move, nav_open, nav_back, nav_touch.

- [ ] Expand `tests/navigation.c`: для i=0..5, после nav_back, `assert(nav_touch(&n,12+100*(i%3),47+82*(i/3)))`, `assert(n.page==i)`. Проверить x=108, y=123, x=-1, y=240, nav_open invalid -2/6 не открывают новую страницу, nav_move не изменяет фокус внутри модуля; ожидания по действующему контракту nav_touch.
- [ ] Run `make test`: существующее правильное поведение должно пройти; если новая проверка падает, воспроизвести и исправить причину, а не weakening test.
- [ ] Impeccable + UI Anti-Slop: visual contract DESIGN.md. Запустить `python3 -m http.server 8765` из корня проекта (если порт занят — использовать существующий server или свободный порт); открыть `/design/preview.html`. В обеих темах проверить 6 ячеек, A/Enter, B/Escape, клики и возврат, отсутствие перекрытия и обрезки названий. Снять screenshots двух тем и изменённых модулей в фактических размерах, отметить разницу preview/native. Не рисовать вымышленные файлы и системные данные как реальные.
- [ ] Исправлять только найденные визуальные/навигационные дефекты с регрессионной проверкой. Не менять арт и структуру без отдельного согласования.
- [ ] Run `make test && make clean all` и повторить UI-проверку после исправлений. Commit tests and fixes: `git commit -m "Verify dual-screen navigation and UI states"` (stage changed paths only).

### Task 4: Аппаратная приёмка и релиз

**Files:** Create `docs/testing/v0.7-checklist.md`; modify `README.md` only with verified status.
**Interfaces:** существующие `list_titles`, `twilight_find`, `homebrew_launch`, `list_files`, `settings_load/settings_save`, `battery_read` и UI действий.

- [ ] Записать версию Luma, модель Old 3DS/2DS, commit SHA, SD test folder и статусы PASS/FAIL/BLOCKED. Не фиксировать персональные данные.
- [ ] На реальной консоли выполнить каждый кейс отдельно:
  - Games: установленная 3DS-игра и DSiWare/forwarder; подтвердить Y, проверить приложение действительно открылось. B отменяет. 3DS-картридж, извлечённый картридж и DS-картридж; с TWiLight и без него. .nds открывает TWiLight, игрок выбирает файл вручную. Не объявлять прямой .nds запуск.
  - Homebrew: валидный .3dsx, повреждённый и отсутствующий; отмена и фактический переход.
  - Files: пустая папка, >128 элементов (явное ограничение), длинное имя, защищённый путь, копирование с конфликтом, недостаток места на тестовой SD без рисков для данных, rename/delete cancel.
  - Settings: переключение обеих тем, выход/повторный запуск, сохранение, отсутствие файла настройки (default Aero Glass).
  - System apps: последовательность Task 2, включая истечение после паузы.
  - Widgets: реальная батарея, зарядка, время, свободная SD, X refresh; ошибки отображаются явно.
  - Производительность: замер кадров в Home и длинном списке на Old 3DS; цель 60 FPS, фиксировать фактическое значение, не придумывать результат. B и START выходят ожидаемо.
- [ ] Для каждого FAIL создать минимальный воспроизводимый тест, пройти Systematic Debugging, исправить отдельно, повторить кейс. Если нет консоли, отметить BLOCKED; не выдавать v0.7 как аппаратно проверенный стабильный релиз.
- [ ] Final gate: `make clean all && make test && test -s build/WizSystem.3dsx`; GitHub Actions обе jobs success, архив .3dsx nonempty, commit совпадает. Записать результаты и ограничения в README; commit только отчёт и актуальную документацию.
- [ ] Опубликовать v0.7 как alpha либо стабильный статус только по результатам матрицы. Перед v0.8 пересмотреть roadmap и выбрать один самостоятельный план.
