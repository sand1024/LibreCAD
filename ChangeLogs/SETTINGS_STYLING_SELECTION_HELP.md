## General scope (Settings, Styling, Selection, Help)

This PR is focused on several areas:

1) Settings and options improvement
   - Improving internal settings support
   - Exposing/adding new settings for management in UI 
   - Creating generic UI framework for managing settings
   - Rework of settings windows
   - Adding support of configuration presets and themes

2) Application customization
   - User-Managed Menus, toolbars, context menus
   - User-Managed command aliases 

3) Improving overall styling UI of the application
   - Custom UI theme (based on Fusion, without usage of QCSS)
   - Manageable UI typography 
   - Native light and dark themes support 
   - More convenient icons styling, presets
   - Management of the application's palette

4) Better management of Drawing Area appearance and behavior, support of presets and metric, export/import of settings. 
 
5) Increasing discoverability of features
   - displaying information about command line aliases in menus and tooltips
   - What's This feature
   - New Help Widget toolbar
    
6) Drawing area improvements:  
    - 3 selection modes (bounding, crossing, fence)
    - Lasso selection
    - Adaptive snap indicator that show different shapes for different snap types
    - Relative point assistant invocation by typing numbers
    - Entity pick box for entities selection
    - Better support of hiRes displays, ability to fine tune sizes of overlays
    - Ability to set screen width of default lines
    - Ability to customize display color for default B/W lines. 
    
7) Various UI improvements
   - icons for tool windows and toolbars 
   - docking improvements (tabs, icons on tabs)
   - more intelligent toggling dock widgets visibility (if invoked and tabbed - activates tab, second invocation - hides tab)
   - locking coordinate widgets (for shortcut assignment, used to lock coordinates widget)
   - now key accelerators in UI (menu, dialogs) are assigned automatically 

8) New Actions
  - What this
  - Copy
  - Toggle Coordinates Widget Lock
    
9) Bugfixes


## Settings UI

4 new settings dialogs are introduced. They replace original Application Preferences, Drawing Prefererences, Widget Settings, Shortcuts Management, Menu and Toolbar Creator dialogs. 

These dialogs are described below. Each dialog ui contains several common areas: 
1) Left part - categories panel with filtering
2) Right part - title area with title and common navigation and preset management bar
3) Details area
4) Optional preview area. 

### Application Preferences Dialog

Includes just generic application settings (like startup, paths, version check etc.)

### Drafting Preferences Dialog

This dialog is used for customization of Drawing Area appearance and behavior.   

Allows managing:
   - general behavior of drafting area;
   - visual themes - presets that controls components of visual style, like colors, line types etc.
   - metrics - presets that holds size relating settings. 

Separation of visual and metrics presets allows to use the same color scheme with different metrics for normal and retina displays.  

All changes in settings are reflected in built-in preview area. 

### Styling Preferences Dialog

This dialogs allows to control appearance of the applications' ui. 

It manages: 
   - General styling options and used style
   - Settings for dock widgets (tool windows). Also, it allows to control how the tabbar for them should look like.
   - Typography - allows to specify base font family and font sizes, used by various controls and elements of UI.
   - Icon Style - reworked management of icon colors, with autogeneration and supporting light and dark themes. 
   - Fusion Style
        - forceful usage of light, dark or system theme
        - colors palette (with palettes auto-generation)
        - Controls styles and decorations, that affects various aspects of UI controls rendering. 
        - UI elements metrics (sizes)  

For convenience of editing, there is special preview window, that demonstrates how changes in settings will be applied to UI.

### Application Customization Dialog

The dialogs allow to manage:
1) Keymaps
2) Command aliases for commands that could be invoked via Cmd widget command line
3) Content of Main Menu and Toolbars
4) Content of Context Menu for Drawing area

**Important:** It is possible to print configurable cheatsheet for keymap and command aliases. Cheatsheets reflects **CURRENT** configurations for shortcuts and commands.
In addition to print version, cheatsheet could be exported to PDF and HTML (single or multi-page format).


### Drawing Preferences Dialog

Nothing new, it was just reworked for using new settings framework.


### Increasing Features Discoverability

- Now it's possible to see command aliases in menus and tooltips
- Improved CAD Tools Matrix
- Improved tooltips
- New **"What's This** tool was added - when activated, the user may press UI control on screen and see help page for it

### Help Tool Window

New Tool Window was added that displays help for various aspects of the application.  

Automatic help mode for tools is supported - when some command is activated like "Line 2 point" or "Move" - help topic that describes it shown automatically.

It is possible to export help topics to printer, PDF or HTML. 

### Drawing Area Improvements

There are several improvements there. The most important are: 

#### Entities Selection Improvement
There are several improvements: 
   - Lasso selection support - in all places where entities selection is expected (not only in selection or default actions)
   - Three selection modes added - contained entities, intersected entities, fence

### Entity Pick Box

Now when application expects the user select the entity, pickbox based on snap range could be shown instead of cursor. 

### Adaptive Snap Indicator

New mode of snap indicator added - it shows different shape based on currently resolved snap mode (i.e grid, intersection, middle, endpoint etc.)

### Relative Point Assistant invocation by number keys
If the action expects selection/entering points, Relative Point Assistant will be invoked not only via shortcuts, but also by simple typing digits (0-9,-.) 

### Colors and sizes 

- Now it's possible to specify substitution color for default B/W lines
- Now it's possible to specify screen width for default widgth lines

### UI Improvements

 - Lot's or UI changes supported in custom theme - various UI rendering modes, adjustable scrollbars, auto-expandable menus, auto expandable collapsed toolbars, highlights, custom grips,   
 - Coordinate widget now could be locked and so it will not update coordinates on mouse move
 - Better rendering of CAD Tools Matrix with grouping and groups boundaries highlighting

### Settings Exchange

Improvements for centralized setup of the application (say, in educational institutions) by supporting exporting/importing presets and configuration profiles.  

Also, added ability to export and import all configuration settings.  

# Internal refactorings
  Several internal refactorings:
  - typed settings variables for consolidated management of default values type safe reading/writing setting values;
  - metadata descriptors level for actions and ui elements
  - actions registrations and invocations, action factory rework, widgets factory rework. 
