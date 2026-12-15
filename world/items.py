from BaseClasses import Item, ItemClassification
from enum import Enum

class ItemType(Enum):
	progression = 0
	filler = 1
	car = 2
	evidence = 3
	trap = 4

from .apshared import *

class SWAItem(Item):
	game = apshared["game"]

from .locations import vanilla_relics, vanilla_gifts

hub_to_locks = (
	(HUB_UNLOCK_APOTOS, APOTOS_CURRENCY, APOTOS_DICTIONARY),
	(HUB_UNLOCK_MAZURI, MAZURI_CURRENCY, MAZURI_DICTIONARY),
	(HUB_UNLOCK_SPAGONIA, SPAGONIA_CURRENCY, SPAGONIA_DICTIONARY),
	(HUB_UNLOCK_HOLOSKA, HOLOSKA_CURRENCY, HOLOSKA_DICTIONARY),
	(HUB_UNLOCK_CHUNNAN, CHUNNAN_CURRENCY, CHUNNAN_DICTIONARY),
	(HUB_UNLOCK_SHAMAR, SHAMAR_CURRENCY, SHAMAR_DICTIONARY),
	(HUB_UNLOCK_EMPIRE_CITY, EMPIRE_CITY_CURRENCY, EMPIRE_CITY_DICTIONARY),
	(HUB_UNLOCK_ADABAT, ADABAT_CURRENCY, ADABAT_DICTIONARY),
	(HUB_UNLOCK_EGGMANLAND, EGGMANLAND_CURRENCY, EGGMANLAND_DICTIONARY),
)

class ItemState:
	def __init__(self):
		self.item_class = {}
		self.chaos_emeralds = 0
		self.shuffle_currencies = 1
		self.shuffle_dictionaries = 1
		self.start_with_currency = 0
		self.start_with_dictionary = 0
		self.trap_chance = 0
		self.trap_weights = []
		self.medal_number = 200
		for item in apshared["items"]:
			self.item_class[item["name"]] = item["classif"]
	
	def create_item(self, world, item):
		return SWAItem(item, self.item_class[item], item_name_to_id[item], world.player)

	def get_filler_item(self, world):
		if len(self.trap_weights) != 0 and world.random.randint(0, 99) < self.trap_chance:
			return world.random.choice(self.trap_weights)
		return world.random.choice(item_name_groups["Junk"])

	def get_items(self, world, include_shuffled=False):
		itempool = []
		precollect = []

		hub_dict = 0
		hub_currency = 0
		for i in hub_to_locks:
			if i[0] == world.free_hub:
				hub_dict = i[2]
				hub_currency = i[1]
				break

		for i in item_name_groups["Shoes"]:
			if world.location_state.include_day:
				itempool.append(i)
			else:
				precollect.append(i)
		
		if not "Shops" in world.location_state.removed_groups:
			for i in item_name_groups["Currencies"]:
				if self.shuffle_currencies:
					if self.start_with_currency and i == hub_currency:
						precollect.append(i)
					else:
						itempool.append(i)
				else:
					precollect.append(i)

		dicts_exist = False
		for sanity in ("NPCs", "Town Missions", "Mission Gifts", "Mission Items"):
			if sanity in world.location_state.sanities:
				dicts_exist = True
		if dicts_exist:
			itempool.append(UNCANNY_CAMERA)
			itempool.append(PITCH_NUTS)
			itempool.append(SUNDAE_SUPREME)
			itempool.append(BROILED_IBANGA)
			itempool.append(CANNED_HORROR)
			for i in item_name_groups["Dictionaries"]:
				if self.shuffle_dictionaries:
					if self.start_with_dictionary and i == hub_dict:
						precollect.append(i)
					else:
						itempool.append(i)
				else:
					precollect.append(i)
		
		if world.shuffle_mission_gifts or (include_shuffled and world.location_state.is_sanity_enabled("Mission Gifts")):
			for gift in vanilla_gifts:
				itempool.append(gift[1])
		if world.shuffle_mission_relics or (include_shuffled and world.location_state.is_sanity_enabled("Mission Relics")):
			for relic in vanilla_relics:
				itempool.append(relic[1])
		
		if world.shuffle_souvenirs or (include_shuffled and world.location_state.is_sanity_enabled("Souvenirs")):
			for i in range(45):
				itempool.append(PROGRESSIVE_SOUVENIR)
		
		if world.medal_items:
			for i in range(self.medal_number):
				itempool.append(SUN_MEDAL)
				itempool.append(MOON_MEDAL)
		else:
			for i in range(6):
				itempool.append(PROGRESSIVE_SUN_LEVEL)
				itempool.append(PROGRESSIVE_MOON_LEVEL)

		for i in item_name_groups["Emeralds"]:
			if self.chaos_emeralds:
				itempool.append(i)
		
		if world.progression_mode == 1:
			for i in item_name_groups["Hubs"]:
				if i == world.free_hub: precollect.append(i)
				else: itempool.append(i)

		free_stages = []
#		if not world.has_sphere_zero:
#			for i in world.location_state.free_stages:
#				free_stages.append(f"Act Unlock: {i}")
		if world.act_items:
			for i in item_name_groups["Acts"]:
				if i in free_stages:
					precollect.append(i)
				else:
					itempool.append(i)
		
		return (itempool, precollect)
	
	def setup_items(self, world):
		itempool, precollect = self.get_items(world)
		ap_pool = []
		for i in itempool:
			ap_pool.append(world.create_item(i))
		num_unfilled = len(world.multiworld.get_unfilled_locations(world.player))
		num_filler = num_unfilled - len(ap_pool)
		for i in range(num_filler):
			ap_pool.append(world.create_filler())
		world.multiworld.itempool += ap_pool
		for i in precollect:
			world.push_precollected(world.create_item(i))
