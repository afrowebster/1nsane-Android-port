# 1nsane port

The words used for the port of 1nsane: the game's own recompiled code, and what is put around it so that it
runs on a phone.

## Picture

**Picture**:
What the game draws in one frame, in the game's own pixels; 640x480 in menus, the **Race resolution** in races.
_Avoid_: screen, window, frame buffer

**Screen**:
The display (or desktop window) the **Picture** is shown on.

**Race resolution**:
The size of the **Picture** in races: the **Screen**'s aspect ratio at the height the player chose.

**Hor+**:
Showing more of the world at the sides on a wide **Screen** while the view up and down stays the same.

**Centre area**:
The 4:3 part in the middle of a wide **Picture**, where the HUD keeps its original layout.

**Un-stretch**:
To undo the game's stretching of its 4:3 layout to the width of the **Picture**.

**Sub-viewport**:
A part of the **Picture** with its own small 3D view, such as the checkpoint arrow.

## Game data

**Bundle**:
The game files packed into the APK, with the list of them and the **Stamp**.

**Stamp**:
The fingerprint of a **Bundle**; a copy in the app's storage means that **Bundle** is completely installed.

**Install**:
Copying the **Bundle** to the app's storage on the first start (and after an update), all or nothing.
_Avoid_: extract, unpack

## Controls

**Key**:
A key of the PC keyboard; everything the player does reaches the game as keys going down and up.

**Holder**:
Whatever keeps a **Key** down: a key of a real keyboard, a controller button or stick, a **Touch button**. A **Key** is
up when its last holder let go.
_Avoid_: source, device

**Pulsed key**:
A **Key** pressed and released quickly again and again, so that a stick or trigger pushed halfway steers or
accelerates halfway.

**Touch button**:
A button drawn on the **Screen** that holds a **Key** while a finger is on it.

## Time

**Game time**:
The time the game goes by, and everything that must keep step with it. Normally the same as **Real time**; in tests
it advances by the same amount with every frame.
_Avoid_: virtual clock, ticks

**Real time**:
The time on the wall, for measuring and pacing frames.
