# Spin & Win — audio trigger and event map

This note connects the 62 loaded FMOD sample handles to the game events that request playback. It is based on the Library copy of `SpinWin.exe`, its call instructions, and the existing callback reconstructions. It is an analysis document only: it does not replace the generated recomp code, call FMOD, or change runtime behavior.

## Playback contract and scope

The common wrapper at `0x00401010` calls `FSOUND_PlaySound(-1, sample)`: ordinary one-shot effects use an automatic channel. The channel-stop wrapper at `0x00401070` is called separately where the game needs to stop an existing loop or replace an active effect.

The sample catalog lists all 62 load calls and all 151 instructions that read one of those sample-handle globals. Those 151 reads converge on 150 distinct playback call instructions because two `X2Bonus` branches share one wrapper call. See [SPINWIN_AUDIO_SAMPLE_CATALOG.md](SPINWIN_AUDIO_SAMPLE_CATALOG.md) for the full address-by-address handle cross-reference.

The descriptions below distinguish three evidence levels:
- **Direct trigger:** the call is immediately preceded by a visible state/phase/hit-test branch in the PE.
- **Callback context:** the sound is inside a known callback/event path, but one or more raw state fields are deliberately left address-named.
- **Unresolved label:** the sample and call site are verified, but the surrounding UI action has not yet been given a semantic name.

## Startup, text entry, common UI and settings

| Sound | Guest call site(s) | Verified trigger |
|---|---|---|
| `BackAmb1.ogg`, `BackAmb2.ogg` | `0x0040326A`, `0x00403275` | Fresh-game/background setup in `sub_004031C0(0)`. Both samples are started into the two ambience-channel globals; the stored background-volume setting at `0x0041F5B8` is applied to those channels. |
| `Intro.ogg` | `0x004099B7` | The high-score/Title entry path in `sub_004099A0`: it stops the two ambience channels, plays the intro sample, stores the returned channel in `0x008EAD00`, and selects the Title label. |
| `MemTableCombo.ogg` | `0x004022E6` | Text-entry completion callback `sub_004022C0`, after the leaderboard insertion attempt. The sound request occurs after the insertion helper returns and the text-entry guard is cleared; it is not conditional on the entry making the top ten. |
| `CountTick.ogg` | `0x00402373` | Text-entry update helper `sub_00402350`: only when text entry is active and the current NUL-terminated name length differs from the previously stored length. It then updates the remembered length and plays one tick. |
| `Click.ogg` | `0x00403A04` | Settings/info-panel control after its UI-object hit/activation helper succeeds and the object's pending-action field is consumed. |
| `CountTick.ogg` | `0x00403CE8` | Settings-panel interaction path after its control hit test succeeds; it requests the click/tick effect and starts the associated menu-opening transition. |
| `MenuClose.ogg` | `0x00403810`, `0x00409851` | The close-progress helper `sub_00403810` and its UI caller. It plays the close sound and writes zero to the supplied progress field. |
| `MenuOpen.ogg` | `0x00403850` | The open-progress helper `sub_00403830`, but only when the supplied progress pointer is valid and its current value passes the original comparison against the open-state constant. It plays the sound and writes the negative opening sentinel. |
| `ButtonFlash.ogg` | `0x0040486F` | A one-shot UI flash when the raw global `0x008EACF8` is zero; the branch then stores the new flash state. The asset and state transition are proven, but the exact visual control label is not. |
| `Wrong2.ogg` | `0x004041B3` | Rejected settings/display-toggle path. The click reaches the option logic, but the active mode or the associated timing/state comparison fails; the code takes the Wrong2 branch instead of the stop/reconfigure path. The raw state is not renamed here. |

The SFX master-volume setting at `0x0041F5B4` is applied through the FMOD master-volume wrapper. The separate background-ambience value at `0x0041F5B8` is applied to the two looping ambience channels. Neither setting is itself one of the 62 sample slots.

## Trial screen and full-board entry sounds

The screen-state dispatcher at `0x0040A600` calls `sub_00407FE0` only when the screen selector `0x008EAC50` equals 1 (the Trial screen). That helper checks raw state `0x008EA72C`:

- If it is zero, the helper reads `FullBoardJingle.ogg` at `0x00407FE9` and calls the alternate `FSOUND_PlaySoundEx` wrapper at `0x00401020` with the original stack arguments `(-1, 200, -1, sample)`; it stores the returned channel at `0x008EAF4C`.
- If it is nonzero, it reads `Success1.ogg` at `0x00408006`, plays it through the ordinary wrapper, and stores that channel at the same address.

There is a second, separate FullBoardJingle request at `0x004078E0`: Game12's event-1 completion path reaches it only when all 16 matching-door state entries have been processed. It marks the enclosing object progress as `500` before playing the jingle. Thus the asset is used both for full-board completion and for one Trial-screen entry branch.

## High-score screen and navigation

| Sound | Guest call site(s) | Verified trigger |
|---|---|---|
| `Click.ogg` | `0x00409BE3` | A valid activated high-score mode action when the three-outcome action field `0x0041F5A0` is not in its no-action state. |
| `Click.ogg` | `0x00409C53` | The three-choice mode-cycle control after its pointer and button-state gates pass. |
| `Click.ogg` | `0x00409D11`, `0x00409DB1` | Successful direct selection of Marathon or Fortune when the selected mode/transition guard requires a mode update. |
| `Tick.ogg` | `0x00409AF4`, `0x00409F20` | Resume/start branches when the signed raw value at `0x0041F5AC` is positive. These branches initialize the Spin path and stop the current background channel. The meaning of `0x0041F5AC` remains unresolved; it is not relabelled as a license or entitlement flag. |
| `CountTick.ogg` | `0x00409AD9`, `0x00409EF8` | The alternative resume/start path when `0x0041F5AC` is zero or negative. It stops the channel at `0x008EAD00` and enters the Trial path. |
| `Wrong2.ogg` | `0x00404A24` | The high-score result-qualification path when `sub_004020B0` rejects the current score/Fortune value for the selected mode. The accepted path instead stops the pending CountLoop channel and continues into the record-entry flow. |
| `Wrong1.ogg` + `CountTick.ogg` | `0x00409B68`, `0x00409B7A` | The activated alternate/new-game control on the saved-session branch. The code clears the saved-session marker, then requests both feedback samples in that order. |
| `CountTick.ogg` | `0x0040A0D0` | Activated exit-to-Title control after its hit test and button-state gate pass. It clears the related screen-transition flag and then requests the Title label. |
| `FlipCard.ogg` | `0x00409F97` | The auxiliary high-score control at local rectangle `(104,398,78,27)`. Once both activation gates pass, the code stops channel `0x008EAD00`, plays FlipCard, calls the guarded 62-sample cleanup helper, and writes the text-state marker. |

For the full input rectangles and state transitions, see [SPINWIN_HIGHSCORE_NAVIGATION.md](SPINWIN_HIGHSCORE_NAVIGATION.md), [SPINWIN_HIGHSCORE_MODE.md](SPINWIN_HIGHSCORE_MODE.md), and [SPINWIN_HIGHSCORE_SOUND_CONTROL.md](SPINWIN_HIGHSCORE_SOUND_CONTROL.md).

## Prize wheel and 2× multiplier

| Sound | Guest call site(s) | Verified trigger |
|---|---|---|
| `GameOver.ogg` | `0x004029FE` | Non-Fortune game path when the ordinary remaining-spin counter is exhausted. The callback clears the counter and marks the game-over presentation state. |
| `GameOver.ogg` | `0x00402A60` | Fortune mode when current credits at `0x008EAC4C` meet or exceed 50,000. |
| `Spin3.ogg` | `0x00402AA0` | The eligible spin-start branch when neither game-over condition applies. |
| `Spin1.ogg` | `0x00402CB5` | Spin-start/update sequence after the spin state is committed and the Fortune spin counter is advanced. |
| `Spin2.ogg` | `0x00402FAB`, `0x00403002` | Two separate spin-animation threshold branches. They compare the wheel's phase accumulator against the original constants and issue the sound when each threshold is crossed. |
| `X2Bonus.ogg` | `0x00402B37`, `0x00402BB6`; shared Game12 playback instruction `0x00407C45` | New-record path after the score-qualification helper accepts the current result. The first branch checks the standard-mode score; the second checks the Fortune-mode value. Both stop the previous spin channel before playing the high-score effect. |
| `Tick.ogg` | `0x00404460` | Periodic tick in the 2× prize animation while its animation phase is below the later countdown phase. The raw phase is checked modulo 128 and the tick is issued at the observed phase value 125. |
| `Success1.ogg` | `0x00404402` | The 2× countdown transition when the decremented countdown reaches exactly `0x140` (320). The same branch doubles the pending bonus-credit value. |
| `X2Bonus.ogg` | `0x00404494` | The next 2× animation stage at phase `0x22F`, but only when the multiplier flag is nonzero and pending bonus credits are positive. It starts the next countdown interval. |
| `CountLoop.ogg` | `0x004044C2` | At phase `0x230`, when pending bonus credits remain positive; the returned channel is stored at `0x008EAD24`. |
| `CountTick.ogg` | `0x00404503` | Repeated while the later multiplier animation is active, after phase `0x230`, at each 32-step phase boundary. |
| `CountDone.ogg` | `0x00404592` | The completion branch when the animation countdown field reaches `0x190` (400) and the completion guard at `0x008EA74C` is still zero. It plays once and stops the CountLoop channel. |

The 2× animation's raw counter fields and timing behavior are documented in [SPINWIN_DOUBLE_PRIZE_TIMER.md](SPINWIN_DOUBLE_PRIZE_TIMER.md) and [SPINWIN_DOUBLE_PRIZE_ANIMATION.md](SPINWIN_DOUBLE_PRIZE_ANIMATION.md). The addresses above preserve its actual phase gates rather than treating every tick as a generic UI sound.

## Game01–Game08 mini-game callbacks

| Game / callback | Sounds | Verified trigger |
|---|---|---|
| **Game01 Bonus Ladder** — `0x00404C90` | `Jingle01` (`0x00404CA2`) | Event-0 initialization. |
| | `Ladder1`–`Ladder5` (`0x00404D58`, `0x00404D6F`, `0x00404D86`, `0x00404D9C`, `0x00404DB4`) | Event-1 lamp-phase wrap; the current rung index selects the corresponding lamp sound. |
| | `Success1` (`0x00404EA9`) | An accepted click while the lamp is in its strict green interval, on one of the first four rungs. |
| | `Fanfare` (`0x00404E6A`) | The accepted fifth/final rung, which awards the 1,500-credit final prize and ends the ladder. |
| | `Wrong1` (`0x00404EBD`) | The click reaches the board but fails the green-lamp timing test. |
| **Game02 Golden Star** — `0x00404F80` | `Jingle02` (`0x00404F95`) | Event-0 initialization. |
| | `Success3` (`0x004050F8`) | The player selects the generated target door. |
| | `Click` (`0x0040511A`) | A valid door pick that is not the target. |
| | `Success1` (`0x0040503D`) | The post-win automatic reveal loop, once per remaining covered door as it awards 100 credits. |
| **Game03 Scratch Cards** — `0x00405290` | `Jingle03` (`0x004052A7`) | Event-0 initialization. |
| | `Scratch` (`0x00405589`) | A valid hit on a card that has not already been revealed. |
| | `Success3` (`0x004054AE`) | The result-display timer reaches exactly 150 updates after a matching pair has been resolved. |
| **Game04 Horse Race** — `0x00405930` | `Jingle04` (`0x0040594D`) | Event-0 race initialization. |
| | `Gun` (`0x00405D97`) | A valid horse-selection click after the pre-race pointer and button-state tests pass. |
| | `HorseLoop1`, `HorseLoop2` (`0x00405DAE`, `0x00405DBA`) | Started immediately after horse selection; the returned channels are stored for later stopping. |
| | `Tick` (`0x00405AA6`, `0x00405B39`, `0x00405BD4`) | A horse other than the player's selected horse crosses a finish milestone. |
| | `Fanfare` + `HorseApplause` + `HorseGoal` (`0x00405A52`, `0x00405A68`, `0x00405A74`) | The selected horse finishes first and receives the 4,000-credit award. |
| | `HorseApplause` + `HorseGoal` (`0x00405AF9`, `0x00405B0F`; `0x00405B96`, `0x00405BAD`) | The selected horse finishes second or third and receives the corresponding award. |
| | `HorseGoal` + `Wrong1` (`0x00405C1C`, `0x00405C28`) | The selected horse finishes fourth; no credit prize is added. |
| **Game05 Question Quiz** — `0x00406180` | `Jingle05` (`0x004061BC`) | Event-0 question selection/setup. |
| | `Success3` (`0x00406412`) | Correct answer selection; the callback adds 2,000 credits. |
| | `Wrong1` (`0x0040642E`) | Incorrect answer selection. |
| **Game06 Cherry Triple** — `0x004064A0` | `Jingle06` (`0x004064C5`) | Event-0 initialization. |
| | `Slot1`, `Slot2`, `Slot3` (`0x00406560`, `0x00406577`, `0x0040669F`) | The player starts a spin and the three reel/slot phases are launched in sequence. |
| | `Success1` (`0x004066FB`, `0x00406749`, `0x0040679B`, `0x004067D2`, `0x004067FD`, `0x0040684A`, `0x00406874`, `0x004068AB`, `0x004068C6`, `0x004068EB`) | The payout-resolution branches that award one of the nonzero Cherry Triple prizes. |
| | `Jingle10a`, `Jingle10b`, `Jingle10c` (`0x00406815`, `0x00406856`, `0x0040688B`, `0x00407397`, `0x004073D5`; `0x004073FF`; `0x00406707`, `0x00406761`, `0x004067A7`, `0x004067E9`, `0x00407433`, `0x00407C3E`) | Reward-tier jingles are reused by Cherry Triple and the Bonus Prize Pick/Matching Doors result controls. The exact award is determined by the branch that leads to each load site, not by the jingle filename alone. |
| | `Wrong2` (`0x00406906`) | No-prize/result branch. |
| | `Success2` (`0x00406519`) | Game06 event-1 branch when object field `+0xD4` equals exactly `1`; the field is then reset. Its state meaning is not yet assigned a semantic name. |
| **Game07 Dice Game** — `0x00406BA0` | `Jingle07` (`0x00406BB0`) | Event-0 initialization. |
| | `Dice1`, `Dice2`, `Dice3` (`0x00406D7F`, `0x00406DCC`, `0x00406E29`) | Each sound is requested when the corresponding die is started by a valid click on its question-mark region. |
| | `Success1` (`0x00406C95`) | One of the die-result reward branches adds its calculated credit amount. |
| | `Success2` (`0x00406D01`) | The final three-die completion path after the required die result fields have been populated. |
| **Game08 Four Spades** — `0x00406F20` | `Jingle08` (`0x00406F3F`) | Event-0 initialization. |
| | `FlipCard` (`0x00407104`) | A valid click reveals a previously unpicked board cell. |
| | `Success2` (`0x0040711A`) | The revealed cell contains a spade. |
| | `Success1` (`0x0040702B`) | Each automatic reveal of a remaining cell in the post-win prize phase; each reveal adds 150 credits. |
| | `Success3` (`0x00407086`) | The callback detects the completed four-spade line and enters the prize phase. |

## Game09–Game12 result handlers

| Game / callback | Sounds | Verified trigger |
|---|---|---|
| **Game09 Spin Reward** — `0x00407270` | `Jingle09` (`0x004072A5`, `0x004072E5`) | Selector 0 awards one extra spin; selector 1 awards two extra spins. |
| | `Wrong1` (`0x00407314`) | Selector 2 reports a lost spin and decrements the ordinary spin counter. |
| **Game10 Bonus Prize Pick** — `0x00407370` | `Jingle10a` (`0x00407397`, `0x004073D5`) | Selectors 0/1 award 100/250 credits. |
| | `Jingle10b` (`0x004073FF`) | Selector 2 awards 500 credits. |
| | `Jingle10c` (`0x00407433`) | Selector 3 awards 750 credits. |
| **Game11 2× Prize Multiplier** — `0x00407480` | `Jingle11` (`0x00407488`) | Event-0 processing of the multiplier icon. The sound occurs before the callback branches on whether the multiplier was already owned. |
| **Game12 Matching Doors** — `0x004075A0` | `Success1` (`0x004075C0`) | Event-0/entry setup feedback. |
| | `MemTableFlip` (`0x00407ADE`) | A previously available door is successfully selected and marked processed. |
| | `MemTableCombo` (`0x00407AA3`) | Two selected door values match. |
| | `MemTableNo` (`0x00407AB5`) | The two selected values do not match. |
| | `Wrong1` (`0x00407ACF`) | The mismatch branch when its additional raw counter condition is met. |
| | `FullBoardJingle` (`0x004078E0`) | Event-1 full-board completion after the callback scans all sixteen positions and confirms they are processed; the object progress field is set to `500` before playback. |
| | `Success1` (`0x0040771A`, `0x00407860`) | Successful option/reward or full-board follow-up branches. |
| | `CountDone` (`0x00407768`, `0x00407787`, `0x004077AB`) | The three option-specific credit-reward branches when their countdown reaches the payout point. |
| | `X2Bonus` (`0x00407BAC`, `0x00407BF6`) | First/second option selection paths. Both read the X2Bonus handle and converge on a shared playback call. |
| | `Jingle10c` (`0x00407C3E`) | Third option selection path. |
| 

The Game12 option amounts are mode-dependent. The sample choice is attached to the actual option branch; this document does not assume that a similar jingle in another callback means the same credit amount.

## Trophy screen, trophy rewards and drag/drop

| Sound | Guest call site(s) | Verified trigger |
|---|---|---|
| `TrophyLoop.ogg` | `0x00408349` | Trophy-screen setup: stop the previous channel at `0x008EAD00`, start the TrophyLoop sample, and store the resulting channel at `0x008EA748`. |
| `TrophyReceive.ogg` | `0x0040841D`, `0x004084F6`, `0x004085CE`, `0x004086A7`, `0x0040876E`, `0x00408877`, `0x0040A1E0` | Trophy/achievement reward milestones. The trophy routine selects different score or Fortune-spin thresholds for the active game mode; the sound is issued when the current value reaches the applicable tier. The secret-code call at `0x0040A1E0` is the GREEDY code while screen state `0x008EAC50 == 5`. |
| `HorseApplause.ogg` | `0x004087B1` | Celebration branch at the end of the trophy-reward sequence after the routine has recorded the final threshold result and cleared the current credit accumulator. |
| `TrophyTrash.ogg` | `0x00409690` | A valid interaction with the trophy-trash target; the callback stores the selected drag/drop state and plays the trash effect. |
| `CountTick.ogg` | `0x00408129`, `0x0040815C` | In the Trial/trophy overlay callback after its pointer hit test succeeds: state `0` plays the tick, stops channel `0x008EAF4C`, and restores the Title label; states `1` or `2` play the tick, stop that channel, run FMOD cleanup, and write the null-text marker. |
| `CountTick.ogg` | `0x0040970F` | The follow-up action when the trophy-room target is accepted with the expected empty-selection state: stop the TrophyLoop channel, play CountTick, then restore the Title label. |
| `Wrong2.ogg` | `0x00409730` | Alternate trophy-room target path when the raw drag/selection state does not match the accepted empty-selection condition. |
| `MenuClose.ogg` | `0x00409851` | A valid trophy-slot swap/close branch; the global and object-side trophy-slot fields are exchanged before the sound request. |
| `TrophyPut.ogg` | `0x0040987B` | A trophy is put into the selected trophy slot; the callback updates the slot/selection fields. |
| `TrophyPick.ogg` | `0x004088AE`, `0x004098CA` | A valid pickup from the trophy display; the selected trophy and related position fields are saved for the drag operation. |

## Secret keyboard words

The keyboard-history routine keeps a bounded recent-input buffer and compares it against three PE strings. These are real executable branches rather than inferred easter-egg names:

- **GREEDY** (`0x00424588`): only handled on the Prices screen (`0x008EAC50 == 5`); plays TrophyReceive at `0x0040A1E0` and starts the corresponding trophy/reward presentation state.
- **ROBME** (`0x00424580`): ignored on Title and Prices screens; otherwise plays Success1 at `0x0040A24B` and writes 2 to the ordinary remaining-spin field `0x0041F5A4`.
- **POINTS** (`0x00424578`): ignored on Title and Prices screens; otherwise plays Success1 at `0x0040A28A` and adds 5,000 to credits at `0x008EAC4C`.

## Remaining caveats

- The 62 sample filenames and 151 handle-read locations are exact. Some labels above remain intentionally broad where a global or float is not semantically proven; the address and branch condition are retained instead of inventing a player-facing meaning.
- A sample name is not a reliable description of every use. For example, Jingle10a/b/c are reused by both Cherry Triple and Bonus Prize Pick/Matching Doors; their event meaning comes from the containing callback.
- The audio calls remain in the original instruction-level recomp runtime. The new C files in `manual_c` remain analysis-only and this document does not connect an alternate C audio engine.
