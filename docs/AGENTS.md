# Documentation

## Purpose

Architecture, decisions, current config behavior, and change progress.

## Ownership

`architecture.md`, `design-decisions.md`, `display-combinations.md`, `product/`, and `changes/`.

## Local Contracts

CAPs describe the checked-out manifest and keymaps. An active CHG is the only progress authority. A planned fork pin is not the current `west.yml` revision.

Keep paired preset build options and flash measurement baselines in `display-combinations.md`. Distinguish firmware build results from physical split and battery testing.

Keep the runtime cycle symbols, tokens, Start behavior, and settings migration in `display-combinations.md` aligned with the firmware and preset catalog.

Keep spatial RGB slot defaults, settings behavior, and geometry coverage in `display-combinations.md` aligned with firmware and the preset catalog.

## Work Guidance

Do not copy UF2 files or secrets into these docs. Keep the usage guide in `../Readme.md`.

## Verification

Run `node scripts/check-product-records.mjs`.

## Child DOX Index

| Child | Owns |
| --- | --- |
| `product/AGENTS.md` | Current capability records. |
| `changes/AGENTS.md` | Planned work and phase progress. |
