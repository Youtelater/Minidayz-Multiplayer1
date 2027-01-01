#-----------------------------------------------------------------
.SUFFIXES:
#-----------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

TOPDIR ?= $(CURDIR)

#-----------------------------------------------------------------
# TARGET CONFIGURATION
#-----------------------------------------------------------------
TARGET		:= minidayz-3ds
ifeq ($(ITEM_TEST),1)
TARGET          := minidayz-3ds-item-test
endif
BUILD		:= build
SOURCES		:= source
DATA		:= data
PORTLIBS	:= /opt/devkitpro/portlibs/3ds
ROMFS		:= romfs
INCLUDES	:= include source /opt/devkitpro/libctru/include $(PORTLIBS)/include

#-----------------------------------------------------------------
# SOURCE & OBJECT MAPPING (Dynamic & Reliable)
#-----------------------------------------------------------------
# Automatically find all source files in the source directory
CPPFILES	:= $(filter-out item_test_console.cpp,$(notdir $(wildcard $(SOURCES)/*.cpp)))
CFILES		:= $(notdir $(wildcard $(SOURCES)/*.c))
SFILES		:= $(notdir $(wildcard $(SOURCES)/*.s))

# Automatically generate corresponding object files inside the build directory
OFILES		:= $(addprefix $(BUILD)/, $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o))
ifeq ($(ITEM_TEST),1)
ITEM_TEST_OBJECTS := $(addprefix $(BUILD)/,main.item-test.o engine.item-test.o item_test_console.item-test.o)
OFILES := $(filter-out $(BUILD)/main.o $(BUILD)/engine.o,$(OFILES)) $(ITEM_TEST_OBJECTS)
endif

# Search paths for source files
vpath %.cpp source
vpath %.c source
vpath %.s source

# Include 3ds_rules AFTER configuration and object mapping variables are set
include $(DEVKITARM)/3ds_rules

#-----------------------------------------------------------------
# COMPILATION FLAGS
#-----------------------------------------------------------------
INCLUDE		:= $(foreach dir,$(INCLUDES),-I$(TOPDIR)/$(dir)) \
			   -I$(TOPDIR)/$(ROMFS) \
			   -I/opt/devkitpro/libctru/include \
			   -I$(PORTLIBS)/include \
			   -I$(DEVKITARM)/arm-none-eabi/include

ARCH		:= -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=cp15

# Added -DMSGPACK_NO_BOOST to prevent looking for external boost headers
CFLAGS		:= -g -Wall -O2 -mword-relocations \
			   -ffunction-sections \
			   $(ARCH) $(DEFINES) -DMSGPACK_NO_BOOST \
			   $(INCLUDE)

CXXFLAGS	:= $(CFLAGS) -std=gnu++17 -fno-rtti

ASFLAGS		:= -g $(ARCH)
LDFLAGS		:= -specs=3dsx.specs -g $(ARCH) -L/opt/devkitpro/libctru/lib -L/opt/devkitpro/portlibs/3ds/lib -Wl,-Map,$(notdir $*.map)

# -lz handles zlib stream decompression
LIBS		:= -lcitro2d -lcitro3d -lctru -lz -lm

# Collect all files inside romfs to track dependencies accurately
# Escape spaces so GNU Make treats each ROMFS filename as one prerequisite.
ROMFS_FILES := $(shell find "$(ROMFS)" -type f -printf '%p\n' 2>/dev/null | sed 's/ /\\ /g')

#-----------------------------------------------------------------
# MAIN RULES
#-----------------------------------------------------------------
.PHONY: all clean stage1-assets

all: stage1-assets $(BUILD) $(TARGET).3dsx

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(TARGET).elf $(TARGET).smdh

# Explicitly depend on generated assets and ROMFS contents so packaging includes them
$(TARGET).3dsx: stage1-assets $(TARGET).elf $(TARGET).smdh $(ROMFS_FILES)
	@echo building 3dsx with romfs ...
	@3dsxtool $(TARGET).elf $@ --smdh=$(TARGET).smdh --romfs=$(ROMFS)

$(TARGET).smdh:
	@smdhtool --create "Mini DAYZ 3DS" "Mini DAYZ Port" "Developer" "" $@ 2>/dev/null || touch $@

$(TARGET).elf: $(OFILES)
	@echo linking ...
	@$(CXX) $(LDFLAGS) $(OFILES) $(LIBS) -o $@

$(OFILES): | stage1-assets $(BUILD)

ifeq ($(ITEM_TEST),1)
$(BUILD)/%.item-test.o: %.cpp
	@echo cxx $< " (item test)"
	@$(CXX) -c $(CXXFLAGS) -DMINIDAYZ_ITEM_TEST $< -o $@
endif

$(BUILD)/%.o: %.cpp
	@echo cxx $<
	@$(CXX) -c $(CXXFLAGS) $< -o $@

$(BUILD)/%.o: %.c
	@echo cc $<
	@$(CXX) -c $(CFLAGS) $< -o $@

$(BUILD)/%.o: %.s
	@echo as $<
	@$(CC) -c $(ASFLAGS) $< -o $@

#-----------------------------------------------------------------
# STAGE 1 SPRITE CATALOG / FRAME ATLAS GENERATION
#-----------------------------------------------------------------
# The engine loads the generated, frame-indexed .t3x atlases directly from
# romfs/gfx. build_sprite_catalog.py writes those atlases beside the existing
# full-sheet .t3x files and generates the matching C++ lookup header.
# Do not run tools/build_textures.py here: bulk PNG -> T3X conversion is no
# longer part of the normal build.
stage1-assets:
	@mkdir -p $(ROMFS)/gfx
	@python3 tools/stage1/reassemble_snapshot.py
	@python3 tools/stage1/extract_construct.py data.deobfuscated.js --out data/stage1
	@python3 tools/stage1/extract_npc_spawn_calls.py
	@python3 tools/stage1/extract_location_templates.py
	@python3 tools/stage1/audit_event_groups.py data/stage1/construct_project_parsed.json --out data/stage1/event_groups.csv
	@python3 tools/stage1/validate_stage1.py
	@python3 tests/test_original_image_names.py
	@python3 tools/stage1/build_sprite_catalog.py
	@python3 tools/stage1/build_night_light_source.py
	@python3 tools/stage1/build_menu_button_frame.py
	@python3 tools/stage1/build_player_skin_catalog.py
	@python3 tools/stage1/build_player_hands_source.py
	@python3 tools/stage1/build_player_spawn_source.py
	@python3 tools/stage1/build_player_equipment_visuals.py
	@python3 tools/stage1/build_mp_quick_pistol_catalog.py
	@python3 tests/test_original_player_skins.py
	@python3 tools/stage1/build_ground_floor.py
	@python3 tools/stage1/build_environment_tilemaps.py
	@python3 tools/stage1/build_source_solid_tile_polygons.py
	@python3 tools/stage1/build_procedural_environment.py
	@python3 tools/stage1/build_location_terrain_program.py
	@python3 tools/stage1/build_source_door_points.py
	@python3 tools/stage1/build_source_tree_impact_points.py
	@python3 tools/stage1/build_source_family_members.py
	@python3 tools/stage1/build_source_house_companions.py
	@python3 tools/stage1/build_category46_source.py
	@python3 tools/stage1/build_source_car_wreck_trunks.py
	@python3 tools/stage1/build_source_building_polygons.py
	@python3 tools/stage1/build_source_roof_family_points.py
	@python3 tools/stage1/build_water_shoreline.py
	@test -s $(ROMFS)/gfx/original_map_details_layout.bin || { echo 'ERROR: original environment terrain layout missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_detail_208.t3x || { echo 'ERROR: original terrain texture object 208 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_detail_211.t3x || { echo 'ERROR: original terrain texture object 211 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_detail_418.t3x || { echo 'ERROR: original terrain texture object 418 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_detail_230.t3x || { echo 'ERROR: original terrain texture object 230 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_ground_layout.bin || { echo 'ERROR: original Map ground layout missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_ground_p000.t3x || { echo 'ERROR: original Map floor atlas missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_road_lvl1.t3x || { echo 'ERROR: source map road texture 1 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_road_lvl2.t3x || { echo 'ERROR: source map road texture 2 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_road_lvl3.t3x || { echo 'ERROR: source map road texture 3 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_road_lvl4.t3x || { echo 'ERROR: source map road texture 4 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_road_lvl5.t3x || { echo 'ERROR: source map road texture 5 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_road_lvl6.t3x || { echo 'ERROR: source map road texture 6 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_road_lvl7.t3x || { echo 'ERROR: source map road texture 7 missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground.t3x || { echo 'ERROR: original source grass background missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl2.t3x || { echo 'ERROR: original level 2 terrain missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl3.t3x || { echo 'ERROR: original level 3 terrain missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl4.t3x || { echo 'ERROR: original level 4 terrain missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl5.t3x || { echo 'ERROR: original level 5 terrain missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl6.t3x || { echo 'ERROR: original level 6 terrain missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl7.t3x || { echo 'ERROR: original level 7 terrain missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl2.t3x || { echo 'ERROR: original level 2 ground texture missing'; exit 1; }
	@test -s $(ROMFS)/gfx/original_map_base_ground_lvl3.t3x || { echo 'ERROR: original level 3 ground texture missing'; exit 1; }
	@test -s $(ROMFS)/gfx/main_menu_logo_sheet0.t3x || { echo 'ERROR: original menu logo missing'; exit 1; }
	@test -s $(ROMFS)/gfx/menu_btn_wood_sheet0.t3x || { echo 'ERROR: original menu buttons missing'; exit 1; }
	@test -s $(ROMFS)/gfx/menu_btn_wood_single.t3x || { echo 'ERROR: cropped original menu button missing'; exit 1; }
	@test -s $(ROMFS)/gfx/tiledbgmenu_city_up.t3x || { echo 'ERROR: original menu background missing'; exit 1; }
	@python3 tools/stage1/build_menu_localization.py
	@python3 tools/stage2/build_item_sprite_catalog.py
	@python3 tools/stage2/build_inventory_ui_art.py
	@python3 tools/stage2/build_item_source_catalog.py
	@python3 tools/stage2/build_item_description_catalog.py
	@python3 tools/stage2/build_unity_302_item_catalog.py
	@python3 tools/stage2/build_unity_302_weapon_catalog.py
	@python3 tools/stage2/build_unity_302_equipment_catalog.py
	@python3 tools/stage2/build_unity_302_map_catalog.py
	@python3 tools/stage2/build_backpack_capacity_catalog.py
	@python3 tools/stage2/build_weather_cold_catalog.py
	@python3 tools/stage2/build_item_secondary_crafting_catalog.py
	@python3 tools/stage2/build_item_crafting_catalog.py
	@python3 tools/stage2/build_source_craft_events.py
	@python3 tools/stage2/build_source_loot_catalog.py
	@python3 tools/stage2/build_original_timed_loot.py
	@python3 tools/stage2/build_original_initial_building_loot.py
	@python3 tools/stage2/build_original_car_trunk_loot.py
	@python3 tools/stage2/extract_item_behavior_trace.py
	@python3 tools/stage2/validate_item_condition_trace.py
	@python3 tools/stage2/audit_source_wear.py
	@python3 tools/stage2/build_source_wear_catalog.py
	@python3 tools/stage2/build_item_effect_catalog.py
	@python3 tools/stage2/build_item_medical_catalog.py
	@python3 tools/stage2/build_item_equipment_catalog.py
	@python3 tools/stage1/build_original_image_catalog.py
	@python3 tools/stage1/verify_all_graphics.py


