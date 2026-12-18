# BUL-LegacyRemoteCallApi

[BedrockUILib](https://github.com/neverforward/BedrockUILib) 的脚本 API 导出

BedrockUILib 是 C++ 客户端库：它画的是游戏自己的控件，根本不知道有脚本引擎。这个 mod 是它的另一半：链接库，把它的窗口经 [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall) 公开出去，于是 JavaScript、Lua、Python 的 LSE 插件得到的是真正的游戏窗口，和 C++ 使用者一样的控件、一样的主题、一样的布局。

拆开是有意的：库本身不搀任何脚本引擎，没装 LSE 的客户端照旧加载；桥接层可以单独更新（或干脆不要）。桥接就是普通依赖：本 mod 链接 LegacyRemoteCall 的导入库，并在 `manifest.json` 里把它写成依赖，所以 mod 一启用函数就注册好，运行期不做任何查找或重试。

脚本这一侧全部在这里，包括窗口文档层（`src/script`）：文档到控件树的映射、主题文档、排队的事件和命令。BedrockUILib 只留控件、模态宿主，以及一个改活动窗口的通用入口（`bul::editWindow`）。

## 脚本示例

```js
const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");

ui.open({
  theme: { panel: "#1E1E24", text: "#E8E8EA", primary: "#3B82F6" },
  root: {
    type: "column",
    gap: 8,
    children: [
      { type: "label", text: "玩家设置", size: 1.4 },
      {
        type: "field",
        label: "昵称",
        description: "聊天列表里显示",
        control: { type: "input", id: "nick", value: "Steve", maxLength: 16 }
      },
      {
        type: "row",
        gap: 6,
        children: [
          { type: "button", id: "save", text: "保存" },
          { type: "button", id: "cancel", text: "取消", variant: "secondary" }
        ]
      }
    ]
  }
});
```

## 文档

参考文档在库的文档站上，和「每个组件三种写法（C++ / spec / 文档对象）」的组件页放在一起：

- [脚本支持（LSE）](https://neverforward.github.io/BedrockUILib/zh/guide/lse)
- [窗口参考](https://neverforward.github.io/BedrockUILib/zh/guide/lse-window)
- [事件](https://neverforward.github.io/BedrockUILib/zh/guide/lse-events)
- [命令](https://neverforward.github.io/BedrockUILib/zh/guide/lse-commands)

每页都有英文版（`/guide/` 不带 `/zh`）。

## 构建

两个依赖都是 xmake 包，一条 configure 会把它们编好：

```bash
xmake f -y -p windows -a x64 -m release --target_type=client
xmake build
```
`legacyremotecall` 自己拉已发布的源码并编译（v0.23.0，和 LSE 0.23.x 在客户端加载的是同一个版本），不需要 checkout。

`bedrockuilib` 来自本项目自己的包仓库（`neverforward/xmake-repo`），在 `xmake.lua` 里和 LeviLamina 的仓库一起注册。它从钉住的提交构建 BedrockUILib，使用方不需要准备库的 checkout；要跟上更新的库，改那条配方里的版本号和 sha 即可。只有想跑测试（`--tests=y`，会直接编译库的模型层源码）时才需要先备好库的 checkout。

产物在 `bin/BUL-LegacyRemoteCallApi/`。LeviLamina 版本和两个依赖锁在同一发布上：只升一边，加载时会表现为缺 `ll` 符号。

LSE 换到别的 LegacyRemoteCall 版本时，改 `xmake.lua` 里的 `add_requires` 即可，包会编新的 tag。改过链接设置后如果报找不到 `bedrock_runtime_api.lib`，先 `xmake clean` 一次。

## 测试
```bash
xmake f -y -p windows -a x64 -m debug --target_type=client --tests=y --bul_dir=../BedrockUILib
xmake build BUL-LegacyRemoteCallApiTests
xmake run BUL-LegacyRemoteCallApiTests
```

## 许可证

MIT（见 [LICENSE](LICENSE)）。
