# Suspension UI fonts

- Japanese: Corporate Logo ver3 Bold, https://logotype.jp/corporate-logo-font-dl.html
- ASCII: Teko SemiBold, https://github.com/itfoundry/teko/blob/master/build/Teko-SemiBold.otf

Both fonts use SIL Open Font License 1.1. Keep the font files, copyright notices,
and license texts together when distributing the game. `SIL_Open_Font_License_1.1.txt`
came with Corporate Logo; `Teko-OFL.txt` is from Google Fonts. The adjacent
`.copyright.txt` files preserve the notices embedded in the actual font files.

`SuspensionTuningPanel::OnAwake()` registers its font sources with the generic
`System::UI::RegisterFont()` API. `System::UI::GetFont()` retrieves the merged font
by name. Renderer loads pending registrations before starting the next ImGui frame
and releases them at shutdown. Source paths, scaling, and exclusions belong to the UI.
Keep `Assets/Font` next to the other game assets at runtime. If the files are
unavailable, the UI uses the existing default font.
