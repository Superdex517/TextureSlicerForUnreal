# Texture Slicer For Unreal

Texture Slicer For Unreal is an Unreal Engine editor plugin that splits a `Texture2D` sprite sheet into separate UI-friendly `UTexture2D` assets.

It is designed for Unreal UI workflows where independent texture assets are easier to use than source-rect based sprites.

## Features

- Opens from `Tools > Texture Slicer For Unreal`
- Selects source textures through a built-in `Texture2D` asset picker
- Splits textures by grid
- Supports cell width, cell height, rows, columns, margins, and spacing
- Shows a live preview that updates when grid settings change
- Marks out-of-bounds slices in the preview
- Supports output folder and asset name pattern
- Can overwrite existing generated assets
- Can trim transparent pixels
- Creates independent `UTexture2D` assets for UMG usage

<img width="720" height="555" alt="화면 캡처 2026-08-11 125340" src="https://github.com/user-attachments/assets/423b459f-ecf3-423e-adf1-eceb738a338e" />
<img width="561" height="675" alt="화면 캡처 2026-08-11 125253" src="https://github.com/user-attachments/assets/79691434-1090-4df1-ba7a-ec38f4bf0c21" />


## Installation

Clone or copy this repository into your Unreal project's `Plugins` folder:

```text
YourProject/
+-- Plugins/
    +-- TextureSlicerForUnreal/
```

Then regenerate project files if needed and rebuild the editor when Unreal prompts you.

## Usage

1. Open your Unreal project.
2. Go to `Tools > Texture Slicer For Unreal`.
3. Click `Browse...` and choose a `Texture2D`.
4. Configure the grid values.
5. Check the live preview.
6. Set the output folder and name pattern.
7. Click `Split`.

Generated textures can be used directly in UMG:

```cpp
Image->SetBrushFromTexture(MySlicedTexture);
```

## Name Pattern

The default pattern is:

```text
{Source}_{Index}
```

Supported tokens:

- `{Source}`: source texture asset name
- `{Index}`: zero-based slice index
- `{Row}`: zero-based row index
- `{Column}`: zero-based column index

## Supported Engine Version

Developed and tested with Unreal Engine 5.8.

The plugin is editor-only and is not intended to be included in packaged games.

## Roadmap

- Content Browser right-click action
- Named slice presets
- Save and re-run slicing recipes
- Per-slice custom names
- Export/import slicer settings

## License

MIT License. See [LICENSE](LICENSE).
