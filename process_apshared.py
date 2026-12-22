import json

location_name_to_id = {}
item_name_to_id = {}
item_name_groups = {}
location_name_groups = {}

with open("apshared.json", "r") as sharedjson:
	shared = json.load(sharedjson)

hub_base = 400
act_base = 430

day_group = "Day Locations"
night_group = "Night Locations"

sanities = {}
sanity_priority = [
	"Completions", "Shoes",
	"Sun Medals", "Mission Sun Medals",
	"Moon Medals", "Mission Moon Medals",
	"Records", "Shop Records",
	"Books", "Shop Books", "Mission Books",
	"Tapes", "Shop Tapes", "Mission Tapes",
	"Shop Items", "Souvenirs",
	"NPCs", "Town Missions", "Mission Relics", "Mission Gifts"
]
unimpl_sanities = []

name_to_check = {}
req_update = {}

current_item_id = 1
current_location_id = 1

def get_stage_groups(stage):
	if not "type" in stage: return []
	stage_groups = [stage["type"]]
	old_len = 0
	new_len = len(stage_groups)
	while old_len != new_len:
		for group in stage_groups.copy():
			if group in shared["stagegroups"]:
				for meta in shared["stagegroups"][group]:
					if not meta in stage_groups:
						stage_groups.append(meta)
		old_len = new_len
		new_len = len(stage_groups)
	return stage_groups

def add_location_groups(stage, check, check_name):
	time_group = ""
	if "evil" in stage:
		if stage["evil"] == 0: time_group = day_group
		if stage["evil"] == 1: time_group = night_group
	if "evil" in check:
		if check["evil"] == 0: time_group = day_group
		if check["evil"] == 1: time_group = night_group
	check_groups = [stage["name"], check["sanity"], f"{stage['name']} {check['sanity']}"]
	if len(time_group):
		check_groups.append(time_group)
	stage_groups = get_stage_groups(stage)
	for stage_group in stage_groups:
		check_groups.append(stage_group)
		check_groups.append(f"{stage_group} {check['sanity']}")
	if "shop" in check and check["shop"]:
		check_groups += ["Shops"]

	old_len = 0
	new_len = len(check_groups)
	while old_len != new_len:
		for group in check_groups.copy():
			if group in shared["metagroups"]:
				for meta in shared["metagroups"][group]:
					if not meta in check_groups:
						check_groups.append(meta)
						check_groups.append(f"{stage['name']} {meta}")
						for stage_group in stage_groups:
							check_groups.append(f"{stage_group} {meta}")
		old_len = new_len
		new_len = len(check_groups)
	
	for group in check_groups:
		if not group in location_name_groups:
			location_name_groups[group] = []
		location_name_groups[group].append(check_name)

for stage in shared["stages"]:
	if stage["type"] == "Hub" and stage["name"] != "World Map":
		shared["items"].append({"name": f"Hub Unlock: {stage['name'][:-4]}", "item_classif": "progression", "group": "Hubs", "id": hub_base})
		shared["items"].append({"name": f"{stage['name'][:-4]} Dictionary", "item_classif": "progression", "group": "Dictionaries", "id": hub_base+1})
		shared["items"].append({"name": f"{stage['name'][:-4]} Currency", "item_classif": "progression", "group": "Currencies", "id": hub_base+2})
		hub_base += 3

	if "Stages" in get_stage_groups(stage):
		shared["items"].append({"name": f"Act Unlock: {stage['name']}", "item_classif": "progression", "group": "Acts", "id": act_base})
		act_base += 1
	
	for check in stage["checks"].copy():
		check_name = f"{stage['name']} - {check['name']}"
		if check["sanity"] in sanity_priority:
			if not check["sanity"] in sanities:
				sanities[check["sanity"]] = []
			sanities[check["sanity"]].append((check_name, check))
		else:
			stage["checks"].remove(check)
			if not check["sanity"] in unimpl_sanities: unimpl_sanities.append(check["sanity"])
			continue
		add_location_groups(stage, check, check_name)
		name_to_check[check["name"]] = (stage, check)
		name_to_check[check_name] = (stage, check)
		req_update[check["name"]] = (stage, check)
		req_update[check_name] = (stage, check)
		
		if not "evil" in check:
			check["evil"] = -1

for souvenir in shared["souvenirs"].values():
	check_name = f"Souvenir - {souvenir['name']}"
	if souvenir["sanity"] in sanity_priority:
		if not souvenir["sanity"] in sanities:
			sanities[souvenir["sanity"]] = []
		sanities[souvenir["sanity"]].append((check_name, souvenir))
	else:
		if not souvenir["sanity"] in unimpl_sanities: unimpl_sanities.append(souvenir["sanity"])
#		stage["checks"].remove(check)
		continue
	add_location_groups({"name": "Souvenir"}, souvenir, check_name)

for sanity in sanity_priority:
	if not sanity in sanities: continue
	for check in sanities[sanity]:
		check[1]["id"] = current_location_id
		location_name_to_id[check[0]] = current_location_id
		current_location_id += 1

print(unimpl_sanities)

for item in shared["items"]:
	if not "id" in item:
		item["id"] = current_item_id
		current_item_id += 1
	item_name_to_id[item["name"]] = item["id"]
	if "group" in item:
		if not item["group"] in item_name_groups:
			item_name_groups[item["group"]] = []
		item_name_groups[item["group"]].append(item["name"])

fake_items = ["Gift1", "Gift2", "Gift3", "Gift4", "Gift5", "Red Tea", "Yellow Tea", "Turquoise Tea", "Blue Tea", "Violet Tea", "White Tea", "Green Tea"]

while len(req_update):
	old_reqs = req_update.copy()
	for k in old_reqs.keys():
		stage = req_update[k][0]
		check = req_update[k][1]
		is_updated = True
		for req in check["req"].copy():
			req_is_item = False
			if req in fake_items: req_is_item = True
			for item in shared["items"]:
				if req == item["name"]:
					req_is_item = True
					break
			if not req_is_item:
				if req in req_update:
					is_updated = False
					break
				else:
					check["req"].remove(req)
					if name_to_check[req][0] != stage:
						if "Stages" in get_stage_groups(name_to_check[req][0]):
							check["req"].append(f"Act Unlock: {name_to_check[req][0]['name']}")
						elif name_to_check[req][0]["type"] == "Hub":
							check["req"].append(f"Hub Unlock: {name_to_check[req][0]['name'][:-4]}")
					for req in name_to_check[req][1]["req"]:
						if not req in check["req"]:
							check["req"].append(req)
		if is_updated:
			for req in check["req"]:
				check_name = f"{stage['name']} - {check['name']}"
				if not req in location_name_groups:
					location_name_groups[req] = []
				if not check_name in location_name_groups[req]:
					location_name_groups[req].append(check_name)
			del req_update[k]

with open("world/apshared.py", "w") as appy:
	appy.write("from BaseClasses import ItemClassification\n")
	appy.write("apshared = ")
	shared_str = json.dumps(shared)
	index = shared_str.find("item_classif")
	while True:
		index = shared_str.find("item_classif")
		if index == -1: break
		part = shared_str.partition('"item_classif": "')
		shared_str = "".join([part[0], '"classif": ItemClassification.'])
		part = part[2].partition('"')
		shared_str = "".join([shared_str, part[0], part[2]])
	appy.write(shared_str)
	appy.write(f"\nlocation_name_to_id = ")
	appy.write(json.dumps(location_name_to_id))
	appy.write("\nitem_name_to_id = ")
	appy.write(json.dumps(item_name_to_id))
	appy.write(f"\nlocation_name_groups = ")
	appy.write(json.dumps(location_name_groups))
	appy.write("\nitem_name_groups = ")
	appy.write(json.dumps(item_name_groups))
	for item in shared["items"]:
		if "const_name" in item:
			item_const = item["const_name"]
		else:
			item_const = item['name'].replace(' ', '_').replace('.', '').replace('-', '').replace(':', '').upper()
		appy.write(f"\n{item_const} = '{item['name']}'")

def write_location(apcpp, check, check_stage, id=0):
	if id == 0: id = check["id"]
	if "rank" in check:
		apcpp.write(f"\tnew CompletionLocation({id}, {check_stage}, {check['rank']}),\n")
	if "inventory" in check:
		apcpp.write(f"\tnew InventoryLocation({id}, {check_stage}, {check['inventory']}),\n")
	if "sun" in check:
		apcpp.write(f"\tnew MedalLocation({id}, {check_stage}, {check['sun']}, true),\n")
	if "moon" in check:
		apcpp.write(f"\tnew MedalLocation({id}, {check_stage}, {check['moon']}, false),\n")
	if "shoe" in check:
		apcpp.write(f"\tnew ShoeLocation({id}, {check['shoe']}),\n")
	if "bFlag" in check:
		apcpp.write(f"\tnew BoolFlagLocation({id}, \"{check['bFlag']}\"),\n")
	for key in check.keys():
		if key.startswith("iFlag"):
			apcpp.write(f"\tnew IntFlagLocation({id}, \"{key}\", {check[key]}),\n")

def get_check(check_name, stage_name=None):
	for stage in shared["stages"]:
		if stage["name"] == stage_name or not stage_name:
			for check in stage["checks"]:
				if check["name"] == check_name:
					return check

medal_to_mission = {
	"The Elder's Book - Sun Medal": "The Elder's Book",
	"Run Yaya Run - Sun Medal": "Run Yaya Run",
	"Final Exam - Sun Medal": "Final Exam",
	"Elio's Nights - Sun Medal": "Elio's Nights",
	"A Promise Made - Sun Medal": "A Promise Made",
	"Chronic Ailment - Sun Medal": "Chronic Ailment",
	"Energy Boost - Sun Medal": "Energy Boost",
	"Missing Son - Sun Medal": "Missing Son",
	"A Dead End - Sun Medal": "A Dead End",
	"Sonic Presents - Sun Medal": "Sonic Presents",
	"Forest Fright - Sun Medal": "Forest Fright",
	"Spooky Shadows - Moon Medal": "Spooky Shadows",
	"Tower Terror - Moon Medal": "Tower Terror",
	"Dinner Thief - Moon Medal": "Dinner Thief",
	"Elio's Loss - Moon Medal": "Elio's Loss",
	"Love Is Jerky - Moon Medal": "Love Is Jerky",
	"Get Pumped - Moon Medal": "Get Pumped",
	"Kung Fu Speed - Moon Medal": "Kung Fu Speed",
	"Ice Dream - Moon Medal": "Ice Dream",
	"Urgent Mission - Moon Medal": "Urgent Mission",
	"Shamaran Peace - Moon Medal": "Shamaran Peace",
	"Passion Power - Moon Medal": "Passion Power",
	
	"Pretty Bouquet": "Working Dad",
	"Old Necklace": "Money Troubles",
	"Lovely Ring": "Money Troubles",
	"Zonshen Medicine": "Deliver-a-Doc",
	"White Bouquet": "A Final Gift",
	"Miracle Cure (Gift)": "Miracle Cure (Mission)"
}

with open("UnleashedRecomp/archipelago/apshared.h", "w") as apcpp:
	apcpp.write("#ifndef SWA_AP_SHARED\n#define SWA_AP_SHARED\n\n")
	apcpp.write("#include \"SWAAP.h\"\n")
	apcpp.write(f"#define SWA_AP_VERSION {shared['version']}\n")
	apcpp.write(f"#define SWA_AP_MIN_VERSION {shared['min_version']}\n")
	apcpp.write(f'#define SWA_AP_GAME "{shared['game']}"\n\n')
	apcpp.write("namespace SWAAP {\n");
	apcpp.write("static APSharedLocation* locations[] = {\n");
	for souvenir in shared["souvenirs"].values():
		if "stage" in souvenir: check_stage = souvenir["stage"]
		else: check_stage = 0
		write_location(apcpp, souvenir, check_stage)
	for stage in shared["stages"]:
		if "stage" in stage: stage_id = stage["stage"]
		else: stage_id = 0
		for check in stage["checks"]:
			if "stage" in check: check_stage = check["stage"]
			else: check_stage = stage_id
			write_location(apcpp, check, check_stage)
			if check["name"] in medal_to_mission:
				write_location(apcpp, get_check(medal_to_mission[check["name"]]), check_stage, check["id"])
	apcpp.write("};\n\n");
	for item in shared["items"]:
		if "const_name" in item:
			item_const = item["const_name"]
		else:
			item_const = item['name'].replace(' ', '_').replace('.', '').replace('-', '').replace(':', '').replace('+', '').upper()
		apcpp.write(f"#define {item_const} {item['id']}\n")
	apcpp.write("\nstatic const char* const VANILLA_ACT_ORDER[] = {\n")
	for stage in shared["stages"]:
		if stage["type"] != "Hub":
			apcpp.write(f'\t"{stage['name']}",\n')
	apcpp.write("};\n")
	apcpp.write("\nstatic const char* const ITEM_TO_NAME[] = {\n")
	for item in shared["items"]:
		apcpp.write(f"\t[{item['id']}] = \"{item['name']}\",\n")
	apcpp.write("\t[511] = \"__IDS_END__\"\n};\n")
	apcpp.write("} // namespace SWAAP\n");
	apcpp.write("\n#endif")

with open("popgen/apshared.lua", "w") as aplua:
	aplua.write("-- Autogenerated by process_apshared.py\nLOCATION_MAPPING = {\n")
	for l in location_name_to_id:
		fixed_name = ""
		if "- Shop -" in l:
			if l.startswith("Apotos Hub"): fixed_name = f"Shops/Surfside Seagull Sundries/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Mazuri Hub"): fixed_name = f"Shops/Treeshade/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Spagonia Hub"): fixed_name = f"Shops/Josef's/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Holoska Hub"): fixed_name = f"Shops/Ursule's Trading Post/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Chun-Nan Hub"): fixed_name = f"Shops/Wang's Emporium/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Shamar Hub"): fixed_name = f"Shops/Golden Trading Company/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Empire City Hub"): fixed_name = f"Shops/Counter of Dreams 2/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Adabat Hub"): fixed_name = f"Shops/Flying Fish Beach Shop/{l[l.rfind(' - ')+3:]}"
			if l.startswith("Eggmanland Hub"): fixed_name = f"Shops/EggShop/{l[l.rfind(' - ')+3:]}"
		elif "- Wentos -" in l: fixed_name = f"Shops/Wentos/{l[l.rfind(' - ')+3:]}"
		aplua.write(f"\t[{location_name_to_id[l]}] = {{ {{\"@{fixed_name}\"}} }},\n")
	aplua.write("}")
