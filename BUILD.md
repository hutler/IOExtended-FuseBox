# Build the FuseBox interlock

1. Place **I/O Variables**, label it `FuseBox`, and add three **Definitions**. Use `Fuses` (Integer, 0), `Required` (Integer, 3) and `PowerOn` (Bool, false). Turn on **Save** for `Fuses` and `PowerOn`. For a World Partition level, clear **Is Spatially Loaded** on this actor if the logic needs to read it throughout the map.
2. Connect the pickup’s output to `FuseBox.Add.Fuses`. Select **Literal** and enter **1**. Connect the power switch to `FuseBox.Toggle.PowerOn`. The container exposes these ports as soon as the definitions are configured.
3. Place **I/O Compare**. Set **Operation** to **Greater Or Equal**. Enable **Use Variable** on both operands and point them at `FuseBox.Fuses` and `FuseBox.Required`. Connect both `Changed.Fuses` and `Changed.PowerOn` to its `Test` input so either change reevaluates the door.
4. Connect the comparison’s `True` output to `Test` on an **I/O Boolean Gate**. Choose **All** and add `FuseBox.PowerOn` as a variable condition. To add another interlock, give it its own Bool condition and connect its change event to the comparison. **Any** allows one true condition to pass.
5. Connect the gate’s `True` output to the Signal Hall door’s `SetOpen` input with literal **true**. For a custom door, declare a Bool input and bind **On Value Received** to its movement logic. The wiring above latches the door open. To make it close when the requirement ceases to hold, wire the `False` outputs of the comparison and gate to `SetOpen(false)`.
6. Insert three fuses with power off. The door stays closed. Toggle power and the door opens. In **Trace**, select the `Changed` event showing `Fuses: 2 → 3` and the `Evaluated` events for the comparison and gate. Run **IOExtended.PIE.FuseBox** to verify the placed actors and connections in this project.


[Back to FuseBox](README.md)
