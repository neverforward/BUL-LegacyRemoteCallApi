# BUL-LegacyRemoteCallApi

The script API of [BedrockUILib](https://github.com/neverforward/BedrockUILib).

BedrockUILib is a C++ client library: it draws the game's own widgets and has no
idea a script engine exists. This mod is the other half. It links the library and
publishes its windows over [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall),
so a JavaScript, Lua or Python LSE plugin opens a real game window instead of a
form: the same widgets, the same theming, the same layout that C++ consumers get.

Keeping it separate is the point: the library stays free of any script engine, it
loads on a client that will never run LSE, and the bridge can be updated (or
dropped) on its own. The bridge is an ordinary dependency: this mod links
LegacyRemoteCall's import library and names it in `manifest.json`, so the functions
are registered the moment the mod is enabled. Nothing is discovered or retried at
run time.

All of the scripting side lives here, including the window document layer
(`src/script`): the document to widget tree mapping, the theme
document, the queued widget events and the commands. BedrockUILib keeps the widgets,
the modal host, and one general door for changing a live window (`bul::editWindow`).

## Requirements

- Windows x64, Minecraft Bedrock GDK client (1.26.60.x) via LeviLauncher.
- LeviLamina client 26.60.x.
- [BedrockUILib](https://github.com/neverforward/BedrockUILib) 26.60.2 or newer in
  the same instance's `mods/`.
- [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall) v0.23.0, which LSE
  installs on the client. This mod links its import library and declares it as a
  dependency, so it is loaded first.
- LSE installed **on the client**: LeviLauncher installs the `#client_*` variant
  of the script engine, and it depends on LegacyRemoteCall, which is the module
  this mod talks to. Both are optional for the game, not for the API: without
  them the functions never appear.

BedrockUILib and LegacyRemoteCall are both declared dependencies, so they are
enabled before this mod and the functions exist as soon as it is. A plugin still
polls from an event (`onJoin`, `onTick`) as usual; if the shim is required before
the mod loaded, it answers with a warning and a no-op instead of throwing.

## A window in one call

The import layer ships in this mod's folder (`lib/BedrockUILib.js` and its
`.d.ts`):

```js
const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");

ui.open({
  theme: { panel: "#1E1E24", text: "#E8E8EA", primary: "#3B82F6" },
  root: {
    type: "column",
    gap: 8,
    children: [
      { type: "label", text: "Player settings", size: 1.4 },
      {
        type: "field",
        label: "Nickname",
        description: "Shown in the chat list",
        control: { type: "input", id: "nick", value: "Steve", maxLength: 16 }
      },
      {
        type: "row",
        gap: 6,
        children: [
          { type: "button", id: "save", text: "Save" },
          { type: "button", id: "cancel", text: "Cancel", variant: "secondary" }
        ]
      }
    ]
  }
});
```

`open` answers `false` when a window is already up; call `ui.lastError()` to see
why. The library owns one modal window at a time, exactly like the C++ API.

## Documentation

The reference lives in the library's documentation site, next to the component pages
that show every widget three ways (C++, spec, and the document object):

- [Scripting (LSE)](https://neverforward.github.io/BedrockUILib/guide/lse)
- [Window reference](https://neverforward.github.io/BedrockUILib/guide/lse-window)
- [Events](https://neverforward.github.io/BedrockUILib/guide/lse-events)
- [Commands](https://neverforward.github.io/BedrockUILib/guide/lse-commands)

Every page has a Chinese edition (`/zh/` before `/guide`), for example
[窗口参考](https://neverforward.github.io/BedrockUILib/zh/guide/lse-window).

## Build

Both dependencies are xmake packages, so one configure builds everything:

```bash
xmake f -y -p windows -a x64 -m release --target_type=client
xmake build
```

`legacyremotecall` fetches and builds the released source (v0.23.0, the build LSE
0.23.x loads on the client) on its own; there is no checkout to prepare.
`bedrockuilib` comes from this project's own package repository
(`neverforward/xmake-repo`), registered in `xmake.lua` next to the LeviLamina
repo. It builds BedrockUILib from the pinned commit, so a consumer needs no
checkout of the library. To pick up a newer library, bump the version and sha in
that recipe. Build a library checkout beforehand only if you want the tests
(`--tests=y`), which compile its model sources.

Output goes to `bin/BUL-LegacyRemoteCallApi/`. The LeviLamina version is pinned to
the same release both dependencies are built with: raising one side without the
other is how a missing `ll` symbol looks at load time.

When LSE moves to another LegacyRemoteCall build, bump `add_requires` in `xmake.lua`;
the package builds the new tag. If the link fails with `bedrock_runtime_api.lib`
after changing link settings, run `xmake clean` once: the prelink cache can otherwise
skip its own step.

## Test

The window document layer (`src/script`) has its own tests: the document to widget
tree mapping, the theme document and the commands. They compile the model half of
BedrockUILib in, so no game and no dll are needed:

```bash
xmake f -y -p windows -a x64 -m debug --target_type=client --tests=y --bul_dir=../BedrockUILib
xmake build BUL-LegacyRemoteCallApiTests
xmake run BUL-LegacyRemoteCallApiTests
```

Reconfigure with `--tests=n` before building the mod itself.

## License

MIT (see [LICENSE](LICENSE)).
