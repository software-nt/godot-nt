# Windows NT editor theme

An optional built-in editor style using classic Windows artwork and fonts. It supports editor font sizing and display scaling, including 100% on 1024×768 screens and original artwork pixels at 200%.

## Editor UI

To use this theme:

1. Open **Editor > Editor Settings > Interface > Theme**.
2. Set **Style** to **Windows NT**.
3. Turn off **Follow System Theme**.
4. Clear **Custom Theme** if one is configured.
5. Optionally select **Fixedsys Excelsior** under **Interface > Editor > Fonts > Code Font Preset**; a custom **Code Font** takes precedence, and **Code Font Size** remains independent.

To restore Godot's normal style, set **Style** to **Modern**.

## Installer configuration

These are per-user editor preferences, shared by the project manager and editor. Close both before editing. Write for the user who will run Godot, rather than an elevated installer's account.

| Installation                | Settings file                                           |
| --------------------------- | ------------------------------------------------------- |
| Normal Windows installation | `%APPDATA%\Godot\editor_settings-4.8.tres`              |
| Self-contained installation | `<executable dir>\editor_data\editor_settings-4.8.tres` |

The filename follows the engine major and minor version (`editor_settings-4.<minor>.tres`); this checkout is 4.8. Godot imports earlier 4.x settings when the current file is absent. Merge those preferences before creating a new current-version file.

If `APPDATA` is unset, `win_nt4`/`win_nt5`/`win_nt6` query the Shell's Application Data folder, then fall back to `<Windows directory>\Application Data`; `win_9x` uses that Windows-directory fallback directly. Resolve these paths rather than assuming a modern profile layout.

For a fresh settings file, create its directory and write:

```ini
[gd_resource type="EditorSettings" format=3]

[resource]
interface/theme/style = "Windows NT"
interface/theme/custom_theme = ""
interface/theme/follow_system_theme = false
```

For an existing file, merge these assignments into its `[resource]` section, preserving unrelated preferences. Optionally set `interface/editor/fonts/code_font_preset = "Fixedsys Excelsior"`. Preserve the custom code-font path and font size. An installer default should seed missing settings; replace an existing choice only when the user requests it.

For an intentionally self-contained distribution, an `_sc_` (or `._sc_`) file beside the executable can supply the same assignments under `[presets]`. These presets apply only when fresh editor settings are created. The marker also redirects editor data to `editor_data`, which must be writable; it is not needed for a normal installation.
