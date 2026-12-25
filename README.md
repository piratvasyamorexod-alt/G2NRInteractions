# G2NRInteractions

«Взаимодействия» для Gothic II: Ночь Ворона 2.6 fix и Union. Отдельный VDF. Для сборки Win32 используется закреплённый шаблон Union, установка G2NRinventory не требуется.

Плагин оформляет штатный список менеджера диалогов, включая интеракции, в которых герой обращается к самому себе через `AI_ProcessInfos`. Игровое окно остаётся источником порядка строк и действий. Сцены, торговля, инвентарь, фоновые субтитры и неизвестные интерфейсы сохраняют штатную отрисовку. Крестик доступен при совпадении штатного индекса выхода с единственной строкой из скриптового символа `DIALOG_ENDE`.

## Версия 0.1.36: переход к рецептам магической робы

Для списка улучшения робы у наставника привязки теперь восстанавливаются по фактически собранным C_INFO в пределах одного вызова CollectInfos, в том числе когда движок сначала перечисляет варианты, а затем получает их тексты. Проверяются точные рецепты и штатные действия; неоднозначные или неизвестные строки оставляют родное окно. Карточка состава и расчёт изготовления по-прежнему принадлежат игре. Тесты покрывают раздельное перечисление, получение текста, неоднозначность и возврат к исправному списку.

## Версия 0.1.21: пропуск реплики правой кнопкой

В активном диалоге правая кнопка работает точно как Escape. Удержание не повторяет действие, а отпущенная кнопка не переносит команду в следующую реплику или окно. Физический Escape и правая кнопка вне диалога не менялись.

## Версия 0.1.20: обычные меню ремесла в «Архолосе»

Главное меню плиты и простые списки категорий, жарки и настроек ингредиентов снова используют наш интерфейс. У проверенных ремесленных станций выбор оформления определяется по фактическим строкам: если в списке есть рецепт со штатной карточкой, вся навигация, включая «Назад», остаётся у игры. Меню количества, предпросмотр рецептов и специальные диалоги не изменены. В Gothic II и «Одиссее» правила прежние.

## Версия 0.1.19: особая сюжетная камера «Архолоса» 2.0.1

В двух сюжетных эпизодах игра выключает обычный флаг катсцены, оставляя специальную камеру. Пока эта камера действительно работает, плагин не перехватывает диалог, мышь или субтитры. После остановки камеры оформление возвращается, даже если скриптовый флаг остался. Обычная Gothic II и «Одиссея» работают по прежним правилам.

## Версия 0.1.18: штатные предпросмотры в «Архолосе» 2.0.1

В проверенных меню продажи особых предметов, рецептов, садоводства и алтарей управление остаётся у самой игры на всём протяжении списка, в том числе на строке «Назад», когда предпросмотр скрыт. Поэтому следующее выделение снова обновляет игру штатно. Обычные диалоги остаются в оформлении плагина, автодобыча не менялась.

## Версия 0.1.17: штатная добыча в «Архолосе» 2.0.1

В проверенной сборке добавлен повтор штатного удара для железа, серебра, магической руды и золота (пещера и шахта Араксоса). Каждая попытка проходит через игровой диалог; шансы, расход жилы, обучение на промахах, здоровье, усталость и кирка считаются самой игрой. В «Архолосе» плагин не ускоряет анимацию окна. После поломки кирки, требования отдыха, отмены, смены жилы или непроверенной сборки управление остаётся у игры. Для старых версий и других модов действуют их прежние правила.

## Версия 0.1.16: совместимость с «Архолосом» 2.0.1

Обычные диалоги используют наш интерфейс. Ввод ответа с клавиатуры, ремесленные подсказки, предпросмотр у Фигаро и в специальных диалогах остаются в штатном интерфейсе, где скрипты игры используют выделенную строку до подтверждения. После них плагин снова оформляет обычные списки. Сюжетные камеры и финальные титры сохраняют штатные субтитры.

Увеличенный шрифт распознаёт проверенную кириллицу из русского пакета, в том числе на Windows с некириллической локалью. В «Одиссее» правила добычи и управления не меняются. Тесты проверяют адаптер и передачу ввода; живой прогон в игре нужен отдельно.

## Версия 0.1.14 (кандидат для проверки)

На 1920×1080 видимая высота прописной кириллической «Н» составляет 27 пикселей в верхней реплике и имени и 23 пикселя в ответах. Высота строки составляет 47 и 41 пиксель соответственно. На меньших разрешениях плагин выбирает меньший шрифт. Верхнее окно учитывает длину текста, а список ответов сохраняет перенос и прокрутку. Разметку имени и реплики и анимацию верхнего окна выполняет движок.

Крупный режим включён по умолчанию. Для умеренного режима добавьте `LargeDialogueText=0` в раздел `[G2NRInteractions]` файла `Gothic.ini` и перезапустите игру. Шрифты остальных меню сохраняются. Файлы метрик теперь содержат переводы строк в формате, который читает ZenGin.

После Alt+Tab текущий диалог снова рисуется в зелёном оформлении. Ввод обрабатывается после возврата фокуса, а уже захваченные нажатия очищаются. Автодобыча при потере фокуса по-прежнему отменяется.

Битмапы диалогового шрифта сгенерированы из Noto Sans Bold. Лицензия включена в VDF и доступна в [fonts/OFL.txt](fonts/OFL.txt).

## Версия 0.1.12

Правая кнопка мыши передаёт одно нажатие штатному обработчику пропуска реплики, в том числе когда NPC заговаривает первым. Курсор остаётся доступен между приветствием и ответами.

## Версия 0.1.11

Зелёный фон верхней рамки применяется и к вступительным репликам NPC: режим `INFO_MGR_MODE_IMPORTANT` обрабатывается отдельно от меню выбора. Движок по-прежнему анимирует рамку; торговля, посторонние субтитры и ввод не менялись.

## Версия 0.1.10

Верхняя рамка берёт зелёную текстуру, но рисуется самим движком, включая переходы открытия и закрытия между репликами. Нижнее меню, ввод и автодобыча не менялись. Для проверки в игре дождитесь двух реплик подряд, затем пропустите ещё одну правой кнопкой: рамка не должна перескакивать, а курсор должен остаться на месте.

## Версия 0.1.9

В обычном разговоре с NPC плагин оформляет фон верхней рамки, сохраняя штатный текст и время его показа. Курсор появляется уже на вступительной реплике. Если игра временно забрала управление, плагин восстанавливает оформление на новом, готовом списке ответов того же NPC, не повторяя предыдущий клик. Это восстановление не применяется к автодобыче.

## Версия 0.1.8

Курсор сохраняет текущую позицию при входе в диалог, выборе реплики и появлении следующего списка. Эксклюзивное устройство освобождается один раз при входе в UI. Во время реплики ПКМ проходит через исходный обработчик пропуска, а движок возвращает себе устройство штатным опросом после освобождения курсора.

На входе в штатный `CGameManager::Done` плагин освобождает курсор, ввод и свои `zCView`, пока игровой движок ещё жив. После начала окончательного выхода создание этих ресурсов отключено. Загрузка, новая игра и смена мира очищают только ресурсы текущего сеанса и допускают их повторное создание.

Зелёная панель использует ход штатного открытия и закрытия. При закрытии она может показать последнюю копию строк, уже удалённых движком. Новый список строится заново после смены варианта или возврата из торговли. После первого подтверждённого списка курсор остаётся видимым и во время реплики. Левый клик выбирает только строку актуального готового списка, правая кнопка в активном диалоге вызывает тот же штатный Escape, что и клавиатура. Подтверждённый ярлык добычи отображается при открытии и принимает клик только после готовности штатного выбора.

Автоматический повтор доступен только на подтверждённой золотой жиле в проверенной русской сборке «Одиссеи» 2.7.5.2 вкладка «Добыть всю руду» подаёт штатный выбор один раз. Следующий вызов возможен только после callback, прироста счётчика добычи и свежего готового списка той же жилы. В подтверждённых автоциклах скрываются фон и текст штатного окна выбора. Положительные пороги его активных переходов открытия и закрытия ограничены 40 мс. Менеджер по-прежнему ждёт штатные флаги завершения, игровые анимации, события и сообщения сохраняются. Общая длительность в игре ещё не замерена. При Escape, исчерпании, смене цели, отказе или отсутствии прогресса управление остаётся у штатного UI.

Для диагностики создайте пустой `G2NRInteractions.trace` рядом с `Gothic2.exe` до запуска игры. Откройте жилу, выберите один ручной шаг и попробуйте выйти клавишей Escape или пунктом «КОНЕЦ». После запуска пришлите только `G2NRInteractions.trace.log`. Журнал ограничен 128 строками за запуск и содержит названия технических переходов, режим, флаги ожидания и числовой результат выбора. После проверки удалите файл-флаг. Сейв для проверки журнала присылать не требуется.

На Windows запустите `Build-Windows.ps1`. Результат — `release/G2NRInteractions.vdf`. CI собирает пакет и выполняет переносимый стенд. Стенд с имитацией движка и сверка скриптов не заменяют запуск игры. Проверка с G2NRinventory также требует запуска обоих VDF в игре.

Archolos 2.0.1 recipe lists can use the custom rows under the native ingredients/properties panel at supported resolutions. The original card, item render, quantities and native tab keys are unchanged. Hover selects but does not confirm; a physical left click uses the native choice action. Plain Adanos prayer has custom rows, while scripted vows and equipment previews remain native.

Archolos 2.0.1: the ship captain’s verified trialogs with Jorn and Timo use the custom choice rows and spoken-dialogue background during native camera playback. Only painting changes: the original list retains its input, selection, confirmation and camera, and the original spoken text keeps its native positioning, colours and timings. Other cutscenes keep their existing behavior.

Archolos 2.0.1: on a supported recipe station, a correctly selected live native recipe card can verify the list when native C_INFO capture is incomplete. Evidence expires on list, station or world changes; unverified and conflicting screens stay native. Cooking recipe preferences use the same presentation while the engine still owns all toggles. The existing `G2NRInteractions.trace` marker additionally records capped numeric recipe decisions in `G2NRInteractions.trace.log` beside Gothic2.exe.

Archolos 2.0.1: verify recipe scripts at their live parser symbol positions in either of two audited, instruction-equivalent builds (original EN/PL and text-only RU, or the alternate RU build with a relocated water animation change). The game's exact lazy Ikarus WHILE/END rewrite is accepted, but unknown, partial, incorrect or mixed script variants keep the native list. The opt-in trace names the failed recipe script and records its numeric signature. No script bytecode is edited.

Archolos 2.0.1 scroll copying: read its live category using the exact const-flagged script symbol expected by the native station. Ordinary scroll recipe rows can use the custom list under the original card, without changing its selection, tabs, amount or writing callbacks. The opt-in trace reports `category-type` for unexpected category metadata.

Archolos 2.0.1: ordinary Innos, Beliar and Adanos altar lists, including their stock prayer/vision choices, can use the custom rows. The game still owns confirmation, rewards and payments; a robe preview, scripted vow, unverified quest row or unknown script build keeps native presentation.

Archolos 2.0.1: Markus's stock trophy selection and quantities can use the custom rows under the native preview. Visible rows must exactly match the game-owned choices and audited callbacks; no new sales, prices, quantities or rewards are implemented by the plugin. Other merchant menus keep their existing behavior.

Archolos 2.0.1: on supported recipe screens, a taller scrollable list sits above the native Ingredients/Properties card and shares its width and theme. The native card remains at its original coordinates with its original text, model, tabs and handlers. The selected tint follows the actual displayed native card; small, busy or unverified layouts keep their safe former placement. Markus's trophy menus and other Gothic variants retain their existing layouts.

Inside an active dialogue, right-click follows the exact same native Escape event path as the keyboard. It never uses a separate speech skip; repeats, release and duplicate window/engine reports do not send another Escape. Combat, inventory, trade, menus and ordinary mouse input outside dialogue are unchanged.

Right mouse uses the same native Escape callback without forfeiting ordinary dialogue presentation, and a focus loss temporarily suspends the pointer even in self dialogues.

Verified Archolos recipe stations use their shared native preview coordinate for an upper preview and a scrollable lower list. The runtime positioning operand is restored on departure, and unknown or too-small layouts retain their original safe arrangement. The card model, ingredients, colours and tabs always remain native.

Rune making and upgrades now use the verified native recipe tables, preserving one-item transactions. The Adanos altar uses its verified visible root and linked native prayer/vision choices only when the game is ready for selection; executing actions and unknown/robe menus keep stock ownership.

Verified Adanos robe blessings and the mana/health toggle use the native mode-2 card above our expanded list; the native item and transaction remain unchanged. Other/unknown card types stay native.

Verified alchemy recipe categories now recognize all native Back routes and poison navigation. Both stock script profiles verify the potion table and direct/quantity callbacks; the engine retains recipes, ingredients, amount calculations and transactions. Unknown quest menus and unsupported categories stay native.

Verified mage robe upgrade INFO lists now retain the native ARMORUPGRADE ingredient preview in the same stacked layout. Hover selects only the native row; the original upgrade callback remains the sole transaction. Unsupported script variants or unverified rows stay native.
