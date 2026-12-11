; names
(identifier) @variable

(assignment name: (identifier) @variable)
(const_declaration (assignment name: (identifier) @constant))
(assignment type: (identifier) @type)
(theme_target name: (identifier) @type)
(theme_target base: (identifier) @type)
(object_initializer type: (identifier) @type)
(variant_initializer type: (identifier) @type.builtin)

(method_call method: (identifier) @function.method)

; built-in consts
((const_declaration (assignment name: (identifier) @constant.builtin))
 (#any-of? @constant.builtin "default_font" "default_base_scale" "default_font_size"))
([(assignment type: (identifier) @type.builtin)
(theme_target name: (identifier) @type.builtin)
(theme_target base: (identifier) @type.builtin)
(object_initializer type: (identifier) @type.builtin)]
 (#any-of? @type.builtin "Control" "SuperActionMapEditor" "ActionBindsProperty" "OpenXRBindingModifierEditor" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "FileSystemDock" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "EditorSpinSlider" "EditorProperty" "ActionBindsProperty" "EditorInspector" "ScriptEditorBase" "ScriptEditor" "EditorToaster" "EditorDock" "FileSystemDock" "ScriptEditor" "ScenePaint2DEditor" "GlyphButton" "BehaviorTreeView" "VirtualJoystick" "FoldableContainer" "GraphEdit" "GraphFrame" "GraphNode" "GraphElement" "GraphFrame" "GraphNode" "VSplitContainer" "HSplitContainer" "SplitContainer" "VSplitContainer" "HSplitContainer" "SubViewportContainer" "RichTextLabel" "ColorPickerButton" "ColorPicker" "SpinBox" "OptionButton" "MenuButton" "MenuBar" "CodeEdit" "TextEdit" "CodeEdit" "Tree" "VideoStreamPlayer" "LineEdit" "ItemList" "TextureProgressBar" "MarginContainer" "FileSystemDock" "ScriptEditor" "EditorDock" "FileSystemDock" "ScriptEditor" "VFlowContainer" "HFlowContainer" "FlowContainer" "VFlowContainer" "HFlowContainer" "PanelContainer" "OpenXRBindingModifierEditor" "ScrollContainer" "EditorInspector" "CenterContainer" "GridContainer" "VBoxContainer" "ScriptEditorBase" "ColorPicker" "HBoxContainer" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "EditorToaster" "BoxContainer" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "ScriptEditorBase" "EditorToaster" "ColorPicker" "VBoxContainer" "ScriptEditorBase" "ColorPicker" "HBoxContainer" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "EditorToaster" "TextureButton" "VSeparator" "HSeparator" "Separator" "VSeparator" "HSeparator" "TabBar" "TabContainer" "AspectRatioContainer" "ReferenceRect" "NinePatchRect" "ColorRect" "TextureRect" "Container" "ActionBindsProperty" "OpenXRBindingModifierEditor" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "FileSystemDock" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "EditorProperty" "ActionBindsProperty" "EditorInspector" "ScriptEditorBase" "ScriptEditor" "EditorToaster" "EditorDock" "FileSystemDock" "ScriptEditor" "FoldableContainer" "GraphFrame" "GraphNode" "GraphElement" "GraphFrame" "GraphNode" "VSplitContainer" "HSplitContainer" "SplitContainer" "VSplitContainer" "HSplitContainer" "SubViewportContainer" "ColorPicker" "MarginContainer" "FileSystemDock" "ScriptEditor" "EditorDock" "FileSystemDock" "ScriptEditor" "VFlowContainer" "HFlowContainer" "FlowContainer" "VFlowContainer" "HFlowContainer" "PanelContainer" "OpenXRBindingModifierEditor" "ScrollContainer" "EditorInspector" "CenterContainer" "GridContainer" "VBoxContainer" "ScriptEditorBase" "ColorPicker" "HBoxContainer" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "EditorToaster" "BoxContainer" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "ScriptEditorBase" "EditorToaster" "ColorPicker" "VBoxContainer" "ScriptEditorBase" "ColorPicker" "HBoxContainer" "OpenXRInteractionProfileEditor" "OpenXRInteractionProfileEditorBase" "OpenXRInteractionProfileEditor" "EditorScriptPicker" "EditorResourcePicker" "EditorScriptPicker" "EditorToaster" "TabContainer" "AspectRatioContainer" "Panel" "LinkButton" "CheckButton" "CheckBox" "VSlider" "HSlider" "Slider" "VSlider" "HSlider" "ProgressBar" "VScrollBar" "HScrollBar" "ScrollBar" "VScrollBar" "HScrollBar" "Range" "EditorSpinSlider" "SpinBox" "TextureProgressBar" "VSlider" "HSlider" "Slider" "VSlider" "HSlider" "ProgressBar" "VScrollBar" "HScrollBar" "ScrollBar" "VScrollBar" "HScrollBar" "Label" "Button" "GlyphButton" "ColorPickerButton" "OptionButton" "MenuButton" "CheckButton" "CheckBox" "BaseButton" "GlyphButton" "ColorPickerButton" "OptionButton" "MenuButton" "TextureButton" "LinkButton" "CheckButton" "CheckBox" "Button" "GlyphButton" "ColorPickerButton" "OptionButton" "MenuButton" "CheckButton" "CheckBox" ))

; references to consts
(reference (identifier) @constant)
((reference (identifier) @constant.builtin)
 (#any-of? @constant.builtin "default_font" "default_base_scale" "default_font_size"))

; keywords
["const" "extends"] @keyword
["Colors" "Constants" "Fonts" "FontSizes" "Sounds" "Icons" "Styles"] @label

; literals
(color) @string.special
(string) @string
(float) @number
(integer) @number
(boolean) @boolean
(comment) @comment

; punctuation
["(" ")" "{" "}"] @punctuation.bracket
["," ":"] @punctuation.delimiter
(method_call ".") @punctuation.delimiter
"=" @operator
