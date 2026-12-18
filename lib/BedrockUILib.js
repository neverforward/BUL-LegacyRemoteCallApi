// BedrockUILib.js —— 脚本侧导入层
//
// 用法（QuickJS / Node.js 引擎）:
//
//   const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");
//
//   ui.open({
//     root: {
//       type: "column",
//       children: [
//         { type: "label", text: "设置", size: 1.4 },
//         { type: "row", gap: 4, children: [
//           { type: "button", id: "ok", text: "确定" },
//           { type: "button", id: "cancel", text: "取消", variant: "secondary" }
//         ]}
//       ]
//     }
//   });
//
//   mc.listen("onTick", () => {
//     const event = ui.pollEvent();
//     if (!event) return;
//     if (event.type === "click" && event.id === "ok") {
//       log("value=" + ui.getValue("input"));
//       ui.close();
//     }
//   });
//
// 说明:
//   · 函数在首次使用时才与库绑定，之后复用；库不存在时调用被忽略并警告一次。
//   · open / setTheme 直接传对象（LSE 会把对象递归转给原生侧），不要自己转字符串。
//   · 事件只能在游戏线程轮询，因为渲染线程不能回调脚本。

'use strict';

const NAMESPACE = "BedrockUILib";
const API_VERSION = 1;

const NAMES = [
  "version",
  "open",
  "close",
  "isOpen",
  "pollEvent",
  "pollEvents",
  "setText",
  "getText",
  "setValue",
  "getValue",
  "setChecked",
  "getChecked",
  "setEnabled",
  "exists",
  "ids",
  "setTheme",
  "getTheme",
  "lastError"
];

const bound = Object.create(null);
const warned = Object.create(null);

function logOnce(key, message) {
  if (warned[key]) return;
  warned[key] = true;
  try {
    if (typeof logger !== "undefined" && logger.warn) logger.warn("[BedrockUILib] " + message);
    else if (typeof console !== "undefined" && console.warn) console.warn("[BedrockUILib] " + message);
  } catch (_) {
    /* 日志不可用时保持安静 */
  }
}

function importFn(name) {
  if (typeof ll === "undefined" || typeof ll.import !== "function") {
    logOnce("no-ll", "ll.import 不可用（没装 LegacyRemoteCall / LSE?）—— 对 " + name + " 的调用被忽略");
    return function noop() {
      return null;
    };
  }
  let fn = null;
  try {
    fn = ll.import(NAMESPACE, name);
  } catch (err) {
    logOnce("throw:" + name, "导入 " + name + " 抛异常: " + err);
  }
  if (typeof fn !== "function") {
    logOnce("missing:" + name, "库里没有 " + name + "（版本不匹配? 需要 API " + API_VERSION + "）");
    return function noop() {
      return null;
    };
  }
  return fn;
}

function bind(name) {
  if (bound[name]) return bound[name];
  const fn = importFn(name);
  bound[name] = fn;
  return fn;
}

const api = {
  /** 这个导入层对应的脚本 API 版本；`apiVersion()` 返回库那边的值 */
  apiVersion: API_VERSION,
  /** 库导出了哪些函数 */
  list: function list() {
    return NAMES.slice();
  },
  /** 库里有没有这个函数（不代表 LSE 已加载） */
  has: function has(name) {
    return NAMES.indexOf(name) >= 0;
  },

  /** 库的版本号，例如 "26.60.1" */
  version: function version() {
    return bind("version")();
  },

  /** 打开一个窗口。参数是描述窗口的对象；已有窗口时返回 false */
  open: function open(document) {
    return bind("open")(document) === true;
  },

  /** 关闭当前窗口 */
  close: function close() {
    return bind("close")() === true;
  },

  /** 是否有窗口开着 */
  isOpen: function isOpen() {
    return bind("isOpen")() === true;
  },

  /** 取一个事件（没有时返回 null） */
  pollEvent: function pollEvent() {
    const event = bind("pollEvent")();
    return event === null || event === undefined ? null : event;
  },

  /** 取走所有事件 */
  pollEvents: function pollEvents() {
    const events = bind("pollEvents")();
    return Array.isArray(events) ? events : [];
  },

  /** 把当前攒下的事件交给 handler，返回条数 */
  drain: function drain(handler) {
    const events = api.pollEvents();
    if (typeof handler === "function") {
      for (let i = 0; i < events.length; i++) handler(events[i]);
    }
    return events.length;
  },

  /** 改文字（label / button / badge / input） */
  setText: function setText(id, text) {
    return bind("setText")(String(id), String(text)) === true;
  },

  /** 读文字 */
  getText: function getText(id) {
    return bind("getText")(String(id));
  },

  /** 改值（input / select / radio） */
  setValue: function setValue(id, value) {
    return bind("setValue")(String(id), String(value)) === true;
  },

  /** 读值；勾选类控件返回 "true" / "false" */
  getValue: function getValue(id) {
    return bind("getValue")(String(id));
  },

  /** 改勾选状态（checkbox / switch） */
  setChecked: function setChecked(id, checked) {
    return bind("setChecked")(String(id), checked === true) === true;
  },

  /** 读勾选状态（不是勾选类控件时返回 false） */
  getChecked: function getChecked(id) {
    return bind("getChecked")(String(id)) === true;
  },

  /** 启用 / 禁用控件 */
  setEnabled: function setEnabled(id, enabled) {
    return bind("setEnabled")(String(id), enabled !== false) === true;
  },

  /** 当前窗口里有没有这个 id */
  exists: function exists(id) {
    return bind("exists")(String(id)) === true;
  },

  /** 当前窗口所有 id */
  ids: function ids() {
    const list = bind("ids")();
    return Array.isArray(list) ? list : [];
  },

  /** 整窗主题（全局生效）；参数同 open 的描述文档风格 */
  setTheme: function setTheme(document) {
    return bind("setTheme")(document) === true;
  },

  /** 当前主题对象（原生侧直接返回对象，不需要再解析） */
  getTheme: function getTheme() {
    const theme = bind("getTheme")();
    return theme && typeof theme === "object" ? theme : null;
  },

  /** 上一次调用失败的原因（空字符串表示成功） */
  lastError: function lastError() {
    const text = bind("lastError")();
    return typeof text === "string" ? text : "";
  },

  /** 显式绑定一个函数（等价于内部懒绑定，便于调试） */
  bind: bind
};

module.exports = api;
