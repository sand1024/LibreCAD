# LibreCAD Action Documentation Markdown Format Specification

## 1. Overview

Action documentation files (`.md`) store the localized help payload (`LC_ActionDescriptorHelp`) for LibreCAD actions (`LC_ActionDescriptor`).

- **Encoding:** UTF-8 (an optional UTF-8 BOM is stripped on load).
- **Line endings:** LF (`\n`) or CRLF (`\r\n`).
- **Rendering labels:** Fixed UI headings (`Goal`, `Program waits for`, `What you see`, etc.) are omitted from `.md` files and supplied by the renderer via Qt `tr()`.
- **Non-documentation metadata:** Action RTTI, group, capabilities, default CLI commands, and toolbar/menu UI metadata (`displayName`, `icon`, `description`) are **not** stored in `.md`; they remain in C++ / registry metadata.
- **Parsing vs. semantic validation:** `LC_ActionDescriptorMdParser::parse()` validates Markdown syntax, structure, and placeholder/link formatting; cross-field semantic checks (e.g., `[[option:...]]`, `[[choice:...]]`, and `relatedActions` integrity) are performed by `LC_ActionDescriptor::validate()`.

---

## 2. Document Structure & Syntax Rules

### 2.1 YAML Frontmatter (Required)

Every `.md` file must begin on line 1 with a YAML frontmatter block delimited by `---`:

```markdown
---
id: DrawLineAngle
relatedActions:
  - DrawLine
  - DrawLineHorizontal
  - DrawLineVertical
---
```

| Field | Required | Format | Constraints |
| --- | --- | --- | --- |
| `id` | Yes | `id: <ActionId>` or `id: "<ActionId>"` | Non-empty string; must exactly match `LC_ActionDescriptor::id()`. |
| `relatedActions` | No | YAML block list (`- <ActionId>`) or inline flow list (`[<Id1>, <Id2>]`, `[]`) | Ranked list of related action IDs, strongest first. Omitted key, empty block (`relatedActions:`), or `[]` yields an empty list. Empty items and duplicate items are ignored on parse; scalar non-list values are errors. |

- Blank lines and `#` comment lines inside the frontmatter are ignored.
- Unknown or duplicate keys are errors.
- Unterminated frontmatter (missing closing `---`) is an error.

---

### 2.2 Section Markers (`#sectionId`)

Top-level sections are introduced by `#` **with no space** after `#` (parsed by CommonMark/`md4c` as a paragraph rather than an H1 heading). Writing `# about` with a space is an error.

| Section Marker | Requirement | Purpose |
| --- | --- | --- |
| `#about` | **Required** | High-level summary (`goal`, `usedFor`, `results`). |
| `#howToUse` | Optional | Ordered step-by-step usage instructions. |
| `#statuses` | Optional | Interactive tool states and prompts. |
| `#commands` | Optional | Interactive sub-commands accepted during execution. |
| `#options` | Optional | Controls shown in the Tool Options panel. |
| `#results` | **Required** | Outcome and visual feedback (`description`, optional `feedback`). |
| `#tips` | Optional | Usage notes and best practices. |

**Constraints:**
- Sections may not be repeated (no duplicate `#sectionId`).
- Any prose before the first `#sectionId` is an error.
- When an optional section is present, it must contain at least one valid entry.
- A blank line (or block boundary) is required *before* a `#sectionId` or `##field` marker when preceded by prose; a blank line *after* a marker is optional.

---

### 2.3 Whitespace, Line Breaks, and Forbidden Markdown Constructs

- **Single newline (`\n`)** inside a paragraph or list item: soft line wrap, converted to a single space `' '`.
- **Hard line break** (`\` or two trailing spaces before `\n`): converted to `'\n'`.
- **Blank line (`\n\n`)** inside a multi-paragraph prose field: separates paragraphs, joined as `"\n\n"` in `LC_CompoundString`.
- **Forbidden constructs:**
    - Ordered lists (`1. ...`)
    - Nested lists
    - Blockquotes (`> ...`)
    - Fenced or indented code blocks
    - Horizontal rules (`---`, `***`) outside the frontmatter
    - Raw HTML blocks or inline HTML tags
    - Tables
    - Images (`![alt](url)`)
    - Inline emphasis (`*italic*`, `_italic_`, `**bold**`, `__bold__`), except the leading `**Step Name:**` prefix in `#howToUse` bullet items
    - Headings other than `###` (level 3), or `###` outside `#statuses`, `#commands`, and `#options`

---

## 3. Section Specifications (Long and Short Formats)

### 3.1 `#about` (Required)

Populates `LC_ActionDescriptorAbout` (`goal`, `usedFor`, `results`). All three values are **mandatory**. Supports two formats (do not mix both inside the same `#about` section):

#### Short Format (Positional Bullet List)
A single `- ` bullet list with **exactly 3 items** in fixed order:
1. `goal`
2. `usedFor`
3. `results`

```markdown
#about
- Place lines with an exact direction and length...
- Laying out a rafter, a brace or a hatch line...
- One click sequence produces one line...
```

#### Long Format (Named Field Markers)
Three `##` field markers (no space after `##`, any order, no duplicates), each followed by 1+ paragraphs:
- `##goal` (required)
- `##usedFor` (required)
- `##results` (required)

```markdown
#about

##goal
Place lines with an exact direction and length...

##usedFor
Laying out a rafter, a brace or a hatch line...

##results
One click sequence produces one line...
```

---

### 3.2 `#howToUse` (Optional)

Populates `QList<LC_NamedDescription>`. If present, must contain at least 1 bullet item.

- **Syntax:** Unordered bullet list (`- `) only; bare paragraphs are rejected.
- **Item format:**
  ```markdown
  - **Step Name:** Description prose with optional [[type:value]] placeholders.
  ```
    - The leading `**...**` bold span maps to `LC_NamedDescription::name`.
    - Trailing separators (`:`, `：`, `-`, `–`, `—`) inside `**...**`, or immediately following `**...**`, are stripped automatically.
    - `name` must be **plain text** (no `[[...]]` placeholders or links).
    - If the leading `**...**` is missing or empty, the parser logs an error via `LC_ERR`, records a parse error, and falls back to `name = ""`.
    - Remaining text in the bullet item maps to `LC_NamedDescription::description` (`LC_CompoundString`).

---

### 3.3 `#statuses` (Optional)

Populates `QList<LC_ActionDescriptorStatus>`. If present, must contain at least 1 `###` status block.

Each status starts with a level-3 heading (`###` **with a space**):

```markdown
### Position
Takes the point the new line starts from, or its middle or end when [[option:Line Snap]] asks for another anchor.

##waits
The position of the line's anchor point, by a [[do:click]] or typed coordinates.

##see
The prompt reads [[prompt:Specify position]] and offers a [[key:Ctrl]] hint...

##can
- [[do:Click]] to accept the position under the cursor...
- Hold [[key:Shift]] while clicking...
```

| Element | Required | Tag (Short / Long Alias) | Target Field & Type | Constraints |
| --- | --- | --- | --- | --- |
| Status Heading | **Yes** | `### <Name>` | `status` (`QString`) | Non-empty plain text; no `[[...]]` or links. |
| Description | **Yes** | *(none — direct paragraph(s) after `###`)* | `statusDescription` (`LC_CompoundString`) | 1+ paragraphs directly under `### <Name>`, before the first `##` tag. |
| Waits For | **Yes** | `##waits` *(alias: `##programWaitsFor`)* | `programWaitsFor` (`LC_CompoundString`) | 1+ paragraphs. |
| What You See | **Yes** | `##see` *(alias: `##whatYouSee`)* | `whatYouSee` (`LC_CompoundString`) | 1+ paragraphs. |
| What You Can Do | **Yes** | `##can` *(alias: `##whatYouCanDo`)* | `whatYouCanDo` (`LC_CompoundStringsList`) | At least 1 item; accepts `- ` bullets **or** `\n\n`-separated paragraphs (do not mix both in one `##can` block). |

**Constraints:**
- No `##` tag or prose may appear before the first `### <Name>` in `#statuses`.
- Every `### <Name>` status block must provide all 4 components (no duplicate `##` tags within the same status).

---

### 3.4 `#commands` (Optional)

Populates `QList<LC_ActionDescriptorCommand>`. If present, must contain at least 1 `###` command block.

```markdown
#commands

### angle {Position}
- Offered while the tool waits for the position, and only for the free-angle lines; the horizontal and vertical variants have a fixed direction.
- Switches to the angle prompt, where the direction of the line is typed in degrees instead of being taken from the options.
```

| Element | Required | Target Field | Constraints |
| --- | --- | --- | --- |
| `### <command> {<state>}` | **Yes** | `command`, `state` (`QString`) | Both `<command>` and `<state>` must be non-empty plain text (no `[[...]]` or links). `<state>` normally matches a `### <Name>` status or `"Any state"`. |
| Bullet 1 (`- ...`) | **Yes** | `availableWhen` (`LC_CompoundString`) | Exactly 2 bullet items per command; bullet 1 is `availableWhen`. |
| Bullet 2 (`- ...`) | **Yes** | `description` (`LC_CompoundString`) | Bullet 2 is `description`. |

- Bare prose before the first `###` or outside bullet items is an error.

---

### 3.5 `#options` (Optional)

Populates `QList<LC_ActionDescriptorOption>`. If present, must contain at least 1 `###` option block.

```markdown
#options

### Angle {double}
Direction of the line in degrees, in the current angle basis.

### Length type {choice | Line | By X | By Y | Free}
How the length value is applied. [[choice:Line]] uses it as the length of the line...

### To Angle Reference {boolean}
When on, a horizontal or vertical line is measured against the axis of the angle reference.
```

| Element | Required | Target Field | Constraints |
| --- | --- | --- | --- |
| `### <Label> {<type>}` or `### <Label> {choice \| <c1> \| <c2> ...}` | **Yes** | `label`, `type`, `choices` | `<Label>` is non-empty plain text. Must end with `{...}` type specification. |
| Prose paragraph(s) directly under `###` | **Yes** | `description` (`LC_CompoundString`) | At least 1 paragraph (multiple paragraphs joined by `"\n\n"`). |

**Allowed `<type>` values (case-insensitive):**

| Markdown Type | Alias | C++ Enum (`LC_ActionDescriptorOptionType`) | `choices` (`\| ...`) |
| --- | --- | --- | --- |
| `text` | `input` | `Text` | Forbidden |
| `boolean` | `check` | `Boolean` | Forbidden |
| `integer` | — | `Integer` | Forbidden |
| `double` | — | `Double` | Forbidden |
| `point` | — | `Point` | Forbidden |
| `button` | — | `Button` | Forbidden |
| `choice` | — | `Choice` | **Required** (`>= 1` non-empty item) |

---

### 3.6 `#results` (Required)

Populates `LC_ActionDescriptorResults` (`description`, optional `feedback`). Supports two formats (do not mix both inside the same `#results` section):

#### Short Format (Positional Bullet List)
A single `- ` bullet list with **1 or 2 items**:
1. `description` (required)
2. `feedback` (**optional**)

```markdown
#results
- One accepted position creates one line in the direction and length currently set...
- The line follows the cursor before it is placed...
```

#### Long Format (Named Field Markers)
`##` field markers (no space after `##`, no duplicates), each followed by 1+ paragraphs:
- `##description` (**required**)
- `##feedback` (**optional**)

```markdown
#results

##description
One accepted position creates one line in the direction and length currently set...

##feedback
The line follows the cursor before it is placed...
```

---

### 3.7 `#tips` (Optional)

Populates `QList<LC_CompoundString>`. If present, must contain at least 1 item.

- Accepts `- ` bullet list items **or** `\n\n`-separated paragraphs.

```markdown
#tips

- Choose the length type before placing the first line: [[choice:By X]] and [[choice:By Y]]...
- Hold [[key:Shift]] while clicking at the position prompt...
```

---

## 4. Inline Placeholders, Links, and Escaping

### 4.1 Semantic Placeholders (`[[type:value]]`)

Each `[[type:value]]` token in prose is converted sequentially into `%1`, `%2`, ... in `LC_CompoundString::m_text` with a corresponding `LC_CompoundStringPlaceholder` entry.

| Markdown Syntax | C++ Enum (`LC_CompoundStringPlaceholderType`) | Meaning & Constraints |
| --- | --- | --- |
| `[[key:Shift]]` | `Key` | Key, chord, or modifier (`Shift`, `Ctrl`, `Ctrl+Z`, `Enter`, `Esc`). |
| `[[do:Click]]` | `Action` | Pointer gesture (`Click`, `click`, `Right-click`, `Double-click`, `drag`). |
| `[[prompt:Specify position]]` | `Prompt` | Verbatim prompt text shown in the UI/command line. |
| `[[command:angle]]` / `[[cmd:@]]` | `Command` | Command-line keyword (`angle`, `lentype`, `s`, `@`). |
| `[[ui:Tool Options]]` | `UiElement` | Labeled UI element or surface (`command line`, `Tool Options`, `Line`). |
| `[[option:Angle]]` | `Option` | Must match an option `label` declared in `#options` (checked by `validate()`). |
| `[[choice:Free]]` | `Choice` | Must match a choice value declared in a `choice` option in `#options` (checked by `validate()`). |

**Placeholder constraints:**
- `value` must be non-empty (trimmed; colons inside `value` such as `[[prompt:Enter angle:]]` are allowed because parsing splits on the first `:`).
- Unknown types, unclosed `[[`, and nested `[[` are errors.
- Maximum **99** placeholders + links in a single `LC_CompoundString` (`%1..%99`).
- Inside inline code spans (`` `...` ``), `[[...]]` is **not** parsed as a placeholder and stays literal text.

---

### 4.2 Cross-Reference Links (`[[kind:...]]` and `[Label](target)`)

Both bracket links and standard Markdown links map to `LC_CompoundStringPlaceholder` (`type = UiElement`). When no custom label is provided (`[[page:id]]`, `[[action:id]]`), `placeholder.text` is empty and resolved to the target page/action title at render time.

| Bracket Syntax | Markdown Link Syntax | `linkKind` | `targetId` | `targetAnchor` | `text` |
| --- | --- | --- | --- | --- | --- |
| `[[action:DrawLine]]` | — | `Action` | `"DrawLine"` | `""` | `""` (auto) |
| `[[action:DrawLine\|2 Points]]` | `[2 Points](action:DrawLine)` | `Action` | `"DrawLine"` | `""` | `"2 Points"` |
| `[[action:DrawLine#options\|Options]]` | `[Options](action:DrawLine#options)` | `Action` | `"DrawLine"` | `"options"` | `"Options"` |
| `[[group:line]]` | `[Line tools](group:line)` | `Group` | `"line"` | `""` | `""` / `"Line tools"` |
| `[[page:snapping#grid]]` | `[Grid](page:snapping#grid)` | `Page` | `"snapping"` | `"grid"` | `""` / `"Grid"` |
| `[[anchor:#options\|Options]]` | `[Options](#options)` | `Anchor` | `""` | `"options"` | `"Options"` |

**Link constraints:**
- Explicit labels (after `|` or inside `[Label]`) must be non-empty plain text (no `[[...]]` or nested links).
- `action:`, `group:`, and `page:` targets require a non-empty id; `#anchor` or `#...` after id requires a non-empty anchor.
- External URLs (`http://`, `https://`) and unknown schemes are errors.

---

### 4.3 Percent (`%`) Rules in Prose

Because `LC_CompoundString` expands placeholders via `%1..%99` / `QString::arg()`:
- Unescaped `%0..%99` (e.g., `%1`) and `%%` anywhere in Markdown prose (including inside inline code spans) are **errors**.
- Single `%` not followed by a digit or `%` (e.g., `100%`, `50% off`) is **valid**.
- A literal `%` immediately before a placeholder (`100%[[key:Shift]]` without a separating space) is an **error**, because it produces `100%%1`.

---

## 5. Detailed Mapping: JSON Schema to Action Markdown Format

### 5.1 Root & Metadata Fields

| JSON Path | Stored in `.md`? | Markdown Target | Notes |
| --- | --- | --- | --- |
| `schemaVersion` | No | — | JSON serialization metadata only. |
| `action.id` | **Yes** | Frontmatter `id: <value>` | Verified against `LC_ActionDescriptor::id()`. |
| `action.rtti` | No | — | Defined in C++ (`RS2::ActionType`). |
| `action.group` | No | — | Defined in C++ (`LC_ActionDescriptor::m_group`). |
| `action.capabilities` | No | — | Defined in C++ (`LC_ActionCapabilities`). |
| `action.defaultCommands` | No | — | Defined in C++ (`LC_CommandItem`). |
| `action.ui` | No | — | Defined in C++ (`LC_ActionDescriptorUi`). |
| `action.related_actions` | **Yes** | Frontmatter `relatedActions` list | Optional ranked list of action IDs (`LC_ActionDescriptorHelp::relatedActions`). |

---

### 5.2 Help Content Mapping

| JSON Path | Markdown Short Format | Markdown Long Format |
| --- | --- | --- |
| `action.about.goal` | `#about` -> bullet 1 (`- ...`) | `#about` -> `##goal` |
| `action.about.usedFor` | `#about` -> bullet 2 (`- ...`) | `#about` -> `##usedFor` |
| `action.about.results` | `#about` -> bullet 3 (`- ...`) | `#about` -> `##results` |
| `action.howToUse[i].name` | `#howToUse` -> `- **<name>:** ...` | *(same)* |
| `action.howToUse[i].description` | `#howToUse` -> `- **...:** <description>` | *(same)* |
| `action.statuses[i].status` | `#statuses` -> `### <status>` | *(same)* |
| `action.statuses[i].statusDescription` | Paragraph(s) directly under `### <status>` | *(same)* |
| `action.statuses[i].programWaitsFor` | `##waits` | `##programWaitsFor` |
| `action.statuses[i].whatYouSee` | `##see` | `##whatYouSee` |
| `action.statuses[i].whatYouCanDo[]` | `##can` -> `- <item>` (or `\n\n` items) | `##whatYouCanDo` -> `- <item>` |
| `action.commands[i].command` | `#commands` -> `### <command> {<state>}` | *(same)* |
| `action.commands[i].state` | `#commands` -> `### <command> {<state>}` | *(same)* |
| `action.commands[i].availableWhen` | `#commands` -> bullet 1 (`- ...`) | *(same)* |
| `action.commands[i].description` | `#commands` -> bullet 2 (`- ...`) | *(same)* |
| `action.options.items[i].label` | `#options` -> `### <label> {<type>...}` | *(same)* |
| `action.options.items[i].type` | `#options` -> `{<type>}` (if not `choice`) | *(same)* |
| `action.options.items[i].choices[]` | `#options` -> `{choice \| <c0> \| <c1> \| ...}` | *(same)* |
| `action.options.items[i].description` | Paragraph(s) directly under `### <label> {...}` | *(same)* |
| `action.results.description` | `#results` -> bullet 1 (`- ...`) | `#results` -> `##description` |
| `action.results.feedback` | `#results` -> bullet 2 (`- ...`, optional) | `#results` -> `##feedback` (optional) |
| `action.tips[i]` | `#tips` -> `- <tip>` (or `\n\n` paragraph) | *(same)* |

---

### 5.3 Prose & Placeholder Object Mapping

In JSON, text fields have two representations:

1. **Plain JSON string:**
   ```json
   "description": "Type 0 to set the angle back to zero."
   ```
   Maps directly to plain Markdown prose:
   ```markdown
   Type 0 to set the angle back to zero.
   ```

2. **Compound string object (`string` + `placeholders`):**
   ```json
   {
     "string": "With the length type set to %1 the first click only anchors the line, and a second %2 fixes its end.",
     "placeholders": [
       { "index": 1, "type": "choice", "text": "Free" },
       { "index": 2, "type": "action", "text": "click" }
     ]
   }
   ```
   Each `%N` token in `"string"` is replaced in-place by `[[<mdType>:<text>]]` using the placeholder entry with `"index": N`:

   | JSON `placeholders[].type` | Markdown `[[<mdType>:...]]` |
   | --- | --- |
   | `"key"` | `[[key:...]]` |
   | `"action"` | `[[do:...]]` |
   | `"prompt"` | `[[prompt:...]]` |
   | `"command"` | `[[command:...]]` |
   | `"uiElement"` | `[[ui:...]]` |
   | `"option"` | `[[option:...]]` |
   | `"choice"` | `[[choice:...]]` |

   Resulting Markdown:
   ```markdown
   With the length type set to [[choice:Free]] the first click only anchors the line, and a second [[do:click]] fixes its end.
   ```