# ANM documentation
This document explains the ANM file format and scripting language
for *Touhou 6: Embodiment of Scarlet Devil*.

## File format
### File structure

An ANM file is generally structured like this:

- File header
- Sprite table
- Script table
- Texture paths
- Sprite data
- Script data

### File header (`AnmRawEntry`)
| Offset (bytes) | Size (bytes) | Member | Description |
| -------------- | ------------ | ------ | ----------- |
| 0x0 | 0x4 | numSprites | The number of sprites. |
| 0x4 | 0x4 | numScripts | The number of scripts. |
| 0x8 | 0x4 | textureIdx | The runtime texture index. The file's value is not used, but is set to the ANM slot by the engine when loaded. |
| 0xc  | 0x4 | width | The runtime width. [^1] |
| 0x10 | 0x4 | height | The runtime height. [^1] |
| 0x14 | 0x4 | format | The runtime format. Refer to the format table below. |
| 0x18 | 0x4 | colorKey | |
| 0x1c | 0x4 | texturePathOffset | The offset to the file path of the main texture. [^2] |
| 0x20 | 0x4 | idOffset | The runtime script/sprite offset. The file's value is not used, but is set to where the engine loads the sprites in the global sprite array. |
| 0x24 | 0x4 | alphaTexturePathOffset | The offset to the file path of the alpha texture. [^2]|
| 0x28 | 0x18 | | Unused. Might be padding to align the header to 64 bytes. |

[^1]: If this does not match the texture, then the texture will be scaled to this width/height.
[^2]: The file path is located usually after the sprite and script table, but this is not mandatory.

### Texture format table (`g_TextureFormatD3D8Mapping`)
| Value | D3D8 format |
| ----- | ----------- |
| 0 | D3DFMT_UNKNOWN[^3] |
| 1 | D3DFMT_A8R8G8B8 |
| 2 | D3DFMT_A1R5G5B5 |
| 3 | D3DFMT_R5G6B5 |
| 4 | D3DFMT_R8G8B8 |
| 5 | D3DFMT_A4R4G4B4 |

[^3]: Wildcard texture.
### Sprite table
Each entry is a 32-bit offset to a sprite.

### Script table
Each entry follows this structure, in the codebase, this is struct `AnmRawScript`:
| Offset (bytes) | Size (bytes) | Member | Description |
| -------------- | ------------ | ------ | ----------- |
| 0x0 | 0x4 | id | The script ID. This is also the offset where the engine loads the script in the global script array, offset by the runtime idOffset field. |
| 0x4 | 0x4 | offset | The offset to the first instruction in the script. |

### Sprite data
In the codebase, this is `AnmRawSprite`.
| Offset (bytes) | Size (bytes) | Member | Description |
| -------------- | ------------ | ------ | ----------- |
| 0x0 | 0x4 | id | The sprite ID. This is also the offset where the engine loads the sprite in the global sprite array, offset by the runtime idOffset field. |
| 0x4 | 0x4 | x | X position of the sprite. |
| 0x8 | 0x4 | y | Y position of the sprite. |
| 0xc | 0x4 | width | Width of the sprite. |
| 0x10 | 0x4 | height | Height of the sprite. |

The coordinates are all **floating point numbers**, and originate from
the **top-left**.

### Script data
An ANM instruction (`AnmRawInstr`) has this structure:
| Offset (bytes) | Size (bytes) | Member | Description |
| -------------- | ------------ | ------ | ----------- |
| 0x0 | 0x2 | time | The time value. |
| 0x2 | 0x1 | opcode | The opcode. |
| 0x3 | 0x1 | argsSize | The size of the arguments. |

Arguments are values placed after the instruction. In practice, every
instruction is 4 bytes, and thus every instruction are aligned by 4
bytes, but this is not needed.

## Script runtime
In Touhou 6, the ANM system is used to render most of the game. Each
sprite, known as an `AnmVm`, can run a script, with each instruction
changing the state of the sprite (hence why it is known as an **ANM**
**v**irtual **m**achine). We'll refer to an instance of a sprite in the
engine as an `AnnVm.` The function which runs these instructions is
`AnmManager::RunAnm` (located at `0x433960` in version 1.02h).

To advance an instruction, add the size of an ANM instruction (4 bytes)
to the argSize field.

An `AnmVm` has an internal clock, `scriptTime`, which is incremented
every time this function is run on an `AnmVm`. If the current
instruction's time is less than the value of `scriptTime`, then the
script will temporarily stop running, until the `scriptTime` value is
greater or equal to the current instruction's time value.

### Interrupts
Interrupts are a way of telling an `AnmVm` to do something from engine
code. A good example is, in the main menu, when you select one of the
items, the menu items move offscreen. This is done by setting an
interrupt value for all the `AnmVm`s which represent the menu items.

Interrupting an `AnmVm` is done by setting the `pendingInterrupt` field.
When this is done, the script runtime will look for the `interrupt_label`
instruction (see below). If it finds the interrupt marker value in
`pendingInterrupt`, or if that wasn't found, if there is an interrupt
marker with value -1, then it will jump to that part of the script.
Therefore, interrupt -1 can be seen as a default interrupt handler.

### Opcodes
The following table are the opcodes for instructions. The names are
from zero318's ANM mapfile, with minor variations.

| Signature | Number | Description |
| ---- | ------ | ----------- |
| anm_delete() | 0 | Terminates script execution and makes the sprite invisible. This instruction is used to mark the end of a script. |
| set_sprite(int sprite) | 1 | Sets the sprite to `sprite` |
| scale(float x, float y) | 2 | Sets the scale to `x` and `y`. |
| alpha(int a) | 3 | Sets the alpha component of the `AnmVm`'s color. |
| color(int color) | 4 | Set the `AnmVm`'s color. This does not affect the alpha channel. |
| jump(int offset) | 5 | Sets the `AnmVm`'s current instruction to the beginning of the script, offset by `offset`. |
| nop() | 6 | Does nothing. |
| scale_flip_x() | 7 | Flips the `AnmVm`'s sprite horizontally. |
| scale_flip_y() | 8 | Flips the `AnmVm`'s sprite vertically. |
| rotation(float x, float y, float z) | 9 | Sets the `AnmVm`'s rotation. For `AnmVm`s drawn in 2D, only the Z component is used. |
| rotation_speed(float x, float y, float z) | 10 | Sets the `AnmVm`'s rotation speed. This is a field that is added to the `AnmVm`'s rotation every time `RunAnm` is called. |
| scale_speed(float x, float y) | 11 | Sets a constant growth factor. (The `AnmVm` changes size every frame at a constant rate) |
| alpha_interp_linear(int alpha, int time) | 12 | Starts a linear interpolation of the `AnmVm`'s alpha, between the current alpha value and the given `alpha` parameter, in `time` frames. |
| blend_mode_additive() | 13 | Sets additive blend mode. (dest blend = `D3DBLEND_ONE`) |
| blend_mode_normal() | 14 | Sets normal blend mode. (dest blend = `D3DBLEND_INVSRCALPHA`) |
| anm_static() | 15 | Same behavior as `anm_delete`, but does not make the `AnmVm` invisible. This instruction is used to mark the end of a script. |
| sprite_set_rand(int sprite) | 16 | Sets the `AnmVm`'s sprite to a random sprite. |
| move_position(float x, float y, float z) | 17 | Sets the current position. [^4]|
| move_position_interp_linear(float x, float y, float z, int time) | 18 | Starts a linear interpolation of the `AnmVm`'s position, between the current position and the given position, in `time` frames. [^4] |
| move_position_interp_decelerate_slow(float x, float y, float z, int time)  | 19 | Starts a slow, decelerating interpolation (uses a quadratic interpolation value, e.g. x^2), otherwise identical to `move_position_interp_linear`. [^4] |
| move_position_interp_decelerate_fast (float x, float y, float z, int time) | 20 | Starts a fast, decelerating interpolation (uses a quartic interpolation value, e.g. x^4), otherwise identical to `move_position_interp_linear`. [^4] |
| anm_halt() | 21 | Stops running the script. Things like rotation speed and active interpolations still run. The `AnmVm` can still be interrupted. |
| interrupt_label()| 22 | Does not do anything, but marks an interrupt handler. |
| anchor_top_left() | 23 | Sets the anchor of the sprite to the top-left. |
| anm_halt_invisible() | 24 | Same behavior as `anm_halt`, but sets the sprite invisible. |
| position_mode(int mode) | 25 | Sets the position mode. There are two positions to use. |
| anm_set_ex_data(int value) | 26 | Sets a field on the `AnmVm` that different parts of the engine's code interpret differently. For a bullet sprite, an enemy sprite, or a player bullet sprite, if set to a non-zero value, this means the sprite rotates with the angle of the entity it is connected to. If it is a 3D background sprite, if set to 2, this means the sprite is billboarded (always facing the camera). |
| scroll_set_x(float x) | 27 | Adds `x` to the image scroll X component. |
| scroll_set_y(float y) | 28 | Adds `y` to the image scroll Y component. |
| anm_flag_visible(bool isVisible) | 29 | Sets whether the `AnmVm` is visible. |
| scale_interp_linear(float x, float y, int time)| 30 | Starts a linear interpolation of the `AnmVm`'s scale, between the current scale and the given scale value, in `time` frames. |
| anm_flag_disable_z_write(bool zWriteDisabled) | 31 | Sets whether writing to the Z-buffer when this `AnmVm` is drawn. |

[^4]: Depending on the current position mode, this will affect one of the two `AnmVm` positions.
