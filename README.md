# FuseBox

An access door needs three fuses and electrical power. The level stores both conditions on a placed I/O Variables actor and reevaluates the door whenever either changes.

**Unreal Engine 5.8.4 · IOExtended 0.4.0** · [Plugin](https://github.com/hutler/IOExtended) · [По-русски](#по-русски)

![Three fuses are installed. Enabling power opens the door.](media/fuse-box.gif)

## Open the project

1. Clone or download this repository. Install **Unreal Engine 5.8.4** and its C++ toolchain. On Windows, use Visual Studio 2022 with **Game development with C++**.
2. Download the matching plugin source and extract it next to `IOExtendedDemo.uproject` so that the descriptor is at `Plugins/IOExtended/IOExtended.uplugin`. [Plugin source ZIP](https://github.com/hutler/IOExtended/releases/download/v0.4.0/IOExtended-0.4.0-Source.zip)
3. Open `IOExtendedDemo.uproject` and allow Unreal to build the C++ modules. The editor opens `/Game/Maps/FuseBox` automatically.

## Try it

Press **E** three times. The HUD shows **3 / 3** and the door stays closed. Press **R** to turn on power and open the door. Press **R** again to cut power and close it. On the host, **F5 / F9** save and load the puzzle.

## Inspect the wiring

1. Select **FuseBox**. Its definitions are `Fuses` (Integer, initially 0), `Required` (Integer, initially 3) and `PowerOn` (Bool, initially false). The pickup calls `Add.Fuses(1)`. The power switch calls `Toggle.PowerOn`. **Save** is enabled on Fuses and PowerOn.
2. Select **Enough fuses**. The `Changed.Fuses` and `Changed.PowerOn` outputs both call its `Test` input. It compares `Fuses >= Required`.
3. Select **Power interlock**. A true comparison calls its Boolean Gate. The gate reads `PowerOn` and sends `SetOpen(true)` or `SetOpen(false)` to the door. A false comparison also closes the door.
4. Open **Window → IOExtended Trace**. Look for **Changed** to see a previous and current value, then **Evaluated** to see the branch the signal took.

[Build the puzzle from scratch](BUILD.md)

## Verify in the editor

Enter `Automation RunTests IOExtended.PIE.FuseBox` in the Output Log. View the result in **Tools → Test Automation**.

## По-русски

Откройте проект в UE 5.8.4 с установленным набором инструментов C++. Распакуйте исходники плагина версии 0.4.0 в папку `Plugins` рядом с `.uproject`. При первом открытии согласитесь на сборку модулей.

Три нажатия **E** устанавливают предохранители. При счёте **3/3** дверь остаётся закрытой до нажатия **R**. Повторное R снимает питание и закрывает дверь. Остановите PIE и выберите **FuseBox**, **Enough fuses** и **Power interlock**, чтобы разобрать связи.

[MIT license](LICENSE) · [IOExtended documentation](https://github.com/hutler/IOExtended/tree/main/docs)
