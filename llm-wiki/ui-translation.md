# Interface language (German / English)

Source anchors: `source/ui_text.h` (matching), `source/ui_text_win.h` (Win32
helpers), `source/gui_language.cpp` (setting and list box), `source/text/de_*.txt`
(the texts), `tools/ui_text_build.py` (tables and checks),
`tests/ui_text_tests.cpp` (15408), `check_shown_texts` in `tools/ui_gates.py`;
Linux: `source/linux_tui_text.h`, `tests/tui_translation_tests.cpp` (15409).

## How it works

- **English inside, German when shown.** Program, service, logs, configuration
  and the pipe stay English. A text becomes German at the moment it is written
  to a window, a menu or a device context. Nothing that is compared, stored or
  logged depends on the language.
- **Lookup by pattern.** The table holds the English text as the source writes
  it, with its format codes. A finished text is matched against that pattern and
  its values are carried over; a value that is itself a known text is translated
  too. Texts put together from several are split at lines, ` | `, sentences
  (longest known beginning first) and `, `.
- **Unknown texts stay English.** Rare technical details of the service are left
  out on purpose: they matter for a bug report.
- **Lists keep their English entries** and are translated when painted
  (`ui_combo_item_shown`), so index and text comparisons keep working.
- **User content is never translated** (edit fields, `ui_text_is_user_content`).
- **Setting:** `[ui] language=auto|de|en` in the settings file; `auto` follows
  Windows. Switching applies at once (`ui_text_refresh`). Setup has no setting
  and follows Windows. A program starts in English until it reads the setting,
  so command line runs and tests read the same on every system.
- **Uninstaller:** its image carries only `de_uninstall.txt`. Setup words in it
  would make it look like a program that installs something; the build checks
  the finished file, and that none of its sentences lacks a German line.
- **Terminal interface (Linux):** `TuiCanvas::text` translates, `raw` does not
  (typed values). Its table is `de_linux.txt`, separate because places are
  narrow. `auto` follows `LC_ALL`, `LC_MESSAGES`, `LANG`. Buttons take their
  width from the shown label. Test 15409 draws every tab in all sizes and fails
  when a German text is cut off where the English one fits.

## Adding or changing a text

1. Write the English text in the source and show it through a helper of
   `ui_text_win.h`; the gate refuses direct `CreateWindowEx`, `SetWindowText`,
   `TextOut`, `DrawTextA`, `AppendMenu` calls in the program.
2. Add the pair to a file in `source/text/`: English line, then `= German line`.
   `~` at the end of the English line stands for the rest of that source text;
   `"%.0s"` in the German text drops an English plural s.
3. Run `python tools/ui_text_build.py`. It writes `source/text/*.inc` and
   refuses a text that no longer exists in the source, other format codes or
   another number of lines. `--gates` runs the same check.

## Open questions

- Command line output stays English.
- Texts from Windows itself (file pickers, system errors) follow Windows.

Last verified: 2026-12-31, example data, both languages, switching while open.
