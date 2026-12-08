# Build the FuseBox circuits

## Wire Set and Compare

Open `/Game/Maps/FuseBoxSet`. Select a sender in the World Outliner and open **Window → IOExtended → Outputs** to inspect its connections. To recreate one, choose **+ Add**, pick the output, set **Address** to **Direct actor**, then choose the target actor and input.

1. Place **I/O Variables** and label it `FuseBox`. Under **Definitions**, create two Integers, `Fuses` starting at 0 and `Required` starting at 3. This creates the input `Set.Fuses` and the output `Changed.Fuses`.
2. Each socket writes the **total after insertion**. Wire `Socket 1.True → FuseBox.Set.Fuses` with **Value source → Literal** set to Integer **1**. Give sockets 2 and 3 the same connection with **2** and **3** respectively. Each socket also sends `TurnOn` to its own indicator.
3. Place **I/O Compare** and label it `Compare`. Set **Operation** to **Equal**. Enable **Use Variable** for both operands. Set the left container to **FuseBox** and name to `Fuses`. On the right, select **FuseBox** and `Required`. Wire `FuseBox.Changed.Fuses → Compare.Test`. The output signals a change. Compare reads both current values when Test arrives.
4. Wire `Compare.True → Door.SetOpen` with a literal Bool **true** and `Compare.False → Door.SetOpen` with **false**. The demo door already exposes this Bool input. These connections complete the puzzle logic.

### How one E key fills three sockets

The three actors labelled **Socket 1**, **Socket 2** and **Socket 3** are also placed **I/O Compare** actors. Each reads `FuseBox.Fuses` on the left and checks **Equal** against a literal Integer, respectively **0**, **1** or **2**. The switch’s `OnPressed` calls `Socket 1.Test`. Wire `Socket 1.False → Socket 2.Test` and `Socket 2.False → Socket 3.Test`. The first match takes its True branch and writes the next count. Once all three are full, another press has no matching socket.

For reset, connect `Switch.OnReset → FuseBox.Set.Fuses` with literal Integer **0**. Send `TurnOff` to the `FuseIndicators` group on reset and from `I/O Auto.OnStart` for the initial empty panel. A second reset at zero delivers the write without emitting another `Changed.Fuses` signal.

[Play the level and inspect its Trace](README.md#read-the-third-press-in-trace)

## Build the power interlock

1. Place **I/O Variables**, label it `FuseBox`, and add three **Definitions**. Use `Fuses` (Integer, 0), `Required` (Integer, 3) and `PowerOn` (Bool, false). Turn on **Save** for `Fuses` and `PowerOn`. For a World Partition level, clear **Is Spatially Loaded** on this actor if the logic needs to read it throughout the map.
2. Connect the pickup’s output to `FuseBox.Add.Fuses`. Select **Literal** and enter **1**. Connect the power switch to `FuseBox.Toggle.PowerOn`. The container exposes these ports as soon as the definitions are configured.
3. Place **I/O Compare**. Set **Operation** to **Greater Or Equal**. Enable **Use Variable** on both operands and point them at `FuseBox.Fuses` and `FuseBox.Required`. Connect both `Changed.Fuses` and `Changed.PowerOn` to its `Test` input so either change reevaluates the door.
4. Connect the comparison’s `True` output to `Test` on an **I/O Boolean Gate**. Choose **All** and add `FuseBox.PowerOn` as a variable condition. To add another interlock, give it its own Bool condition and connect its change event to the comparison. **Any** allows one true condition to pass.
5. Connect the gate’s `True` output to the Signal Hall door’s `SetOpen` input with literal **true**. For a custom door, declare a Bool input and bind **On Value Received** to its movement logic. The wiring above latches the door open. To make it close when the requirement ceases to hold, wire the `False` outputs of the comparison and gate to `SetOpen(false)`.
6. Insert three fuses with power off. The door stays closed. Toggle power and the door opens. In **Trace**, select the `Changed` event showing `Fuses: 2 → 3` and the `Evaluated` events for the comparison and gate. Run **IOExtended.PIE.FuseBox** to verify the placed actors and connections in this project.


[Back to FuseBox](README.md)
