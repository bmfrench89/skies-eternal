# Function docs

What the game's functions do, as the port has worked them out. The decomp's behaviour
notes (`md` in skiesrebuilt-direct) describe each function's
mechanics; these docs add what fixing and running the port taught: the game behavior a
function drives, its inputs and side effects, and how we confirmed it.

Where a function has a hand-written copy in the port (an override in `overrides/`, or a
definition in `src/`), its doc is a comment directly above that definition. Where it
compiles from the decomp through build-time transforms, so there is no copy to comment,
its doc is an entry in the area file here.

Every doc has the same fields:

- **Game**: the behavior it drives, in game terms.
- **In** / **Out**: parameters, globals and fields read; the return value.
- **Side effects**: what it writes, spawns, plays or allocates.
- **Confirmed**: how we know (a port run against Dolphin, a replay, an ASan run, or read
  from code), with the PR and the lesson or game doc.

When a fix or an investigation works out what a function does, document it in the same
commit: a comment on the port's copy, or an entry here, and a row in this table.
Never edit the decomp for this; it is read-only.

The first pass (2026-10-11) went back over the fixes merged up to then, using
lessons learned, the development notes and
[docs/game/](../game/README.md).

| Function | Area | What it does | Documented in |
| --- | --- | --- | --- |
| `screen_filter_adreno_break` | Render | Odin 3 (Adreno 830) workaround in the screen filter: pass break plus a no-op quad | [src/engine/render/screen_filter.c](../../src/engine/render/screen_filter.c) |
| `skies_gx_break_pass` | Render | end aurora's EFB render pass without a copy (GXBreakPass) | [src/sdk/gx_copy.cpp](../../src/sdk/gx_copy.cpp) |
| `fn_802849D4` | Audio | MusyX aramGetZeroBuffer | [src/musyx/fn_802849D4.c](../../src/musyx/fn_802849D4.c) |
| `fn_802841E4` | Audio | MusyX hwGetStreamPlayBuffer | [src/musyx/fn_802841E4.c](../../src/musyx/fn_802841E4.c) |
| `fn_8027A820` | Audio | MusyX adsrSetup | [src/musyx/fn_8027A820.c](../../src/musyx/fn_8027A820.c) |
| `fn_80267B04` | Audio | MusyX seqContinue; does nothing for a sequence that has ended | [src/musyx/fn_80267B04.c](../../src/musyx/fn_80267B04.c) |
| `fn_80267A20` | Audio | MusyX seqSpeed; does nothing for a sequence that has ended | [src/musyx/fn_80267A20.c](../../src/musyx/fn_80267A20.c) |
| `fn_8026C684` | Audio | MusyX synthKeyStateUpdate | [src/musyx/fn_8026C684.c](../../src/musyx/fn_8026C684.c) |
| `fn_8011510C` | Field | ship push-out scan, blocked-floor test first | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_801150DC` | Field | ship push-out scan, open-floor test first | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80094410` | Field camera | probe both sides of the camera's path and pick a turn | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80096260` | Field camera | apply a pending view request to the camera | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800D2CA8` | Field | set the fade layer's mode (the last step of a scene's colour command) | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_8001C7B8` | Battle | whether a character's /BEFF/ action archive is on the disc | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80005968` | Memory and loading | create a game heap | [src/engine/memory/heap.c](../../src/engine/memory/heap.c) |
| `fn_800059D4` | Memory and loading | place the heap descriptors | [src/engine/memory/heap.c](../../src/engine/memory/heap.c) |
| `fn_80005A44` | Memory and loading | set the current game heap | [memory-and-loading.md](memory-and-loading.md#fn_80005a44-set-the-current-game-heap) |
| `fn_80005AD8` | Memory and loading | free to a game heap | [src/engine/memory/heap.c](../../src/engine/memory/heap.c) |
| `fn_80005B50` | Memory and loading | allocate zero-filled memory from a game heap | [memory-and-loading.md](memory-and-loading.md#fn_80005b50-allocate-zero-filled-memory-from-a-game-heap) |
| `fn_80005B9C` | Memory and loading | allocate from a game heap | [src/engine/memory/heap.c](../../src/engine/memory/heap.c) |
| `fn_80005D98` | Graphics | draw one sprite-ring record as a textured quad | [src/engine/draw2d/sprite.c](../../src/engine/draw2d/sprite.c) |
| `fn_8000610C` | Graphics | draw a 2D effect polygon of up to four vertices | [src/engine/draw2d/sprite.c](../../src/engine/draw2d/sprite.c) |
| `fn_8000832C` | Battle, the remaining small files | dispatch a table of keyed match entries | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80008530` | Battle | match-list dispatch over resource tables | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_800086BC` | Battle, the remaining small files | dispatch match entries under a temporary selector pair | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80008AB4` | Battle, the remaining small files | walk an entry list with a kind-selected predicate | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80008C68` | Battle, the remaining small files | test whether a battle command id is offered to an actor | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80008DF4` | Battle, the remaining small files | dispatch the match entries equal to a pair | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80008F08` | Battle, the remaining small files | find the first matching entry of a pair table | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80009030` | Battle, the remaining small files | count the matching entries of a pair table | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80009750` | Battle, the remaining small files | build a .STD path and load its entry table | [src/game/battle/action_ids.c](../../src/game/battle/action_ids.c) |
| `fn_80009874` | Battle | game-over prompt | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_80009FD8` | Battle | battle teardown | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_8000A118` | Battle | battle mode state machine | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_8000A3FC` | Battle | party portrait model task | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_8000AA98` | Battle, the remaining small files | release the shared state's active entries | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_8000ABCC` | Battle, the remaining small files | initialise the shared state's file names for an index | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_8000ACE8` | Battle, the remaining small files | always-true battle state predicate | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_8000AE08` | Battle, the remaining small files | give the edge factor for a step along a direction | [src/game/battle/stage_effects.c](../../src/game/battle/stage_effects.c) |
| `fn_8000C9F8` | Battle, the remaining small files | load or transfer the two sequence resource buffers | [src/game/battle/stage_effects.c](../../src/game/battle/stage_effects.c) |
| `fn_8000CC84` | Battle, the remaining small files | set or clear the stage state's flag 0x01000000 | [src/game/battle/stage_effects.c](../../src/game/battle/stage_effects.c) |
| `fn_8000CCBC` | Battle, the remaining small files | step one fade channel of a model | [src/game/battle/stage_effects.c](../../src/game/battle/stage_effects.c) |
| `fn_8000CFFC` | Battle | stage object path handler | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000D488` | Battle, the remaining small files | advance a value by its velocity with endpoint behaviour | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000DB88` | Battle | step an effect quad through a texture atlas's cells | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000F0A4` | Battle, the remaining small files | look up the stage task callback of a kind | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000F0BC` | Battle, the remaining small files | choose the secondary render mode from the scene mode | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000F6F8` | Battle, the remaining small files | forward to the recursive hierarchy value operation | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000F718` | Battle, the remaining small files | pick a palette colour and pack it | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000F86C` | Battle, the remaining small files | read the active object's status value, or a table fallback | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000F8A4` | Battle, the remaining small files | apply a palette colour to a model | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000F8F8` | Battle, the remaining small files | register the E99 effect resources of a group | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_8000FA30` | Battle, the remaining small files | read a byte value from the live record or its fallback | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_80010340` | Battle, the remaining small files | roll a slot's progress threshold | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_80010474` | Battle, the remaining small files | update a slot's flag from its value against a scaled threshold | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_80010538` | Battle, the remaining small files | raise a member's running counter chance when it takes damage | [src/game/battle/stage_objects.c](../../src/game/battle/stage_objects.c) |
| `fn_800108EC` | Battle, the remaining small files | roll an amount from a base and a mode scale | [src/game/battle/status_rolls.c](../../src/game/battle/status_rolls.c) |
| `fn_80010B5C` | Battle, the remaining small files | always-true predicate | [src/game/battle/status_rolls.c](../../src/game/battle/status_rolls.c) |
| `fn_80010B64` | Battle, the remaining small files | roll a hit between a source and a target record | [src/game/battle/status_rolls.c](../../src/game/battle/status_rolls.c) |
| `fn_80010CBC` | Battle, the remaining small files | read a party slot record's +0x1C halfword | [src/game/battle/status_rolls.c](../../src/game/battle/status_rolls.c) |
| `fn_80010CE4` | Battle, the remaining small files | sort comparator on the second word | [src/game/battle/status_rolls.c](../../src/game/battle/status_rolls.c) |
| `fn_80010CF4` | Battle | roll the battle start mode (first strike or ambush) | [battle.md](battle.md#fn_80010cf4-roll-the-battle-start-mode-first-strike-or-ambush) |
| `fn_80010E68` | Battle, the remaining small files | roll a scaled success check | [src/game/battle/status_rolls.c](../../src/game/battle/status_rolls.c) |
| `fn_80011160` | Battle slots, camera and resources | draw in full the characters not in a list | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80011208` | Battle slots, camera and resources | fade the characters near the camera's eye | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80011394` | Battle slots, camera and resources | draw every character in full | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80011400` | Battle slots, camera and resources | draw one character in full | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80011694` | Battle slots, camera and resources | find the nearest actor through the angular test | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_800117EC` | Battle slots, camera and resources | project a point on the reference ray and test its angle | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80011E50` | Battle slots, camera and resources | adjust a distance at the reference axis boundary | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80012020` | Battle slots, camera and resources | set the non-zero components of the camera shake angles | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80012078` | Battle slots, camera and resources | set the non-zero components of the camera shake eye offset | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_800120D0` | Battle slots, camera and resources | copy the camera block's three words at +0x64 | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_800125A8` | Battle | target camera (fly-in, orbit) | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80013504` | Battle slots, camera and resources | update a vector from two scalars and a delta and pass it on | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_8001359C` | Battle slots, camera and resources | derive a vector and scaled largest extent, selector 1 | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_8001363C` | Battle slots, camera and resources | derive a vector and scaled largest extent, selector 0 | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80013D58` | Battle slots, camera and resources | record a mode in the ten-slot history, or pick its display colours | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_800143A0` | Battle slots, camera and resources | advance a two-state camera setup sequence | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80014474` | Battle | overview camera | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80014808` | Battle slots, camera and resources | put the battle camera's eye and turn into the view (the follow camera's hook) | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80014BA8` | Battle slots, camera and resources | send every battle object its missing-capability mask | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80014C90` | Battle slots, camera and resources | test status bits of a battle slot | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80014EC4` | Battle slots, camera and resources | decide whether an input's selected object is ready | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80014F50` | Battle slots, camera and resources | test whether an object's slot is active | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80014F90` | Battle slots, camera and resources | dispatch the capability masks of one slot group | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80015020` | Battle slots, camera and resources | send one slot's object its missing-capability mask | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80015138` | Battle slots, camera and resources | reconcile the capability flags of one slot group | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_800153A0` | Battle slots, camera and resources | test a two-word record for present and value above 1 | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_800153E0` | Battle slots, camera and resources | classify a key through the selector-0x1D table | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80015460` | Battle slots, camera and resources | look up an item id's mapped value | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_8001552C` | Battle slots, camera and resources | turn two status bits into a mode | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80015554` | Battle slots, camera and resources | start the pending-flag task unless bit 0x8000 blocks it | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80015580` | Battle | camera mode 11 request | [battle.md](battle.md#fn_80015580-camera-mode-11-request) |
| `fn_80015728` | Battle slots, camera and resources | test whether the pending-flag transition may run | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80015828` | Battle slots, camera and resources | recognise an MA name with version 1 or 2 | [src/game/battle/battle_camera.c](../../src/game/battle/battle_camera.c) |
| `fn_80015A58` | Battle, the remaining small files | sample a ring of keyframe vectors by angle | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80015D78` | Battle, the remaining small files | dispatch one of three area queries and test a selector against the result | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80015EC8` | Battle, the remaining small files | find the targets inside a triangle from the origin | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_8001604C` | Battle, the remaining small files | scan lanes along Z for distinct character ids | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80016234` | Battle, the remaining small files | scan a lattice around a side anchor for a tile id | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_800163A4` | Battle, the remaining small files | scan a lattice for a tile id with a mode fallback | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80016A18` | Battle, the remaining small files | test whether a slot range has a masked state above its reference | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80016B20` | Battle, the remaining small files | test whether a slot range has a masked state set | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_800171F0` | Battle, the remaining small files | compute a pair's distance transform and both directions | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80017320` | Battle, the remaining small files | empty hook at the end of the battle frame | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80017778` | Battle, the remaining small files | clear one control flag on every battle character | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_800179B4` | Battle, the remaining small files | test whether a character exists for a state id (8-bit) | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_800179E4` | Battle, the remaining small files | test whether a character exists for a state id | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80017A7C` | Battle, the remaining small files | character handler 19: reset to the origin, then draw | [src/game/battle/member_textures.c](../../src/game/battle/member_textures.c) |
| `fn_80018084` | Battle, the remaining small files | character handler: start a motion task, then draw | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80018178` | Battle | collect the characters whose cell centre is inside a triangle | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80018398` | Battle | the character in the grid cell under a point | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80018498` | Battle, the remaining small files | test a point's X and Z against the ±67.5 range | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80018700` | Battle, the remaining small files | clear a value from the 9 by 9 slot grid | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80018764` | Battle, the remaining small files | read an object's two floats from the shared table | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80019B70` | Battle, the remaining small files | task: play a character's sequence of motions | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80019D7C` | Battle, the remaining small files | character handler: start the bootstrap task, then draw (first copy) | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_80019E44` | Battle, the remaining small files | character handler: start the bootstrap task, then draw (second copy) | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_8001BBF8` | Battle, the remaining small files | reject actor states 0x10, 0x17 and 0x1D | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_8001BC38` | Battle, the remaining small files | test an actor's animation group against six ids | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_8001C1F0` | Battle, the remaining small files | test an actor's state against a mode's conditions | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_8001C31C` | Battle, the remaining small files | clear an actor's pending action request bits | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_8001C7E8` | Battle, the remaining small files | validate an actor's route and apply the result flag | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_8001D1D8` | Battle, the remaining small files | copy an object's position at payload +0x1C | [src/game/battle/character_draw.c](../../src/game/battle/character_draw.c) |
| `fn_8001D288` | Battle pieces and character state | build a character's transformed position | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001D41C` | Battle pieces and character state | read the selection pair, deriving it when no live selection exists | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001D5C0` | Battle pieces and character state | read the current selection pair | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001D628` | Battle | collect the characters in a rectangle of grid cells | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001DB44` | Battle pieces and character state | test a property of the character named by an object's second id | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001DD00` | Battle pieces and character state | push an entry id on a character's ten-slot history | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001DDE0` | Battle pieces and character state | find the first qualifying 0x30032 entry of a record list | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001DE78` | Battle pieces and character state | apply a 0x30007 entry's value to the active object | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E05C` | Battle pieces and character state | resolve an object's partner character | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E138` | Battle pieces and character state | prepare a previous and current vector and apply them to a context | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E19C` | Battle pieces and character state | derive an angle from a translated vector and write a scaled vector | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E4A0` | Battle pieces and character state | transform a point by an object's rotation and add its position | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E50C` | Battle pieces and character state | rotate a point around an object's position | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E5C8` | Battle pieces and character state | copy a character's three-word vector at +0x28 | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E6DC` | Battle pieces and character state | copy a character's position | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001E7F8` | Battle pieces and character state | transform a character's local position to the world | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001EB6C` | Battle pieces and character state | test an object's state against five values | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8001F814` | Battle pieces and character state | turn one character toward another | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020060` | Battle pieces and character state | find the first type-0 record of an action record table | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020700` | Battle pieces and character state | test whether the requested route is available to an actor | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_800207C8` | Battle pieces and character state | test whether an actor's route state allows a coordinate comparison | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020B28` | Battle pieces and character state | commit an actor's pending mode and value | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020B50` | Battle pieces and character state | read an actor's effective mode and value | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020B8C` | Battle pieces and character state | prepare an object for an update, optionally flagging its sibling | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020D50` | Battle pieces and character state | remove a character from the registry | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020E10` | Battle pieces and character state | classify a name against six pairs of strings | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020F68` | Battle pieces and character state | turn the party capability mask into a code | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80020FF0` | Battle pieces and character state | build a six-bit mask of the party members present | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8002111C` | Battle pieces and character state | apply a mode change to a character by id | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_800214FC` | Battle pieces and character state | switch a character to an event by id | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_800215EC` | Battle pieces and character state | find the character with a state id | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80021658` | Battle pieces and character state | find the character with a state id, else the one with id 0 | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80021728` | Battle pieces and character state | test whether any character has a state id | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80021784` | Battle pieces and character state | consume an actor's pending flag and advance it | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_800217D0` | Battle pieces and character state | classify a subsystem selector into a result code | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_8002188C` | Battle pieces and character state | classify a slot into one of three codes | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80021EB8` | Battle pieces and character state | resolve an actor's mode and apply a new result when it changes | [src/game/battle/character_state.c](../../src/game/battle/character_state.c) |
| `fn_80022F74` | Battle | the command ring's party status panel task (battle_status_panel_task; undrawn while SKIES_LIVE=hud keeps its own boxes) | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_8002356C` | Battle | draw a party member's status box | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80023D6C` | Battle, the remaining small files | draw up to four digits of a value | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80023FEC` | Battle, the remaining small files | pick the HUD resource for a digit selector | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80025518` | Battle | element icon colour | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80025624` | Battle | battle command wheel task | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80026B20` | Battle | battle command wheel help texts | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80026FEC` | Battle, the remaining small files | step the title and loading screen text | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80027484` | Battle, the remaining small files | rebuild the title screen texts for modes 1 and 2 | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_800277F4` | Battle, the remaining small files | lay the title texts out on an arc | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80027C04` | Battle | battle spirit gauge task (battle_gauge_hud_task; SKIES_LIVE=hud keeps it up) | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_800290A8` | Battle, the remaining small files | test mask bits of a status window | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_8002923C` | Battle, the remaining small files | clear or latch mask bits on a status window | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80029364` | Functions that shared another function's marker | start or end a status window's activity | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_8002942C` | Functions that shared another function's marker | set a status window's state | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_800294E8` | Functions that shared another function's marker | clear the activity of all twelve status windows | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_800295E0` | Functions that shared another function's marker | clear one status window's activity | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_8002962C` | Functions that shared another function's marker | mark one status window active | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80029678` | Functions that shared another function's marker | whether a status window slot is occupied | [src/game/battle/party_hud.c](../../src/game/battle/party_hud.c) |
| `fn_80029980` | Battle status window and effects | keep a status window from overlapping its neighbours | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80029B70` | Battle status window and effects | place an object's name label on screen | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002A034` | Battle status window and effects | build a status window's icon entries | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002A574` | Battle | battle status window task | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002B200` | Battle status window and effects | draw a coloured connector between two screen points | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002B970` | Battle status window and effects | draw a four-corner textured quad | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002BC4C` | Battle status window and effects | the bookkeeping of a knock-out: mark the member down, count the kill, add the rewards, roll the drop | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002BD88` | Battle status window and effects | apply one battle effect record (filtered by the target's flags only while an action plays) | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C0FC` | Battle status window and effects | battle effect: damage, clearing status 0x40000 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C188` | Battle status window and effects | battle effect: damage (forwarder) | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C1A8` | Battle status window and effects | battle effect: set status 0x40000 with 0x400 and 0x1000000 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C28C` | Battle status window and effects | battle effect: set status 0x400000 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C41C` | Battle status window and effects | battle effect: damage, then status 0x400 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C4A0` | Battle status window and effects | battle effect: damage, then defeat outright | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C5E8` | Battle status window and effects | battle effect: set status 0x10 and 0x4 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C61C` | Battle status window and effects | battle effect: heal a party member, damage an enemy | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C698` | Battle status window and effects | battle effect: damage (forwarder) | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C810` | Battle status window and effects | battle effect: fill the +8 value to 100 with status 0x4 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C874` | Battle status window and effects | battle effect: damage (forwarder) | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C894` | Battle status window and effects | battle effect: set status 0x40 and clear its 16 values | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C8FC` | Battle status window and effects | battle effect: add Spirit and set status 0x1 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C950` | Battle status window and effects | battle effect: set status 0x10 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C974` | Battle status window and effects | battle effect: set status 0x8 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002C998` | Battle status window and effects | battle effect: fill the +8 value to 100 with status 0x1 and 0x2 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002CA54` | Battle status window and effects | battle effect: add Spirit | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002CA88` | Battle status window and effects | battle effect: set status 0x40000 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002CAD8` | Battle status window and effects | battle effect: clear the member's statuses and stat changes, keeping two boosts | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002CBF8` | Battle status window and effects | battle effect: heal and clear every status but 0x8 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002D684` | Battle status window and effects | zero a battle record's stat modifiers and recompute | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002DC14` | Battle status window and effects | battle effect: take the amount from a member's HP (where a hit's damage lands) | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002DD8C` | Battle status window and effects | apply the result held in a slot's piece as one effect | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002E320` | Battle status window and effects | apply a finished action's value and start the follow-up | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002EB4C` | Battle | reaction mode pick (counter) | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002ECA4` | Battle status window and effects | a character's hit event reaches its target: lands the waiting result and sets up the reaction | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002EEFC` | Battle status window and effects | collect the members that respond to an object | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002F0E0` | Battle status window and effects | collect the flags of every battle actor | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002F35C` | Battle status window and effects | advance the battle's music step queue | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002F46C` | Battle status window and effects | fill the render sizes for the current pass | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002F598` | Battle status window and effects | test that a row's ten state flags are all set | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002F630` | Battle status window and effects | clear the ten state flags | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002F670` | Battle status window and effects | empty setup hook called by fn_8000ABCC | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002F80C` | Battle status window and effects | queue the model files of a range of battle characters | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002FA00` | Battle status window and effects | register the model files of a range of battle characters | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8002FE10` | Battle status window and effects | register the enemies' model link files | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800300C4` | Battle status window and effects | look up the task callback of a kind | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800303EC` | Battle status window and effects | count the keyed resources still loading | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800304DC` | Battle | battle intro task | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800308FC` | Battle status window and effects | format a character's model file name | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800309C0` | Battle status window and effects | load the stage models, then initialise six float states | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80030AE8` | Battle status window and effects | give a slot's status code from its flags | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_8003146C` | Battle status window and effects | test whether an action's value is applied reversed | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800314FC` | Battle status window and effects | test for actions 0x1F and 0x20 | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80031524` | Battle status window and effects | test an id against several ranges | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80031580` | Battle status window and effects | set a slot's activity mode unless mode 2 is blocked | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80031788` | Battle status window and effects | clear a slot's availability bit when its state bit is clear | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800317B8` | Battle status window and effects | refresh the slot states unless suppressed | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_800324B8` | Battle status window and effects | send a status window its step 9 and state, gated | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80032AD8` | Battle status window and effects | forward to battle_ninja_tree_write_material_word | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80032AF8` | Battle status window and effects | set a status window's mask, gated | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80032B4C` | Battle status window and effects | forward to the status window reset | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80032B6C` | Battle status window and effects | send a status window a step, gated | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80032BBC` | Battle status window and effects | show or hide a status window, gated | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80032C68` | Battle status window and effects | empty hook called when the battle resources are not ready | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80032FC4` | Graphics | draw a two-point coloured line | [src/game/battle/status_window.c](../../src/game/battle/status_window.c) |
| `fn_80033050` | Battle drawing, commands and maths helpers | submit a textured, coloured quad from a draw record | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_8003316C` | Graphics | submit a ribbon segment's draw record | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800331B0` | Battle drawing, commands and maths helpers | initialise a two-word record with fixed constants | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800333A0` | Battle drawing, commands and maths helpers | submit a four-vertex textured packet at the shared depth | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800334B8` | Battle drawing, commands and maths helpers | draw a textured or flat quad | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800339B0` | Battle drawing, commands and maths helpers | copy one of four eight-value presets | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80033EA0` | Battle drawing, commands and maths helpers | update an effect state and its four colours | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800341B0` | Battle drawing, commands and maths helpers | draw a six-point axis marker around a centre | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80034690` | Battle drawing, commands and maths helpers | draw the full-screen fade quad | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_8003484C` | Graphics | command-task screen effect: model or full-screen fade quad | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80035140` | Battle drawing, commands and maths helpers | dispatch a one-pointer model operation by mode | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800351B4` | Battle drawing, commands and maths helpers | dispatch a two-pointer model operation by mode | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80035228` | Battle drawing, commands and maths helpers | dispatch a two-pointer and scalar model operation by mode | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_8003529C` | Battle drawing, commands and maths helpers | dispatch an animation operation by mode with the guard cleared | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80035380` | Battle drawing, commands and maths helpers | dispatch a two-pointer and scalar model operation by mode (second family) | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800353F4` | Battle drawing, commands and maths helpers | dispatch a three-pointer and scalar model operation by mode | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80035468` | Battle drawing, commands and maths helpers | dispatch a three-pointer and scalar model operation by mode (second family) | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80035518` | Graphics | effect quad builder (packed ARGB colour words) | [graphics.md](graphics.md#fn_80035518-effect-quad-builder) |
| `fn_80035708` | Battle drawing, commands and maths helpers | draw a quad from a four-corner source, textured or coloured | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800358F8` | Battle drawing, commands and maths helpers | get the render submit flags word | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800364B8` | Battle drawing, commands and maths helpers | get an entry's status, creating its fallback payload on failure | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_800364F4` | Battle drawing, commands and maths helpers | count 16-byte records through the sentinel | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80036630` | Battle drawing, commands and maths helpers | empty callback of commands 0x59 and 0x5A | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80036794` | Battle drawing, commands and maths helpers | look up a keyed command handler | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_80036A38` | Battle | resource command MOT PLAY(FP) | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_8003732C` | Battle drawing, commands and maths helpers | dispatch a group-5 "(FP)" command | [src/game/battle/command_entries.c](../../src/game/battle/command_entries.c) |
| `fn_8003801C` | Battle drawing, commands and maths helpers | reset the stage state's transitions | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003DAD0` | Battle drawing, commands and maths helpers | create a battle task node for a callback | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003DB34` | Battle drawing, commands and maths helpers | create a battle task node and count it | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003DBAC` | Battle drawing, commands and maths helpers | format a resource id as its seven-digit name | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003DCF4` | Battle drawing, commands and maths helpers | test whether a command's kind and sub match the context actor | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003DE8C` | Battle drawing, commands and maths helpers | test a kind and sub against another pair | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003E084` | Battle drawing, commands and maths helpers | create the STV sample-bank load task with the default name | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003E0F4` | Battle drawing, commands and maths helpers | create the STV sample-bank load task for one or two indices | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003E1BC` | Battle drawing, commands and maths helpers | create the STV load task with two sample names | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003E464` | Battle drawing, commands and maths helpers | format a random member of the current sample family | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003E4CC` | Battle drawing, commands and maths helpers | map the battle state to its sample family base | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003E7A4` | Battle drawing, commands and maths helpers | map a selector to its mode code | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003F5B8` | Battle drawing, commands and maths helpers | request the voice streams an actor's action mode needs | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003FA30` | Battle drawing, commands and maths helpers | publish the sound id of a member action | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003FB70` | Battle drawing, commands and maths helpers | create the shared event object for a state | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003FC18` | Battle drawing, commands and maths helpers | publish the active state as a shared event value | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_8003FF7C` | Battle drawing, commands and maths helpers | map an id through a halfword table | [src/game/battle/commands.c](../../src/game/battle/commands.c) |
| `fn_800402FC` | Renderer | free a matrix attached to a model joint | [src/game/battle/effect_render.c](../../src/game/battle/effect_render.c) |
| `fn_8004034C` | Renderer | attach a new matrix to a model joint | [src/game/battle/effect_render.c](../../src/game/battle/effect_render.c) |
| `fn_800403AC` | Renderer | value of a looping keyframe table at a tick | [src/game/battle/effect_render.c](../../src/game/battle/effect_render.c) |
| `fn_80046DE4` | Battle | draw a battle character with an effect colour | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_800470F0` | Battle, the remaining small files | submit a quad with a fade added to its colours | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_80047214` | Battle, the remaining small files | set two render states from four flag bits | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_8004754C` | Battle, the remaining small files | draw a polyline with a sine displacement | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_80047A68` | Graphics | draw an effect's triangle fragments at one alpha | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_80048DF0` | Battle, the remaining small files | initialise a matrix, translate and rotate | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_80048E58` | Battle, the remaining small files | spawn the trail task from a record with optional override data | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_80049130` | Battle, the remaining small files | spawn the trail task from the current task's payload | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_800492C0` | Battle, the remaining small files | spawn the trail task from a record carrying its own block fields | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_8004A028` | Battle, the remaining small files | command task: run four timed actions | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_8004BFD8` | Battle, the remaining small files | enable an action-gated state on a character | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_8004C1E4` | Battle, the remaining small files | per-frame handler of a weapon's trail | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_8004DD54` | Battle, the remaining small files | broadcast an effect to the characters related to a node | [src/game/battle/overlays_trails.c](../../src/game/battle/overlays_trails.c) |
| `fn_8004F664` | Battle, the remaining small files | compute interpolation deltas from a base triplet | [src/game/battle/command_lights.c](../../src/game/battle/command_lights.c) |
| `fn_8004F84C` | Battle, the remaining small files | store the fixed default vector of the light commands | [src/game/battle/command_lights.c](../../src/game/battle/command_lights.c) |
| `fn_8005121C` | Battle, the remaining small files | reset the twelve-byte bootstrap dispatch state | [src/game/battle/command_lights.c](../../src/game/battle/command_lights.c) |
| `fn_80051EC8` | Battle, the remaining small files | take the highest point among an object and listed candidates | [src/game/battle/command_camera.c](../../src/game/battle/command_camera.c) |
| `fn_80051FA0` | Battle, the remaining small files | find the farthest point pair among listed candidates | [src/game/battle/command_camera.c](../../src/game/battle/command_camera.c) |
| `fn_8005535C` | Battle, the remaining small files | derive a current position from a source and keep it as the previous | [src/game/battle/command_camera.c](../../src/game/battle/command_camera.c) |
| `fn_800553B4` | Battle, the remaining small files | set up the capture texture, retrying once | [src/game/battle/command_camera.c](../../src/game/battle/command_camera.c) |
| `fn_80056F30` | Battle, the remaining small files | step a fade value up toward 0.0 | [src/game/battle/command_fades.c](../../src/game/battle/command_fades.c) |
| `fn_80056FA4` | Battle, the remaining small files | store one of two start constants | [src/game/battle/command_fades.c](../../src/game/battle/command_fades.c) |
| `fn_80056FC4` | Battle, the remaining small files | step a fade value down toward -1.0 | [src/game/battle/command_fades.c](../../src/game/battle/command_fades.c) |
| `fn_800608C8` | Battle | random camera angle | [battle.md](battle.md#fn_800608c8-random-camera-angle) |
| `fn_8006097C` | Battle drawing, commands and maths helpers | store a rumble packet for the end of the frame | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80060A54` | Battle drawing, commands and maths helpers | refresh whether rumble is available | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80060AB4` | Battle drawing, commands and maths helpers | flush the deferred rumble packet | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80060B98` | Battle drawing, commands and maths helpers | test whether a point lies in a triangle on the XZ plane | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80060DFC` | Battle drawing, commands and maths helpers | rotate a basis by distance and heading and add the movement delta | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80060F6C` | Battle drawing, commands and maths helpers | set, clear or test a bit in a word array | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061114` | Battle drawing, commands and maths helpers | step a float toward a limit | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_8006116C` | Battle drawing, commands and maths helpers | scale a 16-bit value to a float, wrapping negatives | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_800611C0` | Battle drawing, commands and maths helpers | step a vector toward a target | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061340` | Battle drawing, commands and maths helpers | step a vector's X and Z toward targets | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061450` | Battle drawing, commands and maths helpers | reduce each component by a scaled gap | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061654` | Battle drawing, commands and maths helpers | rotate a point about a pivot by three angles | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_800617A8` | Battle drawing, commands and maths helpers | project the distance of two points along Z, signed by height order | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_800618FC` | Battle drawing, commands and maths helpers | build a camera offset from distance, a Z offset and a rotation | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061ABC` | Battle drawing, commands and maths helpers | camera offset from two points through a yaw and pitch | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061C80` | Battle drawing, commands and maths helpers | rotate a Z-axis vector in one of three rotation orders | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061E34` | Battle drawing, commands and maths helpers | rotate a constructed vector by one angle, then by a three-word rotation | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_80061F58` | Battle drawing, commands and maths helpers | allocate tracked memory and fill it | [src/game/battle/glow_headings.c](../../src/game/battle/glow_headings.c) |
| `fn_8006228C` | Battle action handlers | command task: count a shared value down to zero | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80065498` | Battle action handlers | match the cut camera's yaw target to a character's angle | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80067DFC` | Battle action handlers | dispatch a record by its halfword pair | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006801C` | Battle action handlers | register Cupil's model set | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068190` | Battle action handlers | format the selected model's file name | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068348` | Battle action handlers | convert a stored model number to the model table index | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_800683D8` | Battle action handlers | validate and dispatch a battle action on a target | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068640` | Battle action handlers | check that an action from source can act on target | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068778` | Battle action handlers | battle action: give the target a timed result | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068810` | Battle action handlers | battle action: set the effect with the weapon's level as amount | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_800688C4` | Battle action handlers | store an effect code in a slot's result record | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068BE0` | Battle action handlers | battle action: roll a status effect, then damage | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068E20` | Battle action handlers | battle action: summon an enemy and dismiss those of another kind | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80068F68` | Battle action handlers | battle action: hold the target | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069008` | Battle action handlers | battle action: status roll and damage, then the source gives up all its HP | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069070` | Battle action handlers | battle action: damage, then the source gives up all its HP | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_800690DC` | Battle action handlers | battle action: amounts for a full restore | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069150` | Battle action handlers | battle action: copy an item's two parameters to the target | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_800691D8` | Battle action handlers | battle action: amount from the gap between two member bytes | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006922C` | Battle action handlers | store an action's power and flag in the target's result | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_800695A0` | Battle action handlers | battle action: damage only when a rolled byte is non-zero | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069684` | Battle action handlers | battle action: roll damage with value 0 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_800696A8` | Battle action handlers | battle action: roll whether a status effect lands | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069AE4` | Battle action handlers | battle action: restore all of the target's HP | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069B58` | Battle action handlers | battle action: store one rolled result on source and target | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069C24` | Battle action handlers | battle action: amount from a lookup, doubled | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069CD8` | Battle action handlers | battle action: set the effect unless the target has status 0x6100 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069D34` | Battle action handlers | battle action: restore all of the party's Spirit | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069DA0` | Battle action handlers | battle action: store the action's power, no status check | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069E4C` | Battle action handlers | battle action: store the action's power unless the target is excluded | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_80069FF4` | Battle action handlers | battle action: effect 0x1E directly, others by status roll | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A078` | Battle action handlers | battle action: revive the target with full HP | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A114` | Battle action handlers | battle action: roll to revive the target with half HP | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A1F4` | Battle action handlers | battle action: effects 0x12 onward, each blockable by the target | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A2C8` | Battle action handlers | battle action: damage, keeping the effect pending | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A388` | Battle action handlers | battle action: set the effect unless the target has status 0x2100 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A3E4` | Battle action handlers | battle action: roll the three status effects of an attack | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A70C` | Battle action handlers | battle action: status roll unless the target has status 0x7150 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A774` | Battle action handlers | battle action: status roll unless the target has status 0x6350 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A7DC` | Battle action handlers | battle action: status roll, then copy a value from the source (copy a) | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A8A8` | Battle action handlers | battle action: status roll, then copy a value from the source (copy b) | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006A974` | Battle action handlers | battle action: status roll, then copy a value from the source (copy c) | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006AA40` | Battle action handlers | battle action: roll a status effect, then damage (status mask 0x2150) | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006AB04` | Battle action handlers | battle action: status roll unless the target has status 0x2150 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006AB6C` | Battle action handlers | battle action: set the effect when the target has a linked value, else damage | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006AC68` | Battle action handlers | battle action: roll a status effect, then damage (status mask 0x61D0) | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006AD44` | Battle action handlers | battle action: status roll unless the target has status 0x61D0 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006ADAC` | Battle action handlers | battle action: restore all of the target's HP (second copy) | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006AE20` | Battle action handlers | battle action: work out an attack's power and mark the target hit | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006AFD0` | Battle | damage of one battle action | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006B3C4` | Battle action handlers | battle action: set the target's status bit 0x1 | [src/game/battle/command_actions.c](../../src/game/battle/command_actions.c) |
| `fn_8006B3EC` | Battle slots, camera and resources | initialise six float states | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006B460` | Battle slots, camera and resources | empty task callback of descriptor type 3 | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006B464` | Battle slots, camera and resources | empty task callback of descriptor type 1 | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006B468` | Battle slots, camera and resources | empty task callback of descriptor type 0 | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006B5B8` | Battle slots, camera and resources | release the registry slot holding a descriptor | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006B6F4` | Battle slots, camera and resources | get a registry slot's entry pointer | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006B71C` | Battle | light registry reset | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006B8A8` | Battle slots, camera and resources | apply the control state to the paired effect channels | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006BD84` | Battle slots, camera and resources | initialise a registry slot | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006BDB4` | Tasks and actors | start a stage light task | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006C124` | Memory and loading | battle character loader task | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006C860` | Battle slots, camera and resources | join two strings into a path and test that the disc has it | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006C8C4` | Battle slots, camera and resources | test that the battle state word +0x68 is zero | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006C8DC` | Battle slots, camera and resources | write the battle resource directory for a name | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006C9AC` | Battle slots, camera and resources | find the n-th node of an object tree in preorder | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006D1C4` | Battle slots, camera and resources | test that the queued resource work is done | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006D2C4` | Battle slots, camera and resources | sum the pending counts of the resource list | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006D308` | Battle slots, camera and resources | sweep the resource list once nothing is pending | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006D524` | Battle slots, camera and resources | finish the resource cleanup once every request has cleared | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006D8DC` | Battle slots, camera and resources | release one reference to an MLD file id | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006DA04` | Battle slots, camera and resources | classify an encoded id into the special set | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006DAF8` | Battle slots, camera and resources | find a named payload in a record table | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006E5BC` | Battle slots, camera and resources | test that a resource block's entry keys are unique | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006E810` | Battle slots, camera and resources | find the live list node of an id | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006E898` | Battle slots, camera and resources | test whether a named live node exists | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006EDA0` | Battle slots, camera and resources | pick the next usable entry of the rotating selector table | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006EF48` | Battle | Spirit recovery at the end of a round | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8006F4B0` | Battle | battle results: rewards | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_80070C18` | Battle | build the round's turn order (phase 2) | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_8007181C` | Battle slots, camera and resources | reconcile the active selection and publish the next state | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_80071A78` | Battle slots, camera and resources | move two vectors toward each other | [src/game/battle/mld_references.c](../../src/game/battle/mld_references.c) |
| `fn_80071C34` | Battle drawing, commands and maths helpers | heading between two XZ points | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80071D0C` | Battle drawing, commands and maths helpers | offset a position along a pitch and yaw | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80071EEC` | Battle drawing, commands and maths helpers | angles of the direction from b to a | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80071F84` | Battle drawing, commands and maths helpers | angles of the direction from a to b | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_8007201C` | Battle drawing, commands and maths helpers | convert a direction vector to pitch and yaw | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80072DD4` | Battle drawing, commands and maths helpers | build an enemy model name and resolve it | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80072E8C` | Battle drawing, commands and maths helpers | format an enemy model file name | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073024` | Battle drawing, commands and maths helpers | register the crew special's resource names | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073B48` | Battle drawing, commands and maths helpers | list the active crew selectors in table order | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073C44` | Battle drawing, commands and maths helpers | apply a mode to the battle objects by side | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073D0C` | Battle drawing, commands and maths helpers | empty object callback (index 6) | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073D10` | Battle drawing, commands and maths helpers | empty object callback (kind 0) | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073D14` | Battle drawing, commands and maths helpers | empty object callback (kind 20 and 16) | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073D18` | Battle drawing, commands and maths helpers | set the hide bit on one node of two node arrays | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073D3C` | Battle drawing, commands and maths helpers | swap two trees' models, allocating the scratch list first | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073DD0` | Battle drawing, commands and maths helpers | lend one tree's polygon or vertex lists to another's models (turned to stone, cured) | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073F14` | Battle drawing, commands and maths helpers | copy the records chosen by a bitset | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80073FB8` | Battle drawing, commands and maths helpers | copy the first word of 0x34-byte records, all or one | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80074968` | Battle drawing, commands and maths helpers | allocate and fill a record array from an object | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80074D78` | Battle drawing, commands and maths helpers | run one object operation and return 1 | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80074D9C` | Battle drawing, commands and maths helpers | flag an owner whose name is an MA..0 or CR name | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80075040` | Battle drawing, commands and maths helpers | forward to the recursive node mask operation | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_8007576C` | Battle drawing, commands and maths helpers | forward to the show-or-hide of a node tree | [src/game/battle/crew_special.c](../../src/game/battle/crew_special.c) |
| `fn_80075D24` | Battle slots, camera and resources | set an actor's flag 2 while its +0x68 value is zero | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80075D64` | Battle slots, camera and resources | poll an actor's pending bit 31 | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007629C` | Battle slots, camera and resources | apply or release the matrix state of every registration of a handle | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007638C` | Battle slots, camera and resources | remove a motion-matrix registration by tree position | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80076584` | Battle slots, camera and resources | recompute a party member's battle stats | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80077428` | Battle | battle set-up: members and formation | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80077B88` | Battle | enemy config record lookup | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80077CCC` | Battle slots, camera and resources | test whether a present party member carries a target's flag | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80077D40` | Battle slots, camera and resources | drop one reference to an id in the 80-entry table | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80077DA0` | Battle slots, camera and resources | add a reference to an id in the 80-entry table | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80077E34` | Battle slots, camera and resources | map the previous route through a lookup table | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80077E60` | Battle slots, camera and resources | test whether a party member may equip an item | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007814C` | Battle slots, camera and resources | load a party slot's record into its battle state | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007833C` | Battle slots, camera and resources | read the selected slot's command state | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80078354` | Battle slots, camera and resources | look up an enemy resource's class byte | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80078370` | Battle slots, camera and resources | look up an item's class byte | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007838C` | Battle slots, camera and resources | look up a weapon's class byte | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80078478` | Battle | battle slot presentation-code lookup | [battle.md](battle.md#fn_80078478-battle-slot-presentation-code-lookup) |
| `fn_800785EC` | Battle slots, camera and resources | test that a member record is present and able | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80078610` | Battle slots, camera and resources | test that a battle slot is present and able | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80078658` | Battle slots, camera and resources | spawn one of two battle helper tasks | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_800786C0` | Battle slots, camera and resources | step the battle log message | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80078A20` | Battle slots, camera and resources | pick and submit a table message for the current category | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80078D24` | Battle slots, camera and resources | resolve the party position a slot's command points at | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_80079C5C` | Battle slots, camera and resources | battle menu task: choose a party member | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007A890` | Battle slots, camera and resources | battle menu task: choose a category and an entry | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007B958` | Battle | store a chosen command and open its target cursor | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007BC6C` | Battle | battle S-move list | [battle.md](battle.md#fn_8007bc6c-battle-s-move-list) |
| `fn_8007C600` | Battle slots, camera and resources | dispatch a battle menu mode | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007C9CC` | Battle slots, camera and resources | score the active channel's readiness | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007D318` | Battle slots, camera and resources | move a battle menu task to its finish state | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007D3D0` | Battle slots, camera and resources | open the battle command menu task | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007D42C` | Audio | battle-music mood task (boss battle banks m0460/m0462) | [audio.md](audio.md#fn_8007d42c-battle-music-mood-task) |
| `fn_8007DE54` | Battle slots, camera and resources | a small battle helper task | [src/game/battle/slot_state.c](../../src/game/battle/slot_state.c) |
| `fn_8007E264` | Battle pieces and character state | store 0.0 and return 1 | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007E274` | Battle pieces and character state | start the stage state's bit-30 transition | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007E2D8` | Battle pieces and character state | start the stage state's bit-31 transition | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007E344` | Battle pieces and character state | start the stage state's bit-28 transition | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007E3A8` | Battle pieces and character state | start the stage state's bit-29 transition | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007E414` | Battle pieces and character state | set or clear the stage state's flag 0x04000000 | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007E678` | Battle pieces and character state | set bit 0x800 and store the mask | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007EB74` | Battle pieces and character state | get a slot's nested payload pointer | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007EB9C` | Battle pieces and character state | forward to battle_piece_touches | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007F00C` | Battle pieces and character state | hit reaction of one target (command kinds 2, 3, 5, 8, 12) | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007F270` | Battle pieces and character state | apply a kind-1 command's reaction to its target group | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007F6E4` | Battle pieces and character state | hit reaction of one target (command kind 1) | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007FCF0` | Battle pieces and character state | read a slot payload's signed +6 halfword | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007FD20` | Battle | let off a slot that a move with an area did not touch | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007FE0C` | Battle pieces and character state | skip the straight run of a grid path | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8007FFE8` | Battle pieces and character state | filter a slot's readiness against its actor state | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80080710` | Battle pieces and character state | choose a one-cell step away from the nearest candidate | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8008100C` | Battle pieces and character state | decide whether a target slot can be chosen by the acting slot | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_800810FC` | Battle pieces and character state | reset a slot to state 4 | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081134` | Battle pieces and character state | set a slot's state and restart it | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081168` | Battle pieces and character state | change a slot's state, consuming the pending reaction flag | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_800811E4` | Battle pieces and character state | pick a slot's idle state | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081350` | Battle pieces and character state | copy the board grid and mark a piece's cell | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081648` | Battle pieces and character state | mark the cells a piece crossed on its last move | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8008178C` | Battle pieces and character state | move a piece's footprint to a cell if it fits | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_800819D0` | Battle pieces and character state | whether the target of a weapon hit counterattacks (the counter roll) | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081B94` | Battle pieces and character state | resolve a weapon hit on one slot | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081DE0` | Battle pieces and character state | start an action on the chosen target and pick its effect | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081EF4` | Battle pieces and character state | land the result a slot's piece is holding | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80081FEC` | Battle pieces and character state | classify a slot's command into its resource byte | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_8008210C` | Battle pieces and character state | the acting slot's command resource byte (the callee's r3, from a function the decomp declares void) | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80082134` | Battle | apply the acting slot's command to one target | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_800823E4` | Battle pieces and character state | walk the rest of a piece's path and mark the grid | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_800824F0` | Battle pieces and character state | choose a neighbouring cell by preferred direction | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80082840` | Battle pieces and character state | claim a placement cell and queue it | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80082948` | Battle pieces and character state | spread a claim to a cell's neighbours | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80082AC0` | Battle pieces and character state | test whether an actor's square footprint fits at a cell | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80082C98` | Battle pieces and character state | record a formation cell for a pair of actors | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80083728` | Battle pieces and character state | validate a candidate target for a piece | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80083878` | Battle pieces and character state | measure a slot's grid distance and move cost to a point | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_800839D8` | Battle pieces and character state | collect the board's candidate targets for a slot | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80083ACC` | Battle pieces and character state | pick the last of the sorted candidates | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80083BAC` | Battle pieces and character state | pick the first of the sorted candidates | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80083C50` | Battle pieces and character state | pick the first candidate the piece accepts | [src/game/battle/pieces.c](../../src/game/battle/pieces.c) |
| `fn_80083F34` | Battle board and AI | turn a board cell number into a coordinate | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80083FF8` | Battle board and AI | turn three board cell numbers into a position | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80084570` | Battle board and AI | place every piece on the board grid | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80085414` | Battle board and AI | choose an item for a party slot at random | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_800855AC` | Battle board and AI | choose or keep a party slot's target | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008571C` | Battle board and AI | set a party slot's target to suit its command | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_800858B8` | Battle | Run command | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80085ADC` | Battle | Focus command | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80085C88` | Battle | Guard command | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80085CE0` | Battle board and AI | slot task: an interaction applied to a target | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80086308` | Battle | weapon attack state machine (Attack command) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80086C48` | Battle board and AI | forward to battle_piece_task_idle | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80087054` | Battle board and AI | forward to battle_piece_task_idle (second copy) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80087844` | Battle board and AI | slot task: an interaction between two slots | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80087F6C` | Battle board and AI | slot task: move a piece across the board | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80088ABC` | Battle board and AI | the guard command's twin with its own idle callback | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80088B14` | Battle board and AI | slot task: try to leave the battle | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80088CE8` | Battle board and AI | AI target pick: the forced target, or a random party member without status 0x4000 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80088F60` | Battle board and AI | AI target pick 22: empty, so the target is the acting slot | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80088F64` | Battle board and AI | AI target pick: the party member with the highest magic | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089074` | Battle board and AI | AI target pick: the party member with the highest attack | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089184` | Battle board and AI | AI target pick: a random party member without status bit 0x80 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_800892AC` | Battle board and AI | AI target pick: a random party member without status bit 0x1000 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_800893D4` | Battle board and AI | AI target pick: a random party member without status bit 0x80000 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_800894FC` | Battle board and AI | AI target pick: a random party member without status bit 0x400 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089624` | Battle board and AI | AI target pick: a random party member without status bit 0x200 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008974C` | Battle board and AI | AI target pick: a random party member without status bit 0x800 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089874` | Battle board and AI | AI target pick: a random party member without status bit 0x4000 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008999C` | Battle board and AI | pick a target from either side | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_800899C0` | Battle board and AI | AI target pick: a random enemy without flag bits 3 and 4 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089AA0` | Battle board and AI | AI target pick: the enemy with the highest Quick | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089BA4` | Battle board and AI | AI target pick: the enemy with the highest magic defence | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089CA8` | Battle board and AI | AI target pick: the enemy with the highest magic | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089DAC` | Battle board and AI | AI target pick: the enemy with the least HP | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089E3C` | Battle board and AI | AI target pick: the enemy with the most HP | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089EC8` | Battle board and AI | AI target pick: a random enemy | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_80089F78` | Battle board and AI | AI target pick: the party member with the least HP | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A004` | Battle board and AI | AI target pick: the party member with the most HP | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A08C` | Battle board and AI | AI target pick: a random party member | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A12C` | Battle board and AI | pick a target on the party side | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A150` | Battle board and AI | AI target pick 0, the default: the last candidate with flag 1 (returns it, as retail leaves it in r3) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A174` | Battle board and AI | choose or keep an enemy slot's target | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A280` | Battle board and AI | set an enemy slot's target to suit its command | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A424` | Battle board and AI | assign an enemy's command from its AI program; with --scripts its Lua decides (decision 0023) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A880` | Battle board and AI | AI condition: take the actor's Target Search bit (+0x10 bit 0x20000) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A8B4` | Battle board and AI | AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A8E8` | Battle board and AI | AI condition: exactly three enemies are present | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A948` | Battle board and AI | AI condition: all four party members are present | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008A9A8` | Battle board and AI | AI condition: exactly three party members are present | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AA08` | Battle board and AI | AI condition: exactly two party members are present | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AA68` | Battle board and AI | AI condition: exactly one party member is present | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AAC8` | Battle board and AI | AI condition: the actor's first halfword is zero | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AAD8` | Battle board and AI | AI condition: the actor used Destruction or Neglora this round or last | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AB00` | Battle board and AI | AI condition: some party member's first halfword is positive | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AB74` | Battle board and AI | AI condition: some party member has status bit 0x200000 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008ABE8` | Battle board and AI | AI condition: some party member has status bit 0x100000 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AC5C` | Battle board and AI | AI condition: every party member has status bit 0x80000 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008ACD0` | Battle board and AI | AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 55) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AD04` | Battle board and AI | AI condition: at most three enemies are present | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AD6C` | Battle board and AI | AI condition: take the actor's aimed-this-round bit (+0x10 bit 0x2000) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008ADA0` | Battle board and AI | AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 52) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008ADD4` | Battle board and AI | AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 51) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AE08` | Functions that shared another function's marker | AI condition: the actor used an enemy move this round (+0x10 bit 0x8000) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AE24` | Functions that shared another function's marker | AI condition: the actor cast a spell this round (+0x10 bit 0x4000) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AE40` | Battle board and AI | AI condition: take the actor's aimed-this-round bit (+0x10 bit 0x2000) (condition 48) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AE74` | Battle board and AI | AI condition: the actor has used HP Absorb twice this battle (+0x10 bit 0x1000) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AE90` | Battle board and AI | AI condition: the actor has used HP Absorb this battle (+0x10 bit 0x800) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AEAC` | Battle board and AI | AI condition: Vyse's level is at least 8 above the actor's | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AEDC` | Battle board and AI | AI condition: Vyse's level is at least 4 above the actor's | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AF0C` | Battle board and AI | AI condition: the actor has used healing moves twice this battle (+0x10 bit 0x400) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AF28` | Battle board and AI | AI condition: the actor has used a healing move this battle (+0x10 bit 0x200) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AF44` | Battle board and AI | AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 41) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AF78` | Battle board and AI | AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 40) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008AFAC` | Battle board and AI | AI condition: some enemy has a quarter of its HP or less | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B02C` | Battle board and AI | AI condition: some enemy has half of its HP or less | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B0AC` | Battle board and AI | AI condition: the round counter is 5 or more | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B0CC` | Functions that shared another function's marker | AI condition: the actor has cast other spells twice this battle (+0x10 bit 0x80) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B0E8` | Functions that shared another function's marker | AI condition: the actor has cast another spell this battle (+0x10 bit 0x40) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B104` | Functions that shared another function's marker | AI condition: the actor has cast attack spells twice this battle (+0x10 bit 0x20) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B120` | Functions that shared another function's marker | AI condition: the actor has cast an attack spell this battle (+0x10 bit 0x10) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B13C` | Functions that shared another function's marker | AI condition: the actor has cast healing spells twice this battle (+0x10 bit 0x8) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B158` | Functions that shared another function's marker | AI condition: the actor has cast a healing spell this battle (+0x10 bit 0x4) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B174` | Battle board and AI | AI condition: always true | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B17C` | Battle board and AI | AI condition: a 91 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B1D0` | Battle board and AI | AI condition: a 81 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B224` | Battle board and AI | AI condition: a 71 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B278` | Battle board and AI | AI condition: a 61 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B2CC` | Battle board and AI | AI condition: a 51 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B320` | Battle board and AI | AI condition: a 41 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B374` | Battle board and AI | AI condition: a 31 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B3C8` | Battle board and AI | AI condition: a 21 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B41C` | Battle board and AI | AI condition: a 11 in 100 chance | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B470` | Battle | AI condition: party Spirit at or below a quarter | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B4A0` | Battle | AI condition: party Spirit at or below half | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B4D0` | Battle | AI condition: party Spirit full | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B4F8` | Battle board and AI | AI condition: the actor is the only enemy left | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B55C` | Battle board and AI | AI condition: the actor has status bit 0x200 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B568` | Battle board and AI | AI condition: the round counter equals 8 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B580` | Battle board and AI | AI condition: the round counter equals 4 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B598` | Battle board and AI | AI condition: the round counter equals 3 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B5B0` | Battle board and AI | AI condition: the round counter equals 2 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B5C8` | Battle board and AI | AI condition: the round counter equals 1 | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B5E0` | Battle board and AI | AI condition: every party member is more than 45 away (table entry 10) | [src/game/battle/board_ai.c](../../src/game/battle/board_ai.c) |
| `fn_8008B600` | Battle AI tests, slot tasks and ship records | AI test 9: some party member is at least 45 away | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B6C4` | Battle AI tests, slot tasks and ship records | AI test 8: some party member is at least 30 away | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B788` | Battle AI tests, slot tasks and ship records | AI test 7: every party member is more than 45 away | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B84C` | Battle AI tests, slot tasks and ship records | AI test 6: every party member is more than 30 away | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B910` | Functions that shared another function's marker | AI condition: the actor lost HP to a spell this round (+0x10 bit 0x2) | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B92C` | Functions that shared another function's marker | AI condition: the actor lost HP this round (+0x10 bit 0x1) | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B948` | Battle AI tests, slot tasks and ship records | AI test: HP at most a tenth of the maximum | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B97C` | Battle AI tests, slot tasks and ship records | AI test: HP at most a quarter of the maximum | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B9A0` | Battle AI tests, slot tasks and ship records | AI test: HP at most half of the maximum | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008B9C8` | Battle AI tests, slot tasks and ship records | AI test 0: HP equals the maximum | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008BE94` | Battle AI tests, slot tasks and ship records | slot task: enter slot state 0x13, then release | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008BFDC` | Battle | battle piece task: wait, reselect the idle state and rebuild the work list | [battle.md](battle.md#fn_8008bfdc-battle-piece-task-wait-reselect-the-idle-state-and-rebuild-the-work-list) |
| `fn_8008C124` | Battle AI tests, slot tasks and ship records | slot task: take idle state 2, wait, release | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008C21C` | Battle AI tests, slot tasks and ship records | slot task: choose a board cell to move to | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008C6BC` | Battle AI tests, slot tasks and ship records | slot task: reapply the slot's state, wait, release | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008C7B0` | Battle | battle piece task: two-stage callback state machine | [battle.md](battle.md#fn_8008c7b0-battle-piece-task-two-stage-callback-state-machine) |
| `fn_8008CAB4` | Battle AI tests, slot tasks and ship records | slot task: wait for the mode and pending work, then finish | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008CBB8` | Battle AI tests, slot tasks and ship records | slot task: after slot state 0x16, return to idle or re-place | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008CDA8` | Battle AI tests, slot tasks and ship records | slot task: run an interaction to its end | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008D3B0` | Battle AI tests, slot tasks and ship records | slot task: wait for the slot's operation, then the interaction | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008D4A4` | Battle AI tests, slot tasks and ship records | slot task: start an operation with two mode bytes and finish it | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008D610` | Battle AI tests, slot tasks and ship records | slot task: return to state 0, then reapply | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008D6B4` | Battle AI tests, slot tasks and ship records | slot task: an action shared with the target partner | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008DC1C` | Battle AI tests, slot tasks and ship records | whether a slot may be targeted by the acting character | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008E2B0` | Battle AI tests, slot tasks and ship records | set every active piece but one to idle | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008E338` | Battle AI tests, slot tasks and ship records | set every active slot but one to the routing callback | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008F288` | Battle AI tests, slot tasks and ship records | set the value of a keyed node | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008F434` | Battle AI tests, slot tasks and ship records | last node of a keyed list | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008F508` | Battle AI tests, slot tasks and ship records | remove a keyed node from its list | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008F75C` | Battle AI tests, slot tasks and ship records | empty stub of a debug error screen | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008F8FC` | Battle AI tests, slot tasks and ship records | first nonzero list word at an index along an object chain | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008F9B8` | Battle AI tests, slot tasks and ship records | save or free a world map ship's record | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008FC48` | Battle AI tests, slot tasks and ship records | whether the last ship record load made a new record | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008FC50` | Battle AI tests, slot tasks and ship records | load a world map ship's record into the live buffer | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8008FFA4` | Battle AI tests, slot tasks and ship records | position relative to its world map cell's centre | [src/game/battle/ai_predicates.c](../../src/game/battle/ai_predicates.c) |
| `fn_8009009C` | Field | rescale a vector to a length | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_8009014C` | Field | find a value in a table of 1, 2 or 4 byte entries | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090278` | Field | number of decimal digits of a value | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090378` | Field | one decimal digit of a value | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090404` | Field | draw a textured rectangle on screen | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090518` | Field | zero a run of bytes | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090598` | Field | falloff with distance on the wrapping world map | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090664` | Field | draw a model at a position, rotation and scale | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_800906E8` | Field | draw a lit model at a position, rotation and scale | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_8009076C` | Graphics | draw fn_8009090C's effect quad | [graphics.md](graphics.md#fn_8009076c-draw-fn8009090cs-effect-quad) |
| `fn_80090A20` | Field | scroll a model's texture coordinates | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090A7C` | World map | centre of a 2400-unit grid cell | [world-map.md](world-map.md#fn_80090a7c-centre-of-a-2400-unit-grid-cell) |
| `fn_80090B68` | Field | world position of a world map cell's centre | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090BE4` | World map | grid cell steps of a position | [world-map.md](world-map.md#fn_80090be4-grid-cell-steps-of-a-position) |
| `fn_80090D20` | Field | world map cell of a world position | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090D78` | Battle results screen and field minimap | run the battle results screen for a frame | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090D9C` | Battle results screen and field minimap | start the battle results screen | [src/game/field/effect_quad.c](../../src/game/field/effect_quad.c) |
| `fn_80090EE8` | Field scripts and camera | an empty hook of the player task | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80090EEC` | Field scripts and camera | squared distance from the camera reference to a point ahead of an actor | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80091040` | Field scripts and camera | ease a camera follower toward its target | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80091228` | Field scripts and camera | ease a 16-bit angle toward a target | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800912A8` | Field scripts and camera | step a 16-bit angle toward a target, slowing near it | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800914D8` | Field scripts and camera | step a position toward a target | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800916A8` | Field scripts and camera | march a camera probe toward its target | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009194C` | Field scripts and camera | where a sideways probe meets a wall edge | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80091B4C` | Field scripts and camera | sample the ground along a probe's path | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80094800` | Field scripts and camera | step the follow camera's heading | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800949BC` | Field scripts and camera | turn the follow camera and resolve it against walls | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80094C34` | Field scripts and camera | whether a ground sample leaves room for the camera | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80094CEC` | Field scripts and camera | step the follow camera's heading with the full resolve | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80095220` | Field scripts and camera | an actor's position and rotation for the camera | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80095360` | Field scripts and camera | the tracked actor's position and rotation | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800953E4` | Field scripts and camera | step the free-look camera | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009574C` | Field scripts and camera | ask the camera to leave kind 12 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009578C` | Field scripts and camera | ask the camera for kind 12 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80096230` | Field scripts and camera | camera update entry: set motion mode 7 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800967F0` | Field scripts and camera | initialise a camera kind's motion header | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80096814` | Graphics | camera state update | [graphics.md](graphics.md#fn_80096814-camera-state-update) |
| `fn_8009701C` | Field scripts and camera | camera request: set a signed byte | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009703C` | Field scripts and camera | camera request: set a 16-bit value and two scalars (each at least lbl_80348B80) | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097094` | Field scripts and camera | camera request: set the value at +0x60 and the scalar at +0x64 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800970B4` | Field scripts and camera | camera request: set the values at +0x68 and +0x6A and the scalar at +0x6C | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800970D8` | Field scripts and camera | camera request: set the values at +0x60 and +0x62 and the scalar at +0x64 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800970FC` | Field scripts and camera | camera request: set the scalar at +0x50 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097118` | Field scripts and camera | camera request: set the scalar at +0x4C | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097134` | Field scripts and camera | camera request: set the angle at +0x5A | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097150` | Field scripts and camera | camera request: set the value at +0x58 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009716C` | Field scripts and camera | camera request: set the value at +0x62 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097188` | Field scripts and camera | camera request: set the scalars at +0x54 and +0x5C | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800971A8` | Field scripts and camera | camera request: set the limit at +0x5C | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800971C4` | Field scripts and camera | camera request: set the scalar at +0x54 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800971E0` | Field scripts and camera | camera request: set the three words at +0x34 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097204` | Field scripts and camera | camera request: set the vector at +0x28 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097228` | Field scripts and camera | camera request: set the vector at +0x1C | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009724C` | Field scripts and camera | camera request: set the vector at +0x10 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097270` | Field scripts and camera | camera request: set the eye vector at +0x04 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800972AC` | Field scripts and camera | camera request: ask for kind 15 with no options | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800972C4` | Field scripts and camera | clear the camera request | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097318` | Field scripts and camera | camera request: set or clear flag bit 0 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097350` | Field scripts and camera | enable or disable the field camera | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009761C` | Field scripts and camera | signed difference of two 16-bit angles | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009766C` | Field scripts and camera | create the field camera task | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800976EC` | Field scripts and camera | set the camera selector to 1 | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_800976F8` | Field scripts and camera | reset the camera request and re-arm the camera task | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097720` | Audio | battle sound loader and music start | [audio.md](audio.md#fn_80097720-battle-sound-loader-and-music-start) |
| `fn_80097A1C` | Field scripts and camera | start loading the battle sound bank | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_80097B0C` | Battle | step the battle transition after a field encounter (template draw left out) | [src/game/field/field_camera.c](../../src/game/field/field_camera.c) |
| `fn_8009884C` | Field effects | push a set of effect records along a direction | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_80098A68` | Field effects | advance the angle of a set of effect records | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_80098C58` | Field effects | give a set of effect records random spring speeds | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_80099078` | Field effects | step the springs of a set of effect records | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_80099830` | Field effects | allocate the transition effect's buffers | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_800998F4` | World map | fldCloud2: a cloud layer that follows the ship, tinted by region and scrolled | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_80099F28` | Field | fldColorsky2: a sky dome coloured from seven sample points, with the ambient colour | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_8009A700` | World map | fldColorsky: the world map's sky dome and fog colour, from seven regional colours | [src/game/field/effect_lighting.c](../../src/game/field/effect_lighting.c) |
| `fn_8009B6B8` | Field effects | effect command 3: set up the vertex projection | [src/game/field/light_projection.c](../../src/game/field/light_projection.c) |
| `fn_8009B7D4` | Functions that shared another function's marker | effect command 2: set up the second vertex projection | [src/game/field/light_projection.c](../../src/game/field/light_projection.c) |
| `fn_8009C50C` | Field effects | route callback: bit 14 of the record's halfword +0x10 | [src/game/field/light_projection.c](../../src/game/field/light_projection.c) |
| `fn_8009C518` | Audio | field ambience task, world-map music layers | [src/game/field/light_projection.c](../../src/game/field/light_projection.c) |
| `fn_8009CBB8` | Field effects | the ambient sound handler that does nothing | [src/game/field/light_projection.c](../../src/game/field/light_projection.c) |
| `fn_8009CBBC` | Audio | ambient levels from six positional sound sources | [audio.md](audio.md#fn_8009cbbc-ambient-levels-from-six-positional-sound-sources) |
| `fn_8009CDB8` | Audio | ambient levels from three positional sound sources | [audio.md](audio.md#fn_8009cdb8-ambient-levels-from-three-positional-sound-sources) |
| `fn_8009CFD8` | Field player actions and script commands | animate the fish point popups | [src/game/field/fish_point.c](../../src/game/field/fish_point.c) |
| `fn_8009D190` | Field player actions and script commands | show or refresh a fish point popup | [src/game/field/fish_point.c](../../src/game/field/fish_point.c) |
| `fn_8009D274` | Field player actions and script commands | forward to texcoord_translate_tree | [src/game/field/fish_point.c](../../src/game/field/fish_point.c) |
| `fn_8009D760` | Tasks and actors | spawn a particle/effect child actor | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009D88C` | Field effects | push the draw context of an effect object | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009DCA8` | Field effects | apply an effect's attach record | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009E3D0` | Field effects | extent of a model under a scale | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009E4F8` | Field effects | a byte's distance below 255, scaled | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009E530` | Field effects | find a finished child in a slot list | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009E840` | Field effects | put a child in the first free slot of a list | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009E910` | Field effects | set a draw context's blend pair for an effect blend mode | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_8009FDA0` | Field effects | sample an actor node's pose, optionally from another pose | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A0028` | Field | attached actor pose | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A0ADC` | Field effects | curved progress of an effect | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A0BA0` | Field effects | work out an emitter's world position and rotation | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A10A8` | Field effects | second word of an entry in a table of pairs | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A10C4` | Field effects | first word of an entry in a table of pairs | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A10E8` | Field effects | move a point further from an origin | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A1210` | Field effects | place a point on a horizontal circle | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A12D8` | Field effects | rotate a point around another in the horizontal plane | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A13D8` | Field effects | rotation angles of a matrix, yaw first | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A1690` | Field effects | rotation angles of a matrix, roll first | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A1948` | Field effects | copy the camera's angles by a mask | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A1ABC` | Field effects | address of one of an effect's parameters | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A1BA4` | Graphics | draw a full-screen effect quad with its fade; with --widescreen a textured one in picture mode | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A1EB0` | Graphics | screen-projected effect quad | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A2264` | Graphics | world-space effect quad (ribbon trail segments) | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A25E0` | Graphics | effect quad from its draw input | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A2830` | Graphics | effect quad with a texture offset | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A2D2C` | Graphics | sized effect quad with a scrolling, flippable texture | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A322C` | Graphics | camera-facing scrolling effect sprite | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A35E0` | Field effects | state of an object's attached child as a code | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A3ED4` | Tasks and actors | create an effect actor task | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A40B0` | Tasks and actors | copy an effect manager | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `fn_800A4924` | Graphics | trail-particle child effect task | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800A619C` | Graphics | spark trail child effect task | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800A816C` | Tasks and actors | particle effect task | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800A9D24` | Graphics | full-screen textured quad effect task | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800AB834` | Field effects | get a spark trail child for an emitter | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800AB934` | Field effects | task of a spark trail emitter | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800AC44C` | Field effects | restart an emitter and start its inner task | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800AD588` | Field effects | copy a burst particle's spawn state with random spread | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800ADED0` | Field effects | keep an effect attached, or let it go | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800ADF98` | Field effects | apply an effect's attach record when it has one | [src/game/field/particles.c](../../src/game/field/particles.c) |
| `fn_800AE300` | Field effects | task that spreads a change across hexagonal cells | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800AF780` | Field effects | draw the grid screen transition | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800AF8F8` | Graphics | screen transition over a captured frame (battle-intro swirl) | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800AFCC0` | Field effects | start a capture or grid screen transition | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B0278` | Field effects | draw the wave screen transition | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B0900` | Field effects | release the screen transition's buffers | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B09C0` | Field effects | start a wave screen transition | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B0F0C` | Field effects | release the screen transition and clear its records | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B0F54` | Field effects | reset the screen transition module | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B0FD0` | Field effects | task that draws the running screen transition | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B1108` | Graphics | quad effect per-frame step | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B2334` | Field effects | set up a motion light effect | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B2588` | Graphics | clock-gated actor task that tints the radial ring | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B29AC` | Field effects | task of a timeline effect | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B2DC0` | Graphics | start a timed change or a reset on a node of an actor's radial mesh | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B2E84` | Graphics | reset a node of an actor's radial mesh | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B2EEC` | Graphics | radial ring vertex colour blend | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B4038` | Field effects | pulse a radial mesh between two values | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B444C` | Field effects | reset a radial mesh's rings | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B45D4` | Graphics | build the radial ring mesh | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B522C` | Field effects | draw a ribbon trail | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B5A04` | Graphics | push a trail node and restyle the trail | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B6F00` | Graphics | lay out a trail's nodes as a jittered arc | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B77E4` | Field effects | rebuild an arc effect's node chain | [src/game/field/effect_mesh.c](../../src/game/field/effect_mesh.c) |
| `fn_800B9ED8` | Field effects | fill a placed model's draw parameters from its settings | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BA04C` | Field effects | advance a placed model's frame count and animation ends | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BA220` | Field effects | draw a placed model's trail of afterimages | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BA444` | Field effects | draw a placed sprite's trail of afterimages | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BBA70` | Field effects | one active frame of a placed model | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BBC3C` | Field effects | a placed model's idle frame | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BBD4C` | Field effects | set up a placed model | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BD668` | Field effects | fill a snapshot effect's state from its settings | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BE54C` | Field effects | move a point further from a centre | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BF0CC` | Field effects | copy a ship particle's spawn state with random spread | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BF7AC` | Field effects | free an emitter's two entry lists | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800BF800` | Field effects | lay out a ring emitter's entries | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800C0368` | Field effects | current position on a numbered light's key track | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800C04D8` | Field effects | build a light key track from an effect's parameters | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800C0ACC` | Field effects | task of an effect that animates a scene light | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800C1A34` | Field | request a battle on demand | [field.md](field.md#fn_800c1a34-request-a-battle-on-demand) |
| `fn_800C1A50` | World map | pick the current encounter entry and enemy table | [world-map.md](world-map.md#fn_800c1a50-pick-the-current-encounter-entry-and-enemy-table) |
| `fn_800C1C24` | Field | random encounter scheduler | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800C24CC` | Field | load the field map's encounter files | [src/game/field/effect_children.c](../../src/game/field/effect_children.c) |
| `fn_800C2650` | Field | draw the four pieces of the small marker frame | [src/game/field/field_archives.c](../../src/game/field/field_archives.c) |
| `fn_800C287C` | Field | draw the four pieces of the small marker frame (twin) | [src/game/field/field_archives.c](../../src/game/field/field_archives.c) |
| `fn_800C2A88` | Field | draw the five pieces of the large marker frame | [src/game/field/field_archives.c](../../src/game/field/field_archives.c) |
| `fn_800C2D18` | Field | draw the three pieces of the discovery banner | [src/game/field/field_archives.c](../../src/game/field/field_archives.c) |
| `fn_800C3518` | Field | register an object's texture list | [src/game/field/field_archives.c](../../src/game/field/field_archives.c) |
| `fn_800C3648` | Field | per-frame update of camera kind 11 | [src/game/field/field_archives.c](../../src/game/field/field_archives.c) |
| `fn_800C3A50` | Field camera and collision | per-frame update of camera kind 10 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C3C78` | Field camera and collision | per-frame update of camera kind 9 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C40EC` | Field camera and collision | per-frame update of camera kind 8 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C47BC` | Field camera and collision | per-frame update of camera kind 6 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C4B18` | Field camera and collision | per-frame update of camera kind 5 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C4F1C` | Field camera and collision | per-frame update of camera kind 4 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C5108` | Field camera and collision | per-frame update of camera kind 3 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C52F0` | Field camera and collision | per-frame update of camera kind 2 | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C5530` | World map | world-map camera view index by D-pad | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C56AC` | World map | world-map flying camera | [src/game/field/camera_kinds.c](../../src/game/field/camera_kinds.c) |
| `fn_800C5EE8` | Graphics | map object animated texture setup | [src/game/field/map_object_anim.c](../../src/game/field/map_object_anim.c) |
| `fn_800C6310` | Graphics | the modlight task (map object animated texture) | [graphics.md](graphics.md#fn_800c6310-the-modlight-task-map-object-animated-texture) |
| `fn_800C63A4` | Field effects | set up a trigger that sets a flag on a floor | [src/game/field/map_object_anim.c](../../src/game/field/map_object_anim.c) |
| `fn_800C6474` | Field effects | task of a trigger that sets a flag when the player steps on its floor | [src/game/field/map_object_anim.c](../../src/game/field/map_object_anim.c) |
| `fn_800C6724` | Field effects | task of an object drawn while the toggle is off | [src/game/field/map_object_anim.c](../../src/game/field/map_object_anim.c) |
| `fn_800C67A8` | Field effects | task of an object drawn while the toggle is on | [src/game/field/map_object_anim.c](../../src/game/field/map_object_anim.c) |
| `fn_800C682C` | Field effects | task that flips the toggle on a button | [src/game/field/map_object_anim.c](../../src/game/field/map_object_anim.c) |
| `fn_800C6E68` | Field | task of an object that rides a sphere under the player | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C6FD8` | Field | forward to map_cell_follower_delayed | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C6FF8` | Field | forward to map_cell_follower_delayed | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7018` | Field | forward to scrolling_floor_follower_task | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7038` | Field | forward to scrolling_floor_follower_task | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7058` | Field | task of a layer that follows the player and scrolls under them | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7230` | Field | task of an object kept on the player | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7378` | Field | forward to route_task_release | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7744` | Field | task of an object placed relative to a world map cell | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7DFC` | Field | whether the world map's cell files have loaded | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C7F64` | Field | ask for the world map's base and cell files | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C81F0` | Field | map-cell loader task | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C8998` | Field | task that runs the 6 by 7 grid of world map cells | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C8C54` | Field | where a cell lies relative to a position | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C8D90` | Field | whether the stage is one of the open sky maps | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C8E44` | Field | warp to the world map at a position | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C9060` | Field | tell the route manager task to end | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C9070` | Field | create the route manager task | [src/game/field/map_cells.c](../../src/game/field/map_cells.c) |
| `fn_800C926C` | World map | sky fish school | [src/game/field/fish.c](../../src/game/field/fish.c) |
| `fn_800C9E40` | World map | wandering sky fish shoal | [src/game/field/fish.c](../../src/game/field/fish.c) |
| `fn_800CA3C0` | World map | one sky fish, caught by flying close | [src/game/field/fish.c](../../src/game/field/fish.c) |
| `fn_800CAC04` | Field player actions and script commands | draw a number popup with a shadow | [src/game/field/fish.c](../../src/game/field/fish.c) |
| `fn_800CB338` | Field route objects | move a particle grid and release more of it | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CB610` | Field route objects | spawner command 6: take the spawn sequence | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CB650` | Functions that shared another function's marker | spawner command 5: spawn kind 2 | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CB664` | Functions that shared another function's marker | spawner command 4: spawn kind 1 | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CB678` | Functions that shared another function's marker | spawner command 3: spawn kind 0 | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CB6D0` | Field route objects | allocate a particle grid on concentric spheres | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CC114` | Field route objects | randomise a spawned particle | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CC9EC` | Field route objects | find the lowest-ordered record at or above a minimum | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CCA6C` | Field route objects | find the lowest-ordered record of a kind and id | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CCAE4` | Field route objects | find the lowest-ordered record a test accepts, under a maximum | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CCB94` | Field route objects | find the lowest-ordered record a test accepts | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CCC48` | Field route objects | find the first record of a kind and id | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CCCA4` | Field route objects | remove the record with a kind, id and word 2 | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CCE0C` | Field route objects | remove the first record of a kind and id | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CCF68` | Field route objects | remove the first record of a kind | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CD0B8` | Field | post a message to the field message queue | [field.md](field.md#fn_800cd0b8-post-a-message-to-the-field-message-queue) |
| `fn_800CD11C` | Field route objects | free the field record table | [src/game/field/spawner.c](../../src/game/field/spawner.c) |
| `fn_800CD270` | Field route objects | set up a fragment thrown off a lobbed projectile | [src/game/field/route_object_tasks.c](../../src/game/field/route_object_tasks.c) |
| `fn_800CD56C` | Field route objects | task of a fragment thrown off a lobbed projectile | [src/game/field/route_object_tasks.c](../../src/game/field/route_object_tasks.c) |
| `fn_800CD72C` | Field route objects | task of an animated sprite riding a lobbed projectile | [src/game/field/route_object_tasks.c](../../src/game/field/route_object_tasks.c) |
| `fn_800CD924` | Field route objects | task of the scrolling trail model on a lobbed projectile | [src/game/field/route_object_tasks.c](../../src/game/field/route_object_tasks.c) |
| `fn_800CDA38` | Field route objects | task of a projectile lobbed to a target | [src/game/field/route_object_tasks.c](../../src/game/field/route_object_tasks.c) |
| `fn_800CDEF4` | Field route objects | task of one part of a launch or landing burst | [src/game/field/route_object_tasks.c](../../src/game/field/route_object_tasks.c) |
| `fn_800CE064` | Field route objects | task of an object that lobs projectiles | [src/game/field/route_object_tasks.c](../../src/game/field/route_object_tasks.c) |
| `fn_800CE2B4` | World map | start the ship's bridge script (To Bridge) | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CE4B4` | World map | does the ship have a bridge script | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CE4E8` | Field player, ship steering and path followers | height answer of a barrier for the ship | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CE67C` | Field player, ship steering and path followers | push the ship away from a barrier ahead | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CEDDC` | Field player, ship steering and path followers | push the ship away from a barrier within 20 units | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CF554` | Field player, ship steering and path followers | apply barrier steering for the surface under the ship | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CF6A8` | World map | ship climb rate eased near the altitude limits | [world-map.md](world-map.md#fn_800cf6a8-ship-climb-rate-eased-near-the-altitude-limits) |
| `fn_800CF7BC` | Field player, ship steering and path followers | add to a push vector, capped in length | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CF8C4` | Field player, ship steering and path followers | add to the ship's push | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CF988` | Field player, ship steering and path followers | rise and dive speed of the ship | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CFAB8` | Field player, ship steering and path followers | backward speed of the ship | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CFBF4` | Field player, ship steering and path followers | forward speed, turn and bank of the ship | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800CFDF0` | World map | ship steering input and movement | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800D0970` | Audio | the ship's wind sound | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800D1018` | Field | route callback 0xD: copy +0xC0 | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800D1028` | World map | ship actor message 0: motion init and sway | [world-map.md](world-map.md#fn_800d1028-ship-actor-message-0-motion-init-and-sway) |
| `fn_800D1174` | World map | ship motion step and sway | [world-map.md](world-map.md#fn_800d1174-ship-motion-step-and-sway) |
| `fn_800D1268` | Field player, ship steering and path followers | free an actor's entry table | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800D1324` | Field player, ship steering and path followers | build an actor's entry table | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800D1630` | World map | ship route update per frame | [world-map.md](world-map.md#fn_800d1630-ship-route-update-per-frame) |
| `fn_800D1A34` | Field player, ship steering and path followers | one frame of the ship under a script | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800D1B5C` | World map | ship actor set-up | [src/game/field/player_ship.c](../../src/game/field/player_ship.c) |
| `fn_800D208C` | Graphics | set a linear fog in a packed colour | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D2140` | Field effects | set the fog from the fade layer | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D23A8` | Field effects | start the primary wave unless its end is at the limit | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D23F8` | Field effects | start the secondary wave | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D244C` | Field effects | start the primary wave | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D249C` | Field effects | start tweening the fade layer's range | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D2554` | Field effects | set the fade layer's range in one step | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D25C4` | Field effects | start tweening the fade layer's colour | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D2688` | Field effects | step the fade layer's tweens | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D2924` | Field effects | whether an object shows under the fade layer | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D2C44` | Field effects | set the fade layer's target id | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D3464` | Field effects | reset the fade layer module | [src/game/field/fog_fade.c](../../src/game/field/fog_fade.c) |
| `fn_800D3598` | Field player, ship steering and path followers | fade a path follower by its distance from the player | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D3668` | Field player, ship steering and path followers | place a path follower on its path, facing along it | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D3824` | Field player, ship steering and path followers | place a path follower relative to the lead object | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D3A20` | Field player, ship steering and path followers | set up a path follower from its parameters | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D3C00` | Field player, ship steering and path followers | task of an object that rides a path behind the lead | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D3F00` | Field player, ship steering and path followers | task of a path rider that also bobs | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D4690` | Field player, ship steering and path followers | task of an object that rides a path facing ahead | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D4984` | Field player, ship steering and path followers | task that leaves quads behind the player on a surface | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D5184` | Field player, ship steering and path followers | step to the next record of an object's command stream | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D5210` | Field player, ship steering and path followers | run an object's command stream through a handler table | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D5348` | World map | fldFogch: fog colour and range blended by region (retires on the world map) | [world-map.md](world-map.md#fn_800d5348-fldfogch-fog-colour-and-range-by-region) |
| `fn_800D5584` | Field | animated-texture actor setup | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D57E8` | Field | animated-texture actor task | [src/game/field/path_followers.c](../../src/game/field/path_followers.c) |
| `fn_800D59CC` | Graphics | draw a screen-overlay actor's quad | [src/game/field/screen_overlay.c](../../src/game/field/screen_overlay.c) |
| `fn_800D6580` | Field | order two route nodes by distance from the player | [field.md](field.md#fn_800d6580-order-two-route-nodes-by-distance-from-the-player) |
| `fn_800D6C04` | Field | start a door's motion | [src/game/field/doors.c](../../src/game/field/doors.c) |
| `fn_800D7B04` | Field camera and collision | whether the field mode byte is not 2 | [src/game/field/doors.c](../../src/game/field/doors.c) |
| `fn_800D7B28` | Menus and saves | world map Map / To Bridge / Save panel draw | [src/game/field/ship_menu.c](../../src/game/field/ship_menu.c) |
| `fn_800D7D60` | Field player actions and script commands | animate the three-entry ship menu | [src/game/field/ship_menu.c](../../src/game/field/ship_menu.c) |
| `fn_800D7E7C` | Field player actions and script commands | move the selection in the three-entry ship menu | [src/game/field/ship_menu.c](../../src/game/field/ship_menu.c) |
| `fn_800D8014` | Field player actions and script commands | reset the three-entry ship menu | [src/game/field/ship_menu.c](../../src/game/field/ship_menu.c) |
| `fn_800D8214` | Menus and saves | world map ship menu task (Z) | [src/game/field/ship_menu.c](../../src/game/field/ship_menu.c) |
| `fn_800D8584` | Field player actions and script commands | task of a scripted object that acts when the player is near | [src/game/field/scripted_actors.c](../../src/game/field/scripted_actors.c) |
| `fn_800D934C` | Field | a scripted object that follows the player across map cells (kind fldGeneral); the world map's swirl among them | [src/game/field/scripted_actors.c](../../src/game/field/scripted_actors.c) |
| `fn_800D99B4` | Field | platform actor with attached resource | [src/game/field/scripted_actors.c](../../src/game/field/scripted_actors.c) |
| `fn_800D9BA0` | Field route objects | task of a marker fixed in a world map cell | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800D9E00` | Field route objects | task of the hexagon dome in a world map cell | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DA010` | Field route objects | start a ripple on the dome where the ship touches | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DA564` | Field route objects | task of a ripple spreading over the dome | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DB9E4` | Field route objects | task of a path follower that fades with wrapped distance | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DBF5C` | Field route objects | count the nodes of a model tree | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DC524` | Field route objects | copy a list of positions into a model tree | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DC828` | World map | fldAsterWall route object | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DCB78` | World map | fldStorm1 cloud wall | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DCF18` | World map | fldHakken2 discovery box | [world-map.md](world-map.md#fn_800dcf18-fldhakken2-discovery-box) |
| `fn_800DDE60` | Field route objects | copy an object's placed position to its start | [src/game/field/storm.c](../../src/game/field/storm.c) |
| `fn_800DE228` | Field route objects | step a value and report when it reaches its end | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800DE2E4` | Field route objects | read a gate record's three settings | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800DE390` | Field route objects | two records of one kind and type with different ids | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800DE3E8` | Field route objects | two records of one kind, id and type | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800DE440` | Field route objects | find the gate record for an object's id | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800DE554` | Field route objects | which block a gate id is in | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800DE5EC` | Field route objects | hundreds field of a gate id within its block | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800DF5C0` | Field route objects | task wrapper of the route loader | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E0470` | Field route objects | gate callback 3: play the motion backwards | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E04E0` | Field route objects | gate callback 2: jump to the motion's last frame | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E0540` | Field route objects | gate callback 1: play the motion forwards | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E05AC` | Field route objects | gate callback 0: reset the motion | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E0634` | Field route objects | turn a door toward its goal angle | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E082C` | Field route objects | start a door turning back to closed | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E09A0` | Field route objects | start a door turning open | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E0C58` | Field route objects | task of a gate that shows by a story digit | [src/game/field/route_loader.c](../../src/game/field/route_loader.c) |
| `fn_800E1634` | Field route objects | draw the name label of a nearby marker | [src/game/field/route_markers.c](../../src/game/field/route_markers.c) |
| `fn_800E178C` | Field route objects | place a marker's label and fade it | [src/game/field/route_markers.c](../../src/game/field/route_markers.c) |
| `fn_800E1894` | Field route objects | whether two directions are within 35 degrees | [src/game/field/route_markers.c](../../src/game/field/route_markers.c) |
| `fn_800E1A24` | Field route objects | hide or show the minimap on START | [src/game/field/route_markers.c](../../src/game/field/route_markers.c) |
| `fn_800E23B0` | Field | field minimap task ("kmap") | [src/game/field/route_markers.c](../../src/game/field/route_markers.c) |
| `fn_800E28D4` | Field route objects | set the minimap's destination dot | [src/game/field/route_markers.c](../../src/game/field/route_markers.c) |
| `fn_800E29CC` | Field | map trail task: the minimap's trail dots | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E2D0C` | Battle results screen and field minimap | turn a world position into minimap coordinates | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E3058` | Field | draw the minimap's position marker | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E340C` | Field | draw the field minimap | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E3540` | Battle results screen and field minimap | empty stub | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E3544` | Battle results screen and field minimap | clear the minimap's two shared words | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E3594` | Battle results screen and field minimap | drive the battle results screen | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E36B0` | Battle results screen and field minimap | allocate the battle results screen | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E36F8` | Battle results screen and field minimap | lay out the battle results screen | [src/game/field/map_trail.c](../../src/game/field/map_trail.c) |
| `fn_800E4644` | Battle results screen and field minimap | one frame of the battle results screen | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E6554` | Battle results screen and field minimap | draw each member's two result rows; with --widescreen, pinned right | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E6A48` | Battle results screen and field minimap | give the members the battle's experience | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E6E58` | Battle results screen and field minimap | refresh the members' result panels | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E7240` | Battle results screen and field minimap | advance each member's queue of level-up rows | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E7934` | Battle | results gauge phases | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E7D0C` | Battle results screen and field minimap | one member's level-up queue marker on the results screen; with --widescreen, with the panel it sits on | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E88FC` | Battle results screen and field minimap | draw a result row of two items | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E8C6C` | Battle results screen and field minimap | draw the bonus result row | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E9044` | Battle results screen and field minimap | draw a result row of stat gains | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E9424` | Battle results screen and field minimap | draw the experience result row | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E96C0` | Battle results screen and field minimap | draw the results screen's party panel | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E9B04` | Battle results screen and field minimap | draw the members' "Lv" rows; with --widescreen, pinned left | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800E9F28` | Battle results screen and field minimap | draw the results screen's three-number panel | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800EA244` | Battle | draw the battle results' parchment (paper tiles, borders, side borders) | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800EA4A8` | Battle results screen and field minimap | step a colour fade record | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800EA79C` | Battle results screen and field minimap | play the results screen's queued sounds | [src/game/field/level_up_panels.c](../../src/game/field/level_up_panels.c) |
| `fn_800EAAAC` | Field route tasks, puzzle, sonar and world map screens | task of an "esahaiti" spot that signals when the player is near | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800EAE2C` | Field route tasks, puzzle, sonar and world map screens | alert level of an "esahaiti" spot by distance | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800EB460` | Field route tasks, puzzle, sonar and world map screens | task that plays a script and then leaves the field | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800EC040` | Field route tasks, puzzle, sonar and world map screens | reveal the sonar map cell under the cursor | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800EC210` | Field route tasks, puzzle, sonar and world map screens | mark the sonar map cells round the cursor | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800EC3EC` | Field route tasks, puzzle, sonar and world map screens | find the sonar map cell of a position | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800ECC5C` | Field route tasks, puzzle, sonar and world map screens | lay out the sonar map screen's sprites | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800ED360` | Field route tasks, puzzle, sonar and world map screens | act on the sonar map's current mode | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800ED530` | Field route tasks, puzzle, sonar and world map screens | start a sonar map cell's change | [src/game/field/sonar_map.c](../../src/game/field/sonar_map.c) |
| `fn_800ED8C4` | Field route tasks, puzzle, sonar and world map screens | region code of the map cell the player is in | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EDAA4` | Field route tasks, puzzle, sonar and world map screens | state of a world map cell | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EDF38` | Field route tasks, puzzle, sonar and world map screens | create the world map screen's task and state | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EE450` | Field route tasks, puzzle, sonar and world map screens | move the world map cursor with the stick | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EECA8` | Field route tasks, puzzle, sonar and world map screens | copy five map point positions to or from the screen state | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EEDD4` | Field route tasks, puzzle, sonar and world map screens | state of a world map cell, 12 where the map has none | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EEEEC` | Field route tasks, puzzle, sonar and world map screens | find the map hotspot under a point | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EEFB0` | Field route tasks, puzzle, sonar and world map screens | work out which map hotspots are enabled | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EF0D8` | Field route tasks, puzzle, sonar and world map screens | work out the border pieces of the map grid | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800EF734` | World map | Map screen location name label | [world-map.md](world-map.md#fn_800ef734-map-screen-location-name-label) |
| `fn_800F0A18` | World map | fldLightch: ambient tint and main light blended by region | [world-map.md](world-map.md#fn_800f0a18-fldlightch-ambient-tint-and-main-light-by-region) |
| `fn_800F0C68` | Field route tasks, puzzle, sonar and world map screens | move a shape's points a step toward a target list | [src/game/field/world_map_screen.c](../../src/game/field/world_map_screen.c) |
| `fn_800F0D5C` | Field route objects | spawn a path object's particles on its timer | [src/game/field/route_actor_path.c](../../src/game/field/route_actor_path.c) |
| `fn_800F1780` | Graphics | route path particle | [src/game/field/route_actor_path.c](../../src/game/field/route_actor_path.c) |
| `fn_800F1AD8` | Field route objects | task of an object that follows a route path | [src/game/field/route_actor_path.c](../../src/game/field/route_actor_path.c) |
| `fn_800F1DB4` | Field route objects | start an actor moving to a height | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800F2270` | Field route objects | one of four points round an actor's home | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800F4BE8` | Field route objects | pick a random open direction near one of eight | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800F4E08` | Field route objects | pick a random open direction next to one of eight | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800F7438` | Field route objects | choose what a walking NPC does next | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800F7D6C` | Field route objects | map a walking NPC's mode to a task state | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800F816C` | Field route objects | script callback 0xD of a walking NPC | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800F87A0` | Field route objects | task of an NPC that walks about its home | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800FB6F4` | World map | a pursuer: hunts the ship inside its territory and starts its script on contact | [world-map.md](world-map.md#fn_800fb6f4-a-world-map-pursuer-route-follower-that-hunts-the-ship) |
| `fn_800FE254` | Field player actions and script commands | advance a route counter and test its group | [src/game/field/ship_routes.c](../../src/game/field/ship_routes.c) |
| `fn_800FE688` | World map | steer a pursuer toward the ship with a turn limit | [world-map.md](world-map.md#fn_800fe688-steer-a-pursuer-toward-the-players-ship) |
| `fn_800F374C` | Field | shuttle AI: an actor walking back and forth between two points | [src/game/field/route_actor_moves.c](../../src/game/field/route_actor_moves.c) |
| `fn_800FF218` | Field | draw the frame's queued field sprites | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF348` | Field | queue a sprite group for the end of the frame | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF3EC` | Field | queue a menu node for the end of the frame | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF438` | Field | controller to rumble, if rumble is on | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF4B0` | Field | run the deferred callback once | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF4EC` | Field | take a character out of the party, equipment and all | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF5D0` | Field | take a character out of the party | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF6B4` | Field | put a character in the party | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF780` | Field | ask for the route transition | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF7A0` | Menus and saves | apply the saved pose (script command 0x9C) | [menus-and-saves.md](menus-and-saves.md#fn_800ff7a0-apply-the-saved-pose-script-command-0x9c) |
| `fn_800FF908` | Field | remember where the player stands before a warp | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FF9FC` | Field | ask the field mode to leave, flagged | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_800FFA18` | Field | warp to the default stage | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100150` | Field | parse the warp name buffer | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100270` | Field | warp to a named stage | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_8010038C` | Field | whether a named field file has loaded | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_801003F4` | Memory and loading | unload a field data file by its path's base name | [memory-and-loading.md](memory-and-loading.md#fn_801003f4-unload-a-field-data-file-by-its-paths-base-name) |
| `fn_80100424` | Field | ask for a named field file | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_801004C4` | Field | parse a stage name like "ME123a" | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100684` | Field | find or allocate a block kept for this stage | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_801006C0` | Field player actions and script commands | forward to fade_layer_object_shown | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_801006E0` | Functions that shared another function's marker | forward to fade_layer_set_floats | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100700` | Functions that shared another function's marker | forward to fade_layer_set_colour | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100720` | Functions that shared another function's marker | forward to fade_layer_set_mode | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100744` | Functions that shared another function's marker | forward to fade_layer_set_active | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100768` | Functions that shared another function's marker | the plain route object's task | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80100E10` | Field | spawn a route task and set up its object | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_801010CC` | Audio | pick the battle sound bank | [audio.md](audio.md#fn_801010cc-pick-the-battle-sound-bank) |
| `fn_80101158` | Field | field teardown | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80101264` | Field | field mode set-up (reseed) | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80101828` | Field | field mode state machine | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `fn_80101E64` | Field route tasks, puzzle, sonar and world map screens | task of an object that moves a step each time its motion ends | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_801021EC` | Field route tasks, puzzle, sonar and world map screens | horizontal velocity of a falling object toward a point | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_801022FC` | Field route tasks, puzzle, sonar and world map screens | set up a falling object | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_8010250C` | Field route tasks, puzzle, sonar and world map screens | task of an object that falls, bounces and falls away | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80103140` | Field route tasks, puzzle, sonar and world map screens | random point round an object's home | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_801032C8` | Field route tasks, puzzle, sonar and world map screens | spawn one falling child of a spawner | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80103B38` | Field route tasks, puzzle, sonar and world map screens | how far along a second vector a first one reaches | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80103C10` | Field route tasks, puzzle, sonar and world map screens | task of an object whose motion follows the player's position | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80103FF8` | Field route tasks, puzzle, sonar and world map screens | task of an object that moves vertically and starts over | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80104450` | Field route tasks, puzzle, sonar and world map screens | task of a scripted object that spins its offset rotation | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_801046D4` | Field route tasks, puzzle, sonar and world map screens | task of a scripted object that spins its offset rotation, drawn plain | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_8010493C` | Field route tasks, puzzle, sonar and world map screens | task of a scripted object that spins | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80104B70` | Field route tasks, puzzle, sonar and world map screens | move and draw a rising particle | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80104C7C` | Field route tasks, puzzle, sonar and world map screens | velocity of a rising particle from its parameters | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_801051A0` | Field route tasks, puzzle, sonar and world map screens | fade an object in and out by its gate record | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_801052A8` | Field route tasks, puzzle, sonar and world map screens | task that spawns rising particles on a timer | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80105660` | Field route tasks, puzzle, sonar and world map screens | run a paused actor's animation and timer | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80107904` | Field route tasks, puzzle, sonar and world map screens | start an object's texture animation | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80107B18` | Field route tasks, puzzle, sonar and world map screens | task of the "onepic" object | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80107D90` | Field route tasks, puzzle, sonar and world map screens | start a motion sequence when its sync record asks | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80107EF0` | Field route tasks, puzzle, sonar and world map screens | set up a motion sequence task | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_801081BC` | Field route tasks, puzzle, sonar and world map screens | task of an object that plays a sequence of motions | [src/game/field/route_tasks.c](../../src/game/field/route_tasks.c) |
| `fn_80108388` | Field | set up an actor that plays one motion and sets a flag | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_8010850C` | Field | task of an actor that plays one motion and sets a flag | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_80108698` | Field | task of an object looping along a path | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_80108828` | Field | task of a plain textured object | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_801089B8` | Field | task of a scripted object with scrolling textures | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_80108CA4` | Field | forward to route_following_task | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_801090A8` | Field | task that raises a flag once the player exists | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_80109388` | Field | register a light area file | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_80109A4C` | Field | reset the field file table | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_80109A94` | Memory and loading | release a field data file by path | [memory-and-loading.md](memory-and-loading.md#fn_80109a94-release-a-field-data-file-by-path) |
| `fn_80109118` | Memory and loading | drop a route file's registry node | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_80109B8C` | Memory and loading | tear down a field data file | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_8010A270` | Field | number of entries of the warp menu | [src/game/field/field_data.c](../../src/game/field/field_data.c) |
| `fn_8010A834` | World map | fldMoon2: the moon that rises as the player approaches | [world-map.md](world-map.md#fn_8010a834-fldmoon2-the-moon-that-rises-as-the-player-approaches) |
| `fn_8010AB60` | Field scripts and camera | copy the route state into an attached model's record | [src/game/field/script_handlers.c](../../src/game/field/script_handlers.c) |
| `fn_8010C0E4` | Text | message window speaker name | [src/engine/text/message_window.c](../../src/engine/text/message_window.c) |
| `fn_8010C5BC` | Text | draw message window text | [src/engine/text/message_window.c](../../src/engine/text/message_window.c) |
| `fn_8010CB3C` | Text | text window backdrop rectangle | [src/engine/text/message_window.c](../../src/engine/text/message_window.c) |
| `fn_8010CC74` | Text | draw the message window | [src/engine/text/message_window.c](../../src/engine/text/message_window.c) |
| `fn_8010D8C0` | Field player actions and script commands | task of an object that circles the player's ship | [src/game/field/world_actors.c](../../src/game/field/world_actors.c) |
| `fn_8010DDBC` | Field player actions and script commands | task of a child object that takes over the player's update | [src/game/field/world_actors.c](../../src/game/field/world_actors.c) |
| `fn_8010DE84` | Field player actions and script commands | entry of fn_8010DDBC that skips the wait | [src/game/field/world_actors.c](../../src/game/field/world_actors.c) |
| `fn_8010DEE8` | Field player actions and script commands | task of a model that fades in, plays and fades out | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010E074` | Field player actions and script commands | task of a scripted stand-in for the player | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010E270` | Field player actions and script commands | which way the stick points relative to an actor | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010E41C` | Field player actions and script commands | which side of a facing origin a point is on | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010EB88` | Field player actions and script commands | move the carried player by the stick | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010ECD8` | Field player actions and script commands | action state: walking while carried | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010EF00` | Field player actions and script commands | action state: running while carried | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010F198` | Field player actions and script commands | action state: fastest gait while carried | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010F3A8` | Field player actions and script commands | action state: standing while carried | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010F4F4` | Field player actions and script commands | task of a scripted object with a collision list | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8010FA70` | Field | ship/route follower | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_801109AC` | Field player actions and script commands | whether there is floor 24 units ahead of an actor | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80110D00` | Field player actions and script commands | action state: moving on the ground | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80110FBC` | Field player actions and script commands | action state: moving on the ground with a turn that eases out | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80111318` | Field | field player movement tick | [field.md](field.md#fn_80111318-field-player-movement-tick) |
| `fn_801115EC` | Field player actions and script commands | action state: standing on the ground | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_801117C4` | Field | player ship docking motion | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_801119D4` | Field player actions and script commands | action state: hanging from monkey bars | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80111A78` | Field player actions and script commands | action state: moving forward along monkey bars | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80111C38` | Field player actions and script commands | action state: moving back along monkey bars | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80111FC4` | Field player actions and script commands | action state: a climbing motion that moves the player | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8011226C` | Field | ship motion ground test | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80112498` | Field | player ship turn onto a dock | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80112868` | Field player actions and script commands | action state: climbing a rope | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80112BB4` | Field player actions and script commands | action state: holding a rope | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80112E1C` | Field player actions and script commands | action state: moving the other way on a rope | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80113084` | Field player actions and script commands | action state: getting on or off a climb | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_8011356C` | Field player actions and script commands | action state: waiting on a ladder | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80113630` | Field | action state 6: getting off a ladder | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80113934` | Field | climbing a ladder | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80113AF0` | Field | on a ladder | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_80113E28` | Field | action state 5: getting on a ladder | [src/game/field/field_scripts.c](../../src/game/field/field_scripts.c) |
| `fn_801144A4` | Field camera and collision | seat an actor on the ground by three probes | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_801147E8` | Field camera and collision | move an actor along the surface it stands on | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80114950` | World map | may the ship hold this position | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80114A44` | Field camera and collision | push scan test: the floor here can be stood on | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80114AB8` | Field camera and collision | push scan test: the floor here blocks | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80114B24` | World map | ship class barrier test | [world-map.md](world-map.md#fn_80114b24-ship-class-barrier-test) |
| `fn_80114C84` | Field camera and collision | find where a blocked move can stop | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_8011513C` | World map | push the ship out along its axes | [world-map.md](world-map.md#fn_8011513c-push-the-ship-out-along-its-axes) |
| `fn_80115A4C` | World map | sky surface above or below | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80115BBC` | World map | ship position retry and slope check | [world-map.md](world-map.md#fn_80115bbc-ship-position-retry-and-slope-check) |
| `fn_80115EAC` | World map | settle the ship's new position | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80116020` | Field camera and collision | set the gate on the player's 0x800 button action | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_80116028` | Field camera and collision | float +0x2C of the current player variant | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_8011605C` | Field | player footprint and volume from the variant table | [field.md](field.md#fn_8011605c-player-footprint-and-volume-from-the-variant-table) |
| `fn_801161B4` | Field camera and collision | index of the current player variant | [src/game/field/collision_push.c](../../src/game/field/collision_push.c) |
| `fn_8011622C` | Field | execute a pending player change (the variant's movement globals; the diving suit) | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801165C4` | Field player, ship steering and path followers | move the player with what it stands on and remember the pose | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011660C` | Field player, ship steering and path followers | move the player by the stick, pitched toward a target height | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80116898` | Field player, ship steering and path followers | average a stick vector over five frames | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011698C` | Field player, ship steering and path followers | find the floor, refusing floors flagged 0x4800 | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801169D4` | Field player, ship steering and path followers | look for a free spot beside or behind a pose | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80116B84` | Field | floor probe at sample points | [field.md](field.md#fn_80116b84-floor-probe-at-sample-points) |
| `fn_80116F2C` | Field | player floor test dispatcher | [field.md](field.md#fn_80116f2c-player-floor-test-dispatcher) |
| `fn_80117088` | Field player, ship steering and path followers | look for a free spot round a centre | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80117290` | World map | push the ship out of solid volumes | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801173DC` | Field player, ship steering and path followers | fill an actor's parameter block from the template | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011753C` | Field | field player volume push and triggers | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011768C` | Field player, ship steering and path followers | class of what the player is doing | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801177A4` | Field player, ship steering and path followers | start climbing what the player touched | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801179B8` | Field player, ship steering and path followers | act on an end volume while climbing | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80117B9C` | Field player, ship steering and path followers | clear the player's motion offsets | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80118204` | Field player, ship steering and path followers | test the player against the volumes it can touch | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80118368` | Field player, ship steering and path followers | apply a published position command to the player | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80118540` | Field player, ship steering and path followers | empty the position command block | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801185D4` | Field player, ship steering and path followers | play the player's footsteps | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80118948` | Field player, ship steering and path followers | draw the player object | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801189F0` | Field player, ship steering and path followers | place the follower, then draw the player object | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_801195E4` | Field player, ship steering and path followers | classify the stage against a table of 24 | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80119850` | Field | player route object set-up (start position) | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80119A28` | Field player, ship steering and path followers | hide the player while the look camera is close | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80119AF4` | Field player, ship steering and path followers | one frame of the player on foot | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_80119E50` | Field player, ship steering and path followers | give the player the new model's motion | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011A2D4` | World map | fldRain: a rain zone's dark screen quad and lightning | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011A8B0` | Field player, ship steering and path followers | distance between two points, zero when tiny | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011A960` | Field player, ship steering and path followers | subtract two points | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011A994` | Field player, ship steering and path followers | B-spline basis function | [src/game/field/player_change.c](../../src/game/field/player_change.c) |
| `fn_8011AEE4` | Field scripts and camera | evaluate a 2D B-spline | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011B024` | Field scripts and camera | evaluate a 1D B-spline | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011B128` | Field scripts and camera | format a debug message and split it into lines | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011B298` | Field scripts and camera | build a screen wipe's parameters | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011B624` | Field scripts and camera | set a screen wipe's quad to the whole screen | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011B6E0` | Field scripts and camera | slide a screen wipe's quad | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011B820` | Field scripts and camera | draw the screen wipe | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011BAE8` | Field scripts and camera | read a light trail's settings and link it to its actor | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011BD5C` | Field scripts and camera | draw a light trail | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011D548` | Field scripts and camera | sort and draw the queued field quads | [src/game/field/fade_wipe.c](../../src/game/field/fade_wipe.c) |
| `fn_8011D7BC` | Field effects | queue a streak quad | [src/game/field/lens_fx.c](../../src/game/field/lens_fx.c) |
| `fn_8011E72C` | Field effects | place a light's streaks and glare on the screen and queue them; with --widescreen the glare covers the wide frame | [src/game/field/lens_fx.c](../../src/game/field/lens_fx.c) |
| `fn_8011E048` | Field effects | how strongly a streak's light reaches a point | [src/game/field/lens_fx.c](../../src/game/field/lens_fx.c) |
| `fn_8011F000` | World map | discovery particle effect task | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_8011FC10` | World map | seed the discovery effect's particles | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_8011FE2C` | World map | discovery particles: rotate quads | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_8011FFF0` | Field effects | build the quad of a beam between two points | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_801202C4` | World map | discovery particles: move and fade | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_8012048C` | World map | discovery particles: coloured segments | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_8012061C` | World map | discovery particles: spawn | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_8012092C` | Graphics | discovery effect pass | [src/game/field/owner_particles.c](../../src/game/field/owner_particles.c) |
| `fn_801213E8` | Ship battle routes, selectors and effects | "sb_tama00" route callbacks 0 and 13: return 1 | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_801213F0` | Ship battle | cannon effect route setup | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80121680` | Ship battle routes, selectors and effects | advance a guarded transform transition | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80121B1C` | Ship battle routes, selectors and effects | "sb_tama01" route callbacks 0 and 13: return 1 | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_801222A8` | Ship battle routes, selectors and effects | project an object's bounds to a screen extent | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_8012239C` | Ship battle | cannon effect anchor setup | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80122768` | Ship battle routes, selectors and effects | "PadVibration" route callback 13: return 1 | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80122770` | Ship battle routes, selectors and effects | "PadVibration" route callback 0: return 1 | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_801228A0` | Ship battle routes, selectors and effects | create the task that plays a sequence of handle entries | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80123074` | Ship battle routes, selectors and effects | draw a textured ribbon along a polyline | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80123A44` | Ship battle routes, selectors and effects | task: load, play and release a route resource | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80123E8C` | Ship battle routes, selectors and effects | request the route transition with the fixed value | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80123E9C` | Ship battle routes, selectors and effects | request the route transition with the stored value | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80123EE4` | Ship battle routes, selectors and effects | create the route transition task | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80124108` | Ship battle routes, selectors and effects | actor task with a 0xAF0-byte work block | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80124390` | Ship battle routes, selectors and effects | route callback 1: copy the owner object's 0x24-byte transform | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80124428` | Ship battle routes, selectors and effects | flag a spec whose kind and sub match the object's value | [src/game/shipbattle/shot_effects.c](../../src/game/shipbattle/shot_effects.c) |
| `fn_80124634` | Ship battle routes, selectors and effects | selector event handler: probe the position and toggle enable | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80124870` | Ship battle routes, selectors and effects | selector event handler: apply a fixed mode | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80124A7C` | Ship battle routes, selectors and effects | advance the selector's bob animation | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80124C68` | Graphics | draw a selector object's actor | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_801253E8` | Ship battle routes, selectors and effects | step a map cursor record's state | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80125750` | Ship battle routes, selectors and effects | normalise up to three wrapped coordinates and publish them | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80125820` | Ship battle routes, selectors and effects | sync a record's position copies and settle | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80125A08` | Ship battle routes, selectors and effects | pick the next effect row by range | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80125B60` | Ship battle routes, selectors and effects | advance the row selection toward the wanted entry | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80125C90` | Ship battle routes, selectors and effects | free a four-pointer resource owner | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80126014` | Ship battle routes, selectors and effects | run the object's optional updates by its control flags | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80126408` | Ship battle routes, selectors and effects | build a matrix, apply a transform and copy it to an object | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_801264A4` | Ship battle routes, selectors and effects | forward to the path sampler | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_801264C4` | Ship battle routes, selectors and effects | derive bank, yaw and pitch from path samples with springs | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80126BF0` | Ship battle routes, selectors and effects | initialise a selector's resource record by type | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80126E1C` | Ship battle routes, selectors and effects | set byte +7 of a route record | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80126E24` | Ship battle routes, selectors and effects | test two positions within 10 units, then sample | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80126F0C` | Ship battle routes, selectors and effects | copy transform state from a source object | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80126F70` | Ship battle routes, selectors and effects | step a menu's held-key repeat | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_8012705C` | Ship battle routes, selectors and effects | blend an object's angles toward a sampled direction | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_801275E0` | Ship battle routes, selectors and effects | start a pending animation transition and hand over at its end | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_801276E8` | Ship battle routes, selectors and effects | step an animation transition with its timed sounds | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80127B8C` | Ship battle | route slot task's route callback | [src/game/shipbattle/gate_selector.c](../../src/game/shipbattle/gate_selector.c) |
| `fn_80127E24` | Ship battle panels, lists and aim records | settle a selector record at its sampled position | [src/game/shipbattle/selector_record.c](../../src/game/shipbattle/selector_record.c) |
| `fn_80127F20` | Ship battle panels, lists and aim records | task: a route slot | [src/game/shipbattle/selector_record.c](../../src/game/shipbattle/selector_record.c) |
| `fn_8012813C` | System | selector initialiser (first of 14) | [system.md](system.md#fn_8012813c-selector-initialiser-first-of-14) |
| `fn_801281E8` | Ship battle routes, selectors and effects | initialise a selector descriptor (type20 a) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_801282C4` | Ship battle routes, selectors and effects | initialise a selector descriptor (type20 b) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_801283A4` | Ship battle routes, selectors and effects | initialise a selector descriptor (mode2 a) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128414` | Ship battle routes, selectors and effects | initialise a selector descriptor (mode3 a) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_801284C0` | Ship battle routes, selectors and effects | initialise a selector descriptor (type3) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_801285D8` | Ship battle routes, selectors and effects | initialise a selector descriptor (mode b) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128670` | Ship battle routes, selectors and effects | initialise a selector descriptor (mode2 b) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_801286F4` | Ship battle routes, selectors and effects | initialise the five-row configuration | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128938` | Ship battle routes, selectors and effects | initialise a two-row command layout | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128A1C` | Ship battle routes, selectors and effects | initialise a selector descriptor (mode4 a) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128B34` | Ship battle routes, selectors and effects | initialise a selector descriptor (type2) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128C1C` | Ship battle routes, selectors and effects | initialise a selector descriptor (mode4 b) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128DA4` | Ship battle routes, selectors and effects | initialise a selector descriptor (mode3 b) | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128E7C` | System | selector initialiser (last of 14), type-two record | [system.md](system.md#fn_80128e7c-selector-initialiser-last-of-14) |
| `fn_80128F2C` | Ship battle routes, selectors and effects | finalise the shared object at status 2 and configure a descriptor | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80128F80` | Ship battle routes, selectors and effects | load the route-warp descriptor and start the shared route object | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_8012910C` | Ship battle | scripted ship-battle camera | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_80129560` | Ship battle routes, selectors and effects | advance or tear down an object by its lifecycle state | [src/game/shipbattle/animation_config.c](../../src/game/shipbattle/animation_config.c) |
| `fn_801295EC` | Ship battle panels, lists and aim records | task: advance an asynchronous route state | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_801296C4` | Ship battle panels, lists and aim records | advance or tear down an object by its lifecycle state (second copy) | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_80129750` | Ship battle panels, lists and aim records | apply an owner record's transform and action to an object | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_80129814` | Ship battle | crew entry registration | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_801298CC` | Ship battle panels, lists and aim records | get the slot table base of the active weighted record | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_801299B4` | Ship battle | battle clock step and the stop at the end of a turn | [ship-battle.md](ship-battle.md#fn_801299b4-battle-clock-step-and-the-stop-at-the-end-of-a-turn) |
| `fn_80129AA4` | Ship battle panels, lists and aim records | select the route's object on a mode change and update it | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_80129BD4` | Ship battle | route entry for the clock | [ship-battle.md](ship-battle.md#fn_80129bd4-route-entry-for-the-clock) |
| `fn_80129CA8` | Ship battle panels, lists and aim records | classify a resource name by its prefix | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_80129D40` | Ship battle | crew entry lookup by id | [ship-battle.md](ship-battle.md#fn_80129d40-crew-entry-lookup-by-id) |
| `fn_80129DD0` | Ship battle | route timeline per frame | [ship-battle.md](ship-battle.md#fn_80129dd0-route-timeline-per-frame) |
| `fn_8012A26C` | Ship battle panels, lists and aim records | end a route segment | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_8012A39C` | Ship battle panels, lists and aim records | register the ship route entries | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_8012A634` | Ship battle | ship-battle scene reset | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_8012A8DC` | Ship battle panels, lists and aim records | test whether the route id is 500 or more | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `fn_8012A900` | Ship battle panels, lists and aim records | draw a sprite group with the lbl_80346EF8 context | [src/game/shipbattle/gauge_sprites.c](../../src/game/shipbattle/gauge_sprites.c) |
| `fn_8012A954` | Ship battle panels, lists and aim records | draw a sprite group with the lbl_80346EF4 context | [src/game/shipbattle/gauge_sprites.c](../../src/game/shipbattle/gauge_sprites.c) |
| `fn_8012A9A8` | Ship battle panels, lists and aim records | draw a sprite group with the lbl_80346EF0 context | [src/game/shipbattle/gauge_sprites.c](../../src/game/shipbattle/gauge_sprites.c) |
| `fn_8012A9FC` | Ship battle panels, lists and aim records | ask the ship battle HUD tasks to shut down | [src/game/shipbattle/gauge_sprites.c](../../src/game/shipbattle/gauge_sprites.c) |
| `fn_8012AA44` | Ship battle panels, lists and aim records | create the ship battle HUD tasks | [src/game/shipbattle/gauge_sprites.c](../../src/game/shipbattle/gauge_sprites.c) |
| `fn_8012AEF8` | Ship battle panels, lists and aim records | create the status gauge task | [src/game/shipbattle/gauge_sprites.c](../../src/game/shipbattle/gauge_sprites.c) |
| `fn_8012B1D8` | Ship battle panels, lists and aim records | advance the gauge task's state record | [src/game/shipbattle/status_gauge.c](../../src/game/shipbattle/status_gauge.c) |
| `fn_8012B308` | Ship battle panels, lists and aim records | turn the compass dial by a number of notches | [src/game/shipbattle/status_gauge.c](../../src/game/shipbattle/status_gauge.c) |
| `fn_8012B47C` | Ship battle | draw the ship battle's top gauge | [src/game/shipbattle/status_gauge.c](../../src/game/shipbattle/status_gauge.c) |
| `fn_8012BC48` | Ship battle panels, lists and aim records | pick the gauge's resource of a digit | [src/game/shipbattle/status_gauge.c](../../src/game/shipbattle/status_gauge.c) |
| `fn_8012BD34` | Ship battle panels, lists and aim records | animate the status gauge bar | [src/game/shipbattle/status_gauge.c](../../src/game/shipbattle/status_gauge.c) |
| `fn_8012C174` | Ship battle panels, lists and aim records | update the fade state | [src/game/shipbattle/fade_overlay.c](../../src/game/shipbattle/fade_overlay.c) |
| `fn_8012C474` | Ship battle panels, lists and aim records | publish the wheel's eight-bit mask | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012C670` | Ship battle panels, lists and aim records | create the wheel task and its inner state | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012C744` | Ship battle panels, lists and aim records | task: the wheel's five-state lifecycle | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012C7E8` | Ship battle panels, lists and aim records | advance the wheel's resource state machine | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012CA4C` | Ship battle | draw the ship battle's command wheel | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012CE60` | Ship battle panels, lists and aim records | replace the eight slot resources | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012D0F4` | Ship battle panels, lists and aim records | initialise or replace the eight slot resources by mode | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012D508` | Ship battle panels, lists and aim records | select the wheel's paired resources | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012D760` | Ship battle panels, lists and aim records | rotate the eight wheel records by a stick delta | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012DB18` | Ship battle panels, lists and aim records | lay out the eight-entry wheel | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012E570` | Ship battle panels, lists and aim records | set the battle list's payload byte +8 | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012E640` | Ship battle | command list task | [src/game/shipbattle/command_wheel.c](../../src/game/shipbattle/command_wheel.c) |
| `fn_8012E6EC` | Ship battle panels, lists and aim records | draw the two bouncing cursor assets | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_8012F958` | Ship battle | party panel task: the captions along the bottom | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_8012FB10` | Ship battle panels, lists and aim records | draw one party slot's marker | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_8012FE2C` | Ship battle panels, lists and aim records | position a slot's object and submit its record | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_8012FF08` | Ship battle panels, lists and aim records | test whether the rank panel is in modes 13 to 16 | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_80130040` | Ship battle panels, lists and aim records | recolour the panel and publish its eight words | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_801300E0` | Ship battle panels, lists and aim records | cache eight words and publish the selected suffix | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_80130264` | Ship battle panels, lists and aim records | copy an eight-word selection block into the panel and apply it | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_80130304` | Ship battle panels, lists and aim records | store the current selection in the panel | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_80130318` | Ship battle panels, lists and aim records | test the panel's flag | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_80130378` | Ship battle panels, lists and aim records | create the panel task and its 0xE8-byte payload | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `fn_80130B64` | Ship battle panels, lists and aim records | turn a run of selection values into colours | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_80130C6C` | Ship battle panels, lists and aim records | turn all eight selection values into colours | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_80130D30` | Ship battle panels, lists and aim records | draw the selection UI's seven entries | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_80131254` | Ship battle panels, lists and aim records | initialise the panel payload from the configuration | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_80131500` | Ship battle panels, lists and aim records | record the grid panel's mode and install its resource pair | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_80131598` | Ship battle panels, lists and aim records | set the grid panel's selected choice | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_801315EC` | Ship battle panels, lists and aim records | set grid panel byte +3 | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_801315FC` | Ship battle panels, lists and aim records | set grid panel byte +2 | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_80131630` | Ship battle | choice grid slot set | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_801316B4` | Ship battle | choice grid show/hide | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_801316DC` | Ship battle panels, lists and aim records | create the grid-panel task and its 0xB0-byte payload | [src/game/shipbattle/rank_panel.c](../../src/game/shipbattle/rank_panel.c) |
| `fn_80132128` | Ship battle panels, lists and aim records | draw the grid panel's two shared entries | [src/game/shipbattle/grid_panel.c](../../src/game/shipbattle/grid_panel.c) |
| `fn_801330E4` | Ship battle panels, lists and aim records | set menu-panel payload byte +4 | [src/game/shipbattle/status_panels.c](../../src/game/shipbattle/status_panels.c) |
| `fn_801330FC` | Ship battle panels, lists and aim records | set menu-panel payload byte +2 | [src/game/shipbattle/status_panels.c](../../src/game/shipbattle/status_panels.c) |
| `fn_80133114` | Ship battle panels, lists and aim records | set the menu panel's step byte | [src/game/shipbattle/status_panels.c](../../src/game/shipbattle/status_panels.c) |
| `fn_8013312C` | Ship battle panels, lists and aim records | set the menu panel's hide byte | [src/game/shipbattle/status_panels.c](../../src/game/shipbattle/status_panels.c) |
| `fn_80133154` | Ship battle panels, lists and aim records | create the menu-panel task and its 0x28-byte payload | [src/game/shipbattle/status_panels.c](../../src/game/shipbattle/status_panels.c) |
| `fn_801331AC` | Ship battle | ship panel task | [src/game/shipbattle/status_panels.c](../../src/game/shipbattle/status_panels.c) |
| `fn_8013360C` | Ship battle commands and cards | draw up to three state icons of the menu panel | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80134668` | Ship battle commands and cards | pick the resource of a digit | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80134754` | Ship battle commands and cards | copy a saved summary's two lists back to the game state | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80134900` | Ship battle commands and cards | write the ship battle's party state back to the game | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80134A3C` | Ship battle commands and cards | initialise a ship record from its template | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80134C24` | Ship battle commands and cards | initialise a descriptor from a source record and label | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80134D1C` | Ship battle commands and cards | fill a weapon info card | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80134E7C` | Ship battle commands and cards | initialise the party ship's stats from the active configuration | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013506C` | Ship battle commands and cards | snapshot the party state into a summary | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80135290` | Ship battle commands and cards | copy one party member's header into an output | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801353A8` | Ship battle commands and cards | rebuild the shared party record and its four member records | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80135474` | Ship battle commands and cards | rebuild the shared party record, then set up to four values | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013558C` | Ship battle commands and cards | get the four 0x10C-byte side records | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80135598` | Ship battle commands and cards | get the shared party record | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801355A4` | Ship battle commands and cards | task: wait for the subsystem and stage two resource transfers | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801358A0` | Ship battle commands and cards | test whether a command can be placed in a party row | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80135BE8` | Ship battle commands and cards | adjust a multi-row selection's end with the pad | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80135EBC` | Ship battle commands and cards | move the target cursor | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801361B8` | Ship battle commands and cards | initialise a pair of slot columns over a row range | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80136320` | Ship battle commands and cards | move the target cursor (menu variant) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801365D8` | Ship battle commands and cards | step a party row cursor and redraw the markers | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80136848` | Ship battle commands and cards | move a party slot's kind-4 command into a reserve slot | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80136A28` | Ship battle commands and cards | record a command in the window | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80136B10` | Ship battle commands and cards | copy the party selection bytes | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80136C14` | Ship battle commands and cards | decide whether a listed option can be chosen with the budget | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80136FDC` | Ship battle commands and cards | record a kind-7 command for a listed option | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80137058` | Ship battle commands and cards | select a listed option and run the target navigation | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801370B0` | Ship battle commands and cards | navigate the option menu | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80137414` | Ship battle commands and cards | collect one six-entry page of owned options | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801375A0` | Ship battle commands and cards | publish the six option rows | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801377C0` | Ship battle commands and cards | command menu for the 22 listed options | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801380D4` | Ship battle commands and cards | command-page enter handler 7 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801380E4` | Ship battle commands and cards | record a kind-6 command | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80138114` | Ship battle commands and cards | command menu: pick a party slot (kind 6) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801383DC` | Ship battle commands and cards | command-page enter handler 5 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801383EC` | Ship battle commands and cards | record a kind-5 command | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013841C` | Ship battle commands and cards | step the party grid cursor | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80138848` | Ship battle commands and cards | map six local states to a second domain | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801388B4` | Ship battle commands and cards | validate a six-value state | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80138920` | Ship battle commands and cards | sort comparator: ascending cost | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80138930` | Ship battle commands and cards | collect up to six learned skills of a kind, sorted by cost | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80138ADC` | Ship battle commands and cards | build the skill menu's six rows | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80138E80` | Ship battle | command menu (skill) | [ship-battle.md](ship-battle.md#fn_80138e80-ship-battle-command-menu-skill-list) |
| `fn_80139A94` | Ship battle commands and cards | command-page enter handler 4 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80139AA4` | Ship battle commands and cards | command menu: choose the special move's target column | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013A310` | Ship battle commands and cards | command-page enter handler 6 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013A320` | Ship battle commands and cards | clear one command entry | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013A35C` | Ship battle commands and cards | record a kind-4 command and its row range | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013A538` | Ship battle commands and cards | bound a selection index for a member slot | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013A794` | Ship battle commands and cards | adjust a bounded value with the pad and report a change | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013A818` | Ship battle commands and cards | show a party member's name label | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013AD9C` | Ship battle | command menu (special move) | [ship-battle.md](ship-battle.md#fn_8013ad9c-ship-battle-command-menu-special-moves-and-rounds) |
| `fn_8013D3F0` | Ship battle commands and cards | command-page enter handler 3 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013D400` | Ship battle commands and cards | record a kind-3 command | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013D430` | Ship battle commands and cards | command menu: pick a party slot (kind 3) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013D708` | Ship battle commands and cards | command-page enter handler 2 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013D718` | Ship battle commands and cards | test whether a list entry can still be used | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013D938` | Ship battle commands and cards | record a command for the item chosen from a six-entry page | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013DA50` | Ship battle commands and cards | find a list mode that has usable entries | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013DB0C` | Ship battle commands and cards | step the list mode with the pad | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013DB64` | Ship battle commands and cards | pick the first usable list mode | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013DB8C` | Ship battle commands and cards | wrap a page index into the mode's page count | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013DBDC` | Ship battle commands and cards | step the page with the pad | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013DC34` | Ship battle commands and cards | step the item menu's cursor | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013DEFC` | Ship battle commands and cards | list one page of usable entries | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013E0BC` | Ship battle commands and cards | build the item menu's six rows | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013E42C` | Ship battle commands and cards | count the pages of a list | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013E730` | Ship battle commands and cards | count the usable entries of a list | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013EA10` | Ship battle commands and cards | flag which lists have a usable entry | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013ECF4` | Ship battle commands and cards | publish the item menu's state and run one update | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013ED9C` | Ship battle commands and cards | command menu: choose an item and its target | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013F624` | Ship battle commands and cards | command-page enter handler 1 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013F634` | Ship battle commands and cards | record a kind-0 command | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013F664` | Ship battle commands and cards | command-page update handler 0 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013F694` | Ship battle commands and cards | command-page enter handler 0 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013F6A4` | Ship battle commands and cards | clear one command slot | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013F6E0` | Ship battle commands and cards | apply a column's command, then reset and replay the column | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013F8F8` | Ship battle commands and cards | work out which of the eight commands are available | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013FB48` | Ship battle commands and cards | replay a column's pending commands | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013FCF0` | Ship battle commands and cards | report which level rules a row's kind-4 commands satisfy | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013FE10` | Ship battle commands and cards | classify a cell for a requested mode | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8013FF50` | Ship battle commands and cards | clamp a command's target range and redraw the rows | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80140264` | Ship battle commands and cards | clear the empty cells of the party columns | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80140460` | Ship battle commands and cards | mark the selectable and blocked target cells | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80140750` | Ship battle commands and cards | initialise the command window | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80140800` | Ship battle commands and cards | open the menu at the first free slot | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014093C` | Ship battle commands and cards | decode up to eight type and value records | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80140D04` | Ship battle commands and cards | test whether party member 4 can use its second kind | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80140FBC` | Ship battle commands and cards | test a value against the active state's threshold | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80141078` | Ship battle commands and cards | test whether either of two slots has a positive status | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801410D4` | Ship battle commands and cards | clamp a move of the command list's cursor | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80141390` | Ship battle commands and cards | step the command list's cursor | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801415C4` | Ship battle commands and cards | count a column state down and replay | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80141610` | Ship battle | command entry menu: each member enters a command for the coming rounds | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80142F04` | Ship battle commands and cards | publish a state pair and its previous copy | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80142F18` | Ship battle | menu record reset | [ship-battle.md](ship-battle.md#fn_80142f18-battle-menu-record-reset) |
| `fn_801431A0` | Ship battle commands and cards | ship bonus condition 7: event flag 0x42D | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801431D0` | Ship battle commands and cards | ship bonus condition 6: event flag 0x42E | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80143274` | Ship battle commands and cards | ship bonus condition 4: one in two | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014329C` | Ship battle commands and cards | ship bonus condition: one in five | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801432E4` | Ship battle commands and cards | ship bonus condition: one in ten | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014332C` | Ship battle commands and cards | ship bonus condition: one in a hundred | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80143374` | Ship battle commands and cards | ship bonus condition 0: always | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014337C` | Ship battle commands and cards | apply a played card to a player's slot | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014359C` | Ship battle | the enemy's cannon shot against the round's bars | [ship-battle.md](ship-battle.md#fn_8014359c-the-enemys-cannon-shot-against-the-rounds-bars) |
| `fn_8014419C` | Ship battle | apply a slot's score to the hulls and spirit | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80144680` | Ship battle commands and cards | pull the pending records into the live slots | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80144A7C` | Ship battle commands and cards | count down the four timed effect groups | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80144CE4` | Ship battle commands and cards | resolve one slot after a play | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80144E5C` | Ship battle commands and cards | empty update callback of the clock | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80144E60` | Ship battle | apply a ship battle's result: experience, money and drops | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80144E60` | Ship battle commands and cards | apply a ship battle's result | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801453D0` | Ship battle | create the ship-battle table | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014549C` | Ship battle commands and cards | build the selected side's entry list | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801457C4` | Ship battle commands and cards | select a two-way mode for an indexed record | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80143734` | Ship battle commands and cards | fill the enemy ship's card for a round from its rules; with --scripts its Lua plays (decision 0023) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80145844` | Ship battle commands and cards | pick the enemy ship's play for one round from the route's rules | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `ship_actor_follow_leader_task` (0x8014D1F4) | Ship battle | draw a ship part at its leader ship's matrix | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `ship_actor_follow_leader_swing_task` (0x8014D658) | Ship battle | draw a ship part at its leader ship's matrix, its texture scrolled with the ship's motion | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `ship_model_loader_clear_state` (0x801534E8) | Ship battle | clear the ship model loader's state | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80145CA4` | Ship battle commands and cards | test whether a status counter is positive | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80145D84` | Ship battle | the roll to run from a ship battle | [ship-battle.md](ship-battle.md#fn_80145d84-the-roll-to-run-from-a-ship-battle) |
| `fn_80145F50` | Ship battle commands and cards | roll a table percentage for a record and mark it | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80146000` | Ship battle commands and cards | process the command records 0x64 to 0x75 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801462D0` | Ship battle commands and cards | apply a selector's amount to a state entry | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801463E4` | Ship battle commands and cards | card effect handler 14: set side flag 0x40 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80146418` | Ship battle commands and cards | card effect handler 13: set side flag 0x20 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014644C` | Ship battle commands and cards | card effect handler 12: set side flag 0x10 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80146480` | Ship battle commands and cards | card effect handler 11: set side flag 0x08 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801464B4` | Ship battle commands and cards | card effect handler 10: set side flag 0x04 unless the card state is 0 or 4 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80146500` | Ship battle commands and cards | card effect handler 9: set side flag 0x02 unless the card state is 0 or 4 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80146DE4` | Ship battle commands and cards | apply a signed delta to an indexed shared record | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80146E34` | Ship battle commands and cards | add a selector's amount to a runtime record | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80146EF4` | Ship battle commands and cards | pick a table destination for a selector | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147CC4` | Ship battle commands and cards | empty card effect handler 15 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147CC8` | Ship battle | a round's clash: party or enemy, by strength plus two draws (enemy's first) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147DA8` | Ship battle commands and cards | forward to the state pair publish | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147DC8` | Ship battle commands and cards | empty two-argument script command | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147DCC` | Ship battle commands and cards | warp to a named route with selection 40000 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147DF8` | Ship battle commands and cards | warp to the event script me099a.sct | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147E2C` | Ship battle commands and cards | prepare and start a route warp | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147EA4` | Ship battle commands and cards | empty one-argument script command (first) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147EA8` | Ship battle commands and cards | empty one-argument script command (second) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80147EAC` | Ship battle | ship view figures | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148024` | Ship battle commands and cards | map a slot card's kind to a result code | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148108` | Ship battle commands and cards | script command: clear the scene controller's +8 flag | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148124` | Ship battle commands and cards | script command: set the scene controller's +8 flag and start request 0 | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148160` | Ship battle commands and cards | store the shared float as an integer in the battle state | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148188` | Ship battle commands and cards | empty one-argument script command (third) | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014818C` | Ship battle commands and cards | empty (u16, s32) script command | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148190` | Ship battle commands and cards | script command: pause the clock | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801481B0` | Ship battle commands and cards | script command: resume the clock | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801481D0` | Ship battle commands and cards | script command: open the party menu once | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148464` | Ship battle commands and cards | copy eight decoded byte pairs into the halfword table | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801486CC` | Ship battle commands and cards | begin applying a decoded selection | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148790` | Ship battle | the script places the enemy's action on a round | [ship-battle.md](ship-battle.md#fn_80148790-the-script-places-the-enemys-action-on-a-round) |
| `fn_80148954` | Ship battle commands and cards | publish one decoded parameter record into the active table | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_80148BE8` | Ship battle | route entries allocation | [ship-battle.md](ship-battle.md#fn_80148be8-route-entries-allocation) |
| `fn_80148CAC` | Ship battle commands and cards | give a table entry a fresh 0x160-byte state record | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_801490F4` | Ship battle commands and cards | allocate the shared 500-entry table | [src/game/shipbattle/ship_turns.c](../../src/game/shipbattle/ship_turns.c) |
| `fn_8014996C` | Tasks and actors | eff_smoke3 emitter | [src/game/shipbattle/smoke.c](../../src/game/shipbattle/smoke.c) |
| `fn_8014B510` | Graphics | eff_smoke3 billboard | [src/game/shipbattle/smoke.c](../../src/game/shipbattle/smoke.c) |
| `fn_8014B6F8` | Ship battle | two-cannon attack task | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014BD90` | Ship battle | ship gun turret task | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014E0B0` | Ship battle | ship route callback | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014E0E4` | Ship battle | ship task (shp) | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014ED2C` | Ship battle | ship route reset callback | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014F4E8` | Ship battle actors, sides and stats | reset a record's per-frame fields and count down +0x2E | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014F518` | Ship battle actors, sides and stats | classify the active controller slots and publish the selected one | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014F714` | Ship battle actors, sides and stats | mark a record pending unless its +0x28 flag is set | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014F72C` | Ship battle actors, sides and stats | zero a 0x30-byte block and tag it with an index | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014F770` | Ship battle actors, sides and stats | find the change boundaries in a 129-sample strip | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014FB58` | Ship battle actors, sides and stats | combine a side's two status sources into two bits | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014FC9C` | Ship battle actors, sides and stats | latch once on a kind-6 event without an index | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014FCD8` | Ship battle actors, sides and stats | store a value at a record's +0x48 and clear +0x4A | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8014FDFC` | Ship battle | camera blocks allocation | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80150B24` | Ship battle | arm the camera's delayed follow-up shot | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80150CB0` | Ship battle actors, sides and stats | fill one entry of the four-dimensional camera table | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80150DAC` | Ship battle actors, sides and stats | build the 510-entry level lookup table | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80150EF8` | Ship battle | auto-camera command value | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80151128` | Ship battle actors, sides and stats | register an indexed state record and count its fields | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8015128C` | Ship battle actors, sides and stats | dispatch to a slot handler after checking the index | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801514C4` | Ship battle actors, sides and stats | apply one step to a twelve-value track and refresh it | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801515EC` | Ship battle actors, sides and stats | clear word +0x168 of a camera state | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80151610` | Ship battle actors, sides and stats | clamp the camera parameter banks | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_8015205C` | Ship battle actors, sides and stats | clear the input state and set its limit table | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80152284` | Ship battle actors, sides and stats | start a mode-1 effect slot's deferred effect | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801523A4` | Ship battle actors, sides and stats | enable or disable an effect slot | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80152538` | Ship battle | route owner effect slot | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801526C4` | Ship battle actors, sides and stats | run the display worker with one fixed preset | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80152EE8` | Ship battle actors, sides and stats | set word +0x48 of a cannon display control | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80152FC4` | Ship battle actors, sides and stats | get an impact spell's PCM file number | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153014` | Ship battle actors, sides and stats | get an impact spell's effect number | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153270` | Functions that shared another function's marker | end an attachment sub-state's current resource | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801532B4` | Functions that shared another function's marker | construct a 0x24-byte attachment sub-state | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801532F0` | Ship battle | smode effect spawn | [ship-battle.md](ship-battle.md#fn_801532f0-smode-effect-spawn) |
| `fn_80153498` | Ship battle actors, sides and stats | release the model loader's current path | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153518` | Ship battle actors, sides and stats | start loading the model of a numeric id | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801536E0` | Ship battle actors, sides and stats | release the model loader's current path (second copy) | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153730` | Ship battle actors, sides and stats | finish the pending model load once the resource is ready | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153790` | Ship battle | numbered effect spawn | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153958` | Ship battle actors, sides and stats | forward to the no-argument effect stop | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801539C0` | Ship battle actors, sides and stats | empty subsystem hook (shutdown) | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801539C4` | Ship battle actors, sides and stats | empty subsystem hook (per-frame refresh) | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801539C8` | Ship battle actors, sides and stats | empty subsystem hook | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_801539CC` | Ship battle actors, sides and stats | empty subsystem hook (initialisation) | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153A44` | Ship battle actors, sides and stats | script command 2: set a hit-collision cell's four kinds | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80153DC8` | Ship battle | ship follows its side's transform | [src/game/shipbattle/ship_actors.c](../../src/game/shipbattle/ship_actors.c) |
| `fn_80154B6C` | Ship battle routes, selectors and effects | count down the ten queued combinations and start those due | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80154C34` | Functions that shared another function's marker | queue a combination in the first free slot of ten | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80154CC4` | Ship battle | start a command combination (rumble) | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80154E54` | Ship battle routes, selectors and effects | merge an input track into the timed entry list | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_8015519C` | Ship battle | start a combination's input queue | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_801552B0` | Ship battle routes, selectors and effects | create the timed queue's owner and payload | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155624` | Ship battle routes, selectors and effects | move the active queue into the payload | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_801557A8` | Ship battle routes, selectors and effects | refresh a table record and publish four of its fields as bytes | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155848` | Ship battle routes, selectors and effects | reapply an active entry's three stored associations | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_801558B0` | Ship battle routes, selectors and effects | script consumer: store one association record | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_801558EC` | Ship battle routes, selectors and effects | free the association array | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155944` | Ship battle routes, selectors and effects | script consumer: fill an entry of the camera table | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_8015596C` | Ship battle routes, selectors and effects | script consumer: register an auto-camera record | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155994` | Ship battle routes, selectors and effects | script consumer: configure a basic-camera slot | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_801559BC` | Ship battle routes, selectors and effects | decode a float-argument command and dispatch it | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155A88` | Ship battle routes, selectors and effects | empty handler of float commands 0 and 3 | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155A8C` | Ship battle routes, selectors and effects | clear a 20-byte record | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155B78` | Audio | prepare a PCM sound stream by file number | [audio.md](audio.md#fn_80155b78-prepare-a-pcm-sound-stream-by-file-number) |
| `fn_80155CD8` | Ship battle routes, selectors and effects | release the current stream handle | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155D28` | Ship battle routes, selectors and effects | empty subsystem hook (shutdown) | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155D2C` | Ship battle routes, selectors and effects | reset the stream slot and its two counters | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155E60` | Ship battle routes, selectors and effects | select the ship battle sound bank and start loading it | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155F80` | Ship battle routes, selectors and effects | allocate and reset the sound bank state | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80155FF0` | Ship battle routes, selectors and effects | play a ship battle sound effect and return its handle | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80156024` | Ship battle routes, selectors and effects | release the route's resources at the end of a segment | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_801560FC` | Ship battle | init the route owners | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_8015635C` | Ship battle | lane building | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_80156584` | Ship battle routes, selectors and effects | empty ship battle start hook | [src/game/shipbattle/party_positions.c](../../src/game/shipbattle/party_positions.c) |
| `fn_801568F8` | Ship battle panels, lists and aim records | the level distance between two ship lane points | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_80156A3C` | Ship battle panels, lists and aim records | reserve the next thirty ids | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_80156A8C` | Ship battle panels, lists and aim records | find the active table entry carrying an id | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_80156B04` | Ship battle panels, lists and aim records | build an object's matrix from its context | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_80156C6C` | Ship battle panels, lists and aim records | apply a transform's position and rotation to a matrix context | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_80156DA0` | Graphics | draw an actor without animation | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_801570BC` | Ship battle panels, lists and aim records | register a value in the two-slot table of an entry | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_80157530` | Ship battle | record the first ship-battle diagnostic (two values) | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_801575C0` | Ship battle panels, lists and aim records | empty resource hook (already loaded) | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_801575C4` | Ship battle panels, lists and aim records | empty resource hook (not loaded) | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_801575C8` | Ship battle | lane sample with facing | [ship-battle.md](ship-battle.md#fn_801575c8-lane-sample-with-facing) |
| `fn_80157684` | Ship battle | lane table sample | [ship-battle.md](ship-battle.md#fn_80157684-lane-table-sample) |
| `fn_80157948` | Ship battle | lane samples for a route | [ship-battle.md](ship-battle.md#fn_80157948-lane-samples-for-a-route) |
| `fn_80157E54` | Ship battle panels, lists and aim records | copy one 0x58-byte record into the live table | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_80157EA8` | Ship battle | route animation sample | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_801580A4` | Ship battle panels, lists and aim records | convert a direction to two masked rotation words | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_8015823C` | Ship battle panels, lists and aim records | clear a small state object's header | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_801584DC` | Ship battle panels, lists and aim records | flash or remove status bits on a display slot | [src/game/shipbattle/aim_records.c](../../src/game/shipbattle/aim_records.c) |
| `fn_8015887C` | Ship battle | run a ship battle status window (the enemy ship's tag) | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_80158A80` | Ship battle actors, sides and stats | move the eight gauge objects to cleanup and release the shared model | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_80158BE8` | Ship battle actors, sides and stats | advance a slot's fade and copy it to its channels | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_80158DB4` | Ship battle actors, sides and stats | advance a slot's value toward its target and publish it | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_80159020` | Ship battle actors, sides and stats | advance one payload and publish its state value | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_801590F4` | Ship battle actors, sides and stats | build the payload's record list | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015983C` | Ship battle actors, sides and stats | refresh a list's name rows | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_80159C50` | Ship battle actors, sides and stats | centre a string in a fixed-width field | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_80159F28` | Ship battle | subtract a hit from a ship's crew entry HP | [ship-battle.md](ship-battle.md#fn_80159f28-subtract-a-hit-from-a-ships-crew-entry-hp) |
| `fn_8015A36C` | Ship battle actors, sides and stats | add an amount to a side's resource and update its status effects | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015A780` | Ship battle | crew status flags | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015AA18` | Ship battle actors, sides and stats | run one of two cut-in update paths | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015AA88` | Ship battle actors, sides and stats | map ids 0x1E4 to 0x1E9 to internal indices | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015AAF0` | Ship battle actors, sides and stats | map seven input states to output states | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015AB68` | Ship battle actors, sides and stats | fill a command summary from an action list | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015BB58` | Ship battle actors, sides and stats | step the two-sided cut-in timeline | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C468` | Ship battle actors, sides and stats | read one of two bytes of a match row | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C4A0` | Ship battle actors, sides and stats | read one of two bytes of a match row (display table) | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C4D8` | Ship battle | side entries to table | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C5F4` | Ship battle actors, sides and stats | run the two-stage subsystem update | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C644` | Ship battle actors, sides and stats | load the ship-battle route's enemy AI rules (.tec) in host order | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C6F0` | Ship battle actors, sides and stats | submit the nested route object when it exists | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C73C` | Ship battle actors, sides and stats | start the first route-animation mode when it exists | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C788` | Ship battle actors, sides and stats | start the second route-animation mode when it exists | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C7D4` | Ship battle actors, sides and stats | apply the nested route update when it exists | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C820` | Ship battle actors, sides and stats | apply the next nested route update when it exists | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C86C` | Ship battle actors, sides and stats | apply the last nested route update when it exists | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C8B8` | Ship battle actors, sides and stats | select one of six route pointers for an owner | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C8F4` | Ship battle actors, sides and stats | script command 0x27: set or clear state flag 0x10 | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015C928` | Ship battle actors, sides and stats | script command 0x10: select the target's animation-table entry | [src/game/shipbattle/sides.c](../../src/game/shipbattle/sides.c) |
| `fn_8015CF8C` | Field scripts | actor script command: store a halfword in the script link (0x2A) | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015CFA0` | Field scripts | actor script command: move a part to a point over N frames | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015D124` | Field scripts | actor script command: move the actor to a point over N steps | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015D234` | Field scripts | fade an actor's progress value down to -1 | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015D54C` | Field scripts | actor script command: install a texture resource in one of three slots | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015D688` | Field scripts | actor script command: wait N frames (0x1C) | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015D6A4` | Field scripts | actor script command: turn by an angle in degrees (8) | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015DACC` | Field | script command 3: set a character's facial expression | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015DC54` | Field scripts | actor script command: clear link flag 0x80 (0x2C) | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015DC6C` | Field scripts | actor script command: set link flag 0x80 and a float (0x2B) | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015DC8C` | Field | finish an actor's script morph and hand the target's pose back | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015E174` | Field scripts | create an actor's script state copy | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015E30C` | Field scripts | actor script command: do nothing (1) | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015E600` | Tasks and actors | script actor step and message dispatch | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015F298` | Field scripts | pool predicate: same kind 7 record | [src/game/field/script_targets.c](../../src/game/field/script_targets.c) |
| `fn_8015F7A8` | Field scripts | three rotation angles from a matrix | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_8015FAD4` | Field scripts | snap a point to the ground and name the surface | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_8015FB98` | Field camera and collision | refresh a route object's word from its chain lists | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_801600E0` | Field scripts | copy the motion fields between actor records | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_801601AC` | Field scripts | finish an actor's pending script reset | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_80160424` | Field scripts | sample a keyed path with easing | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_80160954` | Field scripts | actor script command: set the attached model's position and rotation | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_801621D4` | Field | script command: jump along an arc | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_80165210` | Field scripts | one step of following a path, turning first | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_80165DE8` | Field scripts | sample a keyed path | [src/game/field/script_animation.c](../../src/game/field/script_animation.c) |
| `fn_80166138` | Field scripts and camera | move toward the velocity goal and switch motion | [src/game/field/script_turns.c](../../src/game/field/script_turns.c) |
| `fn_8016645C` | Field scripts and camera | whether an actor's path has points left | [src/game/field/script_turns.c](../../src/game/field/script_turns.c) |
| `fn_8016679C` | Field scripts | aim an actor at its current path entry | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_8016694C` | Field scripts | rotation from one point toward another, null-safe | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_801669BC` | Field scripts | step one angle delta back toward zero | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_80166A78` | Field scripts | step one angle toward its target | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_80166B2C` | Field scripts | arm a turn to an angle by the shortest way | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_80166BA8` | Field scripts | clamp look angles to the head limits and arm the turn | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_80166D40` | Field scripts | largest angle difference of two rotations, in 12 degree steps | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_80166E14` | Field scripts | set the per-frame steps of three angles for a duration | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_80167374` | Field scripts | discard an actor's pending angle deltas | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_801673D8` | Field scripts | put an actor on a named floor mesh | [src/game/field/script_motion.c](../../src/game/field/script_motion.c) |
| `fn_80167EF0` | Field player actions and script commands | volume level of a positional sound by distance to the player | [src/game/field/sound_emitters.c](../../src/game/field/sound_emitters.c) |
| `fn_80168908` | Field player actions and script commands | keep the three bound sound slots playing | [src/game/field/sound_emitters.c](../../src/game/field/sound_emitters.c) |
| `fn_80169608` | World map | fldSfilter: a mist strip along the screen's edge (the lower one's colour settable, white in retail) | [src/game/field/sound_emitters.c](../../src/game/field/sound_emitters.c) |
| `fn_8016A914` | Field player actions and script commands | scale a value by where the time is in a window | [src/game/field/sound_emitters.c](../../src/game/field/sound_emitters.c) |
| `fn_8016AA0C` | Field player actions and script commands | advance a two-axis interpolation | [src/game/field/sound_emitters.c](../../src/game/field/sound_emitters.c) |
| `fn_8016ABEC` | Field player actions and script commands | close the sailing panels and free their models | [src/game/field/resource_sprites.c](../../src/game/field/resource_sprites.c) |
| `fn_8016AC18` | Field player actions and script commands | create the sailing panels for the current ship | [src/game/field/resource_sprites.c](../../src/game/field/resource_sprites.c) |
| `fn_8016ACA0` | Field player actions and script commands | load the panel model for the current ship | [src/game/field/resource_sprites.c](../../src/game/field/resource_sprites.c) |
| `fn_8016AEBC` | Field player actions and script commands | step a sailing panel's slide and spring | [src/game/field/resource_sprites.c](../../src/game/field/resource_sprites.c) |
| `fn_8016B1E4` | World map | draw the altitude panel | [src/game/field/altitude_panel.c](../../src/game/field/altitude_panel.c) |
| `fn_8016B434` | Field camera and collision | step the altitude panel's task | [src/game/field/altitude_panel.c](../../src/game/field/altitude_panel.c) |
| `fn_8016B4F0` | World map | altitude panel sprite groups | [src/game/worldmap/altitude_panel.c](../../src/game/worldmap/altitude_panel.c) |
| `fn_8016B9C8` | System and world map | step the camera angle panel | [src/game/worldmap/altitude_panel.c](../../src/game/worldmap/altitude_panel.c) |
| `fn_8016BF54` | World map | draw the compass panel and a pursuer's bearing | [src/game/worldmap/camera_angle_panel.c](../../src/game/worldmap/camera_angle_panel.c) |
| `fn_8016C204` | System and world map | run the camera angle panel | [src/game/worldmap/camera_angle_panel.c](../../src/game/worldmap/camera_angle_panel.c) |
| `fn_8016C2C0` | World map | camera-angle panel sprite groups | [src/game/worldmap/camera_angle_panel.c](../../src/game/worldmap/camera_angle_panel.c) |
| `fn_8016C888` | System and world map | step the sailing panel | [src/game/worldmap/sailing_panel.c](../../src/game/worldmap/sailing_panel.c) |
| `fn_8016CCD8` | System and world map | step the sailing panel's gauge | [src/game/worldmap/sailing_panel.c](../../src/game/worldmap/sailing_panel.c) |
| `fn_8016D12C` | System and world map | carry the explored cells over to another map grid | [src/game/worldmap/sailing_panel.c](../../src/game/worldmap/sailing_panel.c) |
| `fn_8016D904` | System and world map | switch the explored map to a larger grid | [src/game/worldmap/sailing_panel.c](../../src/game/worldmap/sailing_panel.c) |
| `fn_8016DAC4` | System and world map | the map grid cell under a position | [src/game/worldmap/sailing_panel.c](../../src/game/worldmap/sailing_panel.c) |
| `fn_8016DBAC` | World map | mark world-map cells explored | [world-map.md](world-map.md#fn_8016dbac-mark-world-map-cells-explored) |
| `fn_8016E1D8` | World map | reveal the map cells under the ship | [src/game/worldmap/sailing_panel.c](../../src/game/worldmap/sailing_panel.c) |
| `fn_8016E3E0` | Menus and saves | draw Cupil's entry | [src/game/menus/node_label.c](../../src/game/menus/node_label.c) |
| `fn_8016E818` | Menus and saves | set up a label node by style | [src/game/menus/node_label.c](../../src/game/menus/node_label.c) |
| `fn_8016F128` | Menus and saves | initialise a mode label node's record | [src/game/menus/node_party_panel.c](../../src/game/menus/node_party_panel.c) |
| `fn_8016F138` | Menus and saves | run a mode label node | [src/game/menus/node_party_panel.c](../../src/game/menus/node_party_panel.c) |
| `fn_8017439C` | Menus and saves | reset the search slot screen | [src/game/menus/search_slot_screen.c](../../src/game/menus/search_slot_screen.c) |
| `fn_801778AC` | Menus and saves | apply the sort chosen on the inventory screen | [src/game/menus/selection_editor.c](../../src/game/menus/selection_editor.c) |
| `fn_8017A040` | Menus and saves | run the Options screen's phase machine | [src/game/menus/settings_screen.c](../../src/game/menus/settings_screen.c) |
| `fn_8017A6A4` | Menus and saves | refresh the settings screen's options | [src/game/menus/settings_screen.c](../../src/game/menus/settings_screen.c) |
| `fn_8017B0F8` | Menus and saves | refresh the route page's options | [src/game/menus/route_page.c](../../src/game/menus/route_page.c) |
| `fn_8017E260` | Menus and saves | menu screen transitions | [src/game/menus/screen_transitions.c](../../src/game/menus/screen_transitions.c) |
| `fn_801812C0` | Menus and saves | the selected member's query result byte | [src/game/menus/moonberry_screen.c](../../src/game/menus/moonberry_screen.c) |
| `fn_80183800` | Menus and saves | whether an item can still raise a member's stat | [src/game/menus/item_use_screen.c](../../src/game/menus/item_use_screen.c) |
| `fn_801838C8` | Menus and saves | the stat a stat-raising item changes | [src/game/menus/item_use_screen.c](../../src/game/menus/item_use_screen.c) |
| `fn_801851C8` | Menus and saves | open the screen chosen on the formation screen | [src/game/menus/formation_screen.c](../../src/game/menus/formation_screen.c) |
| `fn_8018564C` | Menus and saves | refresh the formation screen's options | [src/game/menus/formation_screen.c](../../src/game/menus/formation_screen.c) |
| `fn_801869B8` | Menus and saves | copy a skill table and mark its filled entries | [src/game/menus/node_item_panel.c](../../src/game/menus/node_item_panel.c) |
| `fn_80187F90` | Menus and saves | the owned moon stones as a signed byte | [src/game/menus/node_command_row.c](../../src/game/menus/node_command_row.c) |
| `fn_80187FB4` | Menus and saves | run a command row marker node | [src/game/menus/node_command_row.c](../../src/game/menus/node_command_row.c) |
| `fn_80189900` | Menus and saves | initialise a command list entry | [src/game/menus/node_command_list.c](../../src/game/menus/node_command_list.c) |
| `fn_80189958` | Menus and saves | fill a command list entry from the inventory query | [src/game/menus/node_command_list.c](../../src/game/menus/node_command_list.c) |
| `fn_80189A70` | Menus and saves | colour of the weapon's wielder's moon stone | [src/game/menus/node_command_list.c](../../src/game/menus/node_command_list.c) |
| `fn_80189DB0` | Menus and saves | set an option row node's index | [src/game/menus/node_command_list.c](../../src/game/menus/node_command_list.c) |
| `fn_80189DBC` | Menus and saves | run an option row node | [src/game/menus/node_command_list.c](../../src/game/menus/node_command_list.c) |
| `fn_8018D7F0` | Menus and saves | preview an equipment change on the status panel | [src/game/menus/node_status_panel.c](../../src/game/menus/node_status_panel.c) |
| `fn_8018DFAC` | Menus and saves | set word 2 of a label node's record | [src/game/menus/node_ship_status.c](../../src/game/menus/node_ship_status.c) |
| `fn_8018DFB4` | Menus and saves | set word 0 (the node index) of a label node's record | [src/game/menus/node_ship_status.c](../../src/game/menus/node_ship_status.c) |
| `fn_8018DFBC` | Menus and saves | set word 1 of a label node's record | [src/game/menus/node_ship_status.c](../../src/game/menus/node_ship_status.c) |
| `fn_8018E588` | Menus and saves | draw a two-column page of the 24-entry list | [src/game/menus/node_ship_status.c](../../src/game/menus/node_ship_status.c) |
| `fn_8018E81C` | Menus and saves | initialise a status equipment node's record | [src/game/menus/node_ship_status.c](../../src/game/menus/node_ship_status.c) |
| `fn_8018FB9C` | Menus and saves | draw a row of four equipment values | [src/game/menus/node_ship_status.c](../../src/game/menus/node_ship_status.c) |
| `fn_8018FDAC` | Menus and saves | draw a ship accessory row | [src/game/menus/node_ship_status.c](../../src/game/menus/node_ship_status.c) |
| `fn_8019282C` | Menus and saves | create the task that opens the field menu | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80192888` | Menus and saves | take the ship's fitted parts out of the inventory | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80192920` | Menus and saves | put the ship's fitted parts back into the inventory | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_801929FC` | Menus and saves | the discovery whose grid position is a key | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80192B04` | Menus and saves | whether the current list has at least two found entries | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80192EDC` | Menus and saves | step the list selection to the next found entry | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80193F28` | Menus and saves | the VM exploration counter, compiled out | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80193F78` | Menus and saves | a feature check that always passes | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80193F80` | Menus and saves | Vyse's current title | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80193FBC` | Menus and saves | sort an item category, flipping the order first when asked | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80193FF8` | Menus and saves | flip the sort order and sort an item category | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_8019406C` | Menus and saves | settings option 3 availability, a VM leftover | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_801940AC` | Menus and saves | whether the rumble option is available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_801940FC` | Menus and saves | settings option 1 is always available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194104` | Menus and saves | settings option 0 is always available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_8019410C` | Menus and saves | apply settings option 3: game flag 0x445 | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194150` | Menus and saves | apply the rumble setting: game flag 0x444 | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194210` | Menus and saves | apply settings option 1: game flag 0x443 | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194254` | Menus and saves | store the chosen sound mode | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_801942A4` | Menus and saves | refresh the settings screen's four option bytes | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_8019438C` | Menus and saves | whether the list mode is 1 | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_801943C0` | Menus and saves | the list mode constant 0x10 | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_801943F4` | Menus and saves | the number of columns of the list grid | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194428` | Menus and saves | the list mode node 0x8E or 0x90 | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_8019445C` | Menus and saves | the list mode node 0x8D or 0x8F | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194490` | Menus and saves | the list mode node 0x87 or 0x88 | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194548` | Menus and saves | format the number of the list selection | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_801946E8` | Menus and saves | whether a list entry has been found | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194A18` | Menus and saves | the off-duty crew member of a role, when both are recruited | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194A8C` | Menus and saves | the crew member a role shows | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194B18` | Menus and saves | whether a crew member is on duty | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194B84` | Menus and saves | snapshot the duty state of the 22 crew members | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194C00` | Menus and saves | a crew role's name record | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194C18` | Menus and saves | a crew member's role | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194C38` | Menus and saves | a crew member's description text | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194C50` | Menus and saves | a crew member's record | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194CA0` | Menus and saves | route page callback 1 is always available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194CA8` | Menus and saves | route page callback 0 is always available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194CB0` | Menus and saves | formation slot 4 is always available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194CB8` | Menus and saves | a party status check that always passes | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194CC0` | Menus and saves | formation slot 3 is always available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194CC8` | Menus and saves | count the set flags among 0xAC8 to 0xACF | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194DA0` | Menus and saves | whether the crew slot is available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194E64` | Menus and saves | formation slot 0 is always available | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194E6C` | Menus and saves | the equipment page's page count | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194ECC` | Menus and saves | the equipment page's selected item | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194F3C` | Menus and saves | recompute the ship's stats | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `fn_80194F88` | Menus and saves | draw the animated selection marker | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_801950D0` | Menus and saves | status column value: equipment value kind 6 | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_8019510C` | Menus and saves | status column value: equipment value kind 4 | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195148` | Menus and saves | status column value: equipment value kind 3 | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195184` | Menus and saves | status column value: equipment value kind 2 | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_801953B0` | Menus and saves | a transition check that never passes | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_801953B8` | Menus and saves | whether the ship can be a target in the menu | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_8019540C` | Menus and saves | an empty hook of the equipment compare page | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195540` | Menus and saves | build the query for the field menu's current list | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_801956EC` | Menus and saves | the character screen's magic row state | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_8019576C` | Menus and saves | whether a member knows any spell | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_801959D4` | Menus and saves | make a screen record the field menu's current one | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195A68` | Menus and saves | set a menu record's five option bits | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195B34` | Menus and saves | an empty hook of the selection screen | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195CD0` | Menus and saves | the page count of a menu list query | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195D8C` | Menus and saves | the row count of a menu list query page | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195EA4` | Menus and saves | run a menu list query | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80195F9C` | Menus and saves | draw the field menu's parchment, gold, play time and count | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80199B9C` | Menus and saves | set a panel record's scale | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80199BA4` | Menus and saves | set a panel record's scaling switch | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80199BAC` | Menus and saves | set a panel record's position | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80199BB8` | Menus and saves | set a panel record's target position | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_80199F38` | Menus and saves | step a node's panel record | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_8019A21C` | Menus and saves | the next enabled entry of a menu mask | [src/game/menus/field_menu_nodes.c](../../src/game/menus/field_menu_nodes.c) |
| `fn_8019AD94` | Menus and saves | set the two words of a sequence panel node | [src/game/menus/node_sequence_panel.c](../../src/game/menus/node_sequence_panel.c) |
| `fn_8019ADA0` | Menus and saves | run a sequence panel gauge node | [src/game/menus/node_sequence_panel.c](../../src/game/menus/node_sequence_panel.c) |
| `fn_8019B980` | Menus and saves | draw the sequence panel's three counters | [src/game/menus/node_sequence_panel.c](../../src/game/menus/node_sequence_panel.c) |
| `fn_8019BB54` | Menus and saves | draw the sequence panel's three counters, second layout | [src/game/menus/node_sequence_panel.c](../../src/game/menus/node_sequence_panel.c) |
| `fn_8019CCB8` | Field | wake sprites behind the player | [src/game/menus/fn_8019CCB8.c](../../src/game/menus/fn_8019CCB8.c) |
| `fn_8019D678` | Field player actions and script commands | task of the ribbon trailing the player's ship | [src/game/field/wake_ripples.c](../../src/game/field/wake_ripples.c) |
| `fn_8019DBA8` | Field player actions and script commands | build and draw the 24-segment wake ribbon | [src/game/field/wake_ripples.c](../../src/game/field/wake_ripples.c) |
| `fn_8019DF70` | Field | event-flag motion object task (cabin chest actors) | [src/game/menus/fn_8019DF70.c](../../src/game/menus/fn_8019DF70.c) |
| `fn_8019E248` | Menus and saves | run the card menu | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_8019E294` | Menus and saves | card menu state: close | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_8019E3A8` | Menus and saves | card menu state: fade out | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_8019E3E0` | Menus and saves | card menu state: wait for the windows to settle | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_8019E650` | Menus and saves | card menu state: formatting | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_8019EDEC` | Menus and saves | card menu state: settle, then ask which card | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_8019F898` | Menus and saves | card menu state: close the lists, then ask which card | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_801A0FD8` | Menus and saves | save menu card probe | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_801A1494` | Menus and saves | card menu state: look for memory cards | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_801A18FC` | Menus and saves | save menu state 0 | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_801A1FBC` | Menus and saves | the save file list's scroll arrows; with --widescreen, pinned right | [src/game/menus/save_menu.c](../../src/game/menus/save_menu.c) |
| `fn_801A2424` | Menus and saves | format a memory card slot's label | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A2500` | Menus and saves | mount a memory card and check it | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A2670` | Menus and saves | step the memory card format | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A28A8` | Menus and saves | the format callback, which does nothing | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A28AC` | Menus and saves | a memory card slot's probe status | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A28F4` | Menus and saves | poll both memory card slots | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A2C40` | Menus and saves | reset the memory card poll state | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A2D20` | Menus and saves | store a save transfer's progress | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A2D60` | Menus and saves | save menu memory-card slot scan | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A3510` | Menus and saves | card channel service / save-present check | [menus-and-saves.md](menus-and-saves.md#fn_801a3510-memory-card-channel-service-and-is-there-a-save-check) |
| `fn_801A372C` | Menus and saves | unmount both memory cards | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A37D8` | Menus and saves | does a card hold any Skies save | [menus-and-saves.md](menus-and-saves.md#fn_801a37d8-does-a-card-hold-any-skies-save) |
| `fn_801A388C` | Menus and saves | find a Skies save in the card directory | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A39B4` | Menus and saves | build a save file name from its index | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A3B30` | Menus and saves | write the save file to the card | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A41EC` | Menus and saves | prepare the save buffer for writing | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A4354` | Menus and saves | restore the game from a loaded save image | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A456C` | Menus and saves | build the save image from the game's state | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A4684` | Menus and saves | the XOR checksum of a save region | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A471C` | Menus and saves | clear a card transfer's counters | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A47D8` | Menus and saves | load the save menu's resident files | [menus-and-saves.md](menus-and-saves.md#fn_801a47d8-load-the-save-menus-resident-files) |
| `fn_801A4AF4` | Menus and saves | create the save display's backdrop task | [src/game/menus/memory_card.c](../../src/game/menus/memory_card.c) |
| `fn_801A4B40` | Menus and saves | the save screen's parchment backdrop task (a 10x8 grid of paper tiles under borders and corners) | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A4DCC` | Menus and saves | start a fade of the save display | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A4E58` | Menus and saves | fade the save display | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A4FFC` | Menus and saves | the save screen's card-access bar and its crystals; with --widescreen, pinned left | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A4F30` | Menus and saves | create a save menu display task | [menus-and-saves.md](menus-and-saves.md#fn_801a4f30-create-a-save-menu-display-task) |
| `fn_801A51A8` | Menus and saves | create a save menu display task (sibling) | [menus-and-saves.md](menus-and-saves.md#fn_801a51a8-create-a-save-menu-display-task-sibling) |
| `fn_801A5274` | Menus and saves | draw the save display's text window; with --widescreen, a span along the bottom, its text riding the left end | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A53D4` | Menus and saves | create a save slot row | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A54AC` | Menus and saves | one row of the save file list; with --widescreen, pinned right | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A5600` | Menus and saves | draw a save slot row's box and text | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A5BE8` | Menus and saves | create the save menu display task run by fn_801A5D08 | [menus-and-saves.md](menus-and-saves.md#fn_801a5be8-create-the-save-menu-display-task-run-by-fn801a5d08) |
| `fn_801A5D08` | Menus and saves | the save and load screens' Yes and No boxes (frame, title items, help text); with --widescreen, pinned left, and offside only while parked at x -240 | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A5EB4` | Menus and saves | create the save menu display task run by fn_801A5FD8 | [menus-and-saves.md](menus-and-saves.md#fn_801a5eb4-create-the-save-menu-display-task-run-by-fn801a5fd8) |
| `fn_801A6244` | Menus and saves | create the save menu display task run by fn_801A6344 | [menus-and-saves.md](menus-and-saves.md#fn_801a6244-create-the-save-menu-display-task-run-by-fn801a6344) |
| `fn_801A66AC` | Menus and saves | draw the blinking cursor of a save display; with --widescreen, rides the message box | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A68C4` | Menus and saves | build the save image for the card menu | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A6A04` | Menus and saves | map a card library result to the menu's status | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801AB580` | Menus and saves | build the shop Buy list | [src/game/menus/list_windows.c](../../src/game/menus/list_windows.c) |
| `fn_801AB6E8` | Menus and saves | step the moon stone choice | [src/game/menus/list_windows.c](../../src/game/menus/list_windows.c) |
| `fn_801AB82C` | Menus and saves | step the buy count | [src/game/menus/list_windows.c](../../src/game/menus/list_windows.c) |
| `fn_801ABA30` | Menus and saves | the menus' parchment backdrop task (a 10x8 grid of paper tiles under borders and corners) | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801ABD40` | Menus and saves | draw a shop label window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801ABE90` | Menus and saves | create a shop label window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801ABF70` | Menus and saves | draw a shop icon window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801AC094` | Menus and saves | create a shop icon window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801AC16C` | Menus and saves | draw the discovery detail window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801AC48C` | Menus and saves | draw the wanted list window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801AC678` | Menus and saves | discovery list window task | [menus-and-saves.md](menus-and-saves.md#fn_801ac678-discovery-list-window-task) |
| `fn_801AC87C` | Menus and saves | draw a discovery list page | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801ACC00` | Menus and saves | create the wanted list window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801ACD38` | Menus and saves | create the discovery list window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801ACE70` | Menus and saves | draw the equipment comparison windows; with --widescreen, pinned right | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801AD00C` | Menus and saves | create the equipment comparison windows | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801AFAA4` | Menus and saves | a titled menu box with a mode list; with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801AFBE8` | Menus and saves | create a titled stat box | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B02F4` | Menus and saves | a shop selection panel (ship parts); with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B0470` | Menus and saves | create the selection panel | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B0DF8` | Menus and saves | create the option list panel | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B0F1C` | Menus and saves | draw the purchased item line; with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B1104` | Menus and saves | create the purchased item line | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B11EC` | Menus and saves | shop screen item detail panel; with --widescreen, pinned right | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B1A78` | Menus and saves | create the item detail panel | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B1B3C` | Menus and saves | a five-row selection panel (the Sell list); with --widescreen, pinned right | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B1EA0` | Menus and saves | draw a page of the shop item lists | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B2310` | Menus and saves | create the shop item-list panel | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B2430` | Menus and saves | the shop's price panel; with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B2678` | Menus and saves | create the price panel | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B277C` | Menus and saves | draw the stat comparison window; with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B28D4` | Menus and saves | shop screen stat comparison page | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B46EC` | Menus and saves | draw the ship's three accessory rows | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B49B0` | Menus and saves | draw the ship's four cannon rows with their stats | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B4CF0` | Menus and saves | draw the ship's four cannon rows | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B4F78` | Menus and saves | draw the stat changes between two ship parts | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B54D4` | Menus and saves | create the stat comparison window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B5644` | Menus and saves | point the shop item-detail window at an item | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B571C` | Menus and saves | point the stat comparison window at an item | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B5868` | Menus and saves | the comparison kind of an item | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B58E0` | Menus and saves | paged item-list window task; with --widescreen, pinned right | [menus-and-saves.md](menus-and-saves.md#fn_801b58e0-paged-item-list-window-task) |
| `fn_801B5C4C` | Menus and saves | create a shop selection panel | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B5D68` | Menus and saves | animate and draw a menu panel's anchor marker | [menus-and-saves.md](menus-and-saves.md#fn_801b5d68-animate-and-draw-a-menu-panels-anchor-marker) |
| `fn_801B5EA8` | Menus and saves | draw the equipment detail window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B5FA8` | Menus and saves | draw a shop text window; with --widescreen, a span along the bottom, its text riding the left end | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B60E8` | Menus and saves | the cursor triangle on a shop text window; with --widescreen, rides the box | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B6240` | Menus and saves | create the equipment detail window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B6320` | Menus and saves | create a shop text window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B6420` | Menus and saves | a shop mode button (Buy, Sell, Exit); with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B65CC` | Menus and saves | create a shop description window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B66F8` | Menus and saves | draw the shop detail window (the title box); with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B6950` | Menus and saves | draw the shop's gold window; with --widescreen, pinned left | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B6AE8` | Menus and saves | create the shop's gold window | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B6E5C` | Menus and saves | draw the equipment detail text panel | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B71E8` | Script decoders for the ship battle, and two stragglers | draw one indexed entry in the variant its mode selects | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B7274` | Menus and saves | draw a Wanted List bounty poster's name and bounty | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_801B737C` | Menus and saves | draw the eight-entry menu column | [menus-and-saves.md](menus-and-saves.md#fn_801b737c-draw-the-eight-entry-menu-column) |
| `fn_801B8E68` | Menus and saves | pay the pending gold into the party's purse | [src/game/menus/shop_transaction.c](../../src/game/menus/shop_transaction.c) |
| `fn_801B8F48` | Menus and saves | step the sell count | [src/game/menus/shop_transaction.c](../../src/game/menus/shop_transaction.c) |
| `fn_801B90E4` | Menus and saves | an item's selling price | [src/game/menus/shop_transaction.c](../../src/game/menus/shop_transaction.c) |
| `fn_801B914C` | Menus and saves | step the shop item category | [src/game/menus/shop_transaction.c](../../src/game/menus/shop_transaction.c) |
| `fn_801B94F0` | Menus and saves | does the shop screen have any items | [menus-and-saves.md](menus-and-saves.md#fn_801b94f0-does-the-shop-screen-have-any-items) |
| `fn_801B952C` | Menus and saves | shop item list count by category | [menus-and-saves.md](menus-and-saves.md#fn_801b952c-shop-item-list-count-by-category) |
| `fn_801B995C` | Menus and saves | count how many of an item are equipped | [src/game/menus/shop_transaction.c](../../src/game/menus/shop_transaction.c) |
| `fn_801BA9CC` | Menus and saves | shop Buy menu task | [src/game/menus/shop_exchange.c](../../src/game/menus/shop_exchange.c) |
| `fn_801BD748` | Menus and saves | build the sorted discovery list | [menus-and-saves.md](menus-and-saves.md#fn_801bd748-build-the-sorted-discovery-list) |
| `fn_801BDAC8` | Menus and saves | build the sorted discovery list (stage mode) | [menus-and-saves.md](menus-and-saves.md#fn_801bdac8-build-the-sorted-discovery-list-stage-mode) |
| `fn_801BDEF4` | Menus and saves | the text of a discovery entry for its state | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801BE2F0` | Menus and saves | fill a discovery list item's rank and price state | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801BE468` | Menus and saves | refresh the discovery flags for the current level | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801BE608` | Menus and saves | a discovery entry's rank for the current level | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801BEB10` | Menus and saves | create the shop screen task | [menus-and-saves.md](menus-and-saves.md#fn_801beb10-create-the-shop-screen-task) |
| `fn_801C0814` | Menus and saves | set a counter's step from its value | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C08B4` | Menus and saves | play a menu voice line, stopping the one before | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C0944` | Menus and saves | play a menu sound from the table | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C09A4` | Menus and saves | clear the menus' input repeat counters | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C09F8` | Menus and saves | whether a menu input fires this frame, with auto-repeat | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C0AB4` | Menus and saves | equip an item on one of the shop's party rows | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C0B88` | Menus and saves | whether a shop party row has an item equipped | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C0C14` | Menus and saves | the first shop party row that can equip an item | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C0CA0` | Menus and saves | how many shop party rows can equip an item | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C0D34` | Menus and saves | how many spare copies of an item the party has | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C0FE8` | Menus and saves | take a number of an item out of the inventory | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C1148` | Menus and saves | add a number of an item to the inventory | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C153C` | Menus and saves | whether a ship slot holds a part | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C16D0` | Menus and saves | a ship cannon's slot kind | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C1728` | Menus and saves | preview a ship part against the one fitted | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C1FC0` | Menus and saves | preview a piece of equipment on a party row | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C2C4C` | Menus and saves | set the weapon element of a shop party row's member | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C2C84` | Menus and saves | the weapon element of a shop party row's member | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C2CBC` | Menus and saves | an item's data row, or the blank row for no item | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C2CF4` | Menus and saves | fill a ship part's stat record | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C2E48` | Menus and saves | fill a piece of equipment's stat record | [src/game/menus/shop_screen.c](../../src/game/menus/shop_screen.c) |
| `fn_801C30E0` | Menus and saves | finish a panel record's animation at once | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C3274` | Menus and saves | step a panel record's animation | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C3618` | Menus and saves | set a panel record's animation state and timer | [menus-and-saves.md](menus-and-saves.md#fn_801c3618-set-a-panel-records-animation-state-and-timer) |
| `fn_801C3648` | Menus and saves | work out a panel record's right-hand corners | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C36FC` | Menus and saves | start a panel transition if its target changed | [menus-and-saves.md](menus-and-saves.md#fn_801c36fc-start-a-panel-transition-if-its-target-changed) |
| `fn_801C377C` | Menus and saves | start a panel transition | [menus-and-saves.md](menus-and-saves.md#fn_801c377c-start-a-panel-transition) |
| `fn_801C37D4` | Menus and saves | start a panel record sliding vertically | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C3858` | Menus and saves | set a panel record fully open | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C3888` | Menus and saves | grow or shrink a panel record's box | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C394C` | Menus and saves | grow or shrink a panel record's box and scale | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C3AEC` | Menus and saves | draw a number, or a prefixed packed number | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C3BFC` | Menus and saves | draw number sprites at three coordinates | [src/game/menus/panel_records.c](../../src/game/menus/panel_records.c) |
| `fn_801C4308` | Menus and saves | draw a run of menu sprites | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C4A04` | Menus and saves | fill a menu sprite quad, scaled | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C4F24` | Menus and saves | fill a menu sprite quad | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C5030` | Menus and saves | set a menu sprite quad's texture coordinates | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C5348` | Menus and saves | load a model with its textures for a menu | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C5368` | Menus and saves | restore the field view after a menu | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C5398` | Menus and saves | save the field view as a menu opens | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C53CC` | Menus and saves | free an optional arena block | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `fn_801C5758` | Field | whether a point lies behind a direction, seen from above | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C58FC` | Functions that shared another function's marker | rotate a point by three angle words | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C599C` | Field | horizontal distance between two points | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C59F8` | Field | distance between two points | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5A60` | Field | transform a point by a matrix, null-safe | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5B98` | Field | draw a route object by its draw state | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5BD4` | Field | clear a route object's draw state | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5C80` | Field | a route table value as a fraction | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5D04` | Field | a route table value as a fraction (twin) | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5E80` | Field | collision callback: the other list's id is 1 | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5FC0` | Field | whether the controller's +0x20 record is active | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C5FFC` | Field | whether the object's +0x100 record is active | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C602C` | Field | whether an object has more than N parameters | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C6068` | Field | whether an object has at least N parameters | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C60C8` | Field | add to a fade value and stop at the end | [src/game/field/record_queries.c](../../src/game/field/record_queries.c) |
| `fn_801C6170` | Field camera and collision | mark a task finished | [src/game/field/route_motion_record.c](../../src/game/field/route_motion_record.c) |
| `fn_801C6180` | Tasks and actors | spawn a route actor task | [tasks-and-actors.md](tasks-and-actors.md#fn_801c6180-spawn-a-route-actor-task) |
| `fn_801C64DC` | Memory and loading | synchronous file open | [src/engine/resource/loader.c](../../src/engine/resource/loader.c) |
| `fn_801C6714` | Memory and loading | step a file loader (AKLZ) | [src/engine/resource/loader.c](../../src/engine/resource/loader.c) |
| `fn_801C6F1C` | Memory and loading | AKLZ slice decode | [src/engine/resource/aklz.c](../../src/engine/resource/aklz.c) |
| `fn_801C7A2C` | Field camera and collision | sort a box's eight corners into the canonical order (twin) | [src/game/field/collision_build.c](../../src/game/field/collision_build.c) |
| `fn_801C812C` | Field player actions and script commands | height of a triangle's plane at x, z | [src/game/field/triangle_height.c](../../src/game/field/triangle_height.c) |
| `fn_801C81DC` | Field | face point-in-triangle test | [field.md](field.md#fn_801c81dc-face-point-in-triangle-test) |
| `fn_801C82C8` | Field player actions and script commands | whether a point is inside a four-sided face | [src/game/field/triangle_height.c](../../src/game/field/triangle_height.c) |
| `fn_801CAAD0` | Functions that shared another function's marker | apply a draw context, sending only what has changed | [src/engine/graphics/draw_context.c](../../src/engine/graphics/draw_context.c) |
| `fn_801CAD14` | Graphics | default render-state record (mode 0) | [graphics.md](graphics.md#fn_801cad14-default-render-state-record-mode-0) |
| `fn_801CAD3C` | Graphics | fill a render-state record with defaults | [graphics.md](graphics.md#fn_801cad3c-fill-a-render-state-record-with-defaults) |
| `fn_801CAE8C` | System and world map | an empty hook of the field teardown | [src/game/system/flags.c](../../src/game/system/flags.c) |
| `fn_801CAE90` | System and world map | an empty hook of the disc error screen and the shutdown | [src/game/system/flags.c](../../src/game/system/flags.c) |
| `fn_801CAE94` | System and world map | an empty hook of the boot | [src/game/system/flags.c](../../src/game/system/flags.c) |
| `fn_801CB1AC` | Graphics | count a Ninja vertex list's vertices | [src/engine/graphics/ninja_stream.c](../../src/engine/graphics/ninja_stream.c) |
| `fn_801CB5F4` | Graphics | find the first entry of a kind in a model's polygon list | [src/engine/graphics/ninja_stream.c](../../src/engine/graphics/ninja_stream.c) |
| `fn_801CB744` | Graphics | idle screen dimmer (darkens after a time with no input) | [src/engine/draw2d/fade.c](../../src/engine/draw2d/fade.c) |
| `fn_801CB8E0` | Graphics | fade quads flush | [src/engine/draw2d/fade.c](../../src/engine/draw2d/fade.c) |
| `fn_801CBE38` | Memory and loading | file request queue pump | [src/engine/resource/file_request.c](../../src/engine/resource/file_request.c) |
| `fn_801CC1B4` | Memory and loading | queue a file read | [src/engine/resource/file_request.c](../../src/engine/resource/file_request.c) |
| `fn_801CC3C4` | Memory and loading | load a whole file | [src/engine/resource/file_request.c](../../src/engine/resource/file_request.c) |
| `fn_801CDC68` | Graphics | line packet submit (spark trails to the line emitter) | [graphics.md](graphics.md#fn_801cdc68-line-packet-submit) |
| `fn_801D0B48` | Graphics | set the render-flag word | [graphics.md](graphics.md#fn_801d0b48-set-the-render-flag-word) |
| `fn_801D1714` | Graphics | replay the field's recorded display lists | [graphics.md](graphics.md#fn_801d1714-replay-the-fields-recorded-display-lists) |
| `fn_801D1A40` | Graphics | forget the recorded model lists | [src/engine/graphics/deferred.c](../../src/engine/graphics/deferred.c) |
| `fn_801D1A94` | Graphics | forget the recorded model lists (start-up copy) | [src/engine/graphics/deferred.c](../../src/engine/graphics/deferred.c) |
| `fn_801D4A2C` | Graphics | sprite group quads | [src/engine/draw2d/sprite_group.c](../../src/engine/draw2d/sprite_group.c) |
| `fn_801D4C9C` | Graphics | sprite group quads with state | [src/engine/draw2d/sprite_group.c](../../src/engine/draw2d/sprite_group.c) |
| `fn_801D4F54` | Graphics | draw a sprite group as quads under a render state | [src/engine/draw2d/sprite_group.c](../../src/engine/draw2d/sprite_group.c) |
| `fn_801D538C` | Graphics | sprite group emitter (no render-state push) | [src/engine/graphics/fn_801D538C.c](../../src/engine/graphics/fn_801D538C.c) |
| `fn_801D56C8` | Graphics | sprite group emitter (own render state, fine depth step) | [src/engine/graphics/fn_801D56C8.c](../../src/engine/graphics/fn_801D56C8.c) |
| `fn_801D5A50` | Graphics | sprite group emitter (own render state, 0.05 depth step) | [src/engine/graphics/fn_801D5A50.c](../../src/engine/graphics/fn_801D5A50.c) |
| `fn_801D5DD8` | Graphics | sprite group emitter (angle in s16 units) | [src/engine/graphics/fn_801D5DD8.c](../../src/engine/graphics/fn_801D5DD8.c) |
| `fn_801D616C` | Graphics | is a sprite group drawable | [src/engine/graphics/fn_801D616C.c](../../src/engine/graphics/fn_801D616C.c) |
| `fn_801D61F4` | Graphics | sprite frame table (static buffer for small groups) | [src/engine/graphics/fn_801D61F4.c](../../src/engine/graphics/fn_801D61F4.c) |
| `fn_801D6398` | Graphics | sprite frame table (fresh block) | [src/engine/graphics/fn_801D6398.c](../../src/engine/graphics/fn_801D6398.c) |
| `fn_801D65B4` | Graphics | scale a packed colour's bytes | [src/engine/graphics/fn_801D65B4.c](../../src/engine/graphics/fn_801D65B4.c) |
| `fn_801D66D4` | Menus and saves | load the menu sprite model Sprite00.mld | [src/engine/graphics/fn_801D66D4.c](../../src/engine/graphics/fn_801D66D4.c) |
| `fn_801D6E58` | System | read the pads and rumble | [src/game/system/fn_801D6E58.c](../../src/game/system/fn_801D6E58.c) |
| `fn_801D74FC` | System | pad directions, repeats and pad table | [system.md](system.md#fn_801d74fc-pad-directions-repeats-and-pad-table) |
| `fn_801D78EC` | Graphics | draw a flat-coloured triangle or quad record | [src/engine/graphics/fn_801D78EC.c](../../src/engine/graphics/fn_801D78EC.c) |
| `fn_801D7A14` | Functions that shared another function's marker | set a plain sprite's rectangle | [src/engine/draw2d/sprite_draw.c](../../src/engine/draw2d/sprite_draw.c) |
| `fn_801D7ED4` | Graphics | draw a sprite group's marker quad | [src/engine/graphics/fn_801D7ED4.c](../../src/engine/graphics/fn_801D7ED4.c) |
| `fn_801D81C0` | Graphics | draw a sprite group through the sprite ring | [src/engine/graphics/fn_801D81C0.c](../../src/engine/graphics/fn_801D81C0.c) |
| `fn_801D843C` | Graphics | draw a sprite group through a texture list | [src/engine/graphics/fn_801D843C.c](../../src/engine/graphics/fn_801D843C.c) |
| `fn_801D91F4` | Menus and saves | title screen menu input | [menus-and-saves.md](menus-and-saves.md#fn_801d91f4-title-screen-menu-input) |
| `fn_801DAEB8` | Memory and loading | relocate a loaded model file (.mld) | [src/game/system/fn_801DAEB8.c](../../src/game/system/fn_801DAEB8.c) |
| `fn_801DBA70` | System | fatal-error report | [src/game/system/boot.c](../../src/game/system/boot.c) |
| `fn_801DBBF0` | System | clear the static data band for a soft reset | [system.md](system.md#fn_801dbbf0-clear-the-static-data-band-for-a-soft-reset) |
| `fn_801DBCCC` | System and world map | whether the game is still running | [src/game/system/boot.c](../../src/game/system/boot.c) |
| `fn_801DC420` | System | frame pacing | [system.md](system.md#fn_801dc420-frame-pacing) |
| `fn_801DC62C` | System | game boot | [src/game/system/boot.c](../../src/game/system/boot.c) |
| `fn_801DD7D8` | Field | advance a keyframe animation | [src/engine/graphics/keyframe.c](../../src/engine/graphics/keyframe.c) |
| `fn_801DD8EC` | Field | start a keyframe animation | [src/engine/graphics/keyframe.c](../../src/engine/graphics/keyframe.c) |
| `fn_801DD9AC` | Graphics | release a texture-scroll slot | [graphics.md](graphics.md#fn_801dd9ac-release-a-texture-scroll-slot) |
| `fn_801DDAB0` | Graphics | acquire a texture-scroll slot | [graphics.md](graphics.md#fn_801ddab0-acquire-a-texture-scroll-slot) |
| `fn_801DDC48` | Graphics | texture list compare | [src/engine/graphics/texture_slot.c](../../src/engine/graphics/texture_slot.c) |
| `fn_801DDCA8` | Graphics | destroy the texture-scroll slot manager | [graphics.md](graphics.md#fn_801ddca8-destroy-the-texture-scroll-slot-manager) |
| `fn_801DDECC` | Functions that shared another function's marker | fill a slot's buffers from its key, resource and model | [src/engine/graphics/texture_slot.c](../../src/engine/graphics/texture_slot.c) |
| `fn_801DDF48` | Graphics | texture sample grid | [src/engine/graphics/texture_slot.c](../../src/engine/graphics/texture_slot.c) |
| `fn_801DE504` | Graphics | draw a model through its texture-animation slot, with a motion | [src/engine/graphics/texture_slot.c](../../src/engine/graphics/texture_slot.c) |
| `fn_801DE5F8` | Graphics | draw a model through its texture-animation slot | [src/engine/graphics/texture_slot.c](../../src/engine/graphics/texture_slot.c) |
| `fn_801DF500` | Graphics | fill a vertex set from an object tree | [src/engine/graphics/vertex_set.c](../../src/engine/graphics/vertex_set.c) |
| `fn_801DF600` | Graphics | count a vertex set | [src/engine/graphics/vertex_set.c](../../src/engine/graphics/vertex_set.c) |
| `fn_801DF988` | Graphics | build a model's vertex set | [src/engine/graphics/vertex_set.c](../../src/engine/graphics/vertex_set.c) |
| `fn_801E0CB8` | Graphics | run the projection effect over a vertex set | [src/engine/graphics/vertex_set.c](../../src/engine/graphics/vertex_set.c) |
| `fn_801E15FC` | Memory and loading | free a tracked-arena allocation | [src/engine/resource/arena.c](../../src/engine/resource/arena.c) |
| `fn_801E1C7C` | Memory and loading | allocate from the tracked arena | [memory-and-loading.md](memory-and-loading.md#fn_801e1c7c-allocate-from-the-tracked-arena) |
| `fn_801E1F3C` | Text | draw the queued text | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `fn_801E203C` | Text | draw one character of queued text | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `fn_801E2800` | Text | allocate a text record with a length limit | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `fn_801E2944` | Text | allocate a text record | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `fn_801E3010` | Text | add a debug text line | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `fn_801E31B4` | Text | copy Shift-JIS text | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `fn_801E36A0` | Text | open FontData.US and start its read | [text.md](text.md#fn_801e36a0-open-fontdataus-and-start-its-read) |
| `fn_801E3718` | Text | console font and text buffer setup | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `fn_801E3874` | Graphics | draw an actor model | [src/engine/graphics/model_anim.c](../../src/engine/graphics/model_anim.c) |
| `fn_801E39B4` | Graphics | walk a model's node tree | [graphics.md](graphics.md#fn_801e39b4-walk-a-models-node-tree) |
| `fn_801E3DE0` | Functions that shared another function's marker | sample the animation track the selector bit picks | [src/engine/graphics/model_anim.c](../../src/engine/graphics/model_anim.c) |
| `fn_801E3F34` | Functions that shared another function's marker | sample the first animation track | [src/engine/graphics/model_anim.c](../../src/engine/graphics/model_anim.c) |
| `fn_801E407C` | Functions that shared another function's marker | start sampling an animation descriptor at a frame | [src/engine/graphics/model_anim.c](../../src/engine/graphics/model_anim.c) |
| `fn_801E4128` | Functions that shared another function's marker | whether a descriptor has data for a component in the active mode | [src/engine/graphics/model_anim.c](../../src/engine/graphics/model_anim.c) |
| `fn_801E48A8` | Memory and loading | total byte size of a .mll archive | [src/engine/graphics/fn_801E48A8.c](../../src/engine/graphics/fn_801E48A8.c) |
| `fn_801E5F8C` | Tasks and actors | step actor motion and texture animation | [src/engine/graphics/actor_draw.c](../../src/engine/graphics/actor_draw.c) |
| `fn_801E7654` | Graphics | camera motion sample | [src/engine/graphics/motion_sample.c](../../src/engine/graphics/motion_sample.c) |
| `fn_801E78C8` | Graphics | sample a motion first node | [src/engine/graphics/motion_sample.c](../../src/engine/graphics/motion_sample.c) |
| `fn_801E84C0` | Graphics | build a texture coordinate table | [src/engine/graphics/texcoord.c](../../src/engine/graphics/texcoord.c) |
| `fn_801E8580` | Graphics | reset and free a texture coordinate table | [graphics.md](graphics.md#fn_801e8580-reset-and-free-a-texture-coordinate-table) |
| `fn_801E85BC` | Graphics | apply a texture coordinate table | [src/engine/graphics/texcoord.c](../../src/engine/graphics/texcoord.c) |
| `fn_801E9AE0` | Field route tasks, puzzle, sonar and world map screens | turn a puzzle part to the reference and pulse it | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801E9EA8` | Field route tasks, puzzle, sonar and world map screens | one frame of a puzzle part's falling particle | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801EA974` | Graphics | fixed-colour line | [src/engine/graphics/fn_801EA974.c](../../src/engine/graphics/fn_801EA974.c) |
| `fn_801EAA08` | Field route tasks, puzzle, sonar and world map screens | move a puzzle part with its two swings and fade | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801EB330` | Field route tasks, puzzle, sonar and world map screens | steer the view toward the current puzzle point | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801EBA94` | Field route tasks, puzzle, sonar and world map screens | step the shared target round its seven-point path | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801EBC5C` | Field route tasks, puzzle, sonar and world map screens | motion states of the puzzle's lead object | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801ECA2C` | Field route tasks, puzzle, sonar and world map screens | choose the lead object's next state while wandering | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801ED074` | Field route tasks, puzzle, sonar and world map screens | the wander planner with a fixed range | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801ED69C` | Field route tasks, puzzle, sonar and world map screens | choose the lead object's next state while approaching home | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801EDAC0` | Field route tasks, puzzle, sonar and world map screens | choose the lead object's next state while chasing | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801EDF24` | Field route tasks, puzzle, sonar and world map screens | pick a random direction next to one of eight and face it | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801EE140` | Field route tasks, puzzle, sonar and world map screens | pick a random direction near one of eight and face it | [src/game/field/puzzle.c](../../src/game/field/puzzle.c) |
| `fn_801F0020` | System | reset a party store to empty | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F01E4` | Battle | growth tables load | [src/game/field/party_data.c](../../src/game/field/party_data.c) |
| `fn_801F0284` | System | apply a spell, item or ship item used from the field menu | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F039C` | System | apply a ship item used from the menu | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F1280` | System | start an equipment query for the field menu | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F1774` | System | start an item query for the field menu | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F2508` | System | compare two query records by priority | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F2894` | System | a member's magic experience left to the next grade | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F28B4` | System | a member's experience left to the next level | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F28CC` | System | change Cupil's form after it eats a Cham | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F2E44` | System | teach a member the S-moves their Moonberries have paid for | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F2ED4` | System | set a member's magic experience in one element | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F3024` | System | rebuild a member's level, magic grades and S-moves from their totals | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F35A0` | System and world map | swap the party with its stored copy | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F3844` | System | remove a member from the party with their equipment | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F39EC` | System | remove a member from the party, leaving their armor and accessory | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F3B90` | System | put a member in the first free party slot | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F3CB0` | System | add a member to the party with the equipment they have | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F3E6C` | System | add a member to the party with their starting equipment | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F3F88` | System | whether a member has learned a spell or S-move | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F3FD0` | System | whether a member or the ship can equip an item | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F452C` | System | how many of an item the party owns | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F464C` | System | an item's price scale | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F49DC` | System | the first id of an item's category | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4A60` | System | the length of an item category's inventory list | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4AE4` | System | an item's data row | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4C24` | System | an item id's category | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4CA0` | System | which of the six Moon Stones the party owns | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4D14` | System | whether the party is in good health | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4E04` | System | set a member's accessory | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4E38` | System | set a member's armor | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4E6C` | System | set a member's weapon | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4EA0` | System | sort an inventory category | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F4F54` | System | compare two inventory entries by the first sort key | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F5100` | System | compare two inventory entries by the second sort key | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F53A4` | Script decoders for the ship battle, and two stragglers | test that every id of a group record has status 1 | [src/game/system/party_data.c](../../src/game/system/party_data.c) |
| `fn_801F5468` | Field | script command 175: particle-effect request | [src/game/field/party_data.c](../../src/game/field/party_data.c) |
| `fn_801F58B0` | Field scripts and camera | script command 0x16: a stub that answers 1 | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F58B8` | Field scripts and camera | script command: take an item from the party | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F593C` | Field scripts and camera | script command: give the party an item | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F5BD0` | Field scripts and camera | script command: return from a call | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F6120` | Field scripts and camera | evaluate a script expression ("scptAnarize") | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F6EC8` | Field scripts and camera | find the script object slot holding an id | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F6FC8` | Field scripts and camera | reserve a script object slot for an id | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F7B04` | Field scripts and camera | set script variable 15 | [src/game/field/script_flow.c](../../src/game/field/script_flow.c) |
| `fn_801F8158` | Field | script command MV3 (actor route) | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801F9668` | Field player actions and script commands | script command 0x66: stop a sound request by id | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801F984C` | Field player actions and script commands | script command: stop a sound request whose id is 3 or more | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801F9988` | Field player actions and script commands | script command: start a positional sound | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801F9C18` | Field player actions and script commands | script command: start a panned sound | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801F9EA8` | Field player actions and script commands | script command: start a sound with seven parameters | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FA398` | Field player actions and script commands | script command: queue a music request | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FA630` | Field | script command: post a jump to an actor | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FABDC` | Field player actions and script commands | script command: lay a path onto an actor (tag 0x17) | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FB120` | Field player actions and script commands | script command: lay a path onto an actor (second form) | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FB664` | Field player actions and script commands | script command: lay a path onto an actor (third form) | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FBBA8` | Field player actions and script commands | script command: post a type 6 object with tag 0x12 | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FBD9C` | Field player actions and script commands | script command: post a type 6 object with tag 0x14 | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FBF90` | Field player actions and script commands | script command: post a type 6 object with tag 0x13 | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FC184` | Field player actions and script commands | script command: post a type 6 object with a position, tag 0x0B | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FC408` | Field player actions and script commands | script command: post a type 6 object with a position, tag 0x0A | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FCAAC` | Field player actions and script commands | script command: lay a path onto an actor (tag 6) | [src/game/field/script_transitions.c](../../src/game/field/script_transitions.c) |
| `fn_801FD850` | Field scripts and camera | script command: switch the explored map to a larger grid | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FD8F0` | Field scripts and camera | script command: restore the party's MP | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FD9B0` | Field scripts and camera | script command: restore the party's HP | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FDA70` | Field scripts and camera | script command: restore the ship's HP | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FDAB8` | Field scripts and camera | script command: wait for a button or a time | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FDF0C` | Field scripts and camera | script command: set the actor draw state | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FDFB8` | Field scripts and camera | script command: read how many of an item the party owns | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FE21C` | Field scripts and camera | script command: store a random number in a variable | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FED3C` | Field scripts and camera | script command: command 0xEA, which only yields | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FED58` | Field scripts and camera | script command: ask for the route transition and wait (0x8A) | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FEDC8` | Field scripts and camera | script command 0x2C: a stub that answers 1 | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FEDD0` | Field scripts and camera | script command: start the audio stream (0xD8) | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FEEE8` | Field scripts and camera | script command 0x3A: only logs "scptDELL BG: SYNTAX ERROR!!!" | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FEF18` | Field scripts and camera | script command 0x39: only logs "scptINS BG: SYNTAX ERROR!!!" | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FEF80` | Field scripts and camera | script command: select a collision resource entry | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FF0F8` | Field | script command: release a named file | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FF1E0` | Field scripts and camera | script command 0x43: only logs "scptKill: SYNTAX ERROR!!!" | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FF714` | Field scripts and camera | script command: queue type 9 requests with tag 2, record flag set | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FF8D4` | Field scripts and camera | script command: queue type 9 requests with tag 1, record flag set | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FFA60` | Field scripts and camera | script command: queue type 9 requests with tag 2 | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FFC20` | Field scripts and camera | script command: queue type 9 requests with tag 1 | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FFDB4` | Field scripts and camera | script command: pass a value to the fog fade | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_801FFFA4` | Field scripts and camera | script command: set an indexed value and its mode | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80201228` | Field scripts and camera | script command: start a colour change and a level change of the fade layer | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_802015AC` | Field scripts and camera | script command: fade the screen to black over a time | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80202DEC` | Field | script command: build the camera path | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80204E28` | Field scripts and camera | script command: ease the camera's field of view | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80204F04` | Field scripts and camera | script command: set the camera's field of view | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_802085CC` | Field scripts and camera | script command: set a scene object's face | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80204F8C` | Field scripts and camera | script command: turn the script camera to face a point | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_802051D0` | Field scripts and camera | script command: set script variable 12 | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_8020549C` | Field scripts and camera | script command: turn the script camera to three angles | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_8020623C` | Field scripts and camera | script command: camera effect 1 with six values, vector at +0x28 | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80206424` | Field scripts and camera | script command: camera effect 1 with six values, vector at +0x1C | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80206CBC` | Field scripts and camera | script command: camera effect 3, applied two ticks later | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80206FF4` | Field scripts and camera | script command: camera effect 1 with a vector at +0x28 | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80207130` | Field scripts and camera | script command: camera effect 1 with a vector at +0x1C | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80207368` | Field scripts and camera | script command: let the idle camera start | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_802073B4` | Field scripts and camera | script command: ask for a warp to a stage named in the script | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80208F30` | Field scripts and camera | post a tag 0x1E create request for every active script slot | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_80209238` | Field scripts and camera | post a tag 0x1D create request for every active script slot | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_8020A2C8` | Field scripts and camera | script command: set script variable 12 from a query | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_8020A72C` | Field scripts and camera | a handler that answers 0 | [src/game/field/script_commands.c](../../src/game/field/script_commands.c) |
| `fn_8020AF8C` | Field scripts | build the text of a statistics message | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020B670` | Field scripts | script command: pass a vector and three numbers to the route markers (0xEC) | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020B8AC` | Field scripts | script command: choose the ship battle setup (0xDE) | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020B94C` | Field scripts | script command: recruit a crew member (0xDA) | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020B9EC` | Field scripts | script command: open a selection screen | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020BAE0` | Field scripts | script command: hide the sailing panel | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020BB8C` | Field scripts | script command: show the sailing panel | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020BC38` | Field scripts | script command: hide the camera angle and altitude panels | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020BCF4` | Field scripts | script command: show the camera angle and altitude panels | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020BDB0` | Field scripts | script command: fade a sound's volume | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020D1C0` | Field scripts | script command: store the warp entry ids | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020DA2C` | World map | draw the discovery banner | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020DBC4` | World map | start the discovery card's particle effect | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020DD1C` | World map | script command hakken: the discovery event | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020E984` | Field scripts | result of the highest unlocked choice | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020EF30` | Field | queue a script request and task record | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020EFD4` | Functions that shared another function's marker | queue a script request with tag 1 (record type 98) | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020F078` | Field scripts | store a position and rotation in the script globals | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_8020F0F0` | Field scripts | copy the live camera pose into the script globals | [src/game/field/script_messages.c](../../src/game/field/script_messages.c) |
| `fn_80210338` | Field scripts | draw the script fade overlay when it shows | [src/game/field/script_tasks.c](../../src/game/field/script_tasks.c) |
| `fn_80210390` | Field scripts | draw a coloured quad across the screen | [src/game/field/script_tasks.c](../../src/game/field/script_tasks.c) |
| `fn_80210550` | Field scripts | start the numbered script entry the player triggered | [src/game/field/script_tasks.c](../../src/game/field/script_tasks.c) |
| `fn_80210F74` | Field | insert a script task record | [src/game/field/script_tasks.c](../../src/game/field/script_tasks.c) |
| `fn_80211504` | Field scripts | step the script's light key tracks | [src/game/field/script_tasks.c](../../src/game/field/script_tasks.c) |
| `fn_80212050` | Field scripts and camera | the default rumble channel, or -1 | [src/game/field/script_runtime.c](../../src/game/field/script_runtime.c) |
| `fn_80212084` | Field scripts and camera | reset the scripts' rumble state | [src/game/field/script_runtime.c](../../src/game/field/script_runtime.c) |
| `fn_80212130` | Field | field script runtime tick | [src/game/field/script_runtime.c](../../src/game/field/script_runtime.c) |
| `fn_80212A78` | Field scripts | eased progress of a time within a duration | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_80212C04` | Field scripts | smooth the two handles around a path point | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_80213178` | Field scripts | point on a cubic Bezier segment | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_8021331C` | Field scripts | build the Bezier handles of a path | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_80213478` | Field scripts | pitch and yaw from one point toward another | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_802135B4` | Field scripts | pitch and yaw of a direction | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_802136A8` | Field scripts | rotate a vector by three angles | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_80213718` | Field scripts | point a distance behind another along a rotation | [src/game/field/script_easing.c](../../src/game/field/script_easing.c) |
| `fn_802137D0` | Script decoders for the ship battle, and two stragglers | script command: a counted run of floats for the ship float commands | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_802138A0` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xFF: drop the party menu's list task | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80213920` | Script decoders for the ship battle, and two stragglers | script command: two integers for the state pair | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_802139F8` | Script decoders for the ship battle, and two stragglers | script command: a 14-integer auto-camera record | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80213DD0` | Script decoders for the ship battle, and two stragglers | script command: a seven-integer association record | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80213FE8` | Script decoders for the ship battle, and two stragglers | script command: a basic-camera slot of five integers and twenty floats | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214270` | Script decoders for the ship battle, and two stragglers | script command: a 25-integer camera table entry | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214908` | Script decoders for the ship battle, and two stragglers | script command: warp to a named route | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214994` | Script decoders for the ship battle, and two stragglers | script command: start a route warp | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_802149E0` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xD1: clear the scene controller's flag | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214A20` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xD0: set the scene controller's flag and start request 0 | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214A60` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xCE: store the shared float as an integer | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214AA0` | Script decoders for the ship battle, and two stragglers | script command: one integer for an empty ship command | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214B28` | Script decoders for the ship battle, and two stragglers | script command: an id and an integer for an empty ship command | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214C04` | Script decoders for the ship battle, and two stragglers | script command: two optional integers for an empty ship command | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214CDC` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xC1: one integer for an empty ship command | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214D6C` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xC0: one integer for an empty ship command | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214DFC` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xBF: an object id for ship_view_figures | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214E8C` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xAE: begin a route selection | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214F1C` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xAD: allocate the route entries | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80214FAC` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xAC: give a route entry its state record | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_8021503C` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xAB: pause the ship battle clock | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_8021507C` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xAA: resume the ship battle clock | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_802150BC` | Script decoders for the ship battle, and two stragglers | script command: opcode 0xA7: open the party menu once | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_802150FC` | Script decoders for the ship battle, and two stragglers | script command: five integers for an enemy action | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_8021528C` | Script decoders for the ship battle, and two stragglers | script command: bind the camera path's ships | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80215368` | Script decoders for the ship battle, and two stragglers | script command: link a ship to a route | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80215444` | Script decoders for the ship battle, and two stragglers | script command: eight byte pairs for the halfword table | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_80215590` | Script decoders for the ship battle, and two stragglers | script command: a fixed-layout parameter record | [src/game/field/script_decoder.c](../../src/game/field/script_decoder.c) |
| `fn_802159E0` | Audio | stream request | [src/engine/sound/audio_stream.c](../../src/engine/sound/audio_stream.c) |
| `fn_80216F1C` | Functions that shared another function's marker | play a sound effect of kind 15 | [src/engine/sound/audio_stream.c](../../src/engine/sound/audio_stream.c) |
| `fn_80217830` | Audio | stop a sound request by id | [src/engine/sound/playback.c](../../src/engine/sound/playback.c) |
| `fn_80217FF4` | Audio | play a sound effect | [src/engine/sound/playback.c](../../src/engine/sound/playback.c) |
| `fn_802182F4` | Audio | queue a background-music request list | [src/engine/sound/playback.c](../../src/engine/sound/playback.c) |
| `fn_80218570` | Audio | queue one background-music request | [audio.md](audio.md#fn_80218570-queue-one-background-music-request) |
| `fn_80218678` | Audio | sound manager per-frame update | [src/engine/sound/playback.c](../../src/engine/sound/playback.c) |
| `fn_80218DC4` | Audio | the background music's handle while a field song plays | [audio.md](audio.md#fn_80218dc4-the-background-musics-handle-while-a-field-song-plays) |
| `fn_80219378` | Audio | load a sound bank and wait for it | [audio.md](audio.md#fn_80219378-load-a-sound-bank-and-wait-for-it) |
| `fn_80219B7C` | Audio | complete a sound bank load | [src/engine/sound/track.c](../../src/engine/sound/track.c) |
| `fn_80219D78` | Audio | start the audio system | [src/engine/sound/audio_system.c](../../src/engine/sound/audio_system.c) |
| `fn_8021A094` | Ship battle actors, sides and stats | empty table-update stub | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A11C` | Ship battle actors, sides and stats | look up an option record's value for a kind | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A1C4` | Ship battle actors, sides and stats | list the active selectors | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A2B0` | Ship battle actors, sides and stats | total the equipment and ability bonuses of a kind | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A7B0` | Ship battle actors, sides and stats | compute a record value with a shared contribution | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A83C` | Ship battle actors, sides and stats | reserved ship stat getter that always returns 0 | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A880` | Ship battle actors, sides and stats | ship stat with the kind-6 bonus, capped at 999 | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A940` | Ship battle actors, sides and stats | ship stat from +0x1A, capped at 99 | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021A9C4` | Ship battle actors, sides and stats | ship stat from +0x18, capped at 99 | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021AA48` | Ship battle actors, sides and stats | one of a ship's six channel values | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021AB60` | Ship battle actors, sides and stats | ship stat with the kind-4 bonus, capped at 999 | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021AC20` | Ship battle actors, sides and stats | ship stat with the kind-3 bonus, capped at 999 | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021ACE0` | Ship battle actors, sides and stats | ship stat with the kind-2 bonus, capped at 999 | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021ADA0` | Ship battle | ship maximum HP | [ship-battle.md](ship-battle.md#fn_8021ada0-ship-maximum-hp) |
| `fn_8021AE68` | Ship battle actors, sides and stats | fill an output from a ship weapon slot | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021AF94` | Ship battle actors, sides and stats | fill a ship stats record | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021B1CC` | Ship battle actors, sides and stats | rebuild the active-selector list and apply it to given objects | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021B2B4` | Ship battle actors, sides and stats | rebuild the active-selector list for the shared state | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021B3B4` | Ship battle actors, sides and stats | rebuild the active-selector list and publish its count | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021B4B4` | Ship battle actors, sides and stats | install one of the five ships into the shared state | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021B644` | Ship battle actors, sides and stats | load a ship preset into the ship state block | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021B91C` | Ship battle actors, sides and stats | install a ship and apply one validated field | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021BAEC` | Ship battle | ship preset load | [ship-battle.md](ship-battle.md#fn_8021baec-ship-preset-load) |
| `fn_8021BD7C` | Ship battle actors, sides and stats | reset or select a setup path of the shared state | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021BED0` | Ship battle actors, sides and stats | reset the shared battle-entry state | [src/game/shipbattle/ship_stats.c](../../src/game/shipbattle/ship_stats.c) |
| `fn_8021C62C` | Graphics | lay out and draw a status window | [src/engine/draw2d/status_window.c](../../src/engine/draw2d/status_window.c) |
| `fn_8021F0EC` | Graphics | the fading copy of a status window effect | [src/engine/draw2d/status_window.c](../../src/engine/draw2d/status_window.c) |
| `fn_8021F330` | Graphics | a status window digit effect | [src/engine/draw2d/status_window.c](../../src/engine/draw2d/status_window.c) |
| `fn_8021F8A8` | Graphics | the pulsing icon effect | [src/engine/draw2d/status_window.c](../../src/engine/draw2d/status_window.c) |
| `fn_8021FC5C` | Graphics | one row of the sweeping icon effect | [src/engine/draw2d/status_window.c](../../src/engine/draw2d/status_window.c) |
| `fn_80220074` | Graphics | the popping icon effect | [src/engine/draw2d/status_window.c](../../src/engine/draw2d/status_window.c) |
| `fn_802205E0` | Field camera and collision | push a capsule's end point out of a box | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80220B14` | Field camera and collision | push a sphere out of a box | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80221048` | Field camera and collision | sort a box's eight corners into the canonical order | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80221328` | Field camera and collision | push a capsule out of a capsule | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80221AAC` | Field camera and collision | push a sphere out of a capsule | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80221D04` | Field camera and collision | push a sphere out of a sphere | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80221E24` | Field camera and collision | push a box out of a sphere or capsule | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80221EDC` | Field camera and collision | push one collision shape out of another | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_802223E4` | Field camera and collision | test a capsule against one shape of a list | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_802224D4` | Field camera and collision | test a sphere against one shape of a list | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_802225C0` | Field camera and collision | test a box against one shape of a list | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_802226A8` | Field camera and collision | transform one shape of a list into world space | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80222838` | Field camera and collision | move a collision list's shapes to its owner's pose | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80222964` | Field camera and collision | take a collision list out of the world's list | [src/game/field/collision_volumes.c](../../src/game/field/collision_volumes.c) |
| `fn_80222C80` | Field | build and attach a collision volume list | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80222E00` | Field | find a touching collision volume list by mask | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_8022300C` | Field camera and collision | find a collision list touching this one and tell both | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80223104` | Field camera and collision | find a touching collision list by id | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80223194` | Field camera and collision | find a touching collision list by mask | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80223228` | Field camera and collision | pack a decimal ground attribute into its code | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80223324` | Field camera and collision | set an object's pose from its path and flag a move | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_802233EC` | Graphics | set a pool resource's matrices | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_802238E4` | Field camera and collision | carry a point with a collision reference | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_8022394C` | Field camera and collision | remember a pool resource's pose | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_8022445C` | Field | nearest floor below points in one pool | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80225330` | Field | floor under a position in one pool | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_802254A0` | Field | floor under a position across the pools | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_802256A0` | Field | floor under a position on a named mesh | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_802258BC` | Field camera and collision | allocate a ground probe state | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80225930` | Field camera and collision | initialise a ground probe state in place | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80225FDC` | Field camera and collision | reset the collision pool table | [src/game/field/collision_tests.c](../../src/game/field/collision_tests.c) |
| `fn_80226060` | Tasks and actors | release a task | [tasks-and-actors.md](tasks-and-actors.md#fn_80226060-release-a-task) |
| `fn_8022642C` | Tasks and actors | one task scheduler pass | [src/engine/task/task.c](../../src/engine/task/task.c) |
| `fn_80226670` | Tasks and actors | create a task at the list head | [src/engine/task/task.c](../../src/engine/task/task.c) |
| `fn_80226704` | Tasks and actors | create a payload task after its parent | [src/engine/task/task.c](../../src/engine/task/task.c) |
| `fn_802267AC` | Tasks and actors | create a task after its parent | [src/engine/task/task.c](../../src/engine/task/task.c) |
| `fn_80226848` | Tasks and actors | create a payload task after the current | [src/engine/task/task.c](../../src/engine/task/task.c) |
| `fn_802268E8` | Tasks and actors | tasSetTask | [src/engine/task/task.c](../../src/engine/task/task.c) |
| `fn_80226984` | Tasks and actors | run the deferred queue (late tasks among the sorted geometry) | [src/engine/task/task.c](../../src/engine/task/task.c) |
| `fn_80226D14` | Graphics | copy the frame into the capture texture | [src/engine/graphics/capture.c](../../src/engine/graphics/capture.c) |
| `fn_80227810` | Graphics | register a texture list | [src/engine/graphics/texture_cache.c](../../src/engine/graphics/texture_cache.c) |
| `fn_80228948` | System | one-second play-time alarm | [system.md](system.md#fn_80228948-one-second-play-time-alarm) |
| `fn_80229BEC` | Graphics | title screen day, sunset, night and dawn cycle | [graphics.md](graphics.md#fn_80229bec-the-title-screens-day-sunset-night-and-dawn-cycle) |
| `fn_80228C50` | Menus and saves | title state: draw the title panels, then advance or leave; without "Licensed by Nintendo"; with --widescreen, the copyright line bottom right | [src/game/menus/title_front.c](../../src/game/menus/title_front.c) |
| `fn_80228E00` | Menus and saves | title state: draw the title panels and run the title menu; without "Licensed by Nintendo"; with --widescreen, the copyright line bottom right | [src/game/menus/title_front.c](../../src/game/menus/title_front.c) |
| `fn_80229124` | Menus and saves | title state: draw the title panels and the fade list; without "Licensed by Nintendo"; with --widescreen, the copyright line bottom right | [src/game/menus/title_front.c](../../src/game/menus/title_front.c) |
| `fn_802293E0` | Menus and saves | title state: draw the title panels and restart the music; without "Licensed by Nintendo"; with --widescreen, the copyright line bottom right | [src/game/menus/title_front.c](../../src/game/menus/title_front.c) |
| `fn_80229E54` | Menus and saves | title-screen setup | [src/game/menus/title_front.c](../../src/game/menus/title_front.c) |
| `fn_8022A7F4` | Memory and loading | restore the resource-cache directory after a soft reset | [memory-and-loading.md](memory-and-loading.md#fn_8022a7f4-restore-the-resource-cache-directory-after-a-soft-reset) |
| `fn_8022A824` | Memory and loading | save the resource-cache directory across a soft reset | [memory-and-loading.md](memory-and-loading.md#fn_8022a824-save-the-resource-cache-directory-across-a-soft-reset) |
| `fn_8022DAE8` | Graphics | camera request submit | [src/engine/graphics/camera.c](../../src/engine/graphics/camera.c) |
| `fn_80230920` | Graphics | scroll a strip chunk's texture coordinates (battle effects, stage objects) | [src/engine/graphics/chunk_edit.c](../../src/engine/graphics/chunk_edit.c) |
| `fn_80230F6C` | Graphics | draw a model twice, back then front faces | [graphics.md](graphics.md#fn_80230f6c-draw-a-model-twice-back-faces-then-front-faces) |
| `fn_80231360` | Graphics | send a translucent lit model's strips (the storm walls), with a settable tint | [src/engine/graphics/chunk_draw.c](../../src/engine/graphics/chunk_draw.c) |
| `fn_80231688` | Graphics | two-stage TEV setup for a translucent lit model | [graphics.md](graphics.md#fn_80231688-two-stage-tev-setup-for-a-translucent-lit-model) |
| `fn_8023182C` | Graphics | two lights behind the camera | [graphics.md](graphics.md#fn_8023182c-set-up-the-two-lights-behind-the-camera) |
| `fn_8023AB88` | Memory and loading | DVDReadAsyncPrio | [src/sdk/dvd.c](../../src/sdk/dvd.c) |
| `fn_8023E460` | System | VIWaitForRetrace: end of frame | [src/host/vi.c](../../src/host/vi.c) |
| `skies_fast_idle` | System | --fast: move the virtual clock on while the game waits on the disc | [src/host/vi.c](../../src/host/vi.c) |
| `pace_hold` | System | --pace: keep the virtual clock near real time inside a frame, so loads keep the music | [src/host/vi.c](../../src/host/vi.c) |
| `ready` (intro logo) | System | intro logo: whether its art is loaded; takes the background decode's result on the logo's first frame | [src/features/logo/intro_logo.cpp](../../src/features/logo/intro_logo.cpp) |
| `skies_intro_logo_prepare` | System | intro logo: start decoding its art on a thread of its own at boot | [src/features/logo/intro_logo.cpp](../../src/features/logo/intro_logo.cpp) |
| `skies_exit` | System | end the session: flush, shut aurora down and exit; on Android without the global destructors | [src/host/log.c](../../src/host/log.c) |
| `skies_at_exit` | System | run a handler as the session ends, Android included | [src/host/log.c](../../src/host/log.c) |
| `skies_vlog` | System | the log: console and Android's system log; SKIES_LOG_AS_ERROR writes every line at error priority | [src/host/log.c](../../src/host/log.c) |
| `show_due_picture` | System | --fps: show the in-between picture now due, blended by its display slot or by time | [src/host/vi.c](../../src/host/vi.c) |
| `show_due_lead_picture` | System | --fps-lead: show the picture now due, carried ahead by its slot or by time | [src/host/vi.c](../../src/host/vi.c) |
| `skies_fast_cores_tick` | System | --fps on Android: keep a heavy scene's two busiest threads on the fast cores | [src/host/fast_cores.c](../../src/host/fast_cores.c) |
| `skies_frame_rate_slots` | System | --fps: whether in-between pictures are blended by the display slot they fill | [src/features/graphics/frame_rate.c](../../src/features/graphics/frame_rate.c) |
| `skies_frame_rate_picture_slot` | System | --fps: mark a tick whose in-between pictures missed their refresh, for the governor | [src/features/graphics/frame_rate.c](../../src/features/graphics/frame_rate.c) |
| `skies_frame_rate_replayable` | System | --fps: whether the kept tick may be replayed; hands aurora the copies of the blocks freed since | [src/features/graphics/frame_rate.c](../../src/features/graphics/frame_rate.c) |
| `set_display_count` | System | --fps display: the pictures a tick for a refresh rate, whole steps of 29.97 from 2 to 16 | [src/features/graphics/frame_rate.c](../../src/features/graphics/frame_rate.c) |
| `skies_frame_rate_fit_display` | System | --fps: fit the pictures a tick to the display's refresh (match it with --fps display) | [src/features/graphics/frame_rate.c](../../src/features/graphics/frame_rate.c) |
| `skies_audio_dump_tick` | Audio | --dump-audio: each tick's sample in the dump, in <file>.ticks.txt, to put captured pictures on its timeline | [src/host/audio_output.c](../../src/host/audio_output.c) |
| `skies_capture_screen` | Captures | what ImGui drew in the frame just ended, as a PNG: a launcher script's captures | [src/devtools/capture.cpp](../../src/devtools/capture.cpp) |
| `wait_busy` | System | --fast: what a poll of a busy disc read costs; with --retail-disc-polls only a spin moves the clock | [src/sdk/dvd.c](../../src/sdk/dvd.c) |
| `fn_8024DA00` | Graphics | GXSetArray | [src/sdk/gx_objects.c](../../src/sdk/gx_objects.c) |
| `fn_8024EEE8` | Graphics | GXSetCopyClear; --real-clouds keeps the clear depth for the sky | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `fn_8024F194` | Graphics | GXCopyDisp; with --cel-shade, inks a 3D-only frame | [src/features/graphics/cel_shade.cpp](../../src/features/graphics/cel_shade.cpp) |
| `fn_8024F4D0` | Graphics | GXGetLightAttnK | [src/sdk/gx_misc.c](../../src/sdk/gx_misc.c) |
| `fn_8024F838` | Graphics | GXLoadLightObjImm; --god-rays and --real-clouds take the scene's light 0 as the sun | [src/features/graphics/god_rays.cpp](../../src/features/graphics/god_rays.cpp) |
| `fn_80251B04` | Graphics | GXSetZMode; --real-clouds holds an area's translucent sprites off depth | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `fn_80251F8C` | Graphics | GXSetProjection; the 3D/2D switch where --cel-shade inks the scene | [src/features/graphics/cel_shade.cpp](../../src/features/graphics/cel_shade.cpp) |
| `ink` | Graphics | --cel-shade: the outline pass, faded with distance and each pixel's fog | [src/features/graphics/cel_shade.cpp](../../src/features/graphics/cel_shade.cpp) |
| `skies_cel_shade_draw` | Graphics | a draw starts: whether the frame drew 3D, which the clouds and rays wait for; marks backdrops for the ink | [src/features/graphics/cel_shade.cpp](../../src/features/graphics/cel_shade.cpp) |
| `skies_cel_shade_leave_model` | Graphics | --cel-shade: names one of the two models of the world map's swirl, which the ink leaves alone | [src/features/graphics/cel_shade.cpp](../../src/features/graphics/cel_shade.cpp) |
| `skies_cel_shade_model` | Graphics | --cel-shade: a lit model draws; whether it is one of those two | [src/features/graphics/cel_shade.cpp](../../src/features/graphics/cel_shade.cpp) |
| `skies_cel_shade_outlines` | Graphics | --cel-shade: whether the outlines are on, so backdrops are tracked | [src/features/graphics/cel_shade.cpp](../../src/features/graphics/cel_shade.cpp) |
| `skies_effects_wait` | Graphics | whether a battle's glows and trails, which write no depth, wait until the real clouds are drawn | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `skies_scene_draw_late` | Graphics | draws the clouds, then the items and sorted lists that waited for them | [src/features/graphics/scene.c](../../src/features/graphics/scene.c) |
| `skies_real_clouds_backdrop` | Graphics | whether the draw is inside a backdrop model (sky and cloud layers round the camera) | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `skies_real_clouds_frame_begin` | Graphics | turns the clouds on from the first frame their shaders are built for | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `skies_look_pipelines_prepare` | Graphics | asks for the shaders of the looks that are on, ahead of their first draw, on a thread of their own | [src/features/graphics/look_pipelines.cpp](../../src/features/graphics/look_pipelines.cpp) |
| `skies_vi_settle` | Graphics | has the next ticks wait for the shaders their draws need, 3 s at most | [src/host/vi.c](../../src/host/vi.c) |
| `skies_real_clouds_sky_model` | Graphics | tells a backdrop (a model of radius 1,000 or more whose bounding sphere holds the camera) from scenery and an interior's walls | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `skies_weather_sky` | Graphics | --weather: a tick's storms, lightning and rain, for the clouds' uniforms | [src/features/worldmap/weather.cpp](../../src/features/worldmap/weather.cpp) |
| `skies_weather_scene` | Graphics | --weather: draws the rain, the wet and the bolts, in the tick's picture and each one between ticks | [src/features/worldmap/weather.cpp](../../src/features/worldmap/weather.cpp) |
| `update_sun` | Graphics | --god-rays and --real-clouds: the frame's sun and view, from the copy of light 0 loaded under the view's own rotation | [src/features/graphics/god_rays.cpp](../../src/features/graphics/god_rays.cpp) |
| `skies_god_rays_scene` | Graphics | --god-rays: places the sun, eases the shafts' strength (half a second from none to full) and queues the pass | [src/features/graphics/god_rays.cpp](../../src/features/graphics/god_rays.cpp) |
| `skies_god_rays_light_transformed` | Graphics | --god-rays: light 0's matrix and positions as the light bank transforms them | [src/features/graphics/god_rays.cpp](../../src/features/graphics/god_rays.cpp) |
| `fn_8025228C` | Graphics | GXSetViewportJitter; --real-clouds loads the sky at the far plane | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `fn_80252390` | Graphics | GXSetViewport; --real-clouds loads the sky at the far plane | [src/features/graphics/real_clouds.cpp](../../src/features/graphics/real_clouds.cpp) |
| `fn_8027BF0C` | Audio | sndSeqPlayEx as the game calls it: a Dreamcast recording, or MusyX (the opening's song with --gamecube-intro-music) | [src/features/music/dc_music.c](../../src/features/music/dc_music.c) |
| `fn_80252E4C` | Menus and saves | TEXGet: a TPL file's image entry | [src/engine/platform/tpl.c](../../src/engine/platform/tpl.c) |
| `fn_8025CB24` | System | sprintf | [system.md](system.md#fn_8025cb24-sprintf) |
| `fn_8025ECBC` | System | srand | [src/engine/platform/stdlib.c](../../src/engine/platform/stdlib.c) |
| `fn_8025ECC4` | System | rand | [system.md](system.md#fn_8025ecc4-rand) |
| `fn_8026C48C` | Audio | MusyX synthAddJob | [audio.md](audio.md#fn_8026c48c-musyx-synthaddjob) |
| `fn_8026CF58` | Audio | MusyX SetMasterVolume (master faders) | [audio.md](audio.md#fn_8026cf58-musyx-setmastervolume-master-faders) |
| `fn_8026E41C` | Audio | MusyX streamHandle | [audio.md](audio.md#fn_8026e41c-musyx-streamhandle) |
| `fn_8026EEB0` | Audio | MusyX sndStreamARAMUpdate | [audio.md](audio.md#fn_8026eeb0-musyx-sndstreamaramupdate) |
| `fn_80276E70` | Audio | MusyX macHandleActive | [audio.md](audio.md#fn_80276e70-musyx-machandleactive) |
| `fn_80278464` | Audio | MusyX macStart | [audio.md](audio.md#fn_80278464-musyx-macstart) |
| `fn_8027CDF4` | Audio | MusyX salBuildCommandList | [audio.md](audio.md#fn_8027cdf4-musyx-salbuildcommandlist) |
| `fn_80283C00` | Audio | MusyX hwSetSRCType | [src/musyx/fn_80283C00.c](../../src/musyx/fn_80283C00.c) |
| `fn_80284208` | Audio | MusyX hwTransAddr: a sample bank's DSP address (itself) | [src/musyx/fn_80284208.c](../../src/musyx/fn_80284208.c) |
| `fn_8028541C` | Audio | MusyX salCtrlDsp | [src/musyx/fn_8028541C.c](../../src/musyx/fn_8028541C.c) |
| `fn_80285E48` | Audio | MusyX reverb stereo crosstalk | [src/musyx/fn_80285E48.c](../../src/musyx/fn_80285E48.c) |
| `fn_80285FD8` | Audio | MusyX ReverbHI, one channel | [src/musyx/fn_80285FD8.c](../../src/musyx/fn_80285FD8.c) |
| `fn_80286680` | Audio | MusyX chorus resampler, pitch below 1 | [src/musyx/fn_80286680.c](../../src/musyx/fn_80286680.c) |
| `fn_80286818` | Audio | MusyX chorus resampler, pitch 1 to 2 | [src/musyx/fn_80286818.c](../../src/musyx/fn_80286818.c) |
| `fn_80286EE8` | Graphics | update the scene lights before a draw; hands light 0 to --god-rays | [src/engine/render/light.c](../../src/engine/render/light.c) |
| `fn_802890A4` | Graphics | draw a Ninja chunk model (CPU transform), the sky's backdrops among them | [src/engine/render/chunk_cpu.c](../../src/engine/render/chunk_cpu.c) |
| `fn_80287C14` | Graphics | draw one chunk model of an effect or event scene | [src/engine/render/chunk_cpu.c](../../src/engine/render/chunk_cpu.c) |
| `fn_80288C68` | Graphics | view-frustum cull test for a bounding sphere | [graphics.md](graphics.md#fn_80288c68-view-frustum-cull-test-for-a-models-bounding-sphere) |
| `fn_8028A8C0` | Graphics | textured coloured triangle strip emitter | [graphics.md](graphics.md#fn_8028a8c0-textured-coloured-triangle-strip-emitter) |
| `fn_8028BAEC` | Graphics | look through a camera (the view matrix and the perspective) | [src/engine/render/camera.c](../../src/engine/render/camera.c) |
| `fn_80290ED4` | Graphics | depth-mapped coloured triangle strip emitter | [graphics.md](graphics.md#fn_80290ed4-depth-mapped-coloured-triangle-strip-emitter) |
| `fn_80291064` | Graphics | depth-mapped textured coloured triangle strip emitter | [graphics.md](graphics.md#fn_80291064-depth-mapped-textured-coloured-triangle-strip-emitter) |
| `fn_80292000` | Graphics | X-axis rotation helper | [graphics.md](graphics.md#fn_80292000-x-axis-rotation-helper) |
| `fn_80292A60` | Graphics | Euler rotation into the current matrix | [graphics.md](graphics.md#fn_80292a60-euler-rotation-into-the-current-matrix) |
| `fn_80292D88` | Graphics | draw a model with a motion (plain sky fish) | [graphics.md](graphics.md#fn_80292d88-draw-a-model-with-a-motion-plain-sky-fish) |
| `fn_80293544` | Graphics | draw a model with a motion and input stream (streamed sky fish) | [graphics.md](graphics.md#fn_80293544-draw-a-model-with-a-motion-and-an-input-stream-sky-fish-with-an-animation) |
| `fn_80295738` | Graphics | walk and draw a Ninja object tree | [graphics.md](graphics.md#fn_80295738-walk-and-draw-a-ninja-object-tree) |
| `fn_80295E6C` | Graphics | set the dispatch callback and walk a tree (port: keeps a layered pass's joints for its second draw) | [src/engine/render/motion.c](../../src/engine/render/motion.c), [graphics.md](graphics.md#fn_80295e6c-set-the-render-dispatchs-callback-and-walk-a-model-tree) |
| `fn_802960FC` | Graphics | step the vertex stream to its next pair | [src/engine/render/motion.c](../../src/engine/render/motion.c) |
| `fn_80296130` | Graphics | draw a Ninja object tree with a vertex stream | [src/engine/render/motion.c](../../src/engine/render/motion.c) |
| `fn_8029638C` | Graphics | draw an object tree with a motion, optionally streamed | [src/engine/render/motion.c](../../src/engine/render/motion.c) |
| `fn_802968BC` | Graphics | preset 5 material colour from an ARGB word | [src/engine/render/setup.c](../../src/engine/render/setup.c) |
| `fn_80296B60` | Graphics | material colour from an ARGB word, and a texture | [src/engine/render/setup.c](../../src/engine/render/setup.c) |
| `fn_802970A0` | Graphics | set the renderer up for a screen size (2D and 3D projections, the screen bounds) | [src/engine/render/setup.c](../../src/engine/render/setup.c) |
| `fn_802978F4` | Graphics | texture list release | [src/engine/render/texture.c](../../src/engine/render/texture.c) |
| `fn_80297DC8` | Graphics | bind the texture cached under a key | [src/engine/render/texture.c](../../src/engine/render/texture.c) |
| `fn_80298034` | Graphics | a texture's file name with its extension | [src/engine/render/texture.c](../../src/engine/render/texture.c) |
| `fn_80298ED0` | Graphics | texture cache invalidate | [src/engine/render/texture.c](../../src/engine/render/texture.c) |
| `fn_80299040` | Graphics | current texture list select | [src/engine/render/texture.c](../../src/engine/render/texture.c) |
| `fn_802993C8` | Graphics | set the projection's distance and centre, and the frustum's sides from the screen bounds | [src/engine/render/view.c](../../src/engine/render/view.c) |
| `fn_80299BD8` | Renderer | set the combiner for lit textured strips, five stages | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_80299FC8` | Renderer | set the combiner for two samples of texture 1 times vertex colour | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029A1C8` | Renderer | set the combiner for untextured strips, colour doubled | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029A298` | Renderer | set the combiner for two samples of texture 1 | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029A41C` | Renderer | set the combiner for untextured strips | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029A4EC` | Renderer | set the combiner for textured strips with a second colour added | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029A698` | Renderer | set the combiner for two samples of texture 1, vertex colour and texture 0 | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029AA14` | Renderer | set the combiner for textured strips, colour doubled | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029AB44` | Renderer | set the combiner for two samples of texture 1 times texture 0 | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029AE38` | Renderer | set the combiner for textured strips | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029AF68` | Renderer | declare a vertex of position | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029AFA0` | Renderer | declare a vertex of position, colour | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029AFF0` | Renderer | declare a vertex of position, normal, colour | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029B058` | Renderer | declare a vertex of position, normal | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029B0A8` | Renderer | declare a vertex of position, colour, texture coordinate | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029B110` | Renderer | declare a vertex of position, texture coordinate | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029B160` | Renderer | declare a vertex of position, normal, colour, texture coordinate | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029B1E0` | Renderer | declare a vertex of position, normal, texture coordinate | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029B248` | Renderer | apply a pipeline preset for immediate primitives | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029CBD0` | Renderer | reset the vertex formats and forget the cached preset | [src/engine/render/state.c](../../src/engine/render/state.c) |
| `fn_8029D0F4` | Graphics | bind a texture of the current list | [src/engine/render/material.c](../../src/engine/render/material.c) |
| `fn_8029DCD0` | Renderer | indexed strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029DEDC` | Renderer | indexed strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029E1B4` | Renderer | indexed strips over 28-byte records: position with a normal, a colour, a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029E40C` | Renderer | indexed strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029E5CC` | Renderer | indexed strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029E850` | Renderer | indexed strips over 16-byte records: position with a colour, a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029EA5C` | Renderer | indexed strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029EC1C` | Renderer | indexed strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029EE78` | Renderer | indexed strips over 24-byte records: position with a normal | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029F0F8` | Renderer | indexed strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029F2A8` | Renderer | indexed strips over 16-byte records: position with a colour | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029F400` | Renderer | indexed strips over 12-byte records: position alone | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029F528` | Renderer | indexed strips over 28-byte records: position with a normal (first copy) | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029F680` | Renderer | indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029F9F8` | Renderer | indexed strips over 24-byte records: position with a normal, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029FB54` | Renderer | indexed strips over 12-byte records: position with the position sent again as the normal, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029FCB0` | Renderer | indexed strips over 16-byte records: position with the position sent again as the normal, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029FE0C` | Renderer | indexed strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_8029FFFC` | Renderer | indexed strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A018C` | Renderer | indexed strips over 28-byte records: position with a normal, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A02E8` | Renderer | indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A04D8` | Renderer | indexed strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A0668` | Renderer | indexed strips over 16-byte records: position with the position sent again as the normal | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A07C0` | Renderer | indexed strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A0B38` | Renderer | indexed strips over 12-byte records: position with the position sent again as the normal | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A0DE8` | Renderer | indexed strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy) | [src/engine/render/strips_indexed.c](../../src/engine/render/strips_indexed.c) |
| `fn_802A20F4` | Functions that shared another function's marker | set the first simple light's intensity and ambient level | [src/engine/render/chunk_gpu.c](../../src/engine/render/chunk_gpu.c) |
| `fn_802A2604` | Renderer | direct strips over 16-byte records: position with the position sent again as the normal | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A2770` | Renderer | direct strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A292C` | Renderer | direct strips over 16-byte records: position with a colour | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A2A8C` | Renderer | direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A2C84` | Renderer | direct strips over 16-byte records: position with the position sent again as the normal, a colour | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A2E18` | Renderer | direct strips over 12-byte records: position with the position sent again as the normal | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A2F84` | Renderer | direct strips over 24-byte records: position with a normal | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A30FC` | Renderer | direct strips over 28-byte records: position with a normal | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A3274` | Renderer | direct strips over 28-byte records: position with a normal (second copy) | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A33EC` | Renderer | direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A35F0` | Renderer | direct strips over 28-byte records: position with a normal, a colour | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A3790` | Renderer | direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy) | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A3994` | Renderer | direct strips over 28-byte records: position with a normal, a colour (second copy) | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A3B34` | Renderer | direct strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A3D08` | Renderer | direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A404C` | Renderer | direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, a colour | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A42DC` | Functions that shared another function's marker | direct strips over 16-byte records: position and colour, with a texture coordinate index that counts up within each strip | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A44F0` | Renderer | direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A46EC` | Renderer | direct strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A49F4` | Renderer | direct strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A4C20` | Renderer | direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A4E4C` | Renderer | direct strips over 28-byte records: position with a normal, two skipped index slots per vertex | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A4FC8` | Renderer | direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, a colour | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A52C4` | Functions that shared another function's marker | direct strips over 28-byte records: position, normal and colour, with a texture coordinate index that counts up within each strip | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A5530` | Renderer | direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A5738` | Renderer | direct strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A58DC` | Renderer | direct strips over 24-byte records: position with a normal, two skipped index slots per vertex | [src/engine/render/strips_direct.c](../../src/engine/render/strips_direct.c) |
| `fn_802A5A58` | Graphics | transform points by the current matrix | [src/engine/render/vertex_transform.c](../../src/engine/render/vertex_transform.c) |
| `fn_802A5F2C` | Graphics | weighted position and normal transform | [src/engine/render/vertex_transform.c](../../src/engine/render/vertex_transform.c) |
| `fn_802A75B0` | Functions that shared another function's marker | set the second simple light's intensity and ambient level | [src/engine/render/chunk_gpu.c](../../src/engine/render/chunk_gpu.c) |
| `fn_802AA2F0` | Graphics | line mesh emitter | [graphics.md](graphics.md#fn_802aa2f0-line-mesh-emitter) |
| `fn_802AAE5C` | Graphics | alternating strip or closed line loop emitter | [graphics.md](graphics.md#fn_802aae5c-alternating-strip-or-closed-line-loop-emitter) |
| `fn_802AB460` | Graphics | display frame setup | [graphics.md](graphics.md#fn_802ab460-display-frame-setup) |
| `fn_802AB608` | Graphics | post-copy display pass | [graphics.md](graphics.md#fn_802ab608-post-copy-display-pass) |
| `spawned_task_init_object` | Field | place a map object from its record: placement, draw flags (p5), p6, p7 | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `field_record_spawn_object` | Field | spawn a map object: its record's name picks the handler in lbl_802E2888 | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `skies_map_objects_capture` | Map objects (port) | fingerprint a model file at relocation and keep it when a map file edits it | [src/features/mapobjects/map_hook.c](../../src/features/mapobjects/map_hook.c) |
| `skies_map_objects_publish` | Map objects (port) | point a published field file at its edited records | [src/features/mapobjects/map_hook.c](../../src/features/mapobjects/map_hook.c) |
| `skies_map_objects_release` | Map objects (port) | free the edited records when the field file goes | [src/features/mapobjects/map_hook.c](../../src/features/mapobjects/map_hook.c) |
| `fn_801A5FD8` | Menus and saves | draw a card slot button (Slot A / Slot B); with --save-files the page label; with --widescreen, pinned left | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `fn_801A6344` | Menus and saves | the save screen's "Load"/"Save" title box; with --widescreen, pinned left | [src/game/menus/save_menu_display.c](../../src/game/menus/save_menu_display.c) |
| `skies_auto_save_poll` | Menus and saves | make an automatic save and state when one is due | [src/features/saves/auto_save.c](../../src/features/saves/auto_save.c) |
| `skies_save_files_write_automatic` | Menus and saves | write an automatic save over the oldest of its three files | [src/features/saves/save_files.c](../../src/features/saves/save_files.c) |
| `menu_sprites_draw_placed_glyph` | Save files (port) | draw one quad of a placed sprite list elsewhere: the save list's #08 to #98 | [src/game/menus/menu_sprites.c](../../src/game/menus/menu_sprites.c) |
| `skies_card_menu_trace_state` | Save files (port) | SKIES_CARD_MENU_TRACE: log the card menu's state changes by handler | [src/features/saves/save_files.c](../../src/features/saves/save_files.c) |
| `skies_widescreen_offside` | Widescreen (port) | move a menu box's art parked off a side out with the backdrop's pinned border, while the box says it is parked | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_pin_scale` | Widescreen (port) | draw pinned art smaller about a screen point before it moves to its edge (the live battle's compact status boxes) | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_factor` | Widescreen (port) | the 3D view's width factor k over 4:3 (1 with widescreen off) | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_picture` | Widescreen (port) | picture mode around a full-screen effect quad's draw: a picture keeps its 4:3 shape | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_picture_sides` | Widescreen (port) | cut a full-screen picture at the 4:3 edges and grow sides repeating its edge texel columns | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `widen_art` | Widescreen (port) | draw a 2D quad of wide art or a picture as itself plus a growing quad at each side | [src/sdk/gx_draw.c](../../src/sdk/gx_draw.c) |
| `skies_widescreen_art` | Widescreen (port) | remap a full-screen picture's u onto the pack's wide image, once that image is loaded | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_art_scan` | Widescreen (port) | find the pack's wide art by its images' sizes, and start loading each | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_letterbox_bar` | Widescreen (port) | --no-letterbox: whether a full-screen quad is one of a cutscene's black letterbox bars, which then isn't drawn | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_script_command` | Widescreen (port) | --cutscene-bars: a script camera command starts a cutscene shot, keyed by FNV-1a over its words (the Skies recomp's keys), and whether it is listed | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_framed` | Widescreen (port) | the 3D screen's distance and centre for view_set_projection_centre: the game's, or zoomed for a listed cutscene shot (an edge kept where 4:3 has it) | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_widescreen_field_of_view` | Widescreen (port) | after view_set_field_of_view: remember the game's distance, and zoom it again while a listed cutscene shot runs | [src/features/graphics/widescreen.c](../../src/features/graphics/widescreen.c) |
| `skies_texture_filtering_configure` | Graphics options (port) | --texture-filter, --anisotropy: hand the 3D world's sampler choice to aurora | [src/features/graphics/render_options.cpp](../../src/features/graphics/render_options.cpp) |
| `skies_render_options_apply` | Graphics options (port) | apply --msaa (unless an effect needs the normal buffer) and --resolution once the window is open | [src/features/graphics/render_options.cpp](../../src/features/graphics/render_options.cpp) |
| `skies_renderer_choose` | Graphics options (port) | --renderer: aurora's backend for a name, falling back to Automatic after a start that never showed a frame | [src/features/graphics/render_options.cpp](../../src/features/graphics/render_options.cpp) |
| `skies_fps_counter_draw` | Graphics options (port) | --show-fps: the pictures-a-second counter in the top-left corner | [src/features/graphics/render_options.cpp](../../src/features/graphics/render_options.cpp) |
| `skies_soften_picture` | Graphics options (port) | --soften: blend each line of the finished picture with its neighbours, as the console's GXCopyDisp does | [src/features/graphics/soften.cpp](../../src/features/graphics/soften.cpp) |
| `skies_texture_replacement_loaded` | Texture packs (port) | whether a texture's replacement image is loaded, so a bind now draws it | [src/features/graphics/texture_pack.cpp](../../src/features/graphics/texture_pack.cpp) |
| `skies_texture_pack_prefetch` | Texture packs (port) | start loading a pack image before the game first binds its texture | [src/features/graphics/texture_pack.cpp](../../src/features/graphics/texture_pack.cpp) |
| `skies_trace_2d_stretched_open` | Debug (port) | --trace-2d-stretched: the 2D caller table for the textured primitives the widescreen stretch widens | [src/devtools/trace_callers.c](../../src/devtools/trace_callers.c) |
| `hud_panel_task` | Live battles (port) | SKIES_LIVE=hud: the party status boxes kept on screen through a live battle, rows refreshed every frame, at half size with --widescreen | [src/game/battle/battle_access.c](../../src/game/battle/battle_access.c) |
| `skies_live_battle_gauge_phase` | Live battles (port) | SKIES_LIVE=hud: the SP gauge's phase as phase 1 (drawn) while a live battle runs | [src/features/live_battle/live_battle.c](../../src/features/live_battle/live_battle.c) |
| `light_frame` | Live battles (port) | each step of the live swings: asked for, playing, landed, dropped, over, and falls; a swing that ends takes itself out of its slot's motion record | [src/features/live_battle/live_battle.c](../../src/features/live_battle/live_battle.c) |
| `skies_live_battle_event_begin` | Live battles (port) | a character's hit event: lands a live swing's blow, leaves a classic action's to the game, drops a stray swing's (on the attacker itself, or taken for a swing not playing yet) | [src/features/live_battle/live_battle.c](../../src/features/live_battle/live_battle.c) |
| `skies_easy_until` | Cheats (port) | --easy-until: --easy-battles for battles set up before a frame, none after, so a replay reaches a later battle that plays as the game does | [src/features/cheats/easy_battles.c](../../src/features/cheats/easy_battles.c) |
| `dialogue_log_note` | Dialogue log (port) | --dialogue-log: hand the message the dialog box has just taken to the log, from its parsed nodes | [src/engine/text/message_window.c](../../src/engine/text/message_window.c) |
| `skies_dialogue_log_begin` | Dialogue log (port) | --dialogue-log: keep a message's speakers and text (with `_speaker`, `_text` and `_end`) | [src/features/dialogue/dialogue_log.cpp](../../src/features/dialogue/dialogue_log.cpp) |
| `skies_dialogue_log_pad` | Dialogue log (port) | --dialogue-log: open and close the log with Back or Backspace, scroll it, and hold controller 1 from the game while it is open | [src/features/dialogue/dialogue_log.cpp](../../src/features/dialogue/dialogue_log.cpp) |
| `skies_dialogue_log_stamp` | Dialogue log (port) | --dialogue-log: tag a save image with its log's id (+0x2360) and write the log beside the saves | [src/features/dialogue/dialogue_log.cpp](../../src/features/dialogue/dialogue_log.cpp) |
| `skies_dialogue_log_restore` | Dialogue log (port) | --dialogue-log: bring back a loaded save's log, or start empty | [src/features/dialogue/dialogue_log.cpp](../../src/features/dialogue/dialogue_log.cpp) |
| `skies_dialogue_log_prepare` | Dialogue log (port) | --dialogue-log with Japanese: add the log's font, Fredoka with M PLUS Rounded 1c merged in, before the first frame | [src/features/dialogue/dialogue_log.cpp](../../src/features/dialogue/dialogue_log.cpp) |
| `text_draw_queued_record` | Text | draw a queued text record a character at a time; with Japanese text, codes from 0x8890 are glyphs, not the US placeholder | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `text_find_glyph` | Text | find a character's glyph in the font; with Japanese text, the kanji in FontData.jp's tables 2 to 7 | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `font_loader_open` | Text | open the game's font file (FontData.US, or the language's) | [src/engine/text/text.c](../../src/engine/text/text.c) |
| `message_window_free_nodes` | Text | reset the message window, setting its text position from the language | [src/engine/text/message_window.c](../../src/engine/text/message_window.c) |
| `message_window_show_up_to` | Text | type the message window's text, one character every 1 (US) or 2 (Japanese) frames | [src/engine/text/message_window.c](../../src/engine/text/message_window.c) |
| `skies_field_script_language` | Language (port) | --language ja: put the Japanese script's text into the US field script as it loads | [src/features/scripting/field_hook.c](../../src/features/scripting/field_hook.c) |
| `skies_check_language_scripts` | Language (port) | --check-language-scripts: splice every field script and report | [src/features/scripting/field_hook.c](../../src/features/scripting/field_hook.c) |
| `skies_region_text_apply` | Language (port) | --language ja: apply the Japanese executable's text map to the US DOL | [src/formats/region_text.c](../../src/formats/region_text.c) |
| `skies_text_moved` | Language (port) | where a US string the code addresses moved in the text map | [src/formats/region_text.c](../../src/formats/region_text.c) |
| `skies_language_files` | Language (port) | lend the language's files and its pictures with words to the DVD overlay | [src/features/language/language.c](../../src/features/language/language.c) |
| `skies_language_word_pictures` | Language (port) | put the language's pictures with words into a model file as its textures are registered | [src/features/language/word_pictures.c](../../src/features/language/word_pictures.c) |
| `ending_draw_japanese_verse` | Language (port) | draw a closing verse of the ending from the Japanese pictures | [src/game/menus/ending.c](../../src/game/menus/ending.c) |
| `menu_sprite_model_load` | Menus | load the field menu's sprite model (the US path when the European disc's data leaves it empty) | [src/engine/draw2d/sprite_store.c](../../src/engine/draw2d/sprite_store.c) |
| `skies_drive_status` | Devtools (port) | --disc-error: the drive status the game's disc-error check reads | [src/devtools/disc_status.c](../../src/devtools/disc_status.c) |
| `skies_language_string` | Language (port) | a US string by label, in the language's version | [src/features/language/language.c](../../src/features/language/language.c) |
| `skies_language_japanese` | Language (port) | whether the text is Japanese | [src/features/language/language.c](../../src/features/language/language.c) |
| `skies_language_japanese_dol` | Language (port) | --language zh: put the menu words the Chinese disc left in Japanese into Chinese | [src/features/language/language.c](../../src/features/language/language.c) |
| `skies_language_unicode` | Language (port) | a two-byte code's character for the dialogue log; the Chinese disc's own are private-use ones | [src/features/language/language.c](../../src/features/language/language.c) |
| `skies_language_chinese_glyph` | Language (port) | one of the Chinese disc's characters as a 24 by 24 picture | [src/features/language/language.c](../../src/features/language/language.c) |
| `skies_chinese_font` | Language (port) | whether a FontData.jp is the Chinese disc's | [src/features/language/chinese_disc.c](../../src/features/language/chinese_disc.c) |
| `skies_chinese_words_apply` | Language (port) | write the Chinese words over a Japanese executable | [src/features/language/chinese_disc.c](../../src/features/language/chinese_disc.c) |
| `skies_shift_jis_unicode` | Language (port) | a two-byte Shift-JIS code's Unicode character (code page 932) | [src/features/language/shift_jis.c](../../src/features/language/shift_jis.c) |
| `skies_shift_jis_characters` | Language (port) | every character skies_shift_jis_unicode gives, for a font's glyph ranges | [src/features/language/shift_jis.c](../../src/features/language/shift_jis.c) |
| `fn_8016E52C` | Menus | draw a crew member's row on the Change Crew screen | [src/game/menus/node_label.c](../../src/game/menus/node_label.c) |
| `skies_region_strings_apply` | Language (port) | --language fr, es or de: apply the European string tables to the US DOL | [src/formats/region_text.c](../../src/formats/region_text.c) |
| `skies_language_strings` | Language (port) | which European language's string tables the executable's text takes | [src/features/language/language.c](../../src/features/language/language.c) |
| `skies_language_text_at` | Language (port) | a string the port's code holds as a literal, in the language's version | [src/features/language/language.c](../../src/features/language/language.c) |
| `fn_80009E5C` | Battle | the bar behind the game-over screen's chosen answer | [src/game/battle/game_over.c](../../src/game/battle/game_over.c) |
| `fn_8016EF10` | Menus | a member's box in the field menu: name, level, HP, MP | [src/game/menus/node_party_panel.c](../../src/game/menus/node_party_panel.c) |
| `fn_8016F594` | Menus | the field menu's heading for the open page | [src/game/menus/node_party_panel.c](../../src/game/menus/node_party_panel.c) |
| `fn_801B0838` | Menus | a member's box in the shop: name, level, HP, MP | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `ship_route_segment_end` | Ship battle | ends a ship battle as its map is left: gauges, results, records, files, camera | [src/game/shipbattle/party_members.c](../../src/game/shipbattle/party_members.c) |
| `ship_party_panel_request_shutdown` | Ship battle | asks the panel of weapon names and badges to close | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `ship_party_slot_marker_draw` | Ship battle | the badge on a weapon's name in a ship battle: damage, healing, missed, gone | [src/game/shipbattle/battle_list.c](../../src/game/shipbattle/battle_list.c) |
| `field_mode_teardown` | Field | frees the map's actors, model, files and work blocks as it is left | [src/game/field/field_runtime.c](../../src/game/field/field_runtime.c) |
| `attached_actor_pose` | Field | places an actor attached to another one's bone, through a cache of the anchor's pose | [src/game/field/effect_object.c](../../src/game/field/effect_object.c) |
| `field_menu_list_step_to_found` | Menus | moves a list's cursor to the next entry already found (journal, discoveries) | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `field_menu_list_entry_found` | Menus | whether a list's entry has been found (journal, discoveries) | [src/game/menus/field_menu.c](../../src/game/menus/field_menu.c) |
| `shop_stat_comparison_page` | Menus | the shop's page comparing an item with what is worn, and how many are owned | [src/game/menus/shop_panels.c](../../src/game/menus/shop_panels.c) |
| `fn_802622D8` | System | MSL cos: the game's own fdlibm, so every host gets retail's numbers | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_80262840` | System | MSL sin: the game's own fdlibm | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_80262918` | System | MSL tan: the game's own fdlibm | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_80262990` | System | MSL acos: the game's own fdlibm | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_802629B0` | System | MSL atan2: the game's own fdlibm | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_802629F0` | System | MSL pow: the game's own fdlibm | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_80262A10` | System | MSL sinf: sin of a float, through the game's own sin | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_80262A34` | System | MSL cosf: cos of a float, through the game's own cos | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_80262A58` | System | MSL acosf: acos of a float, through the game's own acos | [src/sdk/msl_math.c](../../src/sdk/msl_math.c) |
| `fn_80238D74` | Graphics | PSMTXRotRad: a rotation about x, y or z, its sine and cosine from the game's own fdlibm | [src/sdk/mtx_trig.c](../../src/sdk/mtx_trig.c) |
| `fn_80238F44` | Graphics | PSMTXRotAxisRad: a rotation about an axis, its sine and cosine from the game's own fdlibm | [src/sdk/mtx_trig.c](../../src/sdk/mtx_trig.c) |
| `fn_802394C4` | Graphics | C_QUATSlerp: blend two rotations, its angle from the game's own acos and sin | [src/sdk/mtx_trig.c](../../src/sdk/mtx_trig.c) |
| `fn_801CF248` | Renderer | layered scene pass: draw or file the staged command in the see-through layers (port: numbers each call for kept joints) | [src/engine/graphics/draw_command.c](../../src/engine/graphics/draw_command.c) |
| `fn_801D075C` | Renderer | draw the staged command (port: a tree with no see-through strip is left out of the layered pass) | [src/engine/graphics/draw_command.c](../../src/engine/graphics/draw_command.c) |
| `fn_802954EC` | Renderer | pose one joint from the active motion (port: a second draw in one layered pass reuses the first's) | [src/engine/render/motion.c](../../src/engine/render/motion.c) |
| `fn_802873BC` | Renderer | draw a chunk model lit by the first light bank (port: layered passes skip parts with nothing to draw) | [src/engine/render/chunk_cpu.c](../../src/engine/render/chunk_cpu.c) |
| `fn_8028AB48` | Renderer | draw a chunk model lit by the second light bank (port: layered passes skip parts with nothing to draw) | [src/engine/render/chunk_cpu.c](../../src/engine/render/chunk_cpu.c) |
| `frame_rate_poll` | System | --fps: end the tick's frame once the game copies its picture out, deliver the interrupts queued meanwhile, then show the picture now due | [src/host/vi.c](../../src/host/vi.c) |
| `deliver_ai` | Audio | the AI's DMA-done interrupt: one sound frame a delivery, catching up at most 8 (40 ms) | [src/host/audio.c](../../src/host/audio.c) |
| `display_sync_update` | System | display sync: tick the game on the display's refresh when a whole number of them fits a tick within 0.5% (0.6% to stay synced) | [src/host/vi.c](../../src/host/vi.c) |
| `sync_lock` | System | display sync: hold each tick's start a set time after a refresh | [src/host/vi.c](../../src/host/vi.c) |
| `sync_presented` | System | display sync: steer the tick's place so the game's presents land half a refresh before the latch deadline | [src/host/vi.c](../../src/host/vi.c) |
| `pace_until_at` | System | --pace: the host time to wait for before the next tick, and the catch-up after a stall | [src/host/vi.c](../../src/host/vi.c) |
| `skies_display_clock_start` | System | display sync: start timing the display's refreshes (Choreographer, CVDisplayLink, DWM) | [src/host/display_clock.c](../../src/host/display_clock.c) |
| `skies_display_clock` | System | display sync: the display's refresh period and a refresh time, once trusted | [src/host/display_clock.c](../../src/host/display_clock.c) |
| `skies_display_clock_deadline` | System | display sync: how long after a refresh a frame must be queued to be shown at the soonest (Android 13 on) | [src/host/display_clock.c](../../src/host/display_clock.c) |
| `skies_ai_host_period` | Audio | display sync: the AI buffer's length on the host's clock | [src/host/audio.c](../../src/host/audio.c) |
| `skies_audio_output_rate` | Audio | display sync: the output's playback rate | [src/host/audio_output.c](../../src/host/audio_output.c) |
| `fn_80210860` (`script_slot_object_post`) | Field scripts | ask an actor's script to take hold before it is given something to do | [src/game/field/script_tasks.c](../../src/game/field/script_tasks.c) |
| `skies_mouse_click_pad` | System | the mouse camera's left click as presses of controller 1: A, or the way to the line of a choice | [src/features/controls/mouse_click.c](../../src/features/controls/mouse_click.c) |
| `skies_menu_click_pad` | System | the mouse in the game's menus as presses of controller 1: the way to the line clicked, B for the right button, the wheel | [src/features/controls/menu_click.c](../../src/features/controls/menu_click.c) |
| `menu_points_open` | Menus | which of the field menu, a shop, the save menu and the title is up, for a click | [src/game/menus/menu_points.c](../../src/game/menus/menu_points.c) |
| `menu_points_ready` | Menus | whether that menu takes a button now | [src/game/menus/menu_points.c](../../src/game/menus/menu_points.c) |
| `menu_points_at` | Menus | the line, tab or arrow at a place on the screen | [src/game/menus/menu_points.c](../../src/game/menus/menu_points.c) |
| `menu_points_toward` | Menus | the next button from the menu's cursor toward it | [src/game/menus/menu_points.c](../../src/game/menus/menu_points.c) |
