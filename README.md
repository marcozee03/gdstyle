# GD Style

## What is it?

A new file format for reading and writing themes. The syntax is a mix of gdscript and CSS. 

## What it is not

This is not an entirely new theming solution. This is a specialized tres format specialized for **Theme** resources.

## Getting started

Below is a sample file/tutorial.

```
# This is a comment

# This is a theme target. it selects the ThemeType you want to target.
LineEdit:
    pass

MyCoolControl:
    # Inside the theme declaration are the 8 sections corresponding to
    # each enum value in Theme::DataType
    FontSizes: # int
        pass
    Constants: # int
        pass
    Colors: # Color
        pass
    Fonts: # Font
        pass
    Icons: # Texture2D
        pass
    Styles: # StyleBox
        pass
    Sounds: # AudioStream
        pass

# Theme targets can also take the form of type variation.
ThemeTypeVariation extends BaseType:
    pass

# you can even target multiple types at once.
LineEdit,
MyCoolControl,
FunButton extends Button:
    pass

# Constants can be set to any variant type.
# Colors can be specified with hex codes
const primary = "#6a00ff"

# assignments can be typed. However typing is loose.
# you can initialize any variant type with their constructor(s).
const skew : Vector2 = Vector2(0,5)

# constants can also be set to any resource type.
const cool_box = StyleBoxFlat{
    # property setters can be comma or new line seperated.
    border_width_left = 5, border_width_right = 5
    border_width_top = 5, border_width_bottom = 5

    # you can initialize variant types with their constructor(s).
    skew = Vector2(0,5)
}

MyCoolButton extends Button:
    FontSizes: # int
        # Inside sections you can assign theme items.
        font_size = 10

    Colors: # Color
        # you can reference previously defined constants...
        font_color = primary
        # ...and call built-in methods on the variant types.
        font_disabled_color = primary.darkened(0.5);

    Fonts: # Font
        # resource based theme items can use uids...
        font = "uid://..."
    Icons: # Texture2D
        #...or res:// paths ...
        image = "res://path/to/image"
    Styles: # StyleBox
        # ...as well as constants ...
        focus = cool_box
        # ... or object intializers
        pressed = StyleBoxFlat {
        }
```
### .gdstyle vs .egdstyle

The theme editor can edit .gdstyle files. However, .egdstyle is imported as .res and cannot be edited in the theme editor.

## Configuration / LSP

The extension has a builtin LSP that can be configured in the editor settings in **network** -> **language_server** -> **gdstyle** -> **remote_port**. The LSP runs on port 6008 by default.
The LSP will need to be configured for your IDE manually. The source code has what you need to configure syntax highlighting with tree-sitter.
