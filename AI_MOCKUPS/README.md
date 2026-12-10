# AI_Mockup

This folder contains AI-generated visual mockups of the **Rosalina Enhanced Menu** concept — an enhanced fork of the Luma3DS Rosalina menu that adds:

- Tabbed, paginated section UI (bottom screen)
- API-driven cheat finder via [NCheats](https://mrjuaumbr.github.io/NCheats/)
- Screen recording controls (integrating `3ds-recorder` sysmodule)
- Amiibo manager (integrating `Wumiibo` sysmodule)
- Theme inspector (parses `BodyCache.bin` from the currently installed Anemone theme)
- In-game overlay HUD (top screen) with FPS, temperature, battery, and time — toggleable per-metric

## 📄 Files in this folder

| File | Tool | Description |
| :--- | :--- | :--- |
| `Manus-Mockup.html` | [ManusAI](https://manus.im) | Self-contained, responsive HTML mockup with FontAwesome / Bootstrap Icons |
| `GPT-Mockup.png` | ChatGPT (DALL·E / GPT-Image) | Photorealistic 3DS hardware mockup |
| `README.md` | — | This file — design spec + prompts |

## 🧭 Screen Architecture (corrected)

| System | Screen | Renders |
| :--- | :--- | :--- |
| **Rosalina Menu** | **Bottom (lower)** — 320×240 | Tabbed settings, cheats, recorder, amiibo, theme inspector |
| **In-Game Overlay HUD** | **Top (upper)** — 400×240 | Compact corner HUD with live metrics |

The menu and HUD are **decoupled**. The menu configures the HUD via a checkbox list; the HUD itself is drawn by a `gsp::Gpu` frame-swap hook, not by the menu renderer.

---

## 🛠️ Prompt for ManusAI → `Manus-Mockup.html`

Copy everything inside the codeblock below into ManusAI.

```text
Create a SINGLE, SELF-CONTAINED, RESPONSIVE HTML file named "Manus-Mockup.html" that renders a high-fidelity visual mockup of an enhanced Nintendo 3DS "Rosalina Menu" homebrew overlay concept — WITHOUT any build step, bundler, or external JS framework. All CSS must be inline in a <style> tag, all JS (if any) inline in a <script> tag. The ONLY allowed external dependency is a single CDN stylesheet for icons (Font Awesome 6 Free OR Bootstrap Icons 1.11 — pick one).

=====================================================================
VISUAL GOAL
=====================================================================
Render a photorealistic-in-spirit 3D-ish mockup of a black Nintendo 3DS console (hinged, dual-screen) centered on a dark wood desk background with subtle vignette and warm ambient lighting. The console must show BOTH screens simultaneously at good size:

- TOP screen (upper, larger, 400:240 aspect ratio ≈ 5:3)
- BOTTOM screen (lower, smaller, 320:240 aspect ratio ≈ 4:3)

Use CSS to draw the 3DS hardware: black matte body, rounded corners, hinge line between the screens, a small camera dot on the top bezel, a subtle inner shadow on each screen, and a slight drop-shadow under the console. Give each screen its own `overflow:hidden` container with `aspect-ratio` CSS. NO external images of a 3DS — draw the hardware entirely with CSS. Do NOT draw a D-pad or buttons unless they are tastefully tiny and do not distract.

=====================================================================
TOP SCREEN CONTENT (400×240 equivalent) — GAMEPLAY + HUD
=====================================================================
Content: a fake Pokemon-style RPG battle screen rendered in HTML/CSS (no images):
- Green grassy background with a subtle pixel-pattern via CSS gradients
- A simple enemy sprite placeholder on the upper-right (a colored rounded rectangle is fine)
- A party HP bar strip across the lower part
- A menu box at the very bottom with options "FIGHT / BAG / POKéMON / RUN"

Overlay HUD: in the TOP-RIGHT corner of the TOP screen, render a compact semi-transparent black rounded rectangle (approx 100×44 px at mockup scale) with a 1px warm red border (#E94560) and backdrop-filter: blur(2px). Inside, three stacked lines of white pixel-style font (use `font-family: 'Press Start 2P', monospace` or a close fallback if the font isn't available — the font is NOT required, but the pixel aesthetic is):
- Line 1: "60 FPS"
- Line 2: "41°C ▮▮▮▮░ 87%"
- Line 3: "14:32"

The HUD must NOT obscure the enemy sprite or HP bars. NO menu, NO tabs, NO Rosalina UI on the top screen — gameplay + HUD only.

=====================================================================
BOTTOM SCREEN CONTENT (320×240 equivalent) — ROSALINA MENU
=====================================================================
Background color: deep navy #1A1A2E.
Accent color: warm red #E94560.
Text: white / off-white #E8E8F0.
Font: pixel-style via CSS font-family stack.

A) Tab bar (top of bottom screen, ~28px tall, full width):
   - Six horizontal icon tabs, evenly spaced
   - Each tab = a single icon from the chosen icon set (see Icon Mapping below) + no text label (icons only)
   - Active tab ("Overlay") is highlighted with a solid red background and white icon
   - Inactive tabs are dim grey (#555577) with no background
   - Render the "Rec" tab with a small pulsing red dot indicator on top of its icon (CSS animation)

B) Settings list (main area, below tab bar):
   Two sections separated by a thin horizontal divider line (#333355):

   Section "Overlay Settings":
   - "Overlay Visibility" .................. ON   (right-aligned value)
   - "Overlay Position" ................. Top-Right
   - "Overlay Opacity" .................. 60%

   Section "Metrics" (checkbox rows):
   - [✓] FPS ............. 60 fps
   - [✓] Temp ............ 41 °C
   - [✓] Battery ......... 87 %
   - [✓] Time ............ 14:32
   - [ ] RAM ............. —

   Each checkbox row:
   - Empty check: 1px border of #555577, no fill
   - Filled check: solid #E94560 fill with a white checkmark icon inside
   - The metric name is white, the value is dim grey on the right
   - The first checkbox row should have a red cursor arrow "►" (use `fa-caret-right` / `bi-caret-right-fill` icon) on its left side

   Right side of every metric label shows the value (e.g. "60 fps", "41 °C", "87 %", "14:32", "—") in dim grey monospace.

C) Footer strip (bottom of bottom screen, ~20px tall, full width):
   - Small pixel font, dim grey
   - Text: "↑↓ Select    A Toggle    B Back"
   - Use small arrow icons from the icon set instead of ↑↓ characters

=====================================================================
ICON MAPPING
=====================================================================
Use icons from Font Awesome 6 Free (CDN: https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.5.1/css/all.min.css) OR Bootstrap Icons 1.11 (CDN: https://cdn.jsdelivr.net/npm/bootstrap-icons@1.11.3/font/bootstrap-icons.css). Pick ONE set and stay consistent.

Tab icons:
- Main          → fa-house            / bi-house
- Cheats        → fa-wand-magic-sparkles / bi-magic
- Rec           → fa-video            / bi-camera-video
- Amiibo        → fa-nfc-symbol       / bi-nfc
- Theme         → fa-palette          / bi-palette
- System        → fa-gear             / bi-gear

In-row icons:
- Checkbox filled  → fa-check                / bi-check-lg
- Cursor arrow     → fa-caret-right          / bi-caret-right-fill
- Footer arrows    → fa-arrow-up / fa-arrow-down / fa-arrow-left / fa-arrow-right  /  bi-arrow-*
- Metric prefixes  → fa-gauge-high (FPS) / fa-temperature-half (Temp) / fa-battery-three-quarters (Battery) / fa-clock (Time) / fa-memory (RAM)  /  bi-speedometer2 / bi-thermometer-half / bi-battery-half / bi-clock / bi-cpu

Place the metric prefix icon BEFORE each metric label with a small gap.

=====================================================================
RESPONSIVE + LAYOUT
=====================================================================
- Desktop / tablet: center the 3DS horizontally, both screens visible stacked with the hinge between them
- Mobile portrait: scale the whole 3DS down to fit, keep proportions intact
- Everything must scale using CSS `aspect-ratio`, `clamp()`, `vw` units, or a flex/grid layout — no hard pixel widths that break on mobile
- Use a subtle radial-gradient vignette on the body background and a soft `box-shadow` under the 3DS to sell the 3D feel
- Add a small header above the 3DS with the title "Rosalina Enhanced Menu — Mockup" and a subtitle "Menu (bottom) + Overlay HUD (top)" in a clean sans-serif

=====================================================================
CONSISTENCY RULES
=====================================================================
- Values on the HUD (60 FPS, 41°C, 87%, 14:32) MUST match the values in the menu's Metrics section — this is the key link proving "menu configures what the HUD shows"
- Red accent (#E94560) used in: HUD border, active tab background, filled checkboxes, cursor arrow
- White pixel font used in: HUD text, menu text, footer
- Do NOT add fake gradients on text, scanlines, gloss overlays, or "loading" spinners
- Do NOT render the HUD on the bottom screen — bottom screen is menu only
- Do NOT render tabs or menu UI on the top screen — top screen is gameplay + HUD only

=====================================================================
DELIVERABLE
=====================================================================
Return ONE complete HTML file (Manus-Mockup.html) that works when opened directly in a browser with no build step. No React, no Vue, no Tailwind build, no npm. Inline CSS + minimal inline JS only if truly needed (e.g. for the pulsing REC dot — though CSS `@keyframes` is preferred).

The file must be at least 300 lines and ready to save directly into the repo's AI_MOCKUP folder.
```

---

## 🎨 Prompt for ChatGPT → `GPT-Mockup.png`

Copy everything inside the codeblock below into ChatGPT (DALL·E / GPT-Image mode). This produces a **photorealistic 3DS photo** to complement the HTML mockup.

```text
Create a photorealistic, high-resolution mockup of a black matte Nintendo 3DS handheld console, viewed slightly from above at a 3/4 angle so both screens are fully visible and legible, with the hinge open and the console resting on a dark wooden desk with warm ambient lighting. No hands. No reflections obscuring the screens. Render at 2× scale so all pixel-font text is sharp. Do NOT use emoji glyphs anywhere — if any icon is shown, use simple geometric shapes or FontAwesome-style line icons.

TOP SCREEN (400×240) — In-game gameplay with overlay HUD:
The top screen shows a fictional Pokemon-style RPG battle scene in progress (pixel-art style, green overworld grass with a menu panel at the bottom of the screen). In the top-right corner of the top screen only, a small semi-transparent black rounded rectangle HUD (roughly 100×44 pixels, ~55% opacity) with a 1px warm red (#E94560) border overlays the game. Inside the HUD, three lines of crisp white bitmap pixel-font text stacked vertically:
- Line 1: 60 FPS
- Line 2: 41°C ▮▮▮▮░ 87%
- Line 3: 14:32
The HUD must not obscure any critical game elements. The rest of the top screen shows normal gameplay with no other overlays.

BOTTOM SCREEN (320×240) — Rosalina custom firmware menu:
The bottom touch screen displays the Rosalina homebrew menu over a deep navy background (#1A1A2E) with warm red (#E94560) accent highlights. At the very top of the bottom screen, a compact horizontal tab bar with six small monochrome icon tabs — use simple line icons (a house, a wand/sparkle, a video-camera, an NFC wave, a palette, a gear), no emoji — and the palette/overlay tab is highlighted in red. Directly below the tab bar, a settings list rendered in a sharp pixel-perfect bitmap font:
- Overlay Visibility ...... ON
- Overlay Position ... Top-Right
- Overlay Opacity ....... 60 %
- ────────────────────────
- [✓] FPS .............. 60 fps   (checkbox filled red)
- [✓] Temp ............. 41 °C    (checkbox filled red)
- [✓] Battery .......... 87 %     (checkbox filled red)
- [✓] Time ............. 14:32    (checkbox filled red)
- [ ] RAM .............. —        (empty checkbox)
At the bottom edge of the bottom screen, a thin footer strip reads: Select / Toggle / Back with tiny arrow glyphs (draw as simple line arrows, not emoji).
The cursor arrow sits on the first row.

Consistency requirements:
- The top-screen HUD and the bottom-screen menu must visually echo each other — same red accent color, same white pixel font, same rounded-corner aesthetic.
- Do not render any menu or tab UI on the top screen — the top screen shows gameplay + HUD only.
- Do not render the HUD on the bottom screen — the bottom screen shows the menu only.
- Do not add extra fake UI chrome, gradients on text, gloss, or scanlines. Keep it clean retro pixel UI.
- Do NOT use emoji (📹, 🎨, ⚙️, etc.). If an icon is needed, draw it as a simple monochrome line icon.
- The 3DS hardware itself should be black matte with subtle screen reflections, HDMI-quality sharpness, studio lighting. Background: soft dark wood desk, shallow depth of field.

Style: clean modern retro, high contrast, Nintendo-official-product-photo aesthetic meets homebrew UI realism. 16:9 landscape composition.
```

---

## 🧭 Icon Reference Table

Both prompts above reference the same icon mapping. When creating the HTML mockup, stick to this table so the HTML and PNG mockups visually agree.

| Tab | Font Awesome 6 Free | Bootstrap Icons 1.11 |
| :--- | :--- | :--- |
| Main | `fa-house` | `bi-house` |
| Cheats | `fa-wand-magic-sparkles` | `bi-magic` |
| Rec | `fa-video` | `bi-camera-video` |
| Amiibo | `fa-nfc-symbol` | `bi-nfc` |
| Theme | `fa-palette` | `bi-palette` |
| System | `fa-gear` | `bi-gear` |

| In-row | Font Awesome 6 Free | Bootstrap Icons 1.11 |
| :--- | :--- | :--- |
| Checkbox filled | `fa-check` | `bi-check-lg` |
| Cursor arrow | `fa-caret-right` | `bi-caret-right-fill` |
| Footer arrows | `fa-arrow-up/down/left/right` | `bi-arrow-up/down/left/right` |
| FPS metric | `fa-gauge-high` | `bi-speedometer2` |
| Temperature | `fa-temperature-half` | `bi-thermometer-half` |
| Battery | `fa-battery-three-quarters` | `bi-battery-half` |
| Time | `fa-clock` | `bi-clock` |
| RAM | `fa-memory` | `bi-cpu` |

---

## 📐 Design Constants (shared by both prompts)

| Token | Value | Used by |
| :--- | :--- | :--- |
| Background | `#1A1A2E` | Bottom screen menu |
| Accent / highlight | `#E94560` | HUD border, active tab, checkboxes, cursor |
| Muted / disabled | `#555577` | Inactive tabs, empty checkboxes |
| Text primary | `#E8E8F0` | All menu text |
| Text secondary | `#8A8AA0` | Values, footer hints |
| HUD opacity | `~55 %` | Top-screen overlay |
| HUD border | `1px solid #E94560` | Top-screen overlay |
| Font | Pixel / bitmap (`Press Start 2P` fallback) | All UI text |

---

## ✅ Why Both Files Exist

- **`Manus-Mockup.html`** — the *functional* mockup. Real HTML/CSS, responsive, clickable (if JS is included), perfect for embedding in the repo's GitHub Pages demo or README screenshot.
- **`GPT-Mockup.png`** — the *presentational* mockup. Photorealistic hardware shot that sells the concept in one glance — ideal for the top of the repo README, a devlog post, or a Reddit/Discord announcement.

Together they cover both "what it will look like" (PNG) and "how it will behave" (HTML).