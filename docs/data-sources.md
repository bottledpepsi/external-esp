# How the data is found

(Moved from the README.)

**Items (agent).** Item entities are found without any Minecraft name. An *ItemStack* is a small class with an `int` (the count; `0` = empty stack) and a resolvable item id: a public no-arg `String` method returning a translation key
(`item.minecraft.diamond_sword`, legacy `item.diamondSword`), or - if the stack has no such method - the id from its item reference (an Item object with that method, or a registry holder printing `ResourceKey[minecraft:item / minecraft:diamond_sword]`).
An *item entity* is a positioned entity from which a non-empty stack is **reachable through a short path of small objects**: in real Minecraft the `ItemEntity` has no stack field, the stack sits in `entityData -> DataItem[] -> value`
(next to `initialValue`, which holds the empty stack), so the path is found by a bounded graph search per entity class and replayed per entity. A ~0.25-block hitbox filters item frames/arrows.
They are read from the level's entity storage (found by generic element type / runtime elements). Per item the agent sends position, hitbox, count, id, enchantments and the tag text:
up to 1.20.4 the stack's NBT prints itself as SNBT (`{Enchantments:[{id:"minecraft:sharpness",lvl:5s}]}`) and enchantments are parsed from it; from 1.20.5 the component graph is searched for
`Map<Holder,Integer>` enchantment maps. The nearest 48 items are sent; labels show `Name xN`, the enchantments (curses red) and optionally the raw tags (ITEMS tab).

**Camera (agent).** The camera object is identified **by value**: its position stays near the local player's eye and two of its float fields track the player's yaw and pitch (this needs the player to
turn their head a little; until then the HUD says `cam: reconstructed`). The FOV comes from the game itself: the renderer's method taking `(Camera, float, boolean)` or `(float, boolean)` and returning degrees -
the one the game uses to build its projection - so sprint/speed/bow/underwater effects are included. Camera distance from the eye gives **first / third person (behind / in front)**.
The C++ side uses that exact pose and FOV; if the camera or FOV method cannot be found it falls back to the player's eye + the configured FOV. Entity **hitbox sizes** (sneaking = shorter) come from the AABB field.

**Skins (C++).** Friends get their real skin face (same pipeline as the C# tool): UUID from the agent if it is an online-mode (v4) UUID, else Mojang API by name → disk cache → Crafatar 16x16 avatar → fallback:
session server textures → skin PNG → head + hat layer composited. WinHTTP downloads, WIC decodes, results are cached in `%TEMP%\mc_esp_avatars`; failures retry after 60 s; a letter placeholder shows meanwhile.
Base URLs can be overridden with `ESP_MOJANG_API`, `ESP_CRAFATAR`, `ESP_SESSION_API` (mirrors / tests).
