from BaseClasses import Region, Location
from rule_builder.rules import True_, Has, HasAll, CanReachLocation, CanReachRegion, AtLeast, HasGroupUnique
from .apshared import *
from .items import SWAItem

class SWALocation(Location):
	game = apshared["game"]

vanilla_relics = (
	("ETF - Maiden Statue", MAIDEN_STATUE),
	("ETF - Blue Tea", PROGRESSIVE_TEA),
	("ETF - Turquoise Tea", PROGRESSIVE_TEA),
	("ETF - Violet Tea", PROGRESSIVE_TEA),
	("ETF - Pick-Me-Up", PICKMEUP),
	("ETF - Yellow Tea", PROGRESSIVE_TEA),
	("ETF - Crystal Ball", CRYSTAL_BALL),
	("ETF - Red Tea", PROGRESSIVE_TEA),
	("ETF - White Tea", PROGRESSIVE_TEA),
	("ETF - Green Tea", PROGRESSIVE_TEA)
)

vanilla_gifts = (
	("Ippolita Gift", PROGRESSIVE_GIFT),
	("Pretty Bouquet", PRETTY_BOUQUET),
	("Ippolita Gift", PROGRESSIVE_GIFT),
	("Old Necklace", OLD_NECKLACE),
	("Lovely Ring", LOVELY_RING),
	("Miracle Cure (Gift)", PROGRESSIVE_GIFT),
	("Zonshen Medicine", ZONSHEN_MEDICINE),
	("Ippolita Gift", PROGRESSIVE_GIFT),
	("White Bouquet", PROGRESSIVE_GIFT)
)

class LocationState:
	def __init__(self):
		self.er_regions = []
		self.sanities = ["Completions", "Shoes"]
		self.removed_groups = []
		self.regen = False
		self.act_levels = {}

		self.goal_stage = 0
		self.eggmanland_sun = 7
		self.eggmanland_moon = 6
		self.required_stages = 0
		
		self.include_day = 1
		self.include_night = 1
	
	def get_location_count(self, world):
		num_locations = 0
		if not "Shops" in self.removed_groups:
			for k in apshared["souvenirs"].keys():
				num_locations += 1
		
		for stage in apshared["stages"]:
			if stage["evil"] == 0 and not self.include_day: continue
			if stage["evil"] == 1 and not self.include_night: continue
			for check in stage["checks"]:
				if self.is_location_allowed(stage, check):
					num_locations += 1

		return num_locations

	def is_location_allowed(self, stage, check):
		if stage["evil"] == 0 and not self.include_day: return False
		if stage["evil"] == 1 and not self.include_night: return False
		if check["evil"] == 0 and not self.include_day: return False
		if check["evil"] == 1 and not self.include_night: return False
		check_name = f"{stage['name']} - {check['name']}"
		allowed = False
		for sanity in self.sanities:
			if check_name in location_name_groups[sanity]:
				allowed = True
				break
		for removed in self.removed_groups:
			if check_name in location_name_groups[removed]:
				allowed = False
				break
		return allowed

	def is_sanity_enabled(self, sanity):
		implied_sanities = [sanity]
		old_len = 0
		new_len = len(implied_sanities)
		while old_len != new_len:
			for group in implied_sanities.copy():
				if group in apshared["metagroups"]:
					for meta in apshared["metagroups"][group]:
						if not meta in implied_sanities:
							implied_sanities.append(meta)
			old_len = new_len
			new_len = len(implied_sanities)
		is_enabled = False
		for enabled_sanity in self.sanities:
			if enabled_sanity in implied_sanities:
				is_enabled = True
				break
		for disabled_sanity in self.removed_groups:
			if disabled_sanity in implied_sanities:
				is_enabled = False
				break
		return is_enabled
	
	def get_stage_groups(self, stage):
		if not "type" in stage: return []
		stage_groups = [stage["type"]]
		old_len = 0
		new_len = len(stage_groups)
		while old_len != new_len:
			for group in stage_groups.copy():
				if group in apshared["stagegroups"]:
					for meta in apshared["stagegroups"][group]:
						if not meta in stage_groups:
							stage_groups.append(meta)
			old_len = new_len
			new_len = len(stage_groups)
		return stage_groups
	
	def setup_regions(self, world):
		menu_region = Region("Menu", world.player, world.multiworld)
		world.multiworld.regions.append(menu_region)
		
		hubs = []
		free_hub = ()
		sphere_zero_stages = []
		all_stages = []
		all_stages_unshuffled = []
		unshuffled_stages = []
		num_stages = 0
		for stage in apshared["stages"]:
			stage_groups = self.get_stage_groups(stage)
			if "Goal Stage" in stage_groups:
				unshuffled_stages.append(stage["name"])
			elif "Stages" in stage_groups:
				all_stages.append(stage["name"])
				all_stages_unshuffled.append(stage["name"])
			
			if stage["evil"] == 0 and not self.include_day: continue
			if stage["evil"] == 1 and not self.include_night: continue
			stage_region = Region(stage["name"], world.player, world.multiworld)
			world.multiworld.regions.append(stage_region)
			for check in stage["checks"]:
				check_name = f"{stage['name']} - {check['name']}"
				if self.is_location_allowed(stage, check):
					stage_region.add_locations({check_name: location_name_to_id[check_name]}, SWALocation)
					rule = True_()
					for req in check["req"]:
						if not req in item_name_to_id.keys():
							if req == "Red Tea": rule = rule & Has(PROGRESSIVE_TEA, 1)
							elif req == "Yellow Tea": rule = rule & Has(PROGRESSIVE_TEA, 2)
							elif req == "Turquoise Tea": rule = rule & Has(PROGRESSIVE_TEA, 3)
							elif req == "Blue Tea": rule = rule & Has(PROGRESSIVE_TEA, 4)
							elif req == "Violet Tea": rule = rule & Has(PROGRESSIVE_TEA, 5)
							elif req == "White Tea": rule = rule & Has(PROGRESSIVE_TEA, 6)
							elif req == "Green Tea": rule = rule & Has(PROGRESSIVE_TEA, 7)
							elif req == "Gift1": rule = rule & Has(PROGRESSIVE_GIFT, 1)
							elif req == "Gift2": rule = rule & Has(PROGRESSIVE_GIFT, 2)
							elif req == "Gift3": rule = rule & Has(PROGRESSIVE_GIFT, 3)
							elif req == "Gift4": rule = rule & Has(PROGRESSIVE_GIFT, 4)
							elif req == "Gift5": rule = rule & Has(PROGRESSIVE_GIFT, 5)
							else: rule = rule & CanReachLocation(req)
						else:
							rule = rule & Has(req)
					if check_name in location_name_groups["Shops"]:
						rule = rule & Has("Shop Access")
						if stage['name'] == "World Map": rule = rule & HasGroupUnique("Currencies", 1)
						if check["sanity"] == "Souvenirs" and not world.shuffle_souvenirs:
							world.get_location(check_name).place_locked_item(world.create_item(PROGRESSIVE_SOUVENIR))
					if check["sanity"] == "Mission Relics" and not world.shuffle_mission_relics:
						for relic in vanilla_relics:
							if relic[0] == check["name"]:
								world.get_location(check_name).place_locked_item(world.create_item(relic[1]))
								break
					if check["sanity"] == "Mission Gifts" and not world.shuffle_mission_gifts:
						for gift in vanilla_gifts:
							if gift[0] == check["name"]:
								world.get_location(check_name).place_locked_item(world.create_item(gift[1]))
								break
					world.set_rule(world.get_location(check_name), rule)
					if check["name"] == "Completion":
						if stage["type"] != "Goal Stage":
							num_stages += 1
							stage_region.add_event(
								f"{check_name} (Event)", "Level Completion",
								location_type=SWALocation, item_type=SWAItem,
								rule=CanReachLocation(check_name), show_in_spoiler=False
							)
						if len(check["req"]) == 0:
							sphere_zero_stages.append(stage["name"])
			
			if "Hub" in stage_groups:
				hubs.append((stage, stage_region))
				if stage["name"] == "Apotos Hub" and world.free_hub == HUB_UNLOCK_APOTOS: free_hub = (stage, stage_region)
				if stage["name"] == "Mazuri Hub" and world.free_hub == HUB_UNLOCK_MAZURI: free_hub = (stage, stage_region)
				if stage["name"] == "Spagonia Hub" and world.free_hub == HUB_UNLOCK_SPAGONIA: free_hub = (stage, stage_region)
				if stage["name"] == "Chun-Nan Hub" and world.free_hub == HUB_UNLOCK_CHUNNAN: free_hub = (stage, stage_region)
				if stage["name"] == "Holoska Hub" and world.free_hub == HUB_UNLOCK_HOLOSKA: free_hub = (stage, stage_region)
				if stage["name"] == "Shamar Hub" and world.free_hub == HUB_UNLOCK_SHAMAR: free_hub = (stage, stage_region)
				if stage["name"] == "Empire City Hub" and world.free_hub == HUB_UNLOCK_EMPIRE_CITY: free_hub = (stage, stage_region)
				if stage["name"] == "Adabat Hub" and world.free_hub == HUB_UNLOCK_ADABAT: free_hub = (stage, stage_region)
				continue

		level_weights = [0, 8, 8, 6, 6, 5, 5, 4]
		levels = []
		for i in range(len(level_weights)):
			for j in range(level_weights[i]):
				levels.append(i)
		if not self.regen:
			self.required_stages = int((self.required_stages/100.0)*num_stages)
			if world.random_act_levels == 1:
				self.free_stages = []
				for sub in free_hub[0]["sub"]:
					if sub["evil"] == 0 and not self.include_day: continue
					if sub["evil"] == 1 and not self.include_night: continue
					if len(sub["req"]): continue
					self.free_stages.append(sub["stage"])
				
				world.random.shuffle(self.free_stages)
				self.free_stages = self.free_stages[:2 if len(self.free_stages) > 2 else len(self.free_stages)]
				for i in range(len(all_stages_unshuffled)):
					if all_stages_unshuffled[i] in self.free_stages:
						self.act_levels[str(i)] = 1
					else:
						self.act_levels[str(i)] = world.random.choice(levels)
			elif world.random_act_levels == 2:
				for i in range(len(all_stages_unshuffled)):
					self.act_levels[str(i)] = 1
			else:
				for i in range(len(all_stages_unshuffled)):
					self.act_levels[str(i)] = -1
		
		for stage in unshuffled_stages:
			all_stages.append(stage)
			all_stages_unshuffled.append(stage)
		
		for hub in hubs:
			for sub in hub[0]["sub"]:
				if sub["evil"] == 0 and not self.include_day: continue
				if sub["evil"] == 1 and not self.include_night: continue
				shuffled_stage = all_stages[all_stages_unshuffled.index(sub["stage"])]
				stage_region = world.get_region(shuffled_stage)
				hub[1].connect(stage_region)
				enter = world.get_entrance(f"{hub[1].name} -> {stage_region.name}")
				index = str(all_stages_unshuffled.index(sub["stage"]))
				if index in self.act_levels:
					level = self.act_levels[index]
				else:
					level = -1
				if (level == -1):
					level = sub["level"]
					self.act_levels[index] = level
				if level > 1:
					if sub["evil"] == 1:
						if world.medal_items: rule = Has(MOON_MEDAL, world.medal_levels[str(level)])
						else: rule = Has(PROGRESSIVE_MOON_LEVEL, level-1)
					elif sub["evil"] == 0:
						if world.medal_items: rule = Has(SUN_MEDAL, world.medal_levels[str(level)])
						else: rule = Has(PROGRESSIVE_SUN_LEVEL, level-1)
					else:
						level = 1
						rule = True_()
				else:
					rule = True_()
				if world.act_items:
					rule = rule & Has(f"Act Unlock: {sub['stage']}")
				for req in sub["req"]:
					if req in item_name_to_id.keys():
						rule = rule & Has(req)
					else:
						rule = rule & Has(f"{req} Complete")
				world.set_rule(enter, rule)
		
		if not "Shops" in self.removed_groups:
			shop_rule = HasAll(HUB_UNLOCK_CHUNNAN, WALL_JUMP_SHOES)
			if self.include_day: shop_rule = shop_rule | AtLeast(2, 
				CanReachLocation("Windmill Isle Day Act 2 - Completion"),
				CanReachLocation("Savannah Citadel Day Act 1 - Completion"),
				CanReachLocation("Rooftop Run Day Act 1 - Completion"),
				CanReachLocation("Dragon Road Day Act 1 - Completion"),
				CanReachLocation("Cool Edge Day Act 1 - Completion"),
				CanReachLocation("Arid Sands Day Act 1 - Completion"),
				CanReachLocation("Skyscraper Scamper Day Act 1 - Completion"),
				CanReachLocation("Jungle Joyride Day Act 1 - Completion")
			)
			menu_region.add_event(
				f"Shop Access", "Shop Access",
				location_type=SWALocation, item_type=SWAItem,
				rule=shop_rule, show_in_spoiler=False
			)

		if not "Shops" in self.removed_groups or world.shuffle_souvenirs:
			souvenir_region = Region("Souvenir", world.player, world.multiworld)
			world.multiworld.regions.append(souvenir_region)
			for k in apshared["souvenirs"].keys():
				souvenir = apshared["souvenirs"][k]
				count = int(k)
				check_name = f"Souvenir - {souvenir['name']}"
				souvenir_region.add_locations({check_name: location_name_to_id[check_name]}, SWALocation)
				world.set_rule(world.get_location(check_name), Has("Progressive Souvenir", count))
			world.create_entrance(menu_region, souvenir_region)
		
		world.spoiler_text += f"Act Levels for {world.multiworld.player_name[world.player]}:\n"
		for i in range(len(all_stages)):
			if all_stages[i] in unshuffled_stages: continue
			world.spoiler_text += f"\t{all_stages_unshuffled[i]} -> {self.act_levels[str(i)]} ({'Moon' if 'Night' in all_stages_unshuffled[i] else 'Sun'})\n"
		
		if world.progression_mode == 1:
			world.create_entrance(menu_region, world.get_region("World Map"))
			world.create_entrance(menu_region, world.get_region("Apotos Hub"), Has(HUB_UNLOCK_APOTOS))
			world.create_entrance(menu_region, world.get_region("Mazuri Hub"), Has(HUB_UNLOCK_MAZURI))
			world.create_entrance(menu_region, world.get_region("Spagonia Hub"), Has(HUB_UNLOCK_SPAGONIA))
			world.create_entrance(menu_region, world.get_region("Holoska Hub"), Has(HUB_UNLOCK_HOLOSKA))
			world.create_entrance(menu_region, world.get_region("Chun-Nan Hub"), Has(HUB_UNLOCK_CHUNNAN))
			world.create_entrance(menu_region, world.get_region("Shamar Hub"), Has(HUB_UNLOCK_SHAMAR))
			world.create_entrance(menu_region, world.get_region("Empire City Hub"), Has(HUB_UNLOCK_EMPIRE_CITY))
			world.create_entrance(menu_region, world.get_region("Adabat Hub"), Has(HUB_UNLOCK_ADABAT))

			egg_req = Has(HUB_UNLOCK_EGGMANLAND) & Has("Level Completion", self.required_stages)
			if world.medal_items:
				egg_req = egg_req & Has(SUN_MEDAL, world.medal_levels[str(self.eggmanland_sun)]) & Has(MOON_MEDAL, world.medal_levels[str(self.eggmanland_moon)])
			else:
				egg_req = egg_req & Has(PROGRESSIVE_SUN_LEVEL, self.eggmanland_sun-1) & Has(PROGRESSIVE_MOON_LEVEL, self.eggmanland_moon-1)
			if world.item_state.chaos_emeralds:
				for i in item_name_groups["Emeralds"]: egg_req = egg_req & Has(i)
			world.create_entrance(menu_region, world.get_region("Eggmanland Hub"), egg_req)
		
		if self.goal_stage == 0:
			goal_location = "Dark Gaia - Completion"
			goal_event = "Defeat Dark Gaia"
		if self.goal_stage == 1:
			goal_location = "Egg Dragoon - Completion"
			goal_event = "Defeat Egg Dragoon"
		if self.goal_stage == 2:
			goal_location = "Eggmanland - Completion"
			goal_event = "Clear Eggmanland"
		
		world.get_location(goal_location).place_locked_item(world.create_item(THE_WORLD_REPAIRED))
		menu_region.add_event(
			goal_event, THE_WORLD_REPAIRED,
			location_type=SWALocation, item_type=SWAItem,
			rule=CanReachLocation(goal_location), show_in_spoiler=False
		)
		world.set_completion_rule(Has(THE_WORLD_REPAIRED))
