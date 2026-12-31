<!--
  HOW TO WRITE A SECTION HERE.  These notes become the GitHub release page
  verbatim: release.yml extracts the "## <VERSION>" section with awk.

  Write to be SCANNED.  Reading only the bold lead of each bullet must tell you
  what area changed, with the description in regular font.

  - One bullet per user-visible change; one line where possible, never > two.
  - Use topic-lead bolding: "- **Topic:** description.", or a bold sentence
    followed by regular-font detail. Avoid all-bold bullets where nothing stands out.
  - Under ~400 words per release.  No nested bullets, no paragraphs of prose.
  - From 0.35.0 on: the main points as bullets right below the intro, then every
    single fix as one row of the folded table (area badge, what is
    better now).  The table does not count towards the words.
  - Every release ends with: "### Compatibility notes",
    "### Downloads and verification", then the "**Full changelog:**" compare
    link.  Do not invent arbitrary subheads.
  - Say what changed FOR THE USER, not how the code changed.  No internal
    symbol/file names, no F-XXX codes, no story of how a bug was found -- that
    belongs in the commit message.
  - Copy the last release's "Compatibility notes" and "Downloads and
    verification" and adjust; update both versions in the compare link.

  0.24.0-0.25.2 are the reference shape.  0.26.0 was first written at 2824
  words against a ~400 word budget, which is why this note exists.
-->

# Changelog

[Deutsch](CHANGELOG.md) · English

## 1.0.0

Green Curve now speaks English and German, has a tidier interface and handles faults reliably.

- **English and German:** switch the language in the window. Setup and the Linux terminal follow the system.
- **Tidier window:** profiles and startup have their own groups, the Apply button stands out, and setup shows the logo.
- **Curve with the mouse:** pointing shows the values, a click jumps to the table, dragging changes the clock. A thin line shows the card's default.
- **Undo:** a button and Ctrl+Z take input back.
- **Small history:** the chart shows temperature, clock and power of the last five minutes.
- **Profile names:** "Slot 2" becomes "Quiet", for example, in the tray and in automatic switching too.
- **Keep these settings?** After applying, Green Curve asks whether everything works. Without an answer, the old values return after 20 seconds.
- **New graphics cards:** unknown cards get a check list, a careful write test and a report. A signed list can enable new cards without a new version.
- **Fan and Apply:** when something fails, the previous values return and the fan stays regulated or runs at 100%.
- **Updates:** they are found even when the last version is long ago.

<details>
<summary><picture><img align="absmiddle" src="https://cdn.jsdelivr.net/gh/Hiarni/Green-Curve@main/docs/badges/fix-en-206.svg" alt="206 bug fixes – Show list"></picture></summary>

<br>

| Area | What is better now |
|:--|:--|
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | Changing one fixed fan speed to another no longer reports an error or jumps back |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | The temperature shown stays current with a fixed fan speed |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | The curve hysteresis you set now always applies |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | Fixed 0 % stays 0 % instead of becoming 50 % |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | The curve dialog keeps interval, points and emptied fields correctly |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | The curve dialog asks if the curve changed in the meantime |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | A change of one or two percent is written too |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | If a fan refuses its speed, it returns to automatic too |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | When the driver refuses the fan, it is tried again until the fan is safe |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | When one fan refuses full speed, the others still run at 100% |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | A fan that stopped stays with the driver until you apply again yourself |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | Reset sets the fan to 100% when the driver does not take it back |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | With two GPUs, an open fan stays tied to its own card, even after a crash |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | Reset on a GPU without a fan works even after the other GPU was removed |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | After a fan stall, the 100 % duty also stays during automatic profile switches |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | A stalled fan is remembered until the next PC restart, even when the service restarts |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | After switching to another GPU it is no longer treated as removed |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | With two GPUs, settings no longer land on the wrong one after a switch, removal or sign-in |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | With two identical cards the right one is remembered again |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | Apply and Reset work after switching to a card without a fan |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | If the driver starts slowly, the card is fully detected later |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | A Pascal card gets the right clock scale even after a driver error |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | Cards in unusual slots of large machines are fully detected |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | Name and extra clocks never come from the previous card anymore |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | Reset checks the selected card again after the question |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | Messages name the clock an adopted point really lands at |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | The clock pin hint also names its lower limit |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | Suggested clocks are checked before they are offered |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | A GPU offset stored in the curve is no longer counted twice |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | The point right before the lock can be adjusted automatically again |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | Hints about points that cannot be adjusted give fitting advice |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | An old clock limit is lifted again after a verified curve with a fractional GPU offset |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | A profile without its own curve releases the old curve |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | Removing a lock no longer deletes typed curve points |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | An empty “Exclude first” field is reported instead of using the old number |
| <picture><img src="https://img.shields.io/badge/Curve-22C55E?style=flat-square" alt="Curve"></picture> | A moved lock no longer keeps its old clock |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | If the service cannot be reached, you are told at once that nothing was changed |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | A late sign-in no longer overwrites newer settings |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Service answers are no longer lost when the connection closes |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | After Reset an old SYS or video clock offset no longer comes back |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | The curve correction no longer stops too early |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | A clock cap that was kept stays until it may really be lifted |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Reset also restores the curve on older cards without their own offset control |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | If an Apply fails, XBAR, SYS and video clocks return to default too |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | A hard clock lock survives memory-only changes and the curve correction |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Small deviations of the power limit are reset too |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Input made while an Apply is running is kept |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | A confirmed Apply or Reset is still carried out when you exit |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | An open result window no longer holds up the next Reset |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | If a Reset fails while you exit, you are told |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Enter presses the focused button in a question |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | A confirmed reset or apply no longer gets lost silently |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | A refusal no longer reads as a lost connection, and an unknown result is called unknown |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Reset also returns XBAR, MSVDD, SYS and VIDEO for certain |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Closing during an operation no longer takes an open question along, and messages appear one after the other |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Save also points out a foreign curve missing from the profile after other edits |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | No false foreign-curve notice with fractional offsets |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | A settings file that cannot be read right now is never replaced by an empty one |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | "For all users" shares exactly the stored profile and reports a half-finished step |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | The editor shows running values for everything a profile leaves out |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | An out-of-range power limit is no longer saved, so the profile stays loadable |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | The start profile stays assigned if the settings are briefly unreadable |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Profiles with a hard clock lock are no longer wrongly refused on Windows |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | The search for the closest possible clock respects the card's fixed low range |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | A profile switch in the background no longer discards an unsaved draft |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | The import names profiles it could not read |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Import and export handle long paths with special characters |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | An unsaved draft is always saved to its own slot |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | The import asks for the memory unit of old files when it is unclear |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Exported old profiles contain exactly what the program applies |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | A damaged profile file names the real error |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | A changed lock on a shared profile is used instead of dropped |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | The logon profile is applied even when the settings were locked for a moment |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Sharing again no longer loses the shared profile when something goes wrong |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Clearing and saving say what happens to the shared copy |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | A removed shared profile no longer shows up hours after logon |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Saving works even when another tool set the power limit outside the allowed range |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | The note about an older shared copy only appears when something really differs |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | A shared profile loaded in the window no longer replaces another one picked beside the clock or automatically |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Long waits before switching now really end |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Turning it off during a switch still brings the default profile back |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | The tray switch no longer overwrites rules changed elsewhere |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Maximized windows no longer count as fullscreen |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Hotkeys can be reassigned and swapped in the dialog, duplicates are refused |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | An empty profile no longer holds automatic switching |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Disabled rules keep their pattern |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | The dialog can be used with the Tab key |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Switching automation off and on drops a postponed choice |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Returning to the default profile is no longer lost after picking an empty slot |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Esc closes the open list first, not the whole dialog |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Hotkeys stay off while the dialog is open |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | After a fan stall, an automatic profile switch replaces all other values again |
| <picture><img src="https://img.shields.io/badge/Automation-6366F1?style=flat-square" alt="Automation"></picture> | Apply or Reset in the window pauses automatic profile switching instead of being overwritten right away |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | A second start without admin rights brings up the open window or says why not |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | Start at logon works with special characters in the name or path |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | A settings file that is briefly locked no longer turns off start at logon |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | Starting the program again brings the open window to the front |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | Start at logon stays when the settings cannot be read |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | The tray icon returns after an Explorer restart with administrator rights too |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | With a taskbar at the top or left, the window opens where it was |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | Windows and fonts fit on monitors with different scaling |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | Dialogs keep their fonts after a scaling change |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | The “already running as administrator” notice follows the dark theme |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | A start profile that is read late no longer overwrites newer input |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | After a graphics card swap, Green Curve asks before profiles of the old card load by themselves |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | The default profile for all accounts also applies with automatic logon to an account that never opened Green Curve |
| <picture><img src="https://img.shields.io/badge/Startup-EC4899?style=flat-square" alt="Startup"></picture> | A graphics card swap is noticed with very old settings too |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | The service no longer hangs when the driver stalls while reading or stopping |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | Apply during a driver recovery no longer ends the service |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | An unreachable file in a user's folder no longer blocks the service |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | If the graphics driver hangs while starting or stopping, the service recovers or still stops |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | A stopped service stays stopped, even during a restart |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | Standby during fan control no longer restarts the service |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | After a driver update without an active profile the service uses the new driver at once |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | Fan readings above 100 % no longer break the display |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | Settings return after standby even if the PC slept during a recovery |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | A sign-in during a service restart is no longer lost |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | A briefly blocked profile file no longer counts as "no profile" |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | A driver that hangs at startup is noticed and the service restarts |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | With several sign-ins in a row the newest one counts |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | An unreachable user folder no longer slows down every request |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | Automatic restore works again after a card switch, and failures are reported correctly |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | A card that came back no longer counts as removed |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | An unreachable user folder no longer slows down every refresh |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | When the service cannot start, the log names the real error |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | `--config` applies to reading and writing, `--apply-config --save-config` stores what was applied |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | A briefly unreadable file no longer wipes other profile settings |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | A redirected settings folder is reported clearly instead of as success |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | Files starting with a UTF-8 mark are read and saved correctly |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | Single settings are stored in one step, a crash costs no profiles |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | Accented characters in the settings file no longer prevent saving |
| <picture><img src="https://img.shields.io/badge/Sensors-06B6D4?style=flat-square" alt="Sensors"></picture> | Saved reports contain current sensor values, also after switching GPUs |
| <picture><img src="https://img.shields.io/badge/Sensors-06B6D4?style=flat-square" alt="Sensors"></picture> | The tray icon also recognizes offsets from the “Advanced” dialog |
| <picture><img src="https://img.shields.io/badge/Sensors-06B6D4?style=flat-square" alt="Sensors"></picture> | No old clock remains after a failed measurement |
| <picture><img src="https://img.shields.io/badge/Reports-64748B?style=flat-square" alt="Reports"></picture> | Reports on slow drives no longer hold up the service |
| <picture><img src="https://img.shields.io/badge/Reports-64748B?style=flat-square" alt="Reports"></picture> | A report to a slow folder no longer holds up other windows |
| <picture><img src="https://img.shields.io/badge/Reports-64748B?style=flat-square" alt="Reports"></picture> | The self-test rates Pascal and Turing cards correctly |
| <picture><img src="https://img.shields.io/badge/Log-64748B?style=flat-square" alt="Log"></picture> | A disabled log stays off after a read error |
| <picture><img src="https://img.shields.io/badge/Log-64748B?style=flat-square" alt="Log"></picture> | A crash no longer writes user folders to the log |
| <picture><img src="https://img.shields.io/badge/Log-64748B?style=flat-square" alt="Log"></picture> | A crash of the terminal interface leaves a report |
| <picture><img src="https://img.shields.io/badge/Command_line-475569?style=flat-square" alt="Command line"></picture> | Unknown switches are reported instead of ignored |
| <picture><img src="https://img.shields.io/badge/Command_line-475569?style=flat-square" alt="Command line"></picture> | Umlauts in paths show correctly in the console |
| <picture><img src="https://img.shields.io/badge/Command_line-475569?style=flat-square" alt="Command line"></picture> | An empty slot is refused instead of being replaced by another profile |
| <picture><img src="https://img.shields.io/badge/Command_line-475569?style=flat-square" alt="Command line"></picture> | Contradictory options and options without effect are refused |
| <picture><img src="https://img.shields.io/badge/Command_line-475569?style=flat-square" alt="Command line"></picture> | The GPU offset and excluded curve points no longer delete each other |
| <picture><img src="https://img.shields.io/badge/Command_line-475569?style=flat-square" alt="Command line"></picture> | “--reset” together with single values also resets the power limit |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Setup gets through even if Windows restarts the service in between |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Setup retries the replacement if the service has just ended |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Start at logon follows a changed install folder |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Leftover setup folders are removed |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | A recovery that became due is caught up after a failed update |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | An update keeps only settings that are really applied, not a clock lock that is merely ticked |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | A failed update is reported together with its reason |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Setup checks itself before windows are closed and opens them again afterwards |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | A power cut during an update no longer leaves a mixed installation |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Updates are found even when the last version is more than 30 days old |
| <picture><img src="https://img.shields.io/badge/Interface-22C55E?style=flat-square" alt="Interface"></picture> | Drop-down lists are dark like the rest, input fields have a frame and centred text |
| <picture><img src="https://img.shields.io/badge/Interface-22C55E?style=flat-square" alt="Interface"></picture> | The numbers on the curve are larger, a tall window gives the curve more room |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | Reset follows the administrator's rule for choosing the GPU |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | The protected-folder check also recognises mapped drives and admin accounts without elevation |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | The command shown for protecting a folder now really fixes the problem |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | The logon task is created without a temporary file |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | Control characters in foreign profile names never reach the terminal |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | The GPU offset no longer counts twice after a lock is released |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | An Apply with reset is no longer refused because of the old curve |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | If the card is not ready after waking, automatic restore stays active |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | A refused Apply no longer deletes the saved settings |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | An open failure on one card is not lost through a second card |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Two windows for different cards no longer disturb each other |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | After a refused Apply the fan stays with its previous owner |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Switching profiles puts the old profile's extra clock offsets back |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | If an Apply fails, the new GPU offset is taken back too |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Cards without clock limits restore the old values after an error |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | A swapped card is recognized even after a status check |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | A profile without a power limit leaves the card's limit alone |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | After an error, clock offsets are taken back on cards without a clock lock too |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Exactly saved profiles can be edited and saved in the terminal |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | An invalid fan curve is reported instead of silently replaced |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Settings files in UTF-16 format survive saving |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Saving to another file no longer changes the startup profile |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Saving with sudo keeps the file with its user |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Alt keys no longer swallow the next input |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | A lock in the terminal no longer deletes captured curve points |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Alt+arrow no longer ends the program |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Settings folders created with sudo belong to the user |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Small and wide windows show all curve points, profiles and notes |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | The generated unit file accepts special characters in paths |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | No false “HARDWARE OVERRIDDEN” with excluded points, a cooler card or an exact power limit |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | The terminal interface shows the value that is really written |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Saving also works below folders you may enter but not list |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | When the driver refuses the fan, the daemon keeps trying until the fan is safe |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | When the GPU was not ready at boot, the startup settings are applied as soon as it is |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | A short read error after a crash no longer leaves the fan unnoticed |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | A startup setting that cannot be read is called that instead of “none” |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | When a change fails, the clock limit stays in place until everything is rolled back |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Startup settings with their own clock offset are applied even when the GPU is ready late |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | The prebuilt Arch package unpacks the right folder again |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | Package and setup script no longer hide each other, a note tells how to switch |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | “apt purge” removes the settings too, a reinstall sets up the group again |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | An account named with GREENCURVE_USER is used, or none |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | Uninstalling deletes nothing while the service is still running |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | The launcher of the setup script has an icon again |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | Switching from the setup script to the package also names the standby service |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | Update and removal say what really runs and what stays on the card |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | “--service-remove” no longer touches a package installation |
| <picture><img src="https://img.shields.io/badge/Linux_packages-B45309?style=flat-square" alt="Linux packages"></picture> | An edited or masked service file no longer counts as a foreign installation |

</details>

### Compatibility notes

- Configuration and profiles stay compatible. Update app and service together.
- Importing a profile that does not name its origin asks for the memory clock unit.
- **Linux:** `--save-config` with a custom `--config` no longer changes a startup profile; use `--startup-profile N` for that.
- **Linux:** do not combine package and setup script. Remove the script installation once, the settings stay.

### Downloads and verification

- **Windows:** run the setup, or use `.7z` for a portable copy.
- **Linux:** install the package for your distribution, or extract `.tar.xz` and run `greencurve-setup.sh`.
- **Verification:** compare with the `.sha256` files. The release is built locally, without build attestation; the rpm packages are unsigned.

**Full changelog:** [0.35.0...1.0.0](https://github.com/Hiarni/Green-Curve/compare/0.35.0...1.0.0)

## 0.35.0

Reliability and security fixes for the background service, setup, the updater and the Linux daemon.

- **Updates:** the update check now uses this repository, with its own signing key. Installed copies up to 0.34.0 still ask the original project: run this version's setup once to switch.
- **More reliable service:** after a driver fault, a refused Apply or a failed update, the card and fans stay in a clean state.
- **Sturdier setup:** it waits for a busy program or stops cleanly instead of installing halfway.
- **More security:** programs get only the rights they need from the background service, and it changes files in user folders only with that user's rights.
- **Linux startup profile:** captured and imported profiles also apply at startup.

<details>
<summary><picture><img align="absmiddle" src="https://cdn.jsdelivr.net/gh/Hiarni/Green-Curve@main/docs/badges/fix-en-45.svg" alt="45 bug fixes – Show list"></picture></summary>

<br>

| Area | What is better now |
|:--|:--|
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | If the driver refuses to take the fan back after a failed Apply, it runs at 100% instead of its last manual speed |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | A running fan curve keeps regulating when an Apply stops before changing anything; during an update the fan runs at 100% if the driver does not take it |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | The fan warning is no longer cut off by long error messages |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | A refused fan handover during an update forces 100% even without a reported fan mode; no cooling alarm without a controllable fan |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | After a driver fault the fan no longer stays at its last manual speed when the service cannot restart cleanly |
| <picture><img src="https://img.shields.io/badge/Fan-0EA5E9?style=flat-square" alt="Fan"></picture> | Locked fan fields are no longer briefly enabled |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | After switching, the curve points and limits of the chosen GPU are used |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | A waiting Reset is no longer dropped when switching GPUs |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | A waiting Apply survives the automatic GPU selection |
| <picture><img src="https://img.shields.io/badge/GPUs-10B981?style=flat-square" alt="GPUs"></picture> | Limits of another GPU no longer apply after a driver fault |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | No failure is reported when the driver accepted the curve only point by point |
| <picture><img src="https://img.shields.io/badge/Apply-F59E0B?style=flat-square" alt="Apply"></picture> | Apply and Reset work again after a failed driver recovery |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Very large sections of other profiles are kept completely when saving |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | A lock point outside the curve is refused instead of moved |
| <picture><img src="https://img.shields.io/badge/Profiles-8B5CF6?style=flat-square" alt="Profiles"></picture> | Publishing a profile no longer costs all shared profiles at the next service start |
| <picture><img src="https://img.shields.io/badge/Window-EC4899?style=flat-square" alt="Window"></picture> | Opening from the tray shows the current GPU state |
| <picture><img src="https://img.shields.io/badge/Window-EC4899?style=flat-square" alt="Window"></picture> | A mismatching or refusing service is named instead of waiting forever |
| <picture><img src="https://img.shields.io/badge/Window-EC4899?style=flat-square" alt="Window"></picture> | Refreshes missed behind a dialog are caught up |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | A client that connects and leaves at once no longer costs a connection slot |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | A failed registration releases its folder, and a manual start type stays manual |
| <picture><img src="https://img.shields.io/badge/Service-14B8A6?style=flat-square" alt="Service"></picture> | The service no longer waits endlessly while another program locks the configuration |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | Programs only get the rights they need on the service connection |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | A logon in the background no longer replaces the pending profile of the active user |
| <picture><img src="https://img.shields.io/badge/Security-EF4444?style=flat-square" alt="Security"></picture> | The service changes files in a user's folder only with that user's rights |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Update settings are saved in one step and failures are reported |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | A month without a successful check is reported, portable copies no longer update a separate installation |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Updates work without TLS 1.3, failed downloads are retried soon |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | A saved update setting is no longer reported as failed |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Settings kept for a failed update no longer come back later |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | After an update only the restore writes, and its failure is reported |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Install no longer freezes the window and warns about unapplied changes; the checkbox shows the real state |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | A completed update is no longer reported as failed |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Windows opened during an update no longer break it, and a downloaded package is kept |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Setup messages stay readable for any folder name |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Wrong arguments in silent mode answer without a window |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Setup waits for a busy program or stops cleanly and keeps the old version intact |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | A double-click no longer starts setup unseen, and signing out waits for setup |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Refused connections no longer flood the log; a full system no longer drives the service to 100% CPU |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Unreadable state files are kept instead of deleted, leftovers of interrupted writes are removed |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Service removal reports leftovers, a reinstall starts even after crashes of the old version |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Removing the service no longer reports success when systemd does not answer |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | An interrupted save of the update settings no longer costs the shared profiles |
| <picture><img src="https://img.shields.io/badge/Settings-64748B?style=flat-square" alt="Settings"></picture> | Backup tools no longer skip configuration and exported profiles |
| <picture><img src="https://img.shields.io/badge/Log-64748B?style=flat-square" alt="Log"></picture> | The log file can be deleted once logging is off |
| <picture><img src="https://img.shields.io/badge/Docs-64748B?style=flat-square" alt="Docs"></picture> | The readme comes in German and English in archives and packages |

</details>

### Compatibility notes

Existing configuration and profiles remain compatible. Update the app and the service together: a portable copy up to 0.34.0 can no longer connect to the new service without administrator rights.

### Downloads and verification

- **Windows:** run the setup, or use `.7z` for a portable copy.
- **Linux:** install the package for your distribution, or extract `.tar.xz` and run `greencurve-setup.sh`.
- **Verification:** compare with the `.sha256` files. The release is built locally, without build attestation; the rpm packages are unsigned.

**Full changelog:** [0.34.0...0.35.0](https://github.com/Hiarni/Green-Curve/compare/0.34.0...0.35.0)

## 0.34.0

Flat-tail locks now say which clocks work instead of leaving you to guess, and Linux TUI profile switching is explicit: select, load, apply, down to very small terminals.

### New

- **Linux TUI mini view:** terminals below 72x24 (down to 40x8) show GPU state and sensors and can select, load and apply a profile.

### Improved

- **Lock clock guidance:** a lock that cannot apply names the working clock range and offers to set one, or switch to Pin; suggestions keep room for temperature drift and Apply warns at a limit.
- **Curve points beyond the offset limit:** the error now names each such point with the clock that works there, and Apply offers to move them (with or without a lock).
- **Offers on a tuned curve:** when a profile is already applied, Apply now offers estimated working clocks (or Pin when no flat tail fits), or applies as asked; a service-side lock refusal also offers the fix directly.
- **Lock tooltips:** hovering a lock checkbox shows the clocks that point can be flattened or pinned at.
- **Quieter Linux daemon log:** an open TUI no longer writes two journal lines per second; repeated client connections are summarized every 10 minutes.

### Fixed

- **Low-clock flat tails:** Green Curve learns how far the driver really lowers the curve and refuses an impossible flat tail before changing anything, instead of applying and rolling back.
- **Flat-tail error messages:** a failed lock reports clocks in MHz against the real stock clock instead of misleading kHz offsets.
- **Linux TUI profile switching:** loading the profile the GPU already runs no longer says the values differ or enables Apply.
- **Linux TUI in tiny terminals:** keys no longer load, save or apply while the screen only asks for a larger window.
- **Linux TUI unsaved-edit prompt:** switching away from a loaded profile only asks when it was actually edited, and the status line says a loaded profile is not applied yet.

### Changed

- **Linux TUI slot arrows:** the arrows and `[` `]` only select a saved slot; `L` loads it and `G` applies it. Both are buttons at every size, and the footer names the slot in the editor.
- **Linux TUI Save:** asks before replacing a saved slot other than the one in the editor.

### Compatibility notes

Existing configuration and profiles remain compatible. App and background service (Linux daemon) move to protocol v41; update them together.

### Downloads and verification

- **Windows:** use the setup installer to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the package for your distribution, or extract `.tar.xz` and run `greencurve-setup.sh`.
- **Verification:** packages include SHA-256 files and [GitHub build attestations](https://github.com/aufkrawall/green-curve/attestations); verify with `gh attestation verify <artifact> --repo aufkrawall/green-curve`.

**Full changelog:** [0.33.0...0.34.0](https://github.com/aufkrawall/green-curve/compare/0.33.0...0.34.0)

## 0.33.0

Live sensors and quick profile switching while tuning, Linux readback warnings that are accurate on hard pins and on notebooks without power or fan control, and a maximized TUI that is clickable everywhere.

### New

- **Live sensors:** clocks, temperature, power, fan and an estimated core voltage stay visible while editing (Windows graph header, Linux TUI header; toggleable), and `--dump-live`/`--json-live` include them.
- **Quick profile switching in the Linux TUI:** `<` and `>` beside the slot in the footer (or the `[` and `]` keys) load the previous or next saved profile in one step.

### Improved

- **Linux readback warnings name the domain:** the TUI header and the live dump now say which settings are partial or overridden.

### Fixed

- **Windows power limit changes on an applied profile:** changing only the power limit no longer reapplies the whole curve or nudges the lock to the live boost clock, so the tray keeps the profile ticked.
- **Windows Apply after loading a profile:** Apply applies the loaded slot when it is not exactly what is running; a true no-change is reported on the status line instead of an error dialog.
- **Linux hard pin status:** the TUI and live dump no longer report "HW OVERRIDDEN" when the GPU's temperature changes after a hard-pinned profile is applied.
- **Linux notebooks without power or fan control:** applying a saved profile no longer leaves the TUI showing "READBACK PARTIAL".
- **Linux TUI in a maximized window:** buttons next to the VF and fan graphs click where they are drawn again, also in terminals that render graph characters with a fallback font.

### Compatibility notes

Existing configuration and profiles remain compatible. App and background service (Linux daemon) move to protocol v40; update them together.

### Downloads and verification

- **Windows:** use the setup installer to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the package for your distribution, or extract `.tar.xz` and run `greencurve-setup.sh`.
- **Verification:** packages include SHA-256 files and [GitHub build attestations](https://github.com/aufkrawall/green-curve/attestations); verify with `gh attestation verify <artifact> --repo aufkrawall/green-curve`.

**Full changelog:** [0.32.0...0.33.0](https://github.com/aufkrawall/green-curve/compare/0.32.0...0.33.0)

## 0.32.0

Profiles can be captured, checked and moved between platforms; curves, cooling and Linux recovery are safer.

### New

- **Profile capture:** save the GPU's current curve, locks and memory as a profile.
- **Profile transfer:** move slots between Windows and Linux or import older configurations, without a GPU.
- **Profile checks:** preview profiles and curve adjustments without touching the GPU.
- **Low-voltage points:** edit curve points below 700 mV.
- **Fan stall protection:** custom cooling hands the fan back when a confirmed RPM reading drops to zero.
- **CMP cards:** experimental modified-driver support.
- **Dialog copying:** Ctrl+C copies message text.
- **Linux packages:** signed RPM, Debian/Ubuntu and Arch packages with distribution-tagged names.

### Improved

- **Curve safety:** clearer conflicts and stronger clock-transition protection.
- **External changes:** curves flattened elsewhere are kept; the window refreshes on activation.
- **Profile matching:** exact values are stored and the active profile is recognized reliably.
- **Linux switching:** flattened and locked curves are verified; curve-only edits keep memory.
- **Laptop GPUs:** system-managed fans and power limits are accepted.
- **Idle disk activity:** Windows background monitoring no longer polls configuration on every tick.

### Fixed

- **Deep undervolting:** per-point undervolts may exceed narrow global limits.
- **Partial profiles:** omitted controls stay untouched, including at logon and after upgrade.
- **Cooling handback:** Reset, shutdown and failed Linux starts reliably return every fan to Auto.
- **Fan curves:** survive profile switches, standby and wake errors without stale active attribution.
- **Reset:** restores memory/power changed elsewhere and works on fanless GPUs.
- **Linux recovery:** the daemon survives an NVIDIA driver that starts late or loses its session.
- **Linux startup and upgrades:** duplicate daemons are prevented and failed upgrades roll back.
- **Scoped curves:** unrelated offsets, locked tails and read-only points survive Reset and rollback.
- **External offsets:** live core offsets are detected immediately on startup before any Apply.
- **Profile capture:** level stock tops and uniform core offsets stay exact curves.
- **Profile files:** keep scope and bindings and never overwrite without confirmation.
- **Curve editing:** no preview spikes; typed values and drafts are kept.
- **Memory changes:** keep the curve, and fractional offsets restore exactly.
- **Invalid requests:** unavailable points, locks and out-of-range targets are refused clearly.
- **Multi-GPU:** views and writes switch together; ambiguous GPU bindings are refused.
- **Windows text:** °C and Unicode display correctly in non-Western locales.
- **Probe reports:** `--probe` writes to the user data folder by default.
- **Tray:** no crash when minimizing after profile actions.
- **Installer:** recovers from locked temporary files.

### Compatibility notes

Profiles remain compatible. Update the app and service together. After downgrading to 0.31.0, re-apply your profile once.

### Downloads and verification

- **Windows:** use the setup installer to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the package for your distribution, or extract `.tar.xz` and run `greencurve-setup.sh`.
- **Verification:** packages include SHA-256 files and [GitHub build attestations](https://github.com/aufkrawall/green-curve/attestations); verify with `gh attestation verify <artifact> --repo aufkrawall/green-curve`.

**Full changelog:** [0.31.0...0.32.0](https://github.com/aufkrawall/green-curve/compare/0.31.0...0.32.0)

## 0.31.0

GPU selection, fan control and recovery improve across hardware changes and failures.

### Improved

- **Linux GPU identity:** saved settings follow the same physical GPU across PCI bus changes, including among identical cards.
- **Profiles across GPUs:** advanced clock settings a GPU does not offer are skipped instead of failing the whole profile.
- **Windows dumps:** notices explain successful driver recovery; documentation clarifies local crash capture.
- **Clock-domain diagnostics:** Windows and Linux can capture advanced-domain descriptions, raw responses and measurements, including unrecognized layouts, without changing GPU settings.

### Fixed

- **Pascal curves:** GTX 10-series curve frequencies and edits use the correct clock units; Linux curve reads no longer fail validation.
- **Linux probe:** power, clock and fan queries work; probe and self-test show the voltage/frequency table layout.
- **Windows multi-GPU systems:** fan, power and clock changes stay on the selected GPU; the power-limit fallback no longer changes other GPUs.
- **Windows failed Apply:** memory, power and fan changes are recovered and reported; unverified ones require Reset before unrelated settings apply.
- **Windows power limit:** a change counts only once the driver reports the requested limit.
- **Clock safety:** unsafe curve raises are refused before any write, with recovery attempted on failure.
- **Voltage/frequency grid:** curve points remain visible as GPU temperature changes.
- **GPU selection:** adding or disabling unrelated devices no longer hides the GPU, and failed saved-location updates retry automatically.
- **Fan control verification:** a conflicting driver target still fails a fan-speed write.
- **Linux late driver start:** clients can reconnect, and explicit Refresh requests are accepted to find a GPU whose driver loaded after the service.
- **Linux fan recovery:** after a crash, failed operation or failed handback, a manual fan is returned to the driver on the GPU that had it.
- **Linux failed operations:** unconfirmed settings stay uncertain instead of being replayed, and automatic restore rechecks before writing.
- **Linux fan curves:** curve tracking starts reliably and cannot be overwritten by a stale poll.
- **Linux GPU replacement:** another model no longer receives the previous card's boot settings.
- **Linux GPU selector:** cycling reaches GPUs that first require Reset.
- **Linux output folders:** privileged saves accept trusted redirected system directories.

### Compatibility notes

Existing configuration and profiles remain compatible. Identical GPUs without a recorded physical identity may still need selection after a bus move. Legacy Linux fan recovery with multiple GPUs may require selecting the GPU and running Reset.

### Downloads and verification

- **Windows:** use the setup installer to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the Arch package, or extract `.tar.xz` and run `greencurve-setup.sh`.
- **Verification:** packages include SHA-256 files and [GitHub build attestations](https://github.com/aufkrawall/green-curve/attestations); verify with `gh attestation verify <artifact> --repo aufkrawall/green-curve`.

**Full changelog:** [0.30.0...0.31.0](https://github.com/aufkrawall/green-curve/compare/0.30.0...0.31.0)

## 0.30.0

Driver-update recovery, diagnostic privacy and local protections improve while existing installations and GPU support remain compatible.

### New

- **Crash dump notice:** when the background service has crash dumps, `greencurve_service_crash_dumps.txt` in your Green Curve folder says where they are and how to copy them.

### Improved

- **Support logs:** Personal paths, including Linux root entries and folders with spaces, are redacted consistently while command results stay readable.
- **Driver and update details in logs:** the debug log names the graphics driver version behind each automatic restore and notes when Green Curve was installed or updated.
- **Automatic restore notices:** Green Curve now also says when a profile was not restored because the graphics driver restarted soon after it was applied, or restarted repeatedly.

### Fixed

- **Driver updates:** the background service no longer crashes while the graphics driver is updated or restarted, so your active profile is restored afterwards instead of the GPU being left at stock.
- **GPU reconnecting:** the status no longer stays on "GPU reconnecting" after a driver recovery that was not allowed to restore the profile.
- **Driver updates without a fan curve:** your profile is now restored after a driver update even when no fan curve is running and the Green Curve window is closed.
- **Driver updates soon after applying:** a profile applied less than 10 minutes before a driver update is now restored too; a driver crash in that window still pauses automatic restore.
- **Driver recovery restart:** overlapping service restarts preserve the saved state needed to restore your profile.

### Security

- **Windows setup:** Improved protection when running setup or portable helpers from Downloads and shared folders.
- **Desktop shortcuts:** Safer shortcut creation and removal preserve support for redirected desktop folders.
- **Setup folder warning:** the suggested administrator command keeps folder names with `$` or backticks intact, so it can no longer act on a different folder.
- **Linux service:** a slow or unresponsive client no longer holds up other clients.

### Compatibility notes

Existing installation paths, service-location choices, GPU support and update settings are retained.

### Downloads and verification

- **Windows:** use the setup installer to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the Arch package, or extract `.tar.xz` and run `greencurve-setup.sh`.
- **Verification:** packages include SHA-256 files and [GitHub build attestations](https://github.com/aufkrawall/green-curve/attestations); verify with `gh attestation verify <artifact> --repo aufkrawall/green-curve`.

**Full changelog:** [0.29.0...0.30.0](https://github.com/aufkrawall/green-curve/compare/0.29.0...0.30.0)

## 0.29.0

Apply reliability, diagnostics and the in-app updater's local protections improve in this release.

### Improved

- **Automatic apply failures:** when a profile fails to apply automatically at logon, after standby or after a driver restart, Green Curve now says so in the window and the tray (on Linux in the TUI and `status`), with the cause and a prompt to press Apply.
- **Crash diagnostics:** installing the background service now also enables Windows crash dumps for Green Curve, so crashes that bypass its own crash handler still leave a dump for diagnosis.
- **Debug log:** routine background activity, including fan-curve speed steps under load, is now summarized every 10 minutes, so the log keeps weeks of history instead of about two days; set `GREEN_CURVE_DEBUG=verbose` for full per-tick detail.

### Fixed

- **Logon profile:** a profile with a selective GPU offset and an undervolt lock no longer fails to apply at logon on a cold GPU, which previously left the GPU at stock and paused automatic restore.
- **In-app update:** an update refused because its signed metadata expired no longer closes your Green Curve window first.
- **CLI log:** signing in no longer erases the earlier entries of `greencurve_cli_log.txt`, including the record of a failed logon handoff.
- **GTX 10 to RTX 40 series profiles:** curve points saved from a uniform GPU offset are now set by measuring how far the offset already moved each point, and repeated curve applies retain that measurement so the offset is never counted twice.
- **CLI dump:** `--dump` no longer fails with "error 5"; it now writes the VF curve to `greencurve_vf_dump.txt` beside the CLI log.
- **RTX 50 series lock validation:** a lock is no longer wrongly refused, or wrongly accepted, because a saved curve point's base moved since the profile was saved.
- **Apply summary:** the "N of M boost points matched" note and the warning level now reflect the final curve after correction.
- **Apply validation:** an out-of-range GPU offset is refused before any reset or offset write, and sparse curve applies that keep an existing offset now follow its real NVML or VF route.
- **Restore notices:** when a safety pause has no recorded automatic-apply cause, Green Curve now says automation is paused rather than falsely claiming an automatic apply failed.
- **RTX 50 series stored lock:** applying from the editor with an inherited lock now places the lock where the saved point really runs today.
- **Linux:** curve and lock applies clear a GPU offset left by an earlier offset-only apply and refuse unexpected changes to the curve's points.

### Security

- **Machine-wide folders:** the service now uses its folders under ProgramData only when it can prove it created them, and otherwise moves them aside and creates fresh ones.
- **Update install:** the installer now runs from a fresh, administrators-only folder holding only the verified copy, checked again right before launch.

### Compatibility notes

- Existing configuration and profiles remain fully compatible.
- App and background service move to protocol v29. They update together, so this needs nothing from you.

### Downloads and verification

- **Windows:** use `setup.exe` to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the Arch package, or extract `.tar.xz` and run `greencurve-setup.sh`.
- Packages include SHA-256 files and GitHub build attestations:
  [![Attestation](https://img.shields.io/badge/GitHub-Attestation_Verified-brightgreen?logo=github)](https://github.com/aufkrawall/green-curve/attestations)

  Verify with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.28...0.29.0](https://github.com/aufkrawall/green-curve/compare/0.28...0.29.0)

## 0.28

Security, updater resilience, and background service hardening improve in this release.

### New

- **Release simulation:** developers can now simulate multi-hop in-app updater runs on a test repository before public release.

### Improved

- **Settings restoration:** updates installed through background services now delegate settings transfer to the active desktop session, preventing lost profiles or unapplied clocks after an upgrade.
- **Upgrade recovery:** interrupted or cancelled installations now clean up stale temporary files automatically, avoiding wedged future upgrades or rollbacks.
- **Service admission:** the background service and Linux daemon now meter client connections per account, preventing resource starvation and lock contention.
- **Clock diagnostics:** update check failures now clearly distinguish expired update manifests from local system clock desynchronization.
- **Profile reload:** background configuration proof checks no longer latch transient read errors permanently, allowing dynamic recovery without a service restart.

### Security

- **Update freshness checks:** update checks now verify cryptographic freshness envelopes to protect clients against replay or freeze attacks.
- **Update origin validation:** the installer requires verified updater origin parameters before skipping redundant settings capture.
- **Staging folder ownership:** update cache and staging directories enforce administrative ownership checks before running downloaded installers.
- **Release provenance:** update manifest signing requires verified build workflow provenance before manifests can be published.

### Compatibility notes

- Existing configuration and profiles remain fully compatible.

### Downloads and verification

- **Windows:** use `setup.exe` to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the Arch package, or extract `.tar.xz` and run `greencurve-setup.sh`.
- Packages include SHA-256 files and GitHub build attestations:
  [![Attestation](https://img.shields.io/badge/GitHub-Attestation_Verified-brightgreen?logo=github)](https://github.com/aufkrawall/green-curve/attestations)

  Verify with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.27.0...0.28](https://github.com/aufkrawall/green-curve/compare/0.27.0...0.28)

## 0.27.0

Setup, crash recovery, and Apply reliability improve in this release.

### New

- **Custom install paths:** setup now supports installation paths across any drive. Custom locations are allowed with fewer restrictions, prompting for security acknowledgment if a chosen path has weak permissions.
- **Dual compiler builds:** running `build.py` locally on Windows now builds both MSVC-ABI and release toolchain artifacts in separate folders (does not affect release packages).

### Improved

- **Antivirus heuristics:** Windows binaries now omit several patterns that contribute to false alarms. Heuristic detections remain possible, and exclusions may still be needed.
- **MSVC optimization:** binaries built with the Visual Studio toolchain now use link-time optimization and omit a debugger-detection import (local and CI builds only).
- **Service management:** service install and removal failures now explain why they failed.
- **Update warnings:** updates now warn if applied settings could not be saved for restoration.
- **GPU telemetry:** the selected GPU now supplies its own memory offset reading.
- **Uninstaller footprint:** uninstaller is now smaller and named `greencurve-uninstall.exe`.

### Fixed

- **Pascal GPUs:** profile switching and curve limits no longer fail due to unsupported hardware clock locks.
- **Power limit:** changing only the power limit no longer resets other GPU settings.
- **Apply reliability:** slow applies under load no longer end with an unknown outcome.
- **Stock reset:** reset no longer reports success while a clock lock may remain.
- **Curve validation:** profiles with a lock below an earlier curve point are refused before anything changes.
- **Auto-profile matching:** rules with non-English characters keep matching after a restart.
- **Auto-profile retry:** a failing automatic profile switch now backs off instead of retrying every second.
- **Linux fans:** daemon now holds a fixed fan speed when the driver takes the fan back.
- **Crash recovery:** a crashed service now returns custom fans to driver control (and returns the GPU to stock on Windows).
- **Service watchdog:** a service stuck in the GPU driver now restarts itself.
- **Fan control:** repeated hardware errors no longer hang the service.
- **Update safety:** custom fans return to driver control during updates.
- **Service lifecycle:** slow service starts and stops are no longer mistaken for failures.
- **Driver recovery:** more driver-update crashes are now recovered, including on Windows on Arm.
- **System tray:** icon and tooltip now keep the applied profile's name.
- **Upgrade rollback:** a failed upgrade now restores the previous installation.
- **Install rollback:** a failed fresh install now removes the folder it created.
- **Move cleanup:** moving an installation now removes its old folder when empty.
- **In-place upgrades:** now remove the legacy `uninstall.exe` left behind by older versions.

### Compatibility notes

- Existing installations update in place without prompting, even when in a custom folder.
- Protected Windows locations and folders holding other files are refused.
- Existing installs in a now-refused folder keep working until moved or reinstalled.
- FAT/exFAT and network folders work with a warning.
- Registering the background service from a portable archive (.7z / .tar.xz) requires an elevated terminal; setup.exe prompts for elevation automatically.
- Uninstalling removes the program folder at the next restart.

### Downloads and verification

- **Windows:** use `setup.exe` to install or upgrade, or `.7z` for a portable copy.
- **Linux:** install the Arch package, or extract `.tar.xz` and run `greencurve-setup.sh`.
- Packages include SHA-256 files and GitHub build attestations:
  [![Attestation](https://img.shields.io/badge/GitHub-Attestation_Verified-brightgreen?logo=github)](https://github.com/aufkrawall/green-curve/attestations)

  Verify with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.26.0...0.27.0](https://github.com/aufkrawall/green-curve/compare/0.26.0...0.27.0)

## 0.26.0

A reliability release: hardening around Apply, plus fixes from a full code audit.

**Updating is recommended.** These changes proactively harden against edge cases
identified during the audit — a failed Apply, the background service restarting
mid-write, or a card left on settings neither profile asked for.

### Fixes & Hardening

- **Profile switches under 3D load no longer fail or take the driver down.**
- **A profile switch can no longer briefly run the card above both profiles.**
  It stays capped at the lower of the two limits throughout.
- **A failed Apply no longer reports success, and now rolls back.**
- **Verification no longer passes a curve it never checked.**
- **Reset to stock no longer hides failures, or clears XBAR and MSVDD offsets it
  does not own.**
- **Hand-edited curve points keep their meaning when you save and reload.**
- **Linux: upgrading no longer makes the daemon forget its settings and start-up
  policy.**
- **Windows: CLI commands now print to your terminal.** Every one of them,
  `--help` included, previously printed nothing at all.
- **The debug log no longer contains your Windows account name.**
- **Machine-wide update settings now require an administrator.**
- **The high-overclock warning now covers XBAR voltage**, at +25 mV and up.
- **Smaller:** uniform fan-curve validation; Linux `--probe` now agrees with the
  daemon; generated Linux `.desktop` and systemd files handle unusual paths;
  mistyped commands report an error instead of failing silently.

### Compatibility notes

- Existing configuration and profiles remain fully compatible.
- A profile written by 0.26.0 and opened by an older version reads as plain
  frequencies — what that version would have done with it anyway.
- App and background service move to protocol v27. They update together, so this
  needs nothing from you.

### Downloads and verification

- **Windows:** use the `setup.exe` for a normal install or upgrade; use the
  `.7z` archive for a portable copy.
- **Linux:** use the ready-to-install Arch Linux `.pkg.tar.zst` on pacman-based
  systems, or extract the `.tar.xz` archive and run `greencurve-setup.sh`.
- Every program package has a matching SHA-256 file and a GitHub
  build-provenance attestation. Verify an artifact with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.25.2...0.26.0](https://github.com/aufkrawall/green-curve/compare/0.25.2...0.26.0)

## 0.25.2

Green Curve 0.25.2 is a reliability and hardening release, featuring
a transition clock ceiling during Apply to prevent profile-switch driver
resets under load, asynchronous log routing across Windows user sessions,
full Linux TUI support for surfaceless/laptop GPU reset, role-derived transport
deadlines on both platforms, and build pipeline enhancements.

### Fixes & Hardening

- **Transition clock ceiling during Apply (F-APPLY-CEILING).** An Apply operation
  raising the VF curve now arms the request's own lock target as a transition
  clock clamp before the first clock-affecting write and reset-to-stock baseline,
  holding the GPU capped across intermediate curve writes until the final lock
  step completes. This eliminates transient high-clock spikes and driver TDRs
  when switching to higher or pinned profiles under 3D load. Also adds an
  apply-clock witness sampling live GPU clock and load across transitions.
- **Cross-session log isolation (F-LOG-ASYNC).** Debug log records are now
  bound to their destination route generation upon enqueue. Session transitions
  advance the route generation and update the target path under thread-safe
  synchronization, preventing records queued during high I/O latency from
  spilling into a different user's profile. File path mutation and log draining
  are decoupled, eliminating data races on session switches.
- **Linux TUI Reset on surfaceless/laptop and non-Blackwell GPUs (F-POWER-RESET).**
  Aligned the terminal UI's preflight check with backend mutation policy: Reset
  now requires only core mutation domains (clocks, VF curve, locks, and fan).
  Power and advanced clock domains (XBAR, SYS_CLK, VIDEO_CLK) are optional,
  enabling Reset on mobile GPUs lacking power surfaces and discrete GPUs without
  auxiliary clock domains.
- **Linux Unix-socket request deadlines (F-DAEMON-DEADLINE).** Replaced
  monolithic socket timeouts with role-derived budgets under compile-time static
  assertions. Operation-result recovery queries now carry mutation-class
  budgets, eliminating false-positive "Apply failed" reports on lengthy writes.
- **Windows named-pipe request deadlines (F-PIPE-DEADLINE).** Client deadlines
  are derived from the background service's serialized dispatch, lock acquisition,
  and hardware refresh bounds.
- **Stale-read preservation (F-READ-MISS).** A missed state read from a busy
  service no longer tears down GUI presentation or treats the service as disconnected.
- **In-flight Apply button greying (F-INFLIGHT-APPLY).** The Apply button is
  greyed while hardware writes run, preventing duplicate submissions, while
  Reset remains immediately accessible as an escape hatch.
- **Updates dialog offloading.** Update commands run on detached worker threads
  with main-window message posting, preventing message-loop hangs.
- **Parallel multi-architecture build PDB collision fix.** Architecture-scoped
  scratch PDB naming in `build.py` eliminates parallel link collisions between
  x64 and ARM64 MSVC toolchain jobs.
- **Packaging and documentation templates.** Synchronized Arch Linux `PKGBUILD`,
  `PKGBUILD.bin`, and `README.md` documentation to current release versions.

### Compatibility notes

- Existing configuration and profiles remain fully compatible.
- Both Windows and Linux service transports remain on protocol v25.

### Downloads and verification

- **Windows:** use the `setup.exe` for a normal install or upgrade; use the
  `.7z` archive for a portable copy.
- **Linux:** use the ready-to-install Arch Linux `.pkg.tar.zst` on pacman-based
  systems, or extract the `.tar.xz` archive and run `greencurve-setup.sh`.
- Every program package has a matching SHA-256 file and a GitHub
  build-provenance attestation. Verify an artifact with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.25.1...0.25.2](https://github.com/aufkrawall/green-curve/compare/0.25.1...0.25.2)

## 0.25.1

Green Curve 0.25.1 is a bug-fix release for power-limit handling and Linux
memory-clock-offset profiles after 0.25.0.

### Fixes

- **An unreadable power target is no longer treated as 0%.** Boards whose
  driver answers the power-limit constraints but refuses to report the limit
  itself (reported on an RTX 3060 Laptop GPU) could capture `0`, turn it into a
  silent request to halve the power limit, and then fail every Apply with
  "Power target did not reset". The power surface is now reported as partial,
  the untouched field stays neutral, and Apply, reset and rollback require a
  complete current/default readback pair on both Windows and Linux. A
  non-default power request on such a board still fails loudly and by name.
- **Linux memory-clock offsets now match Windows effective/display
  semantics.** Linux NVML offsets are converted at every boundary and capped at
  +/-3000 display MHz. Profiles and daemon records written before the change
  are converted once from stored effective units to display units, with
  checksum validation before mutation, so a pre-fix +2500 effective is applied
  as the same effective offset instead of being doubled to +5000.
- **Linux profile migration hardened.** Migration loads are read-only, and the
  migration marker parser rejects malformed records instead of guessing.

### Compatibility notes

- Existing profiles remain compatible. Linux profiles written before 0.25.1
  are migrated once on load; Windows profile handling is unchanged.
- The unreadable-power-target fix was driven by a reported 0.25.0 debug log and
  has regression and source-gate coverage, but no live laptop-GPU pass yet.
- No service-protocol or updater-path change since 0.25.0.

### Downloads and verification

- **Windows:** use the `setup.exe` for a normal install or upgrade; use the
  `.7z` archive for a portable copy.
- **Linux:** use the ready-to-install Arch Linux `.pkg.tar.zst` on pacman-based
  systems, or extract the `.tar.xz` archive and run `greencurve-setup.sh`.
- x64 and ARM64 packages are attached below. ARM64 remains compile- and
  binary-inspection-only; Windows x64 and Linux x64 are the hardware-tested
  targets.
- Every program package has a matching SHA-256 file and a GitHub
  build-provenance attestation. Verify an artifact with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.25.0...0.25.1](https://github.com/aufkrawall/green-curve/compare/0.25.0...0.25.1)

## 0.25.0

Green Curve 0.25.0 strengthens release packaging, Windows hardening, update
security, and mixed-apply rollback behavior while extending Blackwell telemetry
and shipping ready-to-install Arch Linux packages.

### Highlights

- **Ready-to-install Arch Linux packages.** Normal builds now produce native
  pacman packages for x86_64 and aarch64 alongside the existing Linux tarballs.
  The package provisions the service/group, desktop integration and icons, and
  its generated metadata is validated against pacman's accepted `.PKGINFO`
  keys before it can ship.
- **Blackwell MSVDD writes and telemetry corrected.** The XBAR MSVDD field is
  now resolved from its actual domain entry rather than the XBAR frequency
  entry, fixing rejected voltage-offset writes on Blackwell. Active XBAR
  voltage plus the applied offset are published on Windows and Linux; the
  service protocol is now v25. The corrected write/readback path was validated
  live on an RTX 5070 and restored to its original state afterwards.
- **Transactional apply rollback is stricter.** Core clock/power, advanced
  clock and fan failures now follow an explicit mixed-apply rollback contract,
  with transaction boundaries and partial-apply reporting kept consistent so a
  rolled-back request cannot be republished as live state.
- **Windows builds are hardened on both supported toolchain paths.** Stable
  GitHub release binaries are cross-compiled on Linux with pinned llvm-mingw
  for x64 and Zig/LLD for ARM64, with verified CFG/CET and PAC/BTI metadata.
  Native Windows builds additionally prefer verified clang-cl/lld-link and the
  MSVC ABI, while retaining a loud, verified llvm-mingw fallback.
- **Updater and service trust paths are harder to subvert.** The update path now
  fails closed when transport security policy cannot be applied, strengthens
  atomic-write and directory-handle pinning against reparse/TOCTOU attacks,
  tightens signature encoding/verification, and fixes named-pipe lifetime and
  cancellation races.
- **Build and diagnostic reliability improved.** Shared Zig-cache poisoning can
  now be detected and repaired safely, Windows pipe/signer regressions are
  covered, invalid clock-probe selectors are rejected, and several static
  analysis findings and self-test defects were fixed.

### Compatibility notes

- **Windows GUI/service protocol is now v25.** Keep the GUI and service from the
  same release together; mixed-version peers intentionally reject one another.
- The direct Arch packages are new in this release. ARM64 remains a compile- and
  binary-inspection-only target; Windows x64 and Linux x64 are the hardware-
  tested targets.
- The Blackwell MSVDD correction changes where the private driver control field
  is written. The corrected path has live RTX 5070 validation with exact
  readback.

### Downloads and verification

- **Windows:** use the `setup.exe` for a normal install or upgrade; use the
  `.7z` archive for a portable copy.
- **Linux:** use the ready-to-install Arch Linux `.pkg.tar.zst` on pacman-based
  systems, or extract the `.tar.xz` archive and run `greencurve-setup.sh`.
- x64 and ARM64 packages are attached below. ARM64 remains compile- and
  binary-inspection-only.
- Every program package has a matching SHA-256 file and a GitHub
  build-provenance attestation. Verify an artifact with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.24.0...0.25.0](https://github.com/aufkrawall/green-curve/compare/0.24.0...0.25.0)

## 0.24.0

Green Curve 0.24.0 brings advanced auxiliary-clock tuning, native zero-RPM
custom fan curves, and a more resilient Windows service.

### Highlights

- **Advanced clocks on Windows and Linux.** The new Advanced Clocks dialog on
  Windows and Advanced tab on Linux can tune XBAR, SYS, and VIDEO clock offsets
  plus XBAR MSVDD voltage, with live readback and full profile support. Controls
  are available only when the installed NVIDIA driver exposes a validated
  interface.
- **Native zero-RPM fan curves.** A custom curve can now hand fan control back
  to NVIDIA below your chosen temperature so supported cards can stop their
  fans at idle, then resume the custom curve above it. The fan start/stop gap
  and ordinary curve-downshift hysteresis are independently adjustable.
- **More resilient Windows service communication.** The service can now handle
  several local requests independently, so one stalled client no longer blocks
  GPU controls. Reconnects and user-session transitions are also more reliable.
- **Safer, bounded diagnostics.** Debug logs are capped automatically, and
  account, session, and path details are recorded as opaque fingerprints rather
  than plain text.
- **Profile, Linux, and update-path fixes.** Advanced-clock settings now
  round-trip through profiles on both platforms, reset and restore paths are more
  consistent, and updater failure recovery is more robust.

### Compatibility notes

- Existing profiles remain compatible. Native zero-RPM mode is opt-in.
- Advanced clocks have been validated on a Windows RTX 5070. Linux
  advanced-clock writes have automated test and build coverage but have not had a
  live-hardware pass.
- Native zero-RPM uses the GPU firmware's automatic fan policy. Whether the
  fans physically stop is board- and firmware-dependent, and the new mode has
  not yet had a live-board validation.

### Downloads and verification

- **Windows:** use the `setup.exe` for a normal install or upgrade; use the
  `.7z` archive for a portable copy.
- **Linux:** extract the `.tar.xz` archive and run the included
  `greencurve-setup.sh`.
- x64 and ARM64 packages are attached below. ARM64 remains compile- and
  binary-inspection-only; Windows x64 and Linux x64 are the hardware-tested
  targets.
- Every program package has a matching SHA-256 file and a GitHub
  build-provenance attestation. Verify an artifact with:

  ```bash
  gh attestation verify <artifact> --repo aufkrawall/green-curve
  ```

**Full changelog:** [0.23.1...0.24.0](https://github.com/aufkrawall/green-curve/compare/0.23.1...0.24.0)
