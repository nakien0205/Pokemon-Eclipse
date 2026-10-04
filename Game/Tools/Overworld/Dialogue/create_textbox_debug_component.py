"""Create the independent F9 menu lifecycle and applied-style state, once."""


def run():
    blueprint = create_component("BP_TextboxDebugComponent")
    add_reference(blueprint, "TextboxTextures", "/Script/Engine.Texture2D", "Textbox Styles", True, True)
    add_value(blueprint, "AppliedVariantIndex", "int", "Textbox Styles", True)
    add_value(blueprint, "MenuOpen", "bool", "Menu State")
    add_value(blueprint, "PreviousMouseCursorVisible", "bool", "Menu State")
    add_reference(blueprint, "DebugMenu", "/Game/UI/Overworld/Debug/WBP_TextboxDebugMenu.WBP_TextboxDebugMenu_C", "Menu State")
    add_reference(blueprint, "DebugController", "/Script/Engine.PlayerController", "Menu State")
    functions = {}
    for name, params in [
        ("ToggleMenu", ()), ("OpenMenu", ()), ("CloseMenu", ()),
        ("ApplyVariant", (("Index", "int", True),)),
    ]:
        functions[name] = create_function(blueprint, name, params)
    textures = [ref(f"/Game/UI/Overworld/Dialogue/Textures/T_Textbox_{i}.T_Textbox_{i}") for i in (1, 2, 3)]
    set_defaults(blueprint, {"AppliedVariantIndex": 0, "MenuOpen": False, "TextboxTextures": textures})
    return {"blueprint": blueprint, "functions": functions}
