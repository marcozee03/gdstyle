; names
(identifier) @variable

(assignment name: (identifier) @variable)
(const_declaration (assignment name: (identifier) @constant))
(assignment type: (identifier) @type)
(theme_target name: (identifier) @type)
(theme_target base: (identifier) @type)
(object_initializer type: (identifier) @type)
(variant_initializer type: (identifier) @type.builtin)
(section name: (identifier) @label)

(method_call method: (identifier) @function.method)

; built-in consts
((const_declaration (assignment name: (identifier) @constant.builtin))
 (#any-of? @constant.builtin "default_font" "default_base_scale" "default_font_size"))
([(assignment type: (identifier) @type.builtin)
(theme_target name: (identifier) @type.builtin)
(theme_target base: (identifier) @type.builtin)
(object_initializer type: (identifier) @type.builtin)]
 (#any-of? @type.builtin "Control" "BaseButton" "Button" "Label" "Range" "ScrollBar" "HScrollBar" "VScrollBar" "ProgressBar" "Slider" "HSlider" "VSlider" "CheckBox" "CheckButton" "LinkButton" "Panel" "Container" "TextureRect" "ColorRect" "NinePatchRect" "ReferenceRect" "AspectRatioContainer" "TabContainer" "TabBar" "Separator" "HSeparator" "VSeparator" "TextureButton" "BoxContainer" "HBoxContainer" "VBoxContainer" "GridContainer" "CenterContainer" "ScrollContainer" "PanelContainer" "FlowContainer" "HFlowContainer" "VFlowContainer" "MarginContainer" "TextureProgressBar" "ItemList" "LineEdit" "VideoStreamPlayer" "Tree" "TextEdit" "CodeEdit" "MenuBar" "MenuButton" "OptionButton" "SpinBox" "ColorPicker" "ColorPickerButton" "RichTextLabel" "SubViewportContainer" "SplitContainer" "HSplitContainer" "VSplitContainer" "GraphElement" "GraphNode" "GraphFrame" "GraphEdit" "FoldableContainer" "VirtualJoystick" "BehaviorTreeView" "GlyphButton" "ScenePaint2DEditor" "EditorDock" "EditorToaster" "ScriptEditor" "ScriptEditorBase" "EditorInspector" "EditorProperty" "EditorSpinSlider" "EditorResourcePicker" "EditorScriptPicker" "FileSystemDock" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "OpenXRBindingModifierEditor" "ActionBindsProperty" "SuperActionMapEditor"))

; references to consts
(reference (identifier) @constant)
((reference (identifier) @constant.builtin)
 (#any-of? @constant.builtin "default_font" "default_base_scale" "default_font_size"))

; keywords
["const" "extends" "pass"] @keyword
["import"] @keyword.import

; literals
(color) @string.special
(string) @string
(float) @number
(integer) @number
(boolean) @boolean
(comment) @comment
(null) @constant.builtin

; punctuation
["(" ")" "{" "}"] @punctuation.bracket
["," ":"] @punctuation.delimiter
(method_call ".") @punctuation.delimiter
"=" @operator
