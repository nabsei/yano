# Changelog

All notable changes to Yano Log are documented here. Format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versioning
follows [Semantic Versioning](https://semver.org/) adapted for a pre-1.0
beta:

- **PATCH** (0.x.y): bug fixes only, no behavior/feature changes
- **MINOR** (0.x.0): new features or notable user-facing changes
- **MAJOR** (1.0.0+): first stable release, then breaking changes only

## [0.1.0] - 2026-07-16

### Added
- First public beta build. One-knob amapiano log drum synth: FM voice with
  a fast pitch-drop transient, single Amount macro driving pitch-drop
  depth, FM intensity, decay length and drive together.
- Built-in on-screen keyboard, live note-name display.
- Explicit stereo-only bus layout, denormal-safe processing.
- Builds as VST3, AU (passes `auval`), and Standalone on macOS and Windows.
