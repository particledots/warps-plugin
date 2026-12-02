# Changelog

## 0.3.0 — 2 Dec 2026 — CrossWeave
- Restyled in the "gold sections" look (from the Anamnesis plugin) and renamed from "Unofficial Warps" to **CrossWeave**.
- Looks and name only. Same 12 controls, same order, same ids and ranges; plug-in codes unchanged (`aumf Warp Ptdt`); sound code untouched. Projects saved with Unofficial Warps load as saved.
- New panel: 680 x 552 units, five framed sections, flow lines that show the real signal path, blue lamps for chosen settings, Zoom menu (75%, 100%, 125%, 150%, 200%) saved with the project (projects saved before 0.3.0 open at 100%).
- Fixed artwork is a stored picture; only the value texts are redrawn 30 times a second (0.31 ms against 3.0 ms for the whole panel, local run).
- New `WarpsCheck` program, run on every push on Linux: control list identical to 0.2.0, saved-project loading (0.2.0 state, state before Pitch Snap, zoom round trip), every control on the panel and clickable, all 45 texts fit, title (230 of 240 units) inside its area at every zoom in the drawn pixels, nothing drawn outside the frames or cut off, drawing cost. 134 checks, 0 failed. Pictures go to the `panel-pictures` branch.
- Build workflow: checks the AU identity (aumf Warp Ptdt, "particledots: CrossWeave"); artifact is now `CrossWeave-macOS`; the easy installer also removes the old "Unofficial Warps.component".
- Built and green: run 46836764374 (macOS universal, minimum macOS 11; plugin-check job green).
- **Confirmed by Bryn in Logic, 2 Dec 2026:** "everything works and looks good" (which Mac not stated; old projects not separately reported).
- Not verified: sound against a real Warps (no hardware comparison planned).

## 0.2.0 — 23 Oct 2026
- Pitch Snap (Off / Steps / Semitones) for the internal oscillator. Off is the 0.1.0 sound. Confirmed by Bryn 23 Oct and 29 Nov (both Macs).

## 0.1.0 — 13 Oct 2026
- First port of the Warps DSP as AU / VST3 ("Unofficial Warps"); loads on both Macs.
