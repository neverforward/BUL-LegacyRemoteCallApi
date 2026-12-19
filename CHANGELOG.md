# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.1.0] - 2026-12-19

### Added

- The `BedrockUILib` script namespace over LegacyRemoteCall: `open`, `close`,
  `isOpen`, `pollEvent`, `pollEvents`, `setText`, `getText`, `setValue`,
  `getValue`, `setChecked`, `getChecked`, `setEnabled`, `exists`, `ids`,
  `setTheme`, `getTheme`, `lastError`, `apiVersion` and `version`.
- The script import layer `lib/BedrockUILib.js` and `lib/BedrockUILib.d.ts`,
  copied next to the dll by the build.
- The window document layer (`src/script`): an object document becomes a widget
  tree, plus the theme document, the queued widget events and the widget commands,
  with tests. Scripts pass a plain object through LegacyRemoteCall; nothing is
  serialized and the mod parses no text.
- A plain link-time dependency on LegacyRemoteCall: the mod declares it in
  `manifest.json`, links LegacyRemoteCall's import library and registers its
  callbacks through the official `RemoteCallAPI.h`. There is no run-time
  symbol lookup.
- Both dependencies come from xmake packages (`legacyremotecall` and
  `bedrockuilib` from `neverforward/xmake-repo`), so one configure builds
  everything.
