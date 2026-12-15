from worlds.AutoWorld import World, WebWorld
from Options import OptionError

from .items import ItemState
from .locations import LocationState
from .options import SWAOptions, option_groups

from .apshared import (
	apshared,
	HUB_UNLOCK_APOTOS,
	HUB_UNLOCK_MAZURI,
	HUB_UNLOCK_SPAGONIA,
	HUB_UNLOCK_HOLOSKA,
	HUB_UNLOCK_CHUNNAN,
	HUB_UNLOCK_SHAMAR,
	HUB_UNLOCK_EMPIRE_CITY,
	HUB_UNLOCK_ADABAT
)
from .apshared import location_name_to_id as lname_to_id
from .apshared import item_name_to_id as iname_to_id
from .apshared import location_name_groups as lname_groups
from .apshared import item_name_groups as iname_groups

class SWAWebWorld(WebWorld):
    game = apshared["game"]
    option_groups = option_groups

class SWAWorld(World):
	ut_can_gen_without_yaml = True
	
	game = apshared["game"]
	web = SWAWebWorld()
	location_name_to_id = lname_to_id
	item_name_to_id = iname_to_id
	location_name_groups = lname_groups
	item_name_groups = iname_groups

	options_dataclass = SWAOptions
	options: SWAOptions

	def __init__(self, multiworld, player):
		super().__init__(multiworld, player)
		self.location_state = LocationState()
		self.item_state = ItemState()
	
	def generate_early(self):
		self.spoiler_text = ""
		self.progression_mode = 1
		self.location_state.goal_stage = self.options.goal_stage.value
		self.random_act_levels = self.options.random_act_levels.value
#		self.item_state.no_medal_requirements = self.options.no_medal_requirements.value
		self.item_state.chaos_emeralds = self.options.chaos_emeralds.value
		self.act_items = self.options.act_items.value
		
		self.medal_items = self.options.medal_items.value

		self.shuffle_souvenirs = self.options.shuffle_souvenirs.value
		self.shuffle_mission_relics = self.options.shuffle_mission_relics.value
		self.shuffle_mission_gifts = self.options.shuffle_mission_gifts.value
		
		if not self.options.included_hogs.value & 0x1:
			self.location_state.removed_groups += ["Day Locations"]
		self.location_state.include_day = self.options.included_hogs.value & 0x1
		if not self.options.included_hogs.value & 0x2:
			self.location_state.removed_groups += ["Night Locations"]
		self.location_state.include_night = self.options.included_hogs.value & 0x2
#		if not self.options.include_dlc.value:
#			self.location_state.removed_groups += ["DLC Stages"]
		if not self.options.shopsanity.value:
			self.location_state.removed_groups += ["Shops"]
		if not self.options.missionsanity.value:
			self.location_state.removed_groups += ["Missions"]
		
		self.item_state.shuffle_currencies = self.options.shuffle_currencies.value
		self.item_state.shuffle_dictionaries = self.options.shuffle_dictionaries.value
		self.item_state.start_with_currency = self.options.start_with_currency.value
		self.item_state.start_with_dictionary = self.options.start_with_dictionary.value

		self.location_state.eggmanland_sun = self.options.eggmanland_sun.value
		self.location_state.eggmanland_moon = self.options.eggmanland_moon.value
		self.location_state.required_stages = self.options.required_stages.value
		
		medal_levels = [
			self.options.medal_levels["2"],
			self.options.medal_levels["3"],
			self.options.medal_levels["4"],
			self.options.medal_levels["5"],
			self.options.medal_levels["6"],
			self.options.medal_levels["7"],
			0,
			0
		]
		medal_levels.sort()
		self.item_state.medal_number = self.options.medal_number.value
		self.medal_levels = {
			"0": int((medal_levels[0]/100.0)*self.item_state.medal_number),
			"1": int((medal_levels[1]/100.0)*self.item_state.medal_number),
			"2": int((medal_levels[2]/100.0)*self.item_state.medal_number),
			"3": int((medal_levels[3]/100.0)*self.item_state.medal_number),
			"4": int((medal_levels[4]/100.0)*self.item_state.medal_number),
			"5": int((medal_levels[5]/100.0)*self.item_state.medal_number),
			"6": int((medal_levels[6]/100.0)*self.item_state.medal_number),
			"7": int((medal_levels[7]/100.0)*self.item_state.medal_number),
		}

		self.item_state.trap_chance = self.options.trap_chance.value
		for trap in iname_groups["Traps"]:
			for i in range(self.options.trap_weights[trap]):
				self.item_state.trap_weights.append(trap)
		
		if self.options.medalsanity:
			self.location_state.sanities += ["Medals"]
		if self.options.mediasanity:
			self.location_state.sanities += ["Media"]
		if self.options.npcsanity:
			self.location_state.sanities += ["NPCs"]
		if self.options.shopsanity.value == 1:
			self.location_state.sanities += ["Souvenirs"]
		if self.options.shopsanity.value == 2:
			self.location_state.sanities += ["Shop Items"]
		if self.options.missionsanity.value == 2:
			self.location_state.sanities += ["Town Missions"]
		if self.options.missionsanity.value:
			self.location_state.sanities += ["Mission Items"]
		if self.shuffle_mission_gifts:
			self.location_state.sanities += ["Mission Items"]
		if self.shuffle_mission_relics:
			self.location_state.sanities += ["Mission Relics"]
		
		self.has_sphere_zero = False
		if "Medals" in self.location_state.sanities: self.has_sphere_zero = True
		if "Media" in self.location_state.sanities: self.has_sphere_zero = True
		if not self.options.starting_hub.value:
			hub_list = [
				HUB_UNLOCK_APOTOS,
				HUB_UNLOCK_MAZURI,
				HUB_UNLOCK_SPAGONIA,
				HUB_UNLOCK_HOLOSKA,
				HUB_UNLOCK_CHUNNAN,
				HUB_UNLOCK_SHAMAR,
				HUB_UNLOCK_ADABAT
			]
			if self.has_sphere_zero: hub_list.append(HUB_UNLOCK_EMPIRE_CITY)
			self.free_hub = self.random.choice(hub_list)
		else:
			self.free_hub = self.options.starting_hub.value
		
		self.location_state.regen = False
		re_gen_passthrough = getattr(self.multiworld, "re_gen_passthrough", {})
		if re_gen_passthrough and self.game in re_gen_passthrough:
			slot_data = re_gen_passthrough[self.game]
			self.progression_mode = slot_data["progression_mode"]
			self.act_items = slot_data["act_items"]
			self.medal_items = slot_data["medal_items"]
			self.location_state.sanities = slot_data["sanities"]
			self.location_state.act_levels = slot_data["act_levels"]
			self.location_state.goal_stage = slot_data["goal_stage"]
			self.location_state.eggmanland_sun = slot_data["eggmanland_sun"]
			self.location_state.eggmanland_moon = slot_data["eggmanland_moon"]
			self.location_state.required_stages = slot_data["required_stages"]
			self.medal_levels = slot_data["medal_levels"]
			self.item_state.chaos_emeralds = slot_data["chaos_emeralds"]
			self.shuffle_mission_gifts = slot_data["shuffle_mission_gifts"]
			self.shuffle_mission_relics = slot_data["shuffle_mission_relics"]
			self.shuffle_souvenirs = slot_data["shuffle_souvenirs"]
			if "removed_groups" in slot_data:
				self.location_state.removed_groups = slot_data["removed_groups"]
				self.location_state.include_day = not "Day Locations" in slot_data["removed_groups"]
				self.location_state.include_night = not "Night Locations" in slot_data["removed_groups"]
			else:
				self.location_state.removed_groups = []
				self.location_state.include_day = 1
				self.location_state.include_night = 1
			
			self.location_state.regen = True
			self.has_sphere_zero = False
			if "Medals" in self.location_state.sanities: self.has_sphere_zero = True
			if "Media" in self.location_state.sanities: self.has_sphere_zero = True
			return
		
		num_unfilled = self.location_state.get_location_count(self) - 1
		num_item = len(self.item_state.get_items(self, True)[0])
		if (not self.location_state.include_day) and (not self.location_state.include_night):
			raise OptionError("Day and night are both off!")

		while num_item > num_unfilled:
			num_item = len(self.item_state.get_items(self, True)[0])
			if self.medal_items:
				print(f"{self.multiworld.player_name[self.player]}: Too many items! Disabling separate medals")
				self.medal_items = 0
				num_item -= self.item_state.medal_number * 2
				num_item += 12
			elif self.act_items:
				print(f"{self.multiworld.player_name[self.player]}: Too many items! Disabling act items")
				self.act_items = 0
				num_item -= len(iname_groups["Acts"])
			elif self.item_state.chaos_emeralds:
				print(f"{self.multiworld.player_name[self.player]}: Too many items! Precollecting Chaos Emeralds")
				self.item_state.chaos_emeralds = 0
				num_item -= len(iname_groups["Emeralds"])
			else:
				raise OptionError(f"Too many items! Unable to disable more ({num_item} > {num_unfilled})")
	
	def create_regions(self):
		self.location_state.setup_regions(self)

	def create_items(self):
		self.item_state.setup_items(self)

	def create_item(self, name):
		return self.item_state.create_item(self, name)

	def get_filler_item_name(self):
		return self.item_state.get_filler_item(self)

	def write_spoiler(self, spoiler_handle):
		spoiler_handle.write(self.spoiler_text)

	def fill_slot_data(self):
		return {
			"version": apshared["version"],
			"sanities": self.location_state.sanities,
			"removed_groups": self.location_state.removed_groups,
			"progression_mode": self.progression_mode,
			"goal_stage": self.location_state.goal_stage,
			"act_levels": self.location_state.act_levels,
			"act_items": self.act_items,
			"shuffle_mission_gifts": self.shuffle_mission_gifts,
			"shuffle_mission_relics": self.shuffle_mission_relics,
			"shuffle_souvenirs": self.shuffle_souvenirs,
			"medal_items": self.medal_items,
			"chaos_emeralds": self.item_state.chaos_emeralds,
			"eggmanland_sun": self.location_state.eggmanland_sun,
			"eggmanland_moon": self.location_state.eggmanland_moon,
			"required_stages": self.location_state.required_stages,
			"medal_levels": self.medal_levels
		}

	@staticmethod
	def interpret_slot_data(slot_data):
		return slot_data
