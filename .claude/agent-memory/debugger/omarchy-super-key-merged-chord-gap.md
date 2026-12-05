---
name: omarchy-super-key-merged-chord-gap
description: Omarchy's global SUPER+<letter> clipboard shortcuts synthesize Ctrl+<letter> while physical Super is still held, producing a combined ctrlKey+metaKey event neither MathQuill's own keystroke switch nor the browser's native edit commands have a case for
metadata:
  type: project
---

Omarchy ships global Hyprland keybinds (`/usr/share/omarchy/default/hypr/
bindings/clipboard.lua`) that map `SUPER + A/C/V/X` to a synthesized
`Ctrl+<letter>` sent to the focused window via Hyprland's own
`send_key_state` primitive (explicitly NOT `wtype`/any virtual-keyboard
tool — that file's own comment says why: "A virtual keyboard (wtype)
won't do: the physically held SUPER merges into the injected chord at
the seat"). That comment is describing a real, confirmed failure mode,
not a hypothetical: while the user's physical Super key is still held
down and Hyprland injects the synthetic Ctrl+A, the receiving app sees
an event with BOTH `ctrlKey` and `metaKey` true simultaneously — not a
clean `Ctrl+A`.

Confirmed live (2026-12-05) in livesheet: a CDP `Input.dispatchKeyEvent`
with `modifiers: 6` (Ctrl|Meta bits both set) for key 'a' produced NO
select-all, while `modifiers: 2` (Ctrl alone) or `modifiers: 4` (Meta
alone) each correctly produced one. Root cause, read directly from
`mathquill.min.js`: its keystroke() dispatcher builds a modifier string
by individually pushing `"Ctrl"`/`"Meta"`/`"Alt"`/`"Shift"` then joining
with `-`, and its big switch only has
`case"Meta-A":case"Ctrl-A":`(select-all) — no case for the combined
`"Ctrl-Meta-A"` string a merged-chord event produces, so it silently
falls through to nothing. Separately, PLAIN contenteditable lines
(pending/heading, no MathQuill involved) hit the exact same shape of
gap one layer down: the browser's own native Ctrl+A-is-select-all
editing command also recognizes only a bare Ctrl+A, not the combined
modifier state (confirmed live: a bare Ctrl+A selects a line's typed
text, the merged-chord event selects nothing).

This generalizes beyond 'A': ANY of Omarchy's `SUPER+<letter>` universal
shortcuts (`C`/`V`/`X` too, per that same clipboard.lua) could in
principle produce the same merged `ctrlKey+metaKey` shape for whatever
app receives them — not yet confirmed for C/V/X specifically in
livesheet (copy goes through a different code path: this app's own
`selIsCopy` check already does `e.ctrlKey || e.metaKey`, which is
immune by construction; native single-field copy/paste were not
tested) but worth checking first if a similar "Super+<letter> doesn't
work" report comes in for a different letter.

Fixed in `src/notebook.html`'s document-level keydown listener: a
narrow block matching exactly `e.ctrlKey && e.metaKey && !e.shiftKey &&
!e.altKey && (e.key==="a"||e.key==="A")` (a shape a plain Ctrl+A or
plain Meta+A alone never produces) calls the resolved MathQuill field's
own public `.select()` API (confirmed to exist and do exactly what the
native "Ctrl-A"/"Meta-A" switch case does — `mathquill.min.js` also
exposes it externally, not just internally) when a math/graph/matrix-
cell/program/text-math field is focused, or manually builds a
`Range`/`Selection` over the nearest `contentEditable==="true"`
ancestor otherwise (covers pending/heading/text-segment lines) — done
by hand rather than relying on `document.execCommand('selectAll')`,
since that would hit the exact same native-command modifier-matching
gap this fix exists to route around.

**How to reproduce/verify this class of bug without physical hardware**:
wtype could NOT reproduce the real merged-chord event at all in this
sandbox — neither a synthetic `Ctrl+<letter>` nor a synthetic
`Super+<letter>` via wtype's virtual-keyboard-protocol ever reached the
running app (zero captured keydowns), consistent with Omarchy's own
"virtual keyboard won't do" comment and this project's existing
wtype-unreliability lessons. What DID work: calling Hyprland's own
`send_key_state` primitive directly via `hyprctl dispatch
'hl.dsp.send_key_state({mods="CTRL", key="A", state="down"})'` (then
`state="up"` after a short delay) against the real focused app — this
is the literal mechanism Omarchy's global bind uses, confirmed to
reach the page correctly. The merged-chord SHAPE itself (both
modifiers true together) was most reliably reproduced via a direct CDP
`Input.dispatchKeyEvent` with `modifiers: 6` (Ctrl|Meta) against either
a plain `notebook.html` copy in headless Chromium OR the real
`QTWEBENGINE_REMOTE_DEBUGGING`-launched compiled app — both gave
identical results, confirming the gap lives in shared JS/engine-level
code, not anything Qt-specific.

See also [[wtype-ecode-unusable]] for the related, already-documented
wtype limitation (this is a second, independent wtype gap: modifier-
combo delivery, not just `e.code` fidelity).
