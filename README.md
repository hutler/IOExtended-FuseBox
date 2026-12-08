# FuseBox

Press **E** to install a fuse. Each socket writes an absolute count to an **I/O Variables** actor. **I/O Compare** reads that count and opens the access door on the third fuse. The puzzle is wired on placed actors in the level editor.

**Unreal Engine 5.8.4 · IOExtended 0.4.3** · [Plugin](https://github.com/hutler/IOExtended) · [По-русски](#по-русски)

![Three presses of E in FuseBoxSet. Each socket lights up as its fuse is installed. The door opens at 3/3.](media/fuse-set.gif)

## Play in the editor

1. Install Unreal Engine 5.8.4 and its C++ toolchain. On Windows, use Visual Studio 2022 with **Game development with C++**.
2. Download the matching [plugin source ZIP](https://github.com/hutler/IOExtended/releases/download/v0.4.3/IOExtended-0.4.3-Source.zip) and extract it under the project’s `Plugins` folder. The descriptor should be at `Plugins/IOExtended/IOExtended.uplugin`.
3. Open `IOExtendedDemo.uproject` and let Unreal build the project. It opens `/Game/Maps/FuseBoxSet`. Open **Window → IOExtended Trace** and start **Play In Editor**.
4. Press **E** once per socket. At **1/3** and **2/3** the door stays closed. At **3/3** it opens. Another **E** leaves the count at three. **R** resets the count, clears the indicators and closes the door.

## Read the third press in Trace

After the third press, find `FuseBox.Set.Fuses(3)` and note its chain number. Enter that number with the `#` prefix in the filter, scroll to the end and select the delivery to **Door**. The chain number varies between runs.

- **Delivered** · `Socket 3.True → FuseBox.Set.Fuses(3)` writes the Integer.
- **Changed** · `Fuses: 2 → 3` records the old and new values.
- **Delivered** · `FuseBox.Changed.Fuses → Compare.Test` triggers the comparison. Its left operand reads `FuseBox.Fuses`. Its right operand reads `FuseBox.Required`, set to 3.
- **Evaluated** · `Compare` reports `Comparison = true`. The next **Delivered** row shows `Compare.True → Door.SetOpen(true)`. On the first two presses the same actor reports false and sends `SetOpen(false)`.

![The live Unreal Editor Trace tab on the third press, with the change, comparison and selected door delivery.](media/fuse-set-trace.png)

[Recreate the Set and Compare wiring](BUILD.md#wire-set-and-compare) · [Trace on the second press](media/fuse-set-trace-two.png)

## Power interlock level

Open `/Game/Maps/FuseBox` to try the other circuit. **E** adds a fuse with `Add.Fuses(1)`. The door requires both three fuses and electrical power. **R** toggles the power. **F5 / F9** save and load on the host. [Build the interlock](BUILD.md#build-the-power-interlock) · [Watch it in PIE](media/fuse-box.gif)

## Verify

Enter `Automation RunTests IOExtended.PIE.FuseBox` in the Output Log to exercise both maps. The Set test checks the count, the three socket indicators, the door and the ordered Trace events. It also checks a fourth insertion and two consecutive resets.

## По-русски

Откройте `IOExtendedDemo.uproject` в UE 5.8.4 с исходниками плагина 0.4.3 в `Plugins/IOExtended`. На стартовой карте **FuseBoxSet** откройте **Window → IOExtended Trace**, запустите PIE и трижды нажмите **E**. Три гнезда по очереди записывают **1**, **2** и **3** через `Set.Fuses`. **R** очищает гнёзда и закрывает дверь.

Чтобы собрать проверку, в **Definitions** контейнера **FuseBox** создайте `Fuses` типа Integer со значением 0 и `Required` типа Integer со значением 3. Соедините `Changed.Fuses` со входом `Compare.Test`. У **Compare** выберите **Equal** и **Use Variable** у обоих операндов. Слева укажите `FuseBox.Fuses`, справа — `FuseBox.Required`. Выходы **True** и **False** подключите к `Door.SetOpen` с соответствующим литералом Bool.

После второго **E** в Trace видно `Fuses: 1 → 2`, `Comparison = false` и `SetOpen(false)`. После третьего — `Fuses: 2 → 3`, `Comparison = true` и доставку `SetOpen(true)`. Выберите номер цепочки третьего нажатия, чтобы проследить её от гнезда до двери. На второй карте **FuseBox** действует отдельная блокировка по питанию.

[MIT license](LICENSE) · [IOExtended documentation](https://github.com/hutler/IOExtended/tree/main/docs)
