from dataclasses import dataclass

from Options import PerGameCommonOptions, Toggle, DefaultOnToggle, Choice, Range, OptionCounter, OptionGroup

from .apshared import *

class ProgressionMode(Choice):
	"""
	How should the game progress?

	Hub Rando: Each hub is put into the item pool
	"""
	display_name = "Progression Mode"

	option_hub_rando = 1

	default = option_hub_rando

class GoalStage(Choice):
	"""
	Which stage should hold the goal item?
	"""
	display_name = "Goal Stage"

	option_dark_gaia = 0
	option_egg_dragoon = 1
	option_eggmanland = 2

	default = option_dark_gaia

class ActShuffle(Toggle):
	"""
	Should each level entrance shuffle to a different level?
	"""
	display_name = "Act Shuffle"

class ActItems(Toggle):
	"""
	Should each act be locked by an item? You will still need enough sun/moon levels and the hub to access it
	"""
	display_name = "Act Items"

class IncludedHogs(Choice):
	"""
	Which hogs should be included for locations?
	Note that regardless of what this is set as, you may still need to switch in entrance fields, for missions, and for Eggmanland
	"""
	display_name = "Included Hogs"

	option_day_sonic = 1
	option_night_sonic = 2
	option_both_sonics = 3

	default = option_both_sonics

class RandomizeMedalRequirements(Choice):
	"""
	What should be the medal requirements for acts?
	"""
	display_name = "Medal Requirements"

	option_vanilla = 0
	option_randomize = 1
	option_no_requirements = 2

	default = option_vanilla
	
class MedalItems(Toggle):
	"""
	Should the sun/moon medals be separate instead of putting 6 progressive levels each into the pool?
	If this is off, the below options have no effect
	"""
	display_name = "Medal Items"

class ChaosEmeralds(DefaultOnToggle):
	"""
	Should the 7 chaos emeralds be required to access Eggmanland?
	"""
	display_name = "Chaos Emeralds"

class EnableShop(Choice):
	"""
	Should the shop items be locations?
	"""
	display_name = "ShopSanity"

	option_disabled = 0
	option_media_and_medals_only = 1
	option_all_shop_items = 2

	default = option_disabled

class ShuffleCurrencies(DefaultOnToggle):
	"""
	Should the currencies for each country be shuffled into the item pool?
	"""
	display_name = "Shuffle Currencies"

class ShuffleSouvenirs(Toggle):
	"""
	Should the souvenirs be shuffled into the item pool?
	- If ShopSanity is off, this enables the souvenir locations and puts souvenir items into the pool
	- otherwise, if this is off, souvenirs are locked into their vanilla locations
	"""

class EnableMissions(Choice):
	"""
	Should locations from missions be counted for sanities?
	Note: If set to all_missions, this option will be unaffected by include_day and include_night
	"""
	display_name = "MissionSanity"

	option_disabled = 0
	option_media_and_medals_only = 1
	option_all_missions = 2

	default = option_disabled

class ShuffleMissionRelics(Toggle):
	"""
	Should the mission relics (tea, statue, crystal ball, medicine) be shuffled into the item pool?
	- If MissionSanity is off, this enables the Mission Relic locations and shuffles the items into the pool
	- otherwise, if this is off, mission relics are locked into their vanilla locations
	"""
	display_name = "Shuffle Mission Relics"

class ShuffleMissionGifts(Toggle):
	"""
	Should the mission gifts (items given by NPCs during town missions) be shuffled into the item pool?
	- If MissionSanity is off, this enables the locations and shuffles gifts into the item pool
	- Regardless of what this is set to, you will need to find the mission required foods
	"""
	display_name = "Shuffle Mission Gifts"

class MedalSanity(Toggle):
	"""
	Should the sun and moon medals be locations?
	"""
	display_name = "MedalSanity"

class MediaSanity(Toggle):
	"""
	Should the records, tapes, and books be locations?
	"""
	display_name = "MediaSanity"

class NPCSanity(Toggle):
	"""
	Should talking to the 100 NPCs be locations?
	"""
	display_name = "NPCSanity"

class IncludeDLC(Toggle):
	"""
	Should the DLC stages be included?
	Requires the DLC to be installed and the DLC Stage Gates mod to be active
	https://gamebanana.com/mods/579111
	"""
	display_name = "Include DLC"

class TrapChance(Range):
	"""
	What should be the chance of a filler item being replaced with a random trap?
	"""
	display_name = "Trap Chance"

	range_start = 0
	range_end = 100

	default = 10

class StartWithCurrency(Toggle):
	"""
	Should you start with the currency item corresponding to your hub?
	You will not be logically expected to buy anything until you can do the Chun-nan ring glitch or complete 2 main day stages
	"""
	display_name = "Start With Currency"

class ShuffleDictionaries(DefaultOnToggle):
	"""
	Should the dictionaries be shuffled into the item pool?
	"""
	display_name = "Shuffle Dictionaries"

class StartWithDictionary(Toggle):
	"""
	Should you start with the dictionary corresponding to your hub?
	"""
	display_name = "Start With Dictionary"

class StartingHub(Choice):
	"""
	What should the first hub be?
	"""
	display_name = "Starting Hub"

	option_any = 0
	option_apotos = HUB_UNLOCK_APOTOS
	option_mazuri = HUB_UNLOCK_MAZURI
	option_spagonia = HUB_UNLOCK_SPAGONIA
	option_holoska = HUB_UNLOCK_HOLOSKA
	option_chun_nan = HUB_UNLOCK_CHUNNAN
	option_shamar = HUB_UNLOCK_SHAMAR
	option_empire_city = HUB_UNLOCK_EMPIRE_CITY
	option_adabat = HUB_UNLOCK_ADABAT

	default = option_any

class EggmanlandSun(Range):
	"""
	What sun level should be required to access Eggmanland?
	"""
	display_name = "Eggmanland Sun Level"

	range_start = 1
	range_end = 7

	default = 7

class EggmanlandMoon(Range):
	"""
	What moon level should be required to access Eggmanland?
	"""
	display_name = "Eggmanland Moon Level"

	range_start = 1
	range_end = 7

	default = 6

class RequiredStages(Range):
	"""
	What percentage of stages should be required to access Eggmanland?
	"""
	display_name = "Required Stages"

	range_start = 0
	range_end = 100

	default = 0

class MedalLevels(OptionCounter):
	"""
	What percentage of medals should be required for each sun/moon level?
	"""
	display_name = "Medal Percentage Per Level"
	
	min = 0
	max = 100
	default = {"2": 7, "3": 15, "4": 22, "5": 30, "6": 40, "7": 60} # 2 and 4 are slightly inaccurate to vanilla
	valid_keys = {"2", "3", "4", "5", "6", "7"}

class TrapWeights(OptionCounter):
	"""
	What should the odds be of receiving each trap?
	"""
	display_name = "Trap Weights"

	min = 0
	max = 100
	valid_keys = {trap for trap in item_name_groups["Traps"]}
	default = {trap: 1 for trap in item_name_groups["Traps"]}

class MedalNumber(Range):
	"""
	How many sun/moon medals should be in the pool?
	"""
	display_name = "Number of Medals"
	
	range_start = 10
	range_end = 200

	default = 200

@dataclass
class SWAOptions(PerGameCommonOptions):
	goal_stage: GoalStage
	act_items: ActItems
	included_hogs: IncludedHogs
	starting_hub: StartingHub
#	include_dlc: IncludeDLC
#	act_shuffle: ActShuffle
	random_act_levels: RandomizeMedalRequirements
	chaos_emeralds: ChaosEmeralds
	eggmanland_sun: EggmanlandSun
	eggmanland_moon: EggmanlandMoon
	required_stages: RequiredStages
	medal_levels: MedalLevels
	medal_number: MedalNumber
	shuffle_currencies: ShuffleCurrencies
	shuffle_dictionaries: ShuffleDictionaries
	start_with_currency: StartWithCurrency
	start_with_dictionary: StartWithDictionary
	shopsanity: EnableShop
	shuffle_souvenirs: ShuffleSouvenirs
	missionsanity: EnableMissions
	shuffle_mission_relics: ShuffleMissionRelics
	shuffle_mission_gifts: ShuffleMissionGifts
	medalsanity: MedalSanity
	medal_items: MedalItems
	mediasanity: MediaSanity
	npcsanity: NPCSanity
	trap_chance: TrapChance
	trap_weights: TrapWeights

option_groups = [
	OptionGroup(
		"Goal Options",
		[
			GoalStage,
			ChaosEmeralds,
			EggmanlandSun,
			EggmanlandMoon,
			RequiredStages
		]
	),
	OptionGroup(
		"Progression Options",
		[
			IncludedHogs,
			StartingHub,
			RandomizeMedalRequirements,
			ActItems,
			MedalItems,
			MedalNumber,
			MedalLevels
		]
	),
	OptionGroup(
		"Location Options",
		[
			MedalSanity,
			MediaSanity,
			NPCSanity,
			EnableShop,
			EnableMissions
		]
	),
	OptionGroup(
		"Item Options",
		[
			TrapChance,
			TrapWeights,
			ShuffleCurrencies,
			StartWithCurrency,
			ShuffleDictionaries,
			StartWithDictionary,
			ShuffleSouvenirs,
			ShuffleMissionGifts,
			ShuffleMissionRelics
		]
	)
]
