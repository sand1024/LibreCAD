# LibreCAD Structured Documentation Markdown Format Specification

## 1. Overview

Structured documentation files (`.md`) store localized manual pages (`LC_StructuredDocDescriptor`) and guide groups (`LC_StructuredDocGroup`).

Unlike action reference files (which follow a fixed section schema), manual pages and guide groups contain arbitrary ordered sections (`##`, `###`) and heterogeneous content blocks (`Paragraphs`, `Bullets`, `Steps`, `KeyValue`, `Table`, `Figure`, `MediaText`, `CodeBlock`, `Notice`, `IconLinks`).

- **Encoding:** UTF-8 (an optional UTF-8 BOM is stripped on load).
- **Line endings:** LF (`\n`) or CRLF (`\r\n`).
- **Shared inline grammar:** Uses the same `[[...]]` placeholders, cross-reference links, and `%` rules as Action documentation files.
- **Localization separation:** YAML frontmatter holds **only non-translatable structural/machine metadata**; the Markdown body holds **all localizable text**.

---

## 2. Document Structure & Frontmatter

### 2.1 YAML Frontmatter (Required, Non-Localizable Metadata Only)

Every `.md` file must begin on line 1 with a YAML frontmatter block delimited by `---`:

```markdown
---
id: rel-assistant
parent: snapping
icon: ":/icons/relative_len.lci"
weight: 700
---
```

| Field | Applies To | Required | Target C++ Field | Constraints & Notes |
| --- | --- | --- | --- | --- |
| `kind` | Both | No | — | `page` (default) or `group`. |
| `id` | Both | **Yes** | `m_id` | Non-empty unique identifier (must not contain `:` or whitespace). |
| `parent` | Both | No | `m_parentPageId` | Parent group/page id; empty for top-level books. |
| `icon` | Both | No | `m_iconPath` | Qt resource icon path (e.g. `":/icons/..."`). |
| `weight` | Both | No | `m_sortWeight` | Non-negative integer sort weight (`>= 0`); defaults to `100`. Non-integer or negative values are errors. |

- Blank lines and `#` comment lines inside frontmatter are ignored.
- Localizable keys (`title`, `subtitle`, `summary`, `description`, `keywords`, `home_meta`) are **disallowed** in YAML frontmatter and produce parse errors.
- Unknown or duplicate keys are errors.

---

### 2.2 Document Header & Lead Area (Body, Before First `##`/`###`)

All document-level localizable fields are written in the Markdown body after the closing `---` frontmatter line and before the first `##` or `###` section heading:

| Markdown Element | Applies To | Required | Target C++ Field | Constraints & Notes |
| --- | --- | --- | --- | --- |
| `# <Title>` (H1) | Both | **Yes** | `m_title` | Must be the **first** element in the body. Plain text only (no `[[...]]`, links, or `{...}` attributes). Only one H1 is allowed per file. |
| `_<Subtitle>_` (or `*<Subtitle>*`) | Both | No | `m_subtitle` | Single paragraph **directly after** `# <Title>` whose entire content is wrapped in italics (stripped to plain text; no `[[...]]` or links). Any subsequent all-italic paragraph is treated as summary/description prose. Rendered in the header subtitle slot on both `page` and `group` (on `group`, falls back to `"%1 topics"` when omitted and children exist or no sections are authored). |
| Plain prose paragraph(s) | `page` / `group` | No | `m_summary` / `m_description` | One or more paragraphs before the first `##`/`###` heading (joined with `"\n\n"`). `[[...]]` placeholders and cross-reference links are errors. |
| `- <keyword>` bullet list | Both | No | `m_primaryKeywords` | At most one unordered `- ` list before the first `##`/`###` heading. Plain text items only (no nested lists, no `[[...]]` or links); empty and duplicate items are skipped. |
| `> [!META]` blockquote | `group` *(error on `page`)* | No | `m_homeMetaText` | At most one `> [!META]` blockquote before the first `##`/`###` heading (plain text, no `[[...]]` or links). Used on home cards instead of topic count (e.g. `Tool families`). |

**Lead-area constraints:**
- Ordered lists, tables, code blocks, figures/images, horizontal rules, `:::media`, `:::icon-links`, and notice blockquotes (`[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]`, or bare `>`) are **errors** before the first `##`/`###` heading.
- A `page` or `group` may have zero sections (frontmatter and lead area only).

**Group example (`snapping.md`):**
```markdown
---
id: snapping
kind: group
parent: drafting
icon: ":/icons/snap_intersection.lci"
weight: 100
---

# Snapping

The pointer locks onto exact geometry. These pages cover the modes, the toolbar, the indicator, and the two modes with a value to set.

## ...
```

**Group with `home_meta` example (`tools-reference.md`):**
```markdown
---
id: tools-reference
kind: group
icon: ":/icons/tools.lci"
weight: 300
---

# Tools Reference

All drawing and modification tools grouped by family.

> [!META]
> Tool families

- Tools
- Commands
```

---

### 2.3 Whitespace, Line Breaks, and Line Wrapping

- **Single newline (`\n`)** inside a paragraph or list item: soft line wrap, converted to `' '` (`MD_TEXT_SOFTBR`), **except** immediately after a leading image in a `Figure` block where `\n` attaches the figure caption (see Section 4.6). Because `MD_FLAG_COLLAPSEWHITESPACE` is enabled, wrapping ordinary prose with a single `\n` produces identical parsed text, search keywords, and rendered output.
- **Hard line break** (`\` or two trailing spaces before `\n`): converted to `'\n'` (`MD_TEXT_BR`).
- **Blank line (`\n\n`)**: separates blocks (`Paragraphs`, `Figure`, lists, `Notice`, etc.).

**Line-wrapping rules:**
- **Safe to wrap:** Ordinary paragraphs (`Paragraphs`, lead summary/description), list items (`Bullets`, `Steps`, `KeyValue`, `:::icon-links` descriptions after `—`), section intros (`_..._` or `intro: ...`), and `Notice` blockquotes (`> ...`).
- **Must NOT be wrapped (single physical line required, or line breaks are significant):**
  - YAML frontmatter entries (`--- ... ---`).
  - Headings (`#`, `##`, `###`, including `{#id +search}`).
  - GFM pipe table rows (`| ... |`) and separator rows (`| - | - |`).
  - Fenced or indented `CodeBlock` lines (newlines are preserved verbatim in `m_codeLines`).
  - `Figure` image lines `![alt](path){w=N}` (keep `![alt](path)` and `{w=N}` on the same line; caption lines after `\n` may be wrapped).
  - Container fences (`:::media {...}`, `:::icon-links`, `:::`).
  - Link targets `(href)` and `[[type:value]]` placeholder tokens.
- **Continuation-line pitfalls:**
  - Do not leave `2+` trailing spaces or a trailing `\` before `\n` (turns a soft wrap into a hard `<br>`).
  - Do not let a wrapped continuation line start with block-level Markdown syntax (`- `, `* `, `+ `, `<digits>. `, `<digits>) `, `> `, `#`, `---`, `===`, `:::`, ```` ``` ````, `~~~`, or `| `), as doing so starts a new block instead of continuing the paragraph.

---

## 3. Sections (`LC_StructuredDocSection`)

Sections are supported on both pages (`LC_StructuredDocDescriptor::m_sections`) and groups (`LC_StructuredDocGroup::m_sections`). They are introduced by CommonMark H2 (`##`) or H3 (`###`) headings with optional trailing attributes `{...}`:

```markdown
## What the Assistant Does {#what +search}

### The Panel, Part by Part {#anatomy}
_Two read-only rows, one block per parameter, and a switch underneath._
```

| Syntax Part | Target C++ Field | Constraints & Notes |
| --- | --- | --- |
| `##` / `###` | `m_level` | `2` or `3`. `###` is allowed even before any `##`. A second `#` (H1) or `####`+ are errors. |
| Heading text | `m_title` | Non-empty plain text (before `{...}`); placeholders and links are errors. |
| `{#id}` | `m_id` | Optional stable anchor id (must remain untranslated across locales so `#anchor` links stay valid); empty `""` if omitted. Duplicate non-empty section ids within the same document are errors. |
| `+search` *(or `searchable`)* | `m_searchableInPrimaryMode` | Optional flag inside `{...}`; defaults to `false`. |

- Unknown attributes inside `{...}` are parse errors.

### 3.1 Section Intro (`m_intro`, Short and Long Formats)

An optional short lead line immediately after a `##` or `###` heading (before any content block):

- **Short format (without label):** A single paragraph whose **entire** content is wrapped in italics (`_..._` or `*...*` with no un-italicized prose):
  ```markdown
  ### Guide Labels {#labels}
  _The letter or symbol drawn beside a guide is its label; this is the whole vocabulary._
  ```
- **Long format (with label):** A single paragraph starting with `intro:` (soft line-wrapping within that paragraph is allowed):
  ```markdown
  ### Guide Labels {#labels}
  intro: The letter or symbol drawn beside a guide is its label; this is the whole vocabulary.
  ```

**Constraints:**
- `m_intro` is plain text (`QString`); inline formatting inside `_..._` is stripped to plain text, and `[[...]]` placeholders or cross-reference links are errors inside `m_intro`.
- Only the first paragraph directly under a `##`/`###` heading is treated as `m_intro`. If a subsequent paragraph starts with `intro:`, it is parsed as a normal `Paragraphs` block.
- If the first paragraph after a heading has un-italicized text (e.g., `*Note:* some text`) and does not start with `intro:`, it is parsed as a normal `Paragraphs` block, not `m_intro`.

### 3.2 Group Sections, TOC & Child Topic Placement (`{#topics}`)

On `kind: group` documents, all authored `##`/`###` sections are rendered in order alongside the auto-generated child lists (`Subsections`, `Contents` for adopted external pages, and `Topics`):

- **Custom placement via `{#topics}`:** Adding `{#topics}` to a section heading (e.g. `## Available Tools {#topics}`) injects the group's child lists at that section's position, immediately after any blocks authored inside that section:
  - If only one child category (`Subsections`, `Contents`, or `Topics`) is non-empty, its icon list renders directly under that section heading without a redundant subheading.
  - If multiple child categories are non-empty, they render under `<h3>` subheadings (`Subsections`, `Contents`, `Topics`) inside that section.
- **Default placement (no `{#topics}`):** When no section has `id == "topics"`, all authored sections render first, followed by `Subsections`, `Contents`, and `Topics` as `<h2>` sections.
- **Table of Contents:** When `m_includeToc` is enabled and `m_sections` is non-empty, a TOC is rendered for the group's authored sections (plus `Subsections` / `Contents` / `Topics` when `{#topics}` is not used).
- **Empty-group notice:** `"No guide topics are registered in this section yet."` is only rendered when a group has neither child items nor authored sections.
- **Header subtitle:** When `_<Subtitle>_` (`m_subtitle`) is present on a `group`, it is shown in the header subtitle slot; when empty, `"%1 topics"` is shown if the group has child items or no authored sections.

---

## 4. Block Specifications (`LC_StructuredDocBlock::Kind`)

Inline emphasis (`*em*`, `**strong**`) and inline code spans (`` `code` ``) inside `LC_CompoundString`-backed blocks (`Paragraphs`, `Bullets`, `Steps`, `KeyValue`, `Table`, `Figure` caption, `Notice`, `MediaText`) have their Markdown delimiters stripped to plain text (inside `` `code` ``, `[[...]]` remains literal text and `%` rules still apply).

### 4.1 `Paragraphs` (`LC_StructuredDocBlock::Kind::Paragraphs`)
- Plain Markdown paragraphs separated by `\n\n`.
- Consecutive paragraphs (not starting with an image or an initial `intro:`) are grouped into a single `Paragraphs` block (`m_paragraphs: QList<LC_CompoundString>`).

### 4.2 `Bullets` (`LC_StructuredDocBlock::Kind::Bullets`)
- Unordered bullet list (`- ...`) inside a section, where **no** item begins with a leading `**Key:**` bold prefix (`**...**` with `:` or `：` inside or immediately after `**...**`).
- Items map to `m_bullets` (`QList<LC_CompoundString>`).
- Nested lists are errors.
- Plain-text prefixes such as `- Applied: the command receives...` or `- Clear everything: ...` (without `**...**`) are `Bullets`, not `KeyValue`.

### 4.3 `Steps` (`LC_StructuredDocBlock::Kind::Steps`)
- Ordered numbered list (`1. ...`):
  ```markdown
  1. **Start a command that asks for a point:** Line, Circle, Move and the rest of the drawing tools all wait for one.
  2. **Type a digit, or press one of the shortcuts:** The panel appears at the cursor.
  ```
- Maps to `m_steps` (`QList<LC_NamedDescription>`).
- Leading `**...**` maps to `LC_NamedDescription::name` (plain text; trailing `:`, `：`, `-`, `–`, `—` stripped from inside or immediately after `**...**`); remainder maps to `LC_NamedDescription::description` (`LC_CompoundString`).
- Missing or empty leading `**...**` logs an error via `LC_ERR`, records a parse error, and falls back to `name = ""`.
- Nested lists are errors.

### 4.4 `KeyValue` (`LC_StructuredDocBlock::Kind::KeyValue`)
- Unordered bullet list (`- ...`) inside a section where **every** item starts with `**Key:** Value` (leading `**...**` with `:` or `：` inside or immediately after `**...**`):
  ```markdown
  - **Behaviour:** Drafting Behavior, Relative Position Input Modes: Use Last Used Mode keeps the switch as you left it.
  - **Colours and font:** Drafting Behavior, Relative Position Input Assistant: the font of the panel.
  ```
- Maps to `m_keyValues` (`QList<KeyValueItem>`).
- Leading `**...**` (with trailing `:` / `：` stripped) maps to `KeyValueItem::m_label` (non-empty plain text).
- Remaining text in the item maps to `KeyValueItem::m_value` (`LC_CompoundString`); an empty value after `**Key:**` is allowed.
- Nested lists are errors.
- Mixing items with leading `**...:**` and items without leading `**...:**` in the same unordered list is a parse error.

### 4.5 `Table` (`LC_StructuredDocBlock::Kind::Table`)
- Standard GFM pipe table (`| ... |` + `| - | - |`):
  ```markdown
  | Label {+search +compact} | Guide | What it is |
  | - | - | - |
  | ![](:/icons/guiding_line.lci) X | ![](:/icons/snap_grid.lci) Horizontal ray | A ray from a guiding point parallel to the X axis. |
  ```
- **Column header attributes (`{...}` at end of header cell):**
    - `+search` or `primary` -> `TableColumn::m_searchableInPrimaryMode = true`
    - `+compact` or `compact` -> `TableColumn::m_compactWidth = true` (`white-space: nowrap`, overrides default wrapping)
    - `+wrap` or `wrap` -> `TableColumn::m_allowWrap = true` (opts a leading column out of automatic compact/`nowrap` sizing so it wraps normally; cannot be combined with `+compact`)
    - `<N>%` (e.g. `30%`) -> `TableColumn::m_widthPercent = N` (positive integer `1..100`)
    - Unknown header attributes, combining `+compact` with `+wrap`, or width percentages outside `1..100` are parse errors. 
- **Cell icons:** An optional leading `![](:/icons/...)` at the start of **any body cell (`<td>`)** is extracted into `m_tableCellIcons[row][col]` (with `m_tableRowIcons[row]` retaining column 0's icon for compatibility) and stripped from that cell's `LC_CompoundString` so icons are excluded from plain/searchable text. Body cells without a leading image store `""` in `m_tableCellIcons[row][col]`.
  - Multiple images in the same cell, images placed after cell text, images in header cells (`<th>`), images with non-empty alt text or image title, or `{w=...}` inside table cells are parse errors.
- **Constraints:** Every data row must have the same number of cells as the header row.

### 4.6 `Figure` (`LC_StructuredDocBlock::Kind::Figure`)
- A paragraph beginning with `![alt](imagePath)` optionally followed by `{w=<px>}` (or image title `"<px>"`) and an optional caption in the **same paragraph** (separated by a single `\n` without a blank line):
  ```markdown
  ![Visual Snap guides and a derived point](:/help_data/figures/vs_overall.png){w=560}
  A derived point at a distance from an endpoint, aligned vertically with it.
  ```
- Maps to:
  - `m_imageAlt`: image alt text (`QString`)
  - `m_imagePath`: image path (`QString`, non-empty)
  - `m_imageMaxWidthPx`: positive integer from `{w=N}` or title `"N"` (`0` if omitted)
  - `m_caption`: prose after the image within the same paragraph (`LC_CompoundString`, empty if omitted)
- A blank line (`\n\n`) ends the `Figure` block so subsequent paragraphs form a `Paragraphs` block.
- **Constraints:** Images appearing mid-paragraph, multiple images in the same paragraph, invalid `{w=...}` syntax, or non-positive width values are parse errors.

### 4.7 `Notice` (`LC_StructuredDocBlock::Kind::Notice`)
- Blockquote (`>`) callout inside a section:
  ```markdown
  > [!TIP]
  > Every field is filled from the point the cursor had when the panel opened.
  ```
- Optional tag at the start of the blockquote sets `m_noticeKind`:
  - `[!NOTE]` -> `NoticeKind::Note`
  - `[!TIP]` -> `NoticeKind::Tip`
  - `[!IMPORTANT]` -> `NoticeKind::Important`
  - `[!WARNING]` -> `NoticeKind::Warning`
  - *(no tag)* -> `NoticeKind::Generic`
- `[!META]` (reserved for group lead area) and unknown `[!...]` tags are parse errors inside sections.
- Remaining text maps to `m_noticeText` (`LC_CompoundString`); multiple paragraphs inside the blockquote are joined with `"\n\n"`.
- Lists, headings, tables, code blocks, or nested blockquotes inside `>` are parse errors.

### 4.8 `CodeBlock` (`LC_StructuredDocBlock::Kind::CodeBlock`)
- Fenced code block (```` ``` ````) or indented code block. An optional fenced info string (e.g. ```` ```cpp ````) is ignored.
- Lines (preserving internal indentation, without outer fence) populate `m_codeLines` (`QStringList`).
- Because `m_codeLines` stores raw text rather than `LC_CompoundString`, `%0..%99` and `%%` checks are skipped inside `CodeBlock`.

### 4.9 `MediaText` (`LC_StructuredDocBlock::Kind::MediaText`)
- Container fence `:::media {attributes}` ... `:::`:
  ```markdown
  :::media {left 40%}
  ![Alt](:/help_data/figures/example.png){w=400}
  Optional caption line

  First text paragraph...

  Second text paragraph...
  :::
  ```
- Attributes inside `{...}` (all optional):
  - `left` -> `MediaPlacement::ImageLeft` (default)
  - `right` -> `MediaPlacement::ImageRight`
  - `<N>%` (`1..100`) -> `m_imageColumnPercent` (default `40`)
  - Unknown attributes or width percentages outside `1..100` are parse errors.
- Contents inside `:::media`:
  - Required: one `Figure` paragraph (`![alt](path){w=N}` + optional single-`\n` caption) -> `m_imagePath`, `m_imageAlt`, `m_imageMaxWidthPx`, `m_caption`.
  - Required: one or more text paragraphs -> `m_paragraphs` (`QList<LC_CompoundString>`).
  - Non-paragraph blocks (lists, tables, headings, etc.) inside `:::media` are parse errors.

### 4.10 `IconLinks` (`LC_StructuredDocBlock::Kind::IconLinks`)
- Container fence `:::icon-links` ... `:::`:
  ```markdown
  :::icon-links
  - ![](:/icons/snap_grid.lci) [The Snap Toolbar](page:snap-toolbar) — Every button on the snap bar and the inline editors.
  - ![](:/icons/snap_visual.lci) [Visual Snap](page:snap-visual) — The guide-based assistant.
  :::
  ```
- Only unordered bullet list items (`- ...`) are allowed inside `:::icon-links`; non-list blocks are parse errors.
- Each `- ` bullet item populates an `IconLinkItem`:
  - Optional leading `![](iconPath)` -> `m_iconPath`
  - `[Title](href)` -> `m_title`, `m_href` (required; validates scheme `page:`, `action:`, `group:`, or `#anchor`, while storing the raw href in `m_href`)
  - Optional trailing text after `—`, `–`, `-`, or `:` -> `m_description` (trailing text without one of these separators is a parse error)
- `[[...]]` placeholders inside `m_title` or `m_description` are parse errors.

### 4.11 Unsupported CommonMark & Fence Constructs
- Horizontal rules (`---` inside the document body), raw HTML blocks/spans, strikethrough, task lists, and unclosed `:::` container fences are parse errors.

---

## 5. Inline Placeholders, Links, and Percent Rules

### 5.1 Semantic Placeholders (`[[type:value]]`)

| Markdown Syntax | C++ Enum (`LC_CompoundStringPlaceholderType`) | Meaning |
| --- | --- | --- |
| `[[key:Tab]]` | `Key` | Key, chord, or modifier (`Shift`, `Shift + D`, `Esc`). |
| `[[do:Click]]` | `Action` | Pointer gesture (`Click`, `Right-click`, `drag`). |
| `[[prompt:Specify position]]` | `Prompt` | Verbatim prompt text shown in the UI/command line. |
| `[[command:angle]]` / `[[cmd:@]]` | `Command` | Command-line keyword or token (`@`, `angle`). |
| `[[ui:By Offset]]` | `UiElement` | Labeled UI control, row, panel, or setting name. |
| `[[option:Angle]]` | `Option` | Option label (used mainly when referencing action options). |
| `[[choice:Free]]` | `Choice` | Choice value (used mainly when referencing option choices). |

- Inside inline code spans (`` `...` ``), `[[...]]` stays literal text.
- Maximum **99** placeholders + links per `LC_CompoundString` (`%1..%99`).

### 5.2 Cross-Reference Links (`[[kind:...]]` and `[Label](target)`)

| Bracket Syntax | Markdown Link Syntax | `linkKind` | `targetId` | `targetAnchor` | `text` |
| --- | --- | --- | --- | --- | --- |
| `[[page:snap-visual]]` | — | `Page` | `"snap-visual"` | `""` | `""` (auto-resolved title) |
| `[[page:snap-visual#explicit]]` | — | `Page` | `"snap-visual"` | `"explicit"` | `""` (auto-resolved title) |
| `[[page:snap-visual\|Visual Snap]]` | `[Visual Snap](page:snap-visual)` | `Page` | `"snap-visual"` | `""` | `"Visual Snap"` |
| `[[action:SetRelativeZero]]` | `[Set Relative Zero](action:SetRelativeZero)` | `Action` | `"SetRelativeZero"` | `""` | `""` / `"Set Relative Zero"` |
| `[[group:snapping]]` | `[Snapping](group:snapping)` | `Group` | `"snapping"` | `""` | `""` / `"Snapping"` |
| `[[anchor:#modes\|Modes]]` | `[Modes](#modes)` | `Anchor` | `""` | `"modes"` | `"Modes"` |

- When no custom label is specified (`text` is `""`), the renderer resolves the label from the target page, section, group, or action title.

### 5.3 Percent (`%`) Rules in Prose

- Unescaped `%0..%99` and `%%` in prose (including inline code spans `` `...` ``, but **excluding** `CodeBlock`) are errors.
- Standalone `%` not followed by a digit or `%` (e.g., `100%`) is valid, except immediately before a `[[...]]` placeholder (`100%[[key:Shift]]` without a space).

---

## 6. Detailed Mapping: YAML Schema & Groups to Structured Doc Markdown

### 6.1 Document-Level Metadata & Header Mapping

| Source (YAML / `LC_StructuredDocGroup`) | Markdown Target | Notes |
| --- | --- | --- |
| *(file type)* | Frontmatter `kind: page` / `kind: group` | `page` is default when omitted. |
| `id` | Frontmatter `id: <value>` | Required. |
| `parent` | Frontmatter `parent: <value>` | Optional. |
| `icon` | Frontmatter `icon: "<path>"` | Optional. |
| `weight` | Frontmatter `weight: <int>` | Optional (`>= 0`, default `100`). |
| `title` | Body `# <value>` (H1) | Required; first line of body after `---`. |
| `subtitle` | Body `_<value>_` directly under H1 | Optional (`page` and `group`). |
| `summary` *(page)* / `description` *(group)* | Body lead paragraph(s) before first `##`/`###` | Optional. |
| `keywords[]` | Body `- <keyword>` list before first `##`/`###` | Optional (`page` and `group`). |
| `homeMetaText` *(group)* | Body `> [!META]` blockquote before first `##`/`###` | Optional (`group` only). |

---

### 6.2 Section Mapping (`sections[]`)

Applies to both `page` (`LC_StructuredDocDescriptor::m_sections`) and `group` (`LC_StructuredDocGroup::m_sections`):

| YAML Path | Markdown Target | Notes |
| --- | --- | --- |
| `sections[i].level` (`2` or `3`) | `##` (`2`) or `###` (`3`) | Required. |
| `sections[i].title` | Heading text after `##`/`###` | Required. |
| `sections[i].id` | `{#id}` at end of heading | Optional; anchors remain stable across translations. Use `{#topics}` on a `group` section to place child lists (`Subsections`, `Contents`, `Topics`) there. |
| `sections[i].searchable` (`true`) | `+search` inside `{...}` | Optional (`false` when omitted). |
| `sections[i].intro` | `_<intro>_` **(short)** OR `intro: <intro>` **(long)** directly under heading | Optional. |
| `sections[i].blocks[]` | Ordered Markdown blocks below heading/intro | Mapped per Section 6.3. |

---

### 6.3 Block Mapping (`sections[i].blocks[]`)

| YAML `kind` & Fields | Markdown Representation |
| --- | --- |
| `kind: Paragraphs`<br>`paragraphs[]` | Plain paragraphs separated by `\n\n`. |
| `kind: Bullets`<br>`bullets[]` | Unordered `- ` bullet list (without `**...:**` on any item). |
| `kind: Steps`<br>`steps[{title, text}]` | Ordered `1. **<title>:** <text>` list. |
| `kind: KeyValue`<br>`items[{key, value}]` | Unordered `- **<key>:** <value>` list (all items start with `**...:**`). |
| `kind: Table`<br>`columns[{title, primary, compact, wrap, width}]`<br>`rows[{icon, cells[]}]` / `cellIcons[][]` | Pipe table:<br>Header cell: `<title>` + optional `{+search +compact +wrap <N>%}`<br>Body cells: optional leading `![](<icon>) ` before cell text in any column |
| `kind: Figure`<br>`image`, `alt`, `max_width`, `caption` | `![<alt>](<image>){w=<max_width>}` followed by `\n<caption...>` (single `\n`, ended by `\n\n`). |
| `kind: Notice`<br>`notice` (`note`/`tip`/`important`/`warning`/generic), `text` | Blockquote `> [!NOTE]` / `> [!TIP]` / `> [!IMPORTANT]` / `> [!WARNING]` (or bare `>` for `Generic`), followed by `> <text>`. |
| `kind: CodeBlock`<br>`lines[]` | Fenced code block (```` ``` ```` ... ```` ``` ````). |
| `kind: MediaText`<br>`placement`, `imageColumnPercent`, `image`/`alt`/`max_width`/`caption`, `paragraphs[]` | `:::media {left\|right <N>%}`<br>`![<alt>](<image>){w=<N>}\n<caption>`<br><br>`<paragraphs>`<br>`:::` |
| `kind: IconLinks`<br>`links[{icon, title, href, description}]` | `:::icon-links`<br>`- ![](<icon>) [<title>](<href>) — <description>`<br>`:::` |

---

### 6.4 Inline Syntax Mapping (YAML Prose -> Markdown)

- `[[ui:...]]`, `[[key:...]]`, `[[prompt:...]]`, `[[option:...]]`, `[[choice:...]]` -> unchanged.
- `[[cmd:...]]` and `[[command:...]]` -> both valid (canonical `[[command:...]]` or `[[cmd:...]]`).
- `[[page:...]]`, `[[action:...]]`, `[[group:...]]` -> unchanged (or with `|Custom Label` / `[Custom Label](...)`).
- Note: pointer-gesture tokens (if added manually) use `[[do:...]]`, never `[[action:...]]`.

---

### 6.5 Side-by-Side Example (`snap-visual.yaml` Excerpt -> `.md`)

**YAML input:**
```yaml
id: snap-visual
title: Visual Snap
parent: snapping
subtitle: Reference
summary: >-
  The guide-based assistant: what it derives, how its solution is built and cleared, what its
  labels mean, and how to lock it for reuse.
icon: ":/icons/snap_visual.lci"
weight: 450
keywords:
  - Visual Snap
  - Guiding Points
sections:
  - id: what
    title: What Visual Snap Does
    level: 2
    searchable: true
    blocks:
      - kind: Paragraphs
        paragraphs:
          - >-
            A solution is used before the magnetic modes are consulted, so it always wins when it
            has an answer ([[page:snap-general#snap-general-sec-priority]]).
      - kind: Bullets
        bullets:
          - Document entities - lines, arcs and circles, added by hovering over them.
      - kind: Figure
        image: ":/help_data/figures/vs_overall.png"
        alt: Visual Snap guides and a derived point
        caption: A derived point at a distance from an endpoint, aligned vertically with it.
        max_width: 560
      - kind: Notice
        notice: important
        text: >-
          Visual Snap is not a second snap engine for ordinary points.

  - id: labels
    title: Guide Labels
    level: 3
    intro: The letter or symbol drawn beside a guide is its label; this is the whole vocabulary.
    blocks:
      - kind: Table
        columns:
          - {title: Label, primary: true, compact: true}
          - {title: Guide}
          - {title: What it is}
        rows:
          - {icon: ":/icons/guiding_line.lci", cells: ["X", "Horizontal ray", "A ray parallel to the X axis."]}

  - id: settings
    title: Settings and Performance
    level: 3
    blocks:
      - kind: KeyValue
        items:
          - key: Behavior
            value: Drafting Preferences > Drafting Behavior > Visual Snap
```

**Equivalent Structured Doc Markdown:**
```markdown
---
id: snap-visual
parent: snapping
icon: ":/icons/snap_visual.lci"
weight: 450
---

# Visual Snap

_Reference_

The guide-based assistant: what it derives, how its solution is built and cleared, what its labels mean, and how to lock it for reuse.

- Visual Snap
- Guiding Points

## What Visual Snap Does {#what +search}

A solution is used before the magnetic modes are consulted, so it always wins when it has an answer ([[page:snap-general#snap-general-sec-priority]]).

- Document entities - lines, arcs and circles, added by hovering over them.

![Visual Snap guides and a derived point](:/help_data/figures/vs_overall.png){w=560}
A derived point at a distance from an endpoint, aligned vertically with it.

> [!IMPORTANT]
> Visual Snap is not a second snap engine for ordinary points.

### Guide Labels {#labels}
_The letter or symbol drawn beside a guide is its label; this is the whole vocabulary._

| Label {+search +compact} | Guide | What it is |
| - | - | - |
| ![](:/icons/guiding_line.lci) X | Horizontal ray | A ray parallel to the X axis. |

### Settings and Performance {#settings}

- **Behavior:** Drafting Preferences > Drafting Behavior > Visual Snap
```
