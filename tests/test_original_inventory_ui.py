#!/usr/bin/env python3
"""Source-art and touch-integrity regression for MiniDAYZ's 3DS inventory.

The underlying artwork is authored in the supplied root Construct project;
the original GUI_layout coordinates share a uniform 3DS touchscreen projection.
"""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
src=(R/"source/main.cpp").read_text(encoding="utf-8")
builder=(R/"tools/stage2/build_inventory_ui_art.py").read_text(encoding="utf-8")
for filename in (
    "gui_inventory-sheet0.png",
    "gui_inventory_card-sheet0.png",
    "gui_inv_card_vest-sheet0.png",
    "gui_inv_card_outerwear-sheet0.png",
    "gui_inv_card_backpack-sheet0.png",
    "gui_slot-sheet0.png",
    "gui_slot_bg-sheet0.png",
):
    assert filename in builder, f"Missing original inventory art mapping: {filename}"
    assert (R/"assets/gfx"/filename).exists(), f"Missing original root PNG: {filename}"
# The original gui_slot sprite SHEET contains item icons (the first is a
# soda can), NOT an empty slot texture. Never paint it on empty cells.
assert "kOriginalSlotArt" not in src
assert "draw_inventory_item(renderer,item->item_id," in src
assert "renderer.draw_item_icon(item_id, x, y, width, height, depth, rotation)" in src
assert "renderer.draw_text(label, x - width * 0.45f, y - 3.0f, 0.16f)" in src
# The original cyan gui_slot_bg is used only on a selected/drag target.
assert "ui_art({294,0,0}" in src
grid=src.split("for(int local=0;local<16;++local) {",1)[1].split(
    "        draw_bottom_nav();\n        if(!drag_moved_){",1)[0]
assert "kOriginalInventoryCardArt" not in grid, (
    "Backpack slots must not be composed from full equipment cards")
assert "const bool highlight=selected || (enabled && drag_target_slot_==index)" in grid
# The source background paints the slot grid. Native solid cell boxes must
# not cover it; only the original selection outline is drawn on a highlight.
assert "ui_art({294,0,0},x,y,cell.w,cell.h,0.55f)" in grid
assert "draw_solid_rect(x,y,cell.w,cell.h," not in grid
assert "if(!enabled && (!item || item->empty())) continue;" in grid
assert "minidayz::items::ammo_box_rounds(*item) : item->count" in grid
assert "amount_to_show > (ammo_box ? 0u : 1u)" in grid
assert "minidayz::items::pack_ammo_into_box(inventory_, from, to)" in src
assert "visible_inventory_index(local,inventory_page_)" in src
assert "visible_inventory_cell(local)" in src
assert "render_live_nearby(renderer);" in src
assert "nearby_open_=true" not in src
reach = (R/"include/minidayz/source_loot_reach.hpp").read_text()
assert "kSourceLootReach = 20.0f" in reach
assert "kNearbyLootRadius=minidayz::items::kSourceLootReach" in src
assert "kNearbyLootRadius, ground_loot_pickup_access()" in src
assert "kNearbyLootRadius,ground_loot_pickup_access()" in src
assert "!(source==0 && displayed_gear_for_card(source)==minidayz::items::EquipmentSlot::underlayer" in src
assert "if(!changed && !mask_locked" in src and "if (!changed && !mask_locked)" in src
assert "!scene->headgear_pickup_locked(loot.item.item_id)" in src
assert "if(entry && headgear_pickup_locked(entry->item.item_id))" in src
assert "MASK RECHARGING" not in src
assert "OLD SAVE ITEMS" not in src and "\"SATCHEL\"" not in src
assert "ORIGINAL PERKS" not in src and "BACK TO BAG" not in src
assert "TAP TO STORE / TAKE" not in src and "NO STORAGE NEARBY" not in src
assert "renderer.draw_text(label,10.0f,25.0f,0.19f)" not in src
assert "frame=(satchel==460 || satchel==754)?11u:10u;" in src
assert "ui_art({1141,0,1}" in src
assert "pin(1141,1)" in src
assert "if(!e || !access.allows(*e))continue;" in src
assert "return blocked_at(scene,x,y,nullptr);" in src
assert "bind_source_storage(" in src
assert "original_gui_icon(item_id)" in src
assert "source_backpack_capacity(inventory_.equipped_backpack())" in src
assert "ground_loot_.equip_or_pickup_at(" in src
assert "ground_loot_.equip_or_pickup_nearest(" in src
assert "const auto popup = selected_item_popup();" in src
assert "popup_action<0" in src
assert "render_selected_item_popup(renderer);" in src
assert "minidayz::items::ui::kEquipment" in src
# Original HUD buttons, Info_popup and Perks menu replace invented strips.
for token in ("kNavBag","kNavGuide","kNavPerks","kNavStorage",
              "kNavPrevious","kNavNext","kInfoPopup","kPerkCells","kPerkBuy"):
    assert token in src, token
assert "bg_paper.png" in src
assert "bg_rust.png" in src
# HUD perks face follows the selected survivor skin; t512 frame 0 is the car
# interact icon and frame 1 is the original hand pickup icon.
assert "perk_button_animation(selected_skin_)" in src
assert "kPerkButtonObject" in src
assert "ui_art({512,0,1}" in src
assert "ui_art({512,0,0}" not in src
# Crafting guide page 15 is 154x250; pages 14/18/19 are 186x241, and every
# page shows its original localized title and two explanation lines.
assert "guide_widths[4]={186.0f,186.0f,186.0f,154.0f}" in src
assert "guide_heights[4]={241.0f,241.0f,241.0f,250.0f}" in src
for token in ("IMPROVISED BACKPACKS", "LOOT STASH", "MOLOTOV and ROPE",
              "FIREPLACE", "Rope + Burlap sack = improvised bag (3 slots)",
              "Burlap Sack x2 = Canvas", "Rags x3 = Rope",
              "Wood piles + rags/wooden sticks/papers = fireplace kit"):
    assert token in src, token
# No-helmet portrait must not use the holiday skin_h frames 29..31.
assert "std::uint32_t head_frame = kSourcePortraitSkinFrames[1];" not in src
# Source-localized selected-item popup labels (l_eng_ui.xml GUI_text ids).
for old,new in (("label=\"Skin\"","Flay"),("label=\"Fish\"","Start fishing"),
                ("label=\"Place generator\"","Deploy generator"),
                ("label=\"Capture chicken\"","Bag chicken"),
                ("label=\"Capture pig\"","Bag pig"),
                ("label=\"Call dog\"","Recall dog"),
                ("label=\"Release animal\"","Release"),
                ("label=\"Charge at generator\"","Charge battery"),
                ("label=\"Store primary\"","Store main firearm"),
                ("label=\"Equip holster\"","Holster in boots")):
    assert old not in src, old
    assert f"label=\"{new}\"" in src, new
# More exact source labels: l_eng_ui.xml 489 Install flashlight,
# 563 Install over tent, 487 Filter lake water, 304 Toggle, 302 Eject,
# 463 Remove, 464 Store, 448 Take out, 452 Equip, 324 Use.
for old in ("Attach light","Fire flare","Hang lights","Install on dog",
            "Toggle device","Eject battery","Remove mask","Remove liner",
            "Retrieve primary","Store in holster","Draw holster pistol",
            "Sling melee","Draw slung melee",'"Collect"'):
    assert old not in src, old
for new in ('label="Install flashlight"','label="Install over tent"',
            'menu.add(5,"Filter lake water")','menu.add(4,"Toggle")',
            'menu.add(5,"Eject")','menu.add(5,"Remove")',
            '"Take out":"Store"','?"Store":"Take out"',
            'label="Take out"','label="Equip"'):
    assert new in src, new
assert "kOriginalPerkMenuDescriptions" in src
assert "kOriginalPerkMenuLabels" in (R/"include/minidayz/perks.hpp").read_text()
assert "Detach Scope" in src and "Detach Suppressor" in src
assert "Detach Bandolier" in src and "Detach attachments" in src
assert "ui_art({648,0,0}" not in src
assert "draw_source_sprite_fitted(648,0,0" in src
assert "draw_source_sprite_fitted(292,0,0" in src
assert "kPageNavigation" not in src
assert "kDetails" not in src
assert "action_at" not in src and "action_rect" not in src
# Touch down must not instantly unequip gear, or original item condition
# and drop targets are lost before the release event.
press=src.split("const int equipment_target = equipment_slot_at",1)[1].split(
    "            const int slot = inventory_slot_at(input.touch.px,",1)[0]
assert "drag_equipped_source_slot_=equipment_target" in press
assert "unequip_to_inventory" not in press
release=src.split("if(drag_equipped_source_slot_>=0)",1)[1].split(
    "else if (drag_source_slot_ >= 0",1)[0]
assert "unequip_to_inventory" in release
assert "unequip_backpack_to_slot" in release
assert "unequip_satchel_to_slot" in release
assert "touch_released" in src
# A stylus drag that returns to its starting cell is NOT a second tap:
# otherwise a consumed medical item or food can activate accidentally.
assert "tap_was_selected_ && !drag_moved_)" not in src
assert "Consumption requires" in src
# Source equipment requires a genuine stylus drag into a visible storage cell.
# A stationary touch selects worn gear for inspection, not auto-unequip.
assert "drag_moved_ && drag_target_slot_>=0" in src
assert "selected_equipment_slot_=equipment_target" in src
assert "if(source<5 || source==7 || source==8)" in src
assert "equip_quick_pistol_from_inventory" in src
assert "unequip_quick_pistol_to_inventory" in src
assert "active_quick_pistol_" in src
assert "gear_slot_for_card" in src
# Equipment card 7 is the firearm UI position, but Weapon is native
# EquipmentSlot 6. An unconverted cast makes guns impossible to equip.
assert "const auto target = gear_slot_for_card(drag_target_equipment_slot_);" in src, (
    "Stylus equipment drops must translate firearm card 7 to Weapon slot 6")
assert "static_cast<minidayz::items::EquipmentSlot>(\n                    drag_target_equipment_slot_)" not in src
# Item details for the selected firearm must not index a seven-element
# equipment condition array using the UI card number 7.
assert "equipment_.snapshot().conditions[gear_index_for_card(static_cast<int>(i))]" in src
assert "equipment_.snapshot().conditions[static_cast<std::size_t>(slot)]" not in src
assert "kOriginalInventoryBackgroundArt" in src
# World visuals stay on the TOP 400x240 display. Every inventory,
# equipment, crafting, item details and storage card is rendered solely
# inside Scene::render_bottom for the 320x240 touchscreen.
top=src.split("    void render(minidayz::Renderer& renderer) noexcept override {",1)[1].split(
    "\nprivate:\n",1)[0]
bottom=src.split("    void render_bottom(minidayz::Renderer& renderer) noexcept override {",1)[1].split(
    "    void render(minidayz::Renderer& renderer) noexcept override {",1)[0]
assert "kOriginalSlotArt" not in bottom
assert "inventory_.equipped_backpack()" in bottom
assert "inventory_.equipped_satchel()" in bottom
assert "drag_target_equipment_slot_==static_cast<int>(i)" in bottom
assert "equipment_labels" not in bottom
assert "kClothingCards" in bottom
assert "card_objects[]{496,502,503,504}" in bottom
assert "kEquipmentPanel" not in bottom and "kStoragePanel" not in bottom
assert "kEmptyCovers" in bottom
assert "ui_art({hider,0,0}" not in bottom
assert "0.0f, 0.0f, 320.0f, 240.0f, 0.05f" in bottom
assert "render_original_survival_hud(renderer);" in top
assert "const auto meter" not in bottom
assert "EXPOSURE" not in bottom
assert "reserve_original_interface(renderer);" in top
assert "p.temperature" in src.split("void render_original_survival_hud",1)[1]
assert "art(0,0,261,9,120,40,0.92f)" in src
assert "bar(11,743,24,p.temperature)" in src
assert "ui_art({294,0,0}" in bottom
assert "bag.count!=0 || (bag.kind==0 && equipped)" in bottom
assert "render_nearby_loot(renderer)" not in bottom
assert 'return inventory_.slot_enabled(index) || (item && !item->empty())' in src
assert "if (crafting_open_)" in bottom
assert "if (storage_open_)" in bottom
assert "if(details_open_)" in bottom
assert "kOriginalSlotArt" not in top
assert "active_held_slot_" in top

assert "i==7?-1.5707963268f:0.0f);" in bottom, "Original firearm orientation"
assert "active_held_slot_" in src, "Separate firearm/melee mode must control player stance"
assert "std::uint16_t item_id=selected && !selected->empty()" in src
assert "source_item_description(item_id)" in src
assert "details_scroll_+=3" in src
assert "drag_touch_x_=input.touch.px" in src
assert "drag_touch_y_=input.touch.py" in src
assert "if(drag_moved_ && (drag_source_slot_>=0 ||" in src
assert "27.0f,27.0f,0.98f" in src, "Original item must follow touchscreen drag in foreground"
assert "stage2_audio_.play_item_pickup();" in src
# Tent/stash cells must not display a soda can in empty cells; real items
# render only when their inventory slot is populated.
storage=src.split("        if (storage_open_) {\n            // Tent/stash interaction",1)[1].split("        if (crafting_open_) {",1)[0]
assert "kOriginalSlotArt" not in storage
assert "if (!item || item->empty()) continue;" in storage
assert "storage_at(" in src
assert "ui::kEquipment" in src
# Original artwork must not vanish under its own fallback panel.
assert "C2D_Color32(70, 60, 48, 255),0.01f" in src
print("PASS: original inventory art, selection, equipment drag and depth checks")

# Independently check all source-derived projected positions against the
# original Construct layout, not another native UI design.
import json, math, re
project=json.loads(re.sub(r"(?<![A-Za-z0-9_.])-\s+(?=\d)","-",
    (R/"data/stage1/construct_project_parsed.json").read_text(encoding="utf-8-sig")))["project"]
# Original timer text t287 is pinned to the clock background sprite t196.
clock=project[3][196][7][0][7][0]
assert clock[0].endswith("/gui_time_bg-sheet0.png") and clock[4:6]==[59,24]
assert "draw_source_sprite_fitted(196,0,0," in src
assert 'std::snprintf(time,sizeof(time),"%02u:%02u"' in src
assert "day_night_.hour(),day_night_.minute()" in src
layout=next(l for l in project[5] if l[0]=="GUI_layout")
layers={l[0]:l[14] for l in layout[6]}
def instance(layer, obj, uid):
    return next(i[0] for i in layers[layer] if i[1:3]==[obj,uid])
def source_rect(g):
    x,y,_,w,h,_,angle,_,ax,ay=g[:10]
    pts=[(x+math.cos(angle)*a-math.sin(angle)*b,
          y+math.sin(angle)*a+math.cos(angle)*b)
         for a in (-w*ax,w*(1-ax)) for b in (-h*ay,h*(1-ay))]
    xx,yy=zip(*pts)
    return tuple(round(v) for v in (min(xx),min(yy),max(xx)-min(xx),max(yy)-min(yy)))
header=(R/"include/minidayz/inventory_touch_layout.hpp").read_text()
def array_rects(name):
    block=header.split(name+"{{",1)[1].split("}};",1)[0]
    return [tuple(map(int,m)) for m in re.findall(r"project_rect\((-?\d+),(-?\d+),(\d+),(\d+)\)",block)]
assert source_rect(instance("GUI",22,4775))==(-2351,236,838,566)
assert array_rects("kClothingCards")==[
    source_rect(instance("GUI",o,u)) for o,u in
    ((496,8809),(502,8822),(503,8823),(504,8824))]
gear=array_rects("kEquipment")
for n,o,u in ((0,5,3110),(1,9,3112),(2,12,3109),(3,13,3104),
              (4,19,3105),(5,4,3111),(7,1,3106),(8,24,1048)):
    assert gear[n]==source_rect(instance("Rust_layer",o,u))
assert array_rects("kInventoryCells")==[
    source_rect(instance("Rust_layer",6,u)) for u in
    (4660,4661,4664,3107,3113,3108,3126,4659,4665,3114,3116,3118,3115,3117,3119)]
print("PASS: inventory projected rectangles match original GUI_layout instance geometry")

assert source_rect(instance("Rust_layer",6,152))==(-1873,420,60,60)
assert "project_rect(-1873,420,60,60)" in header
# Validate GUI equipment records directly from Pick_player_item.
def walk(events):
    for event in events:
        if isinstance(event,list) and len(event)>=7 and event[0]==0:
            yield event
            if len(event)>7 and isinstance(event[7],list):
                yield from walk(event[7])
events=list(walk(dict(project[6])["Game_events"]))
root=next(e for e in events if e[4]==5927561196015282)
byobj={}; byname={}
for lay in project[5]:
    for layer in lay[6]:
        for inst in layer[14] if len(layer)>14 and isinstance(layer[14],list) else []:
            if len(inst)<4 or not isinstance(inst[3],list) or len(inst[3])<=16:continue
            v=inst[3]
            id=v[16][0] if isinstance(v[16],list) and v[16] else None
            if isinstance(id,int) and 0<id<800:
                byobj.setdefault(inst[1],set()).add(id)
                if isinstance(v[10],list) and v[10] and isinstance(v[10][0],str):
                    byname.setdefault(v[10][0].lower(),set()).add(id)
# GUI sprite SetFrame actions, not the separate player state variables.
# The latter can point to another item's artwork (e.g. gas mask vs cap).
gui_objects={5,4,12,9,13,19,24,1}
frames={}
for event in walk([root]):
    ids=set()
    for c in event[5]:
        if c[:2]==[1030,71] and c[-1][:2]==[[10,10],[8,0]] and c[-1][2][1][0]==2:
            ids |= byname.get(c[-1][2][1][1].lower(),set())
        if c[1]==92 and c[0] in byobj:ids |= byobj[c[0]]
    for a in event[6]:
        if a[0] not in gui_objects or a[1]!=72:
            continue
        val=a[5][0][1]
        if val[0]!=0 or not isinstance(val[1],int) or val[1]<0:
            continue
        obj,frame=a[0],val[1]
        if frame>=len(project[3][obj][7][0][7]):continue
        for id in ids:frames.setdefault(id,set()).add((obj,frame))
art=(R/"include/minidayz/source_inventory_gui_icons.hpp").read_text()
records=[tuple(map(int,m)) for m in re.findall(r"\{(\d+),(\d+),(\d+)\},",art)]
assert len(records)==166
# Compare the complete domain, not just the existing native rows:
# otherwise a missing item (Metal Sheet 215 or Torch 216) passes.
assert len({id for id,_,_ in records})==len(records)
assert {id for id,_,_ in records}==set(frames)
for id,obj,frame in records:
    assert frames[id]=={(obj,frame)}, (id,obj,frame,frames[id])
# Verify the source vest card AND the distinct player vest state.
for id,uid,frame in ((409,8363333681820220,10),(413,759086351630817,14),
                     (414,119904092132142,15),(415,846089198087693,16)):
    event=next(e for e in events if e[4]==uid)
    assert any(a[:2]==[12,72] and a[5]==[[0,[0,frame]]] for a in event[6])
    assert any(a[:2]==[181,88] and a[5][0]==[10,11] for a in event[6])
    assert (id,12,frame) in records
# Verify the original identity chain independently of the GUI art.
import xml.etree.ElementTree as ET
names={int(i.findtext("id")):i.findtext("name","").strip()
       for i in ET.parse(R/"l_eng_items.xml").getroot().findall("item")}
catalog=(R/"include/minidayz/generated/item_catalog.hpp").read_text(encoding="utf-8")
for id,name in names.items():
    assert f"{{{id}, {json.dumps(name,ensure_ascii=False)}}}," in catalog, (id,name)
table=re.sub(r"\\u([0-9a-fA-F]{4})",lambda m:chr(int(m[1],16)),
             (R/"mp_itemtable.js").read_text(encoding="utf-8-sig"))
table=table.split("MDZItemTable",1)[1].split("}",1)[0]
objects_by_id={int(id):name for id,name in re.findall(r'(\d+)\s*:\s*"([^"]+)"',table)}
for id,name,obj,gui_obj,gui_frame,sheet in (
    (250,"Gas Mask",61,5,4,"gasmask-sheet0.png"),
    (256,"Cap",72,5,7,"baseball_cap-sheet0.png"),
    (353,"Raincoat",66,9,6,"raincoat_blue-sheet0.png"),
    (356,"Hoodie",49,9,1,"hoodie_gray-sheet0.png"),
    (357,"Hoodie",63,9,4,"hoodie_red-sheet0.png"),
):
    assert names[id]==name
    assert objects_by_id[id]==project[3][obj][0]
    assert id in byobj[obj]
    idle=next(a for a in project[3][obj][7] if a[0]=="idle_down")
    assert idle[7][0][0].endswith("/"+sheet)
    assert (id,gui_obj,gui_frame) in records
print("PASS: original equipment GUI frames and live nearby geometry")

# HUD perks face t602 uses the selected survivor skin animation. Validate
# the port table against the source skin list and t602 animation names.
ui_text={int(i.findtext("id")):i.findtext("name","").strip()
         for i in ET.parse(R/"l_eng_ui.xml").getroot().findall("text")}
for id,text in ((321,"Flay"),(388,"Start fishing"),(496,"Deploy generator"),
                (505,"Bag chicken"),(506,"Bag pig"),(468,"Recall dog"),
                (492,"Release"),(514,"Charge battery"),
                (470,"Store main firearm"),(467,"Holster in boots")):
    assert ui_text[id]==text,(id,ui_text.get(id),text)
perk_art=(R/"include/minidayz/source_perk_menu_art.hpp").read_text()
mapping_block=perk_art.split(
    "kPerkButtonAnimationForSkin[kPerkButtonSkinCount]={",1)[1].split("};",1)[0]
mapping=[int(n) for n in re.findall(r"^\s*(\d+),",mapping_block,re.M)]
skin_rows=[]
for index,obj in enumerate(project[3]):
    animations=obj[7] if len(obj)>7 and isinstance(obj[7],list) else []
    idle=next((a for a in animations if isinstance(a,list) and len(a)>7 and
               str(a[0]).lower()=="idle_down" and
               isinstance(a[7],list) and a[7]),None)
    if idle is None or not isinstance(idle[7][0],list) or not idle[7][0]:
        continue
    first=idle[7][0][0]
    if not isinstance(first,str):
        continue
    label=Path(first.replace("\\","/")).name.lower().split("-sheet")[0]
    if not label.startswith("player_skin_") or label=="player_skin_dead":
        continue
    named={str(a[0]).lower():len(a[7]) for a in animations
           if isinstance(a,list) and len(a)>7 and isinstance(a[7],list)}
    if not all(named.get(f"idle_{d}",0)>0 and named.get(f"run_{d}",0)>0
               for d in ("down","up","left","right")):
        continue
    skin_rows.append((index,label.removeprefix("player_skin_")))
skin_rows.sort(key=lambda row:(row[0]!=679,row[0]==744,row[1],row[0]))
assert len(skin_rows)==21 and len(mapping)==21,(len(skin_rows),mapping)
animations=[str(a[0]) for a in project[3][602][7]]
assert animations[:4]==["Tutorial","White","Yellow","Black"]
assert animations[16]=="Zed" and animations[22]=="Bandit_Black"
renamed={"def_1":"White","def_2":"Yellow","def_3":"Black",
         "ganzo":"Hanzo","bandit_black":"Bandit_Black"}
expected=[animations.index(renamed.get(name,name.capitalize()))
          for _,name in skin_rows]
assert mapping==expected,(mapping,expected)
assert 0 not in mapping and 16 not in mapping
print("PASS: HUD perks skin animation and source-localized popup labels")


# All 66 original firearm templates initialize attachment variables 17-20
# to zero. Normal Spawn_drop never overrides those values for firearm IDs.
# Empty factory attachment state is therefore source-authored, not missing.
firearm_ids=set(range(151,200)) | set(range(230,247))
map_layout=next(layout for layout in project[5] if layout[0]=="Map")
firearm_objects={}
for layer in map_layout[6]:
    for instance in layer[14] if len(layer)>14 else []:
        values=instance[3]
        if not isinstance(values,list) or len(values)<21:
            continue
        if not isinstance(values[16],list) or not values[16]:
            continue
        item=values[16][0]
        if not isinstance(item,int) or item not in firearm_ids:
            continue
        assert values[17:21]==[[0]]*4,(item,values[17:21])
        firearm_objects[item]=instance[1]
assert set(firearm_objects)==firearm_ids
def source_events(events):
    for event in events:
        if isinstance(event,list) and len(event)>=7 and event[0]==0:
            yield event
            if len(event)>7:
                yield from source_events(event[7])
game_events=next(sheet[1] for sheet in project[6] if sheet[0]=="Game_events")
source_by_uid={event[4]:event for event in source_events(game_events)}
spawn=source_by_uid[5418835019314848]
for event in spawn[7]:
    if not isinstance(event,list) or len(event)<7 or event[0]!=0:
        continue
    firearm=False
    for condition in event[5]:
        if condition[:2]!=[189,112]:
            continue
        param=condition[9][-1][1]
        if isinstance(param,list) and param[0]==0 and param[1] in firearm_ids:
            firearm=True
    if not firearm:
        continue
    for child in source_events([event]):
        for action in child[6]:
            if action[0] not in firearm_objects.values() or action[1]!=88 or len(action)<6:
                continue
            assert action[5][0] not in [[10,17],[10,18],[10,19],[10,20]]
assert "draw_original_firearm_card(renderer,item_id,weapon_state" in bottom
assert "kFirearmGuiPins[gui.frame][j]" in src
assert "objects[]={768,769,774,949}" in src
print("PASS: all 66 original firearm templates and normal Spawn_drop start with no attached parts")

# Original MRE decrements instance value by 50, and original medkit
# waits six seconds before adding health. Neither may become one
# immediate generic consumption in native gameplay.
mre=source_by_uid[240443286380760]
assert any(a[:2]==[189,272] and a[5]==[[7,[18,[12,[5,[20,189,93,False,None,[[0,1]]],[0,50]],[0,0]],[0,0],[5,[20,189,93,False,None,[[0,1]]],[0,50]]]]] for a in mre[6])
assert any(a[:2]==[-1,54] and a[5]==[[0,[0,3]]] for a in mre[6])
medkit=source_by_uid[3636204879010892]
wait=next(i for i,a in enumerate(medkit[6]) if a[:2]==[-1,54] and a[5]==[[0,[0,6]]])
heal=next(i for i,a in enumerate(medkit[6]) if a[:2]==[181,83] and a[5]==[[10,15],[7,[0,50]]])
assert wait<heal
print("PASS: original MRE charge and medkit wait provenance")

# Ground sprites use source on_ground, independent of the inventory/map panel.
engine=(R/"source/engine.cpp").read_text(encoding="utf-8")
assert '::strcasecmp(anim->name,"on_ground")==0' in engine
assert '18.0f,18.0f,depth,0.0f,true' in src
assert 'e->x,e->y,18,18,0,0,true' in src
assert 'equipment_.tear_equipped(inventory_,ground_loot_' in src

# Original submenu restrictions and exact one-rag result.
outer_tear=source_by_uid[4137902571418443]
assert {c[9][1][1][1] for c in outer_tear[5]}=={1,2,3,4,11,15}
for uid in (1712694223552946,2208237799005683):
    assert any(a[:2]==[189,69] and a[5]==[[1,[2,"Check_space_inventory"]],[13,[7,[0,-1]],[7,[0,26]],[7,[0,1]]]] for a in source_by_uid[uid][6])

# Source-localized action and proximity label regression.
assert 'case SourceConsumeSound::soft:case SourceConsumeSound::crunchy:label="Eat"' in src
assert 'menu.add(1,"Tear into rags")' in src
equipment_popup=src.split('ItemPopup selected_item_popup()',1)[1].split('void render_selected_item_popup',1)[0]
assert 'equipment_.equipped(gear)' in equipment_popup
assert 'if(card<2 && equipment_.can_tear_equipped(gear))' in equipment_popup
assert 'if(menu.id)menu.rect=item_popup(anchor,menu.count);' in equipment_popup
assert 'render_nearby_item_label(renderer,camera_x,camera_y);' in top
label=src.split('void render_nearby_item_label',1)[1].split('struct ItemPopup',1)[0]
assert 'access.allows(*e)' in label and 'source_item_name(nearest->item.item_id)' in label
