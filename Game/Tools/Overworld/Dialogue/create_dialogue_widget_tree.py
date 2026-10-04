"""Create the independent NPC speech-box Designer hierarchy, once.

No runtime-only widget construction. Brushes, typography, padding, wrapping and
the tail remain separately editable in this Widget Blueprint's Designer.
"""


def run():
    folder = "/Game/UI/Overworld/Dialogue"
    name = "WBP_NPCDialogue"
    path = folder + "/" + name
    if invoke(ASSET_TOOLS, "exists", {"path": path}):
        blueprint = ref(path + "." + name)
    else:
        blueprint = invoke("UMGToolSet.UMGToolSet", "CreateWidgetBlueprint", {
            "folderPath": folder, "assetName": name,
            "parentClass": ref("/Script/UMG.UserWidget")})
    existing = invoke("UMGToolSet.UMGToolSet", "GetWidgets", {"widgetBlueprint": blueprint})["widgets"]
    widgets = {}

    def add(kind, name, parent=None):
        for item in existing:
            if item["widgetName"] == name:
                result = {"Widget": item["widget"], "Slot": item["slot"]}
                widgets[name] = result
                invoke("UMGToolSet.UMGToolSet", "ToggleWidgetAsVariable", {
                    "widgetBlueprint": blueprint, "widget": result["Widget"], "bIsVariable": True})
                return result
        arguments = {"widgetBlueprint": blueprint,
                     "widgetClass": ref("/Script/UMG." + kind),
                     "widgetDisplayName": name}
        if parent is not None:
            arguments["parentWidget"] = parent["Widget"]
        result = invoke("UMGToolSet.UMGToolSet", "AddWidget", arguments)
        if not result or "widget" not in result:
            raise RuntimeError(f"Could not create {name}: {result}")
        result = {"Widget": result["widget"], "Slot": result["slot"]}
        widgets[name] = result
        invoke("UMGToolSet.UMGToolSet", "ToggleWidgetAsVariable", {
            "widgetBlueprint": blueprint, "widget": result["Widget"], "bIsVariable": True})
        return result

    root = add("VerticalBox", "DialogueStack")
    body = add("SizeBox", "MeasuredBody", root)
    overlay = add("Overlay", "BodyLayers", body)
    add("Image", "FrameBody", overlay)
    add("RichTextBlock", "MessageText", overlay)
    tail_size = add("SizeBox", "TailSize", root)
    add("Image", "SpeakerTail", tail_size)
    for variable, type_name, category, editable in [
        ("FullMessage", "string", "Reveal State", False),
        ("RevealedCharacters", "int", "Reveal State", False),
        ("RevealElapsedSeconds", "float", "Reveal State", False),
        ("IsRevealing", "bool", "Reveal State", False),
        ("CharactersPerSecond", "float", "Text Reveal", True),
        ("MinimumBodySize", "Vector2D", "Layout", True),
        ("SpeakerScreenOffset", "Vector2D", "Placement", True),
        ("SpeakerWorldOffset", "Vector", "Placement", True),
        ("VariantIndex", "int", "Style", False),
    ]:
        add_value(blueprint, variable, type_name, category, editable)
    add_reference(blueprint, "Speaker", "/Script/Engine.Actor", "Placement")
    for name in ("FrameBrushes", "TailBrushes"):
        add_struct(blueprint, name, "/Script/SlateCore.SlateBrush", "Style", True, True)
    add_reference(blueprint, "TextStyleTables", "/Script/Engine.DataTable", "Style", True, True)
    functions = {}
    for name, params in [
        ("ShowMessage", (("Message", "string", True),)),
        ("RevealAll", ()), ("RefreshRevealedText", ()),
        ("ApplyVariant", (("Index", "int", True),)),
        ("FollowSpeaker", ()),
        ("EscapeRichText", (("Value", "string", True), ("Escaped", "string", False))),
    ]:
        functions[name] = create_function(blueprint, name, params)
    set_defaults(blueprint, {"CharactersPerSecond": 30.0,
        "MinimumBodySize": {"x": 160.0, "y": 72.0},
        "SpeakerScreenOffset": {"x": 0.0, "y": -12.0},
        "SpeakerWorldOffset": {"x": 0.0, "y": 0.0, "z": 90.0},
        "VariantIndex": 0, "IsRevealing": False})
    return {"blueprint": blueprint, "widgets": widgets, "functions": functions}
