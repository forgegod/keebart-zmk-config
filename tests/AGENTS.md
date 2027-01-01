# Host tests

## Purpose

Exercise product record validation and spatial RGB helpers without firmware hardware.

## Ownership

`records-evidence.test.mjs` and `spatial_rgb_test.c`.

## Local Contracts

Compile spatial RGB tests against the same effect, geometry, and slot sources used by firmware. Check the published catalog against the compiled label and reactive mappings.

## Work Guidance

## Verification

Run `node --test tests/records-evidence.test.mjs` and `python3 scripts/test_spatial_rgb.py` from the repository root.

## Child DOX Index

None.
