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

class ItemState:
	def __init__(self):
		self.item_class = {}
		self.chaos_emeralds = 0
		self.shuffle_currencies = 1
		self.shuffle_dictionaries = 1
		self.trap_chance = 0
		for item in apshared["items"]:
			self.item_class[item["name"]] = item["classif"]
	
	def create_item(self, world, item):
		return SWAItem(item, self.item_class[item], item_name_to_id[item], world.player)

	def get_filler_item(self, world):
		if world.random.randint(0, 99) < self.trap_chance:
			return world.random.choice(item_name_groups["Traps"])
		return world.random.choice(item_name_groups["Junk"])
	
	def setup_items(self, world):
		itempool = []
		precollect = []

		for i in item_name_groups["Shoes"]:
			if world.location_state.include_day:
				itempool.append(world.create_item(i))
			else:
				precollect.append(i)
		
		if not "Shops" in world.location_state.removed_groups:
			for i in item_name_groups["Currencies"]:
				if self.shuffle_currencies:
					itempool.append(world.create_item(i))
				else:
					precollect.append(i)

		dicts_exist = False
		for sanity in ("NPCs", "Town Missions", "Mission Gifts", "Mission Items"):
			if sanity in world.location_state.sanities:
				dicts_exist = True
		if dicts_exist:
			itempool.append(world.create_item(UNCANNY_CAMERA))
			itempool.append(world.create_item(PITCH_NUTS))
			itempool.append(world.create_item(SUNDAE_SUPREME))
			itempool.append(world.create_item(BROILED_IBANGA))
			itempool.append(world.create_item(CANNED_HORROR))
			for i in item_name_groups["Dictionaries"]:
				if self.shuffle_dictionaries:
					itempool.append(world.create_item(i))
				else:
					precollect.append(i)
		
		if world.shuffle_mission_gifts:
			for gift in vanilla_gifts:
				itempool.append(world.create_item(gift[1]))
		if world.shuffle_mission_relics:
			for relic in vanilla_relics:
				itempool.append(world.create_item(relic[1]))
		
		if world.shuffle_souvenirs:
			for i in range(45):
				itempool.append(world.create_item(PROGRESSIVE_SOUVENIR))
		
		if world.medal_items:
			for i in range(200):
				itempool.append(world.create_item(SUN_MEDAL))
				itempool.append(world.create_item(MOON_MEDAL))
		else:
			for i in range(6):
				itempool.append(world.create_item(PROGRESSIVE_SUN_LEVEL))
				itempool.append(world.create_item(PROGRESSIVE_MOON_LEVEL))

		for i in item_name_groups["Emeralds"]:
			if self.chaos_emeralds:
				itempool.append(world.create_item(i))
			else:
				precollect.append(i)
		
		if world.progression_mode == 1:
			for i in item_name_groups["Hubs"]:
				if i == world.free_hub: precollect.append(i)
				else: itempool.append(world.create_item(i))

		free_stages = []
		if not world.has_sphere_zero:
			for i in world.location_state.free_stages:
				free_stages.append(f"Act Unlock: {i}")
		if world.act_items:
			for i in item_name_groups["Acts"]:
				if i in free_stages:
					precollect.append(i)
				else:
					itempool.append(world.create_item(i))
		
		num_unfilled = len(world.multiworld.get_unfilled_locations(world.player))
		num_filler = num_unfilled - len(itempool)
		for i in range(num_filler):
			itempool.append(world.create_filler())
		world.multiworld.itempool += itempool
		for i in precollect:
			world.push_precollected(world.create_item(i))
