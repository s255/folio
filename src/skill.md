---
name: folio
description: >
  Print a day's booklet on one A4 sheet. Use when the user wants a paper
  plan for the day: tasks, events, weather, a route, and a note, folded
  into a booklet.
---

# Folio

Folio lays one day onto a landscape A4 sheet of eight panels. The top row is
printed upside down. Fold the top half away, then bring the cover to the front.

The booklet is `$XDG_DATA_HOME/folio/booklet.json`. A corrupt file is not overwritten.

- `folio export --out FILE --json` writes the PDF. Exit 0, or 1 with the error on stderr.
- `folio skill install` copies this skill to `~/.agents/skills/folio`.

The sheet opens first. Enter asks, in order: tasks, events, route, note, name.
An empty line moves on. Weather is fetched and shown. It is not typed.
Contacts and the ruled panel stay blank paper for a pen.

Panels, in order: weather, tasks, route, ruled lines, notes, contacts, day, cover.
Lines are plain text. Events look like `09:00 Market`. Tasks look like `[ ] Bread`.
A route is the destination, such as `Market`. Folio measures the straight-line distance from the weather fix and prints it in kilometres. The place name is not printed. Each panel title has a subtitle.
