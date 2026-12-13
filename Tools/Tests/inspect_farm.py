"""UE PythonScriptCommandlet에서 실제 제작소, 웨이브, 애니메이션과 HUD 참조를 검사한다.

게임 에셋은 저장하지 않는다. 검증 결과는 Saved/Tests/FarmCatalog.json에 쓴다.
"""
import json
from pathlib import Path

import unreal as ue


def prop(obj, name):
    return obj.get_editor_property(name)


def load(name):
    obj = ue.load_asset(name)
    assert obj, name
    return obj


def compile_asset(path):
    bp = load(path)
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    assert "ERROR" not in str(prop(bp, "status")), path
    return bp


def recipes(clips):
    bp = compile_asset("/Game/Gameplay/Farm/BP_FarmWeaponStall")
    subsystem = ue.get_engine_subsystem(ue.SubobjectDataSubsystem)
    sub = ue.SubobjectDataBlueprintFunctionLibrary
    parts = [sub.get_object_for_blueprint(sub.get_data(h), bp)
             for h in subsystem.k2_gather_subobject_data_for_blueprint(bp)]
    stall = next(c for c in parts if isinstance(c, ue.FarmWeaponShopTarget)
                 and c.get_name().startswith("ShopInteraction"))
    offers = prop(stall, "weapon_offers")
    assert len(set(offers)) == len(offers) == 24
    rows = []
    for offer in offers:
        tower = isinstance(offer, ue.FarmTurretDefinition)
        name = offer.get_name()
        info = {"id": name, "tower": tower}
        for key in ("display_name", "summary", "fire_cue", "ingredient", "technique"):
            info[key] = str(prop(offer, key))
        for key in ("potato_price", "ingredient_count", "damage", "attack_interval",
                    "projectile_range", "splash_radius", "slow_duration", "arc_range", "volley"):
            info[key] = round(prop(offer, key), 4)
        assert info["fire_cue"] in clips, info
        for key in ("icon", "held_mesh", "projectile_mesh", "combat_effects"):
            assert prop(offer, key), (name, key)
            info[key] = prop(offer, key).get_path_name()
        assert "/T_Icon_" in info["icon"], info["icon"]
        if tower:
            assert prop(offer, "blocked_material") and prop(offer, "preview_material")
            support = prop(offer, "cultivation")
            info["growth_rate"] = round(prop(support, "growth_rate"), 4)
            info["harvest_scale"] = round(prop(support, "harvest_time_scale"), 4)
            if info["growth_rate"] > 1 or info["harvest_scale"] < 1:
                assert prop(offer, "cultivation_icon"), name
        sheet = prop(offer, "impact_sheet")
        if sheet:
            size = prop(offer, "frame_size")
            count = prop(offer, "frame_count")
            assert min(size.x, size.y, count) > 0, name
            assert count <= (sheet.blueprint_get_size_x() // size.x) * (sheet.blueprint_get_size_y() // size.y), name
            info["sheet"] = sheet.get_name()
        rows.append(info)
    assert sum(row["tower"] for row in rows) == 12
    for key in ("display_name", "held_mesh", "icon", "fire_cue"):
        assert len({row[key] for row in rows}) == len(rows), key
    return rows


def season(clips):
    data = load("/Game/Gameplay/Farm/DA_FarmSeason")
    waves = []
    cast = {}
    for line in prop(data, "waves"):
        order = list(prop(line, "order"))
        assert order and all(order)
        boss = prop(line, "boss")
        for kind in order + ([boss] if boss else []):
            cast[kind.get_name()] = kind
        waves.append({"theme": str(prop(line, "theme")), "order": [m.get_name() for m in order],
                      "elite": prop(line, "elite_interval"), "gift": prop(line, "reward"),
                      "boss": boss.get_name() if boss else None})
    last = prop(data, "final_boss")
    cast[last.get_name()] = last
    assert len(waves) == 30 and len(cast) == 14
    assert [i for i, w in enumerate(waves, 1) if w["boss"]] == [10, 20, 30]
    actors = []
    for name, kind in cast.items():
        bp = compile_asset(kind.get_path_name().split(".")[0])
        cdo = ue.get_default_object(bp.generated_class())
        cue = str(prop(cdo, "entrance_cue"))
        assert cue in clips, (name, cue)
        actors.append({"class": name, "sound": cue, "hp": prop(cdo, "max_health"),
                       "range": prop(cdo, "attack_range")})
    assert len({a["sound"] for a in actors}) == 14
    gifts = [{"name": str(prop(g, "title")), "id": str(prop(g, "perk")),
              "detail": str(prop(g, "detail")), "icon": prop(g, "icon").get_name()}
             for g in prop(data, "gifts")]
    assert len(gifts) == len({g["id"] for g in gifts}) == len({g["icon"] for g in gifts}) == 20
    return waves, actors, gifts


def widgets():
    system = ue.get_default_object(ue.UMGToolSet)
    for path in ("Shop/WBP_FarmWeaponShopRow", "Shop/WBP_FarmWeaponShop", "Shop/WBP_ShopSign",
                 "Run/WBP_FarmRun", "Farm/Health/WBP_FarmCropHealthBar", "Farm/WBP_FarmHarvestHUD"):
        bp = compile_asset("/Game/UI/" + path)
    tree = {prop(row, "widget").get_name(): prop(row, "widget")
            for row in prop(system.call_method("GetWidgets", (bp,)), "widgets")}
    for name in ("PotatoBadge", "MaterialTray", "InteractionPrompt"):
        assert prop(tree[name].slot, "auto_size"), name
    panel = tree["InteractionPrompt"]
    border = prop(panel, "background")
    assert prop(border, "draw_as") == ue.SlateBrushDrawType.BOX
    frame = prop(border, "resource_object")
    assert frame.get_name() == "T_FarmPromptFrame"
    margins = prop(border, "margin")
    padding = prop(panel, "padding")
    assert padding.left >= 24 and padding.right >= 24
    assert padding.top >= 14 and padding.bottom >= 18
    mouse = prop(tree["MouseIconSize"], "height_override")
    mouse_pad = prop(tree["ClickBadge"], "padding")
    height = padding.top + padding.bottom + mouse + mouse_pad.top + mouse_pad.bottom
    assert height > frame.blueprint_get_size_y() * (margins.top + margins.bottom)
    return {"prompt_height": height, "slice": [margins.left, margins.top, margins.right, margins.bottom]}


def inspect():
    bank = load("/Game/Audio/Harvest/DA_FarmSounds")
    clips = {str(k): sound for k, sound in prop(bank, "clips").items()}
    assert clips and all(s and prop(s, "duration") > 0 for s in clips.values())
    for key in ("Step", "Rustle", "Dig", "Harvest", "Coin", "Impact", "Hurt", "Burst"):
        assert key in clips, key
    variants = {}
    for key, group in prop(bank, "variations").items():
        name = str(key)
        sounds = list(prop(group, "alternates"))
        assert name in clips and sounds, name
        assert all(sound and prop(sound, "duration") > 0 and not prop(sound, "looping") for sound in sounds), name
        paths = [sound.get_path_name() for sound in [clips[name], *sounds]]
        assert len(paths) == len(set(paths)), name
        variants[name] = paths[1:]
    assert {"Step", "Dig", "Harvest", "Impact", "Hurt", "Burst", "Sling"} <= set(variants)
    items = recipes(clips)
    waves, actors, gifts = season(clips)
    hud = widgets()
    report = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Tests/FarmCatalog.json"
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps(dict(items=items, clips=sorted(clips), alternates=variants, actors=actors,
                                      waves=waves, gifts=gifts, hud=hud),
                                 ensure_ascii=False, indent=2), encoding="utf-8")
    ue.log(f"FARM_CATALOG_PASSED {len(items)} / {len(actors)} / {len(gifts)} / {len(clips)}")


if __name__ == "__main__":
    inspect()
