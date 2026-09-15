# Local Gen 7 numeral font

`build_gen7_special_font.py` converts the owner's supplied symbol atlas into an
outline font that UMG can use for HP numbers and level labels. It reads the
original sheet without changing it. Ordinary text keeps the existing font.

Requires Python with Pillow and fontTools:

```powershell
python Game/Tools/UI/build_gen7_special_font.py 'C:\Users\phong\Downloads\Solaris\Gen 7 Special Font' 'D:\Python\Projects\Pokemon Solarus\Game\Content\Art\Fonts\Gen7Special.ttf'
```

In Unreal, import that TTF or run `Game/Content/Python/import_gen7_special_font.py`.
The expected assets are `/Game/Art/Fonts/Gen7Special` (FontFace) and
`/Game/Art/Fonts/Gen7Special_Font` (Font). Existing imports are not overwritten.

The supplied atlas and generated font remain local under the existing ignored
Art directory. This tool does not establish redistribution rights. A new local
checkout needs the owner-supplied source and these generated assets before the
refined widgets can render their special numerals.

The sheet's `L` glyph contains the complete `Lv.` mark. The UI draws it separately
in yellow, beside white level digits. Gender and EXP are intentionally unbound
placeholders in this refinement.
