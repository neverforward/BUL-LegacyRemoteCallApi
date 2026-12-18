// BedrockUILib 脚本导入层的类型声明（LSE / TypeScript）
//
//   import ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");
//
// 只描述脚本看到的形状：窗口是 JSON 文档，事件靠轮询。

declare namespace BedrockUILib {
  /** 长度：数字是 GUI 单位（px），字符串带单位，例如 "1.5em"、"50%"、"12px" */
  type Length = number | string;

  /** 颜色："#RRGGBB"、"#AARRGGBB"，或 [r, g, b] / [r, g, b, a]（0-255） */
  type Color = string | [number, number, number] | [number, number, number, number];

  /** 内边距 / 外边距：一个值，或 CSS 那样的 1-4 个值 */
  type Padding = Length | Length[];

  interface StyleDocument {
    color?: Color;
    backgroundColor?: Color;
    borderColor?: Color;
    accentColor?: Color;
    borderWidth?: Length;
    gap?: Length;
    fontSize?: Length;
    padding?: Padding;
    margin?: Padding;
    width?: Length;
    height?: Length;
    minWidth?: Length;
    minHeight?: Length;
    maxWidth?: Length;
    maxHeight?: Length;
    lineHeight?: Length;
    borderRadius?: Length;
    letterSpacing?: Length;
    textAlign?: "left" | "center" | "right";
    visibility?: "visible" | "hidden";
    textTransform?: "none" | "uppercase" | "lowercase" | "capitalize";
    whiteSpace?: "normal" | "nowrap" | "pre";
    verticalAlign?: "top" | "middle" | "bottom";
    display?: "block" | "none";
    fontWeight?: "normal" | "bold";
    fontStyle?: "normal" | "italic";
    opacity?: number;
    obfuscated?: boolean;
  }

  interface NodeBase {
    /** 事件里回传的 id；交互控件不写 id 时会拿到自动生成的 auto-<n> */
    id?: string;
    className?: string;
    /** 在 row / column 里占剩余空间的比例（> 0 才生效） */
    stretch?: number;
    margin?: Length;
    width?: Length;
    height?: Length;
    minWidth?: Length;
    minHeight?: Length;
    maxWidth?: Length;
    maxHeight?: Length;
    style?: StyleDocument;
    /** 让本来不交互的节点（label / badge / 容器）也发 click 事件 */
    clickable?: boolean;
  }

  interface LabelNode extends NodeBase {
    type: "label" | "text";
    text?: string;
    /** 字号倍数，相对于主题字号 */
    size?: number;
    color?: Color;
    align?: "left" | "center" | "right";
    verticalAlign?: "top" | "center" | "bottom";
    wrap?: boolean;
    maxWidth?: Length;
    maxLines?: number;
    lineSpacing?: number;
    elide?: boolean;
    muted?: boolean;
  }

  interface ButtonNode extends NodeBase {
    type: "button";
    text?: string;
    variant?: "default" | "secondary" | "destructive" | "outline" | "link";
    size?: "xsmall" | "small" | "default" | "large";
    disabled?: boolean;
  }

  interface BadgeNode extends NodeBase {
    type: "badge";
    text?: string;
    variant?: "default" | "secondary" | "outline" | "destructive";
  }

  interface InputNode extends NodeBase {
    type: "input" | "textfield";
    value?: string;
    placeholder?: string;
    kind?: "text" | "password" | "search" | "file";
    disabled?: boolean;
    invalid?: boolean;
    required?: boolean;
    maxLength?: number;
    chooseText?: string;
    emptyFileText?: string;
  }

  interface CheckboxNode extends NodeBase {
    type: "checkbox";
    text?: string;
    checked?: boolean;
    indeterminate?: boolean;
    readOnly?: boolean;
    disabled?: boolean;
    invalid?: boolean;
    required?: boolean;
  }

  interface SwitchNode extends NodeBase {
    type: "switch" | "toggle";
    text?: string;
    checked?: boolean;
    readOnly?: boolean;
    disabled?: boolean;
    invalid?: boolean;
    required?: boolean;
  }

  interface SelectItem {
    value: string;
    label?: string;
    disabled?: boolean;
  }

  interface SelectNode extends NodeBase {
    type: "select" | "dropdown";
    placeholder?: string;
    value?: string;
    items?: SelectItem[];
    disabled?: boolean;
    required?: boolean;
    open?: boolean;
  }

  interface RadioOption {
    value: string;
    text?: string;
    disabled?: boolean;
  }

  interface RadioNode extends NodeBase {
    type: "radio" | "radiogroup";
    value?: string;
    options?: RadioOption[];
    direction?: "vertical" | "horizontal";
    gap?: Length;
    disabled?: boolean;
    readOnly?: boolean;
    invalid?: boolean;
    required?: boolean;
  }

  interface StackNode extends NodeBase {
    type: "row" | "column" | "stack" | "hstack" | "vstack";
    gap?: Length;
    children?: Node[];
  }

  interface GridNode extends NodeBase {
    type: "grid";
    columns?: number;
    gap?: Length;
    children?: Node[];
  }

  interface ScrollNode extends NodeBase {
    type: "scroll" | "scrollview";
    viewport?: Length;
    wheelStep?: Length;
    scrollbar?: boolean;
    /** 内容节点；和 children 二选一 */
    content?: Node;
    children?: Node[];
  }

  interface FieldNode extends NodeBase {
    type: "field";
    label?: string;
    description?: string;
    orientation?: "vertical" | "horizontal";
    gap?: Length;
    disabled?: boolean;
    invalid?: boolean;
    required?: boolean;
    control?: Node;
  }

  interface Track {
    value?: number;
    weight?: number;
  }

  interface TableCell {
    row: number;
    column: number;
    control: Node;
  }

  interface TableNode extends NodeBase {
    type: "table";
    columns?: (number | Track)[];
    rows?: (number | Track)[];
    columnGap?: Length;
    rowGap?: Length;
    padding?: Length;
    cellPadding?: Length;
    border?: boolean;
    borderColor?: Color;
    cells?: TableCell[];
  }

  type Node =
    | LabelNode
    | ButtonNode
    | BadgeNode
    | InputNode
    | CheckboxNode
    | SwitchNode
    | SelectNode
    | RadioNode
    | StackNode
    | GridNode
    | ScrollNode
    | FieldNode
    | TableNode;

  interface ThemeDocument {
    text?: Color;
    textMuted?: Color;
    panel?: Color;
    panelBorder?: Color;
    accent?: Color;
    primary?: Color;
    primaryHover?: Color;
    primaryText?: Color;
    button?: Color;
    buttonHover?: Color;
    secondary?: Color;
    secondaryHover?: Color;
    destructive?: Color;
    destructiveHover?: Color;
    destructiveText?: Color;
    input?: Color;
    inputHover?: Color;
    inputBorder?: Color;
    invalid?: Color;
    fontScale?: number;
    fontSize?: number;
    gap?: number;
    scrim?: number;
    windowPadding?: number;
    padding?: Padding;
    color?: Color;
    background?: Color;
    border?: Color;
    borderWidth?: Length;
    borderRadius?: number;
    opacity?: number;
    letterSpacing?: number;
    bold?: boolean;
    italic?: boolean;
    obfuscated?: boolean;
    textAlign?: "left" | "center" | "right";
    lineHeight?: Length;
    textTransform?: "none" | "uppercase" | "lowercase" | "capitalize";
    whiteSpace?: "normal" | "nowrap" | "pre";
    verticalAlign?: "top" | "middle" | "bottom";
  }

  /** 窗口文档：root 是根节点；只写 children 时按 column 处理 */
  interface WindowDocument {
    theme?: ThemeDocument;
    root?: Node;
    type?: Node["type"];
    children?: Node[];
    gap?: Length;
  }

  interface UiEvent {
    type: "click" | "change" | "submit" | "close";
    id?: string;
    /** change 的值：文本控件是字符串，勾选控件是布尔 */
    value?: string | boolean;
  }

  interface BedrockUI {
    /** 导入层对应的 API 版本 */
    readonly apiVersion: number;
    list(): string[];
    has(name: string): boolean;

    version(): string;
    open(document: WindowDocument): boolean;
    close(): boolean;
    isOpen(): boolean;
    pollEvent(): UiEvent | null;
    pollEvents(): UiEvent[];
    drain(handler: (event: UiEvent) => void): number;

    setText(id: string, text: string): boolean;
    getText(id: string): string;
    setValue(id: string, value: string): boolean;
    getValue(id: string): string;
    setChecked(id: string, checked: boolean): boolean;
    getChecked(id: string): boolean;
    setEnabled(id: string, enabled: boolean): boolean;
    exists(id: string): boolean;
    ids(): string[];

    setTheme(document: ThemeDocument): boolean;
    getTheme(): ThemeDocument | null;
    lastError(): string;

    bind(name: string): (...args: unknown[]) => unknown;
  }
}

declare const ui: BedrockUILib.BedrockUI;
export = ui;
