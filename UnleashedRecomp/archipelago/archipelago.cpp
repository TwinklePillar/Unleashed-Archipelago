#include "SWAAP.h"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <Archipelago.h>
#include <cstdio>
#include <chrono>

#include <ui/achievement_overlay.h>
#include <api/SWA.h>
#include <mod/ini_file.h>
#include <user/paths.h>
#include <ui/message_window.h>
#include <user/config.h>

#include <kernel/heap.h>

#include "apshared.h"
#include "imgui.h"
#include "kernel/function.h"
#include "kernel/memory.h"

namespace SWAAP {

int ArchipelagoManager::version{};
int ArchipelagoManager::progressionMode{};
int ArchipelagoManager::actItems{};
bool ArchipelagoManager::chaosEmeralds{};
int ArchipelagoManager::eggmanSun{};
int ArchipelagoManager::eggmanMoon{};
int ArchipelagoManager::requiredStages{};
int ArchipelagoManager::medalLevels[8]{};
std::map<std::string, int> ArchipelagoManager::actLevels{};
int ArchipelagoManager::itemState[AP_ITEM_MAX]{};
std::set<int64_t> ArchipelagoManager::locationState{};
bool ArchipelagoManager::hasInit{};
bool ArchipelagoManager::connectAttempt{};
std::string ArchipelagoManager::ipport{};
std::string ArchipelagoManager::slot{};
std::string ArchipelagoManager::password{};
std::vector<APSharedLocation*> ArchipelagoManager::locations{};
double ArchipelagoManager::initTime{};

int64_t ArchipelagoManager::uuid = 0;
std::set<std::string> ArchipelagoManager::tags{};

static SaveData g_lastSaveData{};
static double elapsed = -1;
static auto lastFlags = std::map<const char*, uint32_t>();

static auto excludedIndices = std::set<int>();
static auto indexStat = std::filesystem::file_time_type();

static std::map<std::string, int> msgCount{};
static std::set<std::string> ignoredMsg{};

bool ArchipelagoManager::isDebug = false;

xpointer<CEvilSonicContext> ArchipelagoManager::evilContext;

void ArchipelagoManager::DebugLog(std::string buf) {
	if (isDebug) {
		AP_Say(buf);
		DisplayMessage(APMessageType::MEMORY_DEBUG, buf);
	}
}

static void watchFlags(hh::vector<FlagManager::RegisteredFlag> flags) {
	for (auto cur = flags.begin(); cur < flags.end(); cur++) {
		uint32_t value = 0;
		switch (*cur->flag->name.get()) {
			case 'e': value = cur->flag->eFlag.value; break;
			case 'b': value = cur->flag->bFlag.value; break;
			case 'i': value = cur->flag->iFlag.value; break;
		}
		if (*cur->flag->name.get() == 'e') {
		//	printf("%s: %p\n", cur->flag->name.get(), cur->flag.get());
		}
		if (lastFlags.contains(cur->flag->name.get())) {
			if (value != lastFlags[cur->flag->name.get()]) {
				uint32_t oldV = lastFlags[cur->flag->name];
				uint32_t newV = value;
				SWAAP::APSharedLocation::CheckLocation(cur->flag->name.get(), 0, newV);
				char buf[256] = {0};
				snprintf(buf, 256, "(FLAG) %s: %u -> %u", cur->flag->name.get(), oldV, newV);
				SWAAP::ArchipelagoManager::DebugLog(buf);
				lastFlags[cur->flag->name.get()] = value;
			}
		} else lastFlags.emplace(cur->flag->name.get(), value);
	}
}

void FlagManager::SetBoolFlag(const char* name, bool value) {
	FlagManager* fm = FlagManager::GetInstance();
	for (auto cur = fm->bFlag.begin(); cur < fm->bFlag.end(); cur++) {
		const char* flagName = cur->flag->name.get();
		if (strcmp(flagName, name) == 0) {
			cur->flag->bFlag.value = value;
			break;
		}
	}
}

void FlagManager::SetIntFlag(const char* name, int value) {
	FlagManager* fm = FlagManager::GetInstance();
	for (auto cur = fm->iFlag.begin(); cur < fm->iFlag.end(); cur++) {
		const char* flagName = cur->flag->name.get();
		if (strcmp(flagName, name) == 0) {
			cur->flag->iFlag.value = value;
			break;
		}
	}
}

void FlagManager::SetListFlag(const char* name, std::string value) {
	FlagManager* fm = FlagManager::GetInstance();
	FlagManager::Flag* flag = nullptr;
	for (auto cur = fm->eFlag.begin(); cur < fm->eFlag.end(); cur++) {
		const char* flagName = cur->flag->name.get();
		if (strcmp(flagName, name) == 0) {
			flag = cur->flag.get();
			break;
		}
	}
	if (!flag) return;
	int i = 0;
	for (auto cur = flag->eFlag.named.begin(); cur < flag->eFlag.named.end(); cur++) {
		if (strcmp(value.c_str(), cur->get()) == 0) {
			flag->eFlag.value = i;
			break;
		}
		i++;
	}
}

bool FlagManager::GetBoolFlag(const char* name) {
	FlagManager* fm = FlagManager::GetInstance();
	for (auto cur = fm->bFlag.begin(); cur < fm->bFlag.end(); cur++) {
		const char* flagName = cur->flag->name.get();
		if (strcmp(flagName, name) == 0) {
			return cur->flag->bFlag.value;
		}
	}
	return false;
}

int FlagManager::GetIntFlag(const char* name) {
	FlagManager* fm = FlagManager::GetInstance();
	for (auto cur = fm->iFlag.begin(); cur < fm->iFlag.end(); cur++) {
		const char* flagName = cur->flag->name.get();
		if (strcmp(flagName, name) == 0) {
			return cur->flag->iFlag.value;
		}
	}
	return -1;
}


const char* FlagManager::GetListFlag(const char* name) {
	FlagManager* fm = FlagManager::GetInstance();
	for (auto cur = fm->eFlag.begin(); cur < fm->eFlag.end(); cur++) {
		const char* flagName = cur->flag->name.get();
		if (strcmp(flagName, name) == 0) {
			return cur->flag->eFlag.named[cur->flag->eFlag.value];
		}
	}
	return NULL;
}

static void setupFlags(void) {
	FlagManager::SetIntFlag("iFlag_TownSecNo", 270);
	FlagManager::SetIntFlag("iFlag_ProfInfo_State", 101);
	FlagManager::SetIntFlag("iFlag_Tails", 9);
	FlagManager::SetIntFlag("iFlag_Rin", 2);
	FlagManager::SetIntFlag("iFlag_Sunafkin", 50);
//	setListFlag("eFlag_ReturnPlace", 2);
	
	FlagManager* fm = FlagManager::GetInstance();
	for (auto cur = fm->bFlag.begin(); cur < fm->bFlag.end(); cur++) {
		const char* flagName = cur->flag->name.get();
		if (!strncmp(flagName, "bFlag_StgClear", 14)) {
			cur->flag->bFlag.value = true;
		}
		if (!strncmp(flagName, "bFlag_IsVisit", 13)) {
			cur->flag->bFlag.value = false;
		}
		if (!strncmp(flagName, "bFlag_Event", 11)) {
			cur->flag->bFlag.value = true;
		}
		if (!strncmp(flagName, "bFlag_IsStageOpen", 17)) {
			cur->flag->bFlag.value = true;
		}
		if (!strncmp(flagName, "bFlag_BossOpen", 14)) {
			cur->flag->bFlag.value = true;
		}
		if (!strncmp(flagName, "bFlag_IsStageRescue", 19)) {
			cur->flag->bFlag.value = false;
		}
	}
	if (!TrapManager::IsActive(TUTORIAL_TRAP)) {
		FlagManager::SetBoolFlag("bFlag_IsVisitWorldMap", true);
	}

	int emeralds[] = {
		BLUE_CHAOS_EMERALD,
		RED_CHAOS_EMERALD,
		PURPLE_CHAOS_EMERALD,
		CYAN_CHAOS_EMERALD,
		GREEN_CHAOS_EMERALD,
		YELLOW_CHAOS_EMERALD,
		WHITE_CHAOS_EMERALD
	};
	int numEmerald = 0;
	for (int emerald : emeralds) {
		if (ArchipelagoManager::itemState[emerald]) numEmerald += 1;
	}
	switch (numEmerald) {
		case 7: FlagManager::SetBoolFlag("bFlag_IsStageRescue_EggManBase", true); FlagManager::SetBoolFlag("bFlag_IsStageRescueEvent_EggManBase", true);
		case 6: FlagManager::SetBoolFlag("bFlag_IsStageRescue_SouthEastAsia", true); FlagManager::SetBoolFlag("bFlag_IsStageRescueEvent_SouthEastAsia", true);
		case 5: FlagManager::SetBoolFlag("bFlag_IsStageRescue_PetraCapital", true); FlagManager::SetBoolFlag("bFlag_IsStageRescueEvent_PetraCapital", true);
		case 4: FlagManager::SetBoolFlag("bFlag_IsStageRescue_Snow", true); FlagManager::SetBoolFlag("bFlag_IsStageRescueEvent_Snow", true);
		case 3: FlagManager::SetBoolFlag("bFlag_IsStageRescue_EuropeanCity", true); FlagManager::SetBoolFlag("bFlag_IsStageRescueEvent_EuropeanCity", true);
		case 2: FlagManager::SetBoolFlag("bFlag_IsStageRescue_China", true); FlagManager::SetBoolFlag("bFlag_IsStageRescueEvent_China", true);
		case 1: FlagManager::SetBoolFlag("bFlag_IsStageRescue_Africa", true); FlagManager::SetBoolFlag("bFlag_IsStageRescueEvent_Africa", true);
		default: break;
	}
}

static void resetWatchers() {
	lastFlags.clear();
	auto appdoc = SWA::CApplicationDocument::GetInstance();
	auto save = (SaveData*)appdoc->m_pMember->m_spGameParameter->m_pSaveData.get();
	memcpy(&g_lastSaveData, save, sizeof(SaveData));
}

static bool wasRefused = false;
static double lastCheckTime = 0;

void ArchipelagoManager::Update(double dt, PPCContext& ctx, uint8_t* base) {
	if (connectAttempt && !hasInit && ((ImGui::GetTime() - lastCheckTime) > 15)) {
		lastCheckTime = ImGui::GetTime();
		int result = -1;
		MessageWindow::Open("15 seconds and not connected! This may be caused by an inactive room, the wrong port, or a bad internet connection", &result);
	}
	
	bool isRefused = AP_GetConnectionStatus() == AP_ConnectionStatus::ConnectionRefused;
	if (isRefused && !wasRefused) {
		int result = -1;
		MessageWindow::Open("Connection Refused! (usually caused by an incorrect port or incorrect slot name)", &result);
		DisconnectFromArchipelago();
		return;
	}
	wasRefused = isRefused;
	
	bool wasInit = hasInit;
	hasInit = AP_GetConnectionStatus() == AP_ConnectionStatus::Authenticated;
	if (hasInit && !wasInit) {
		ConnectInfo& connect = ConnectMenu::connectInfos[ConnectMenu::curConnect];
		AP_RoomInfo room{};
		AP_GetRoomInfo(&room);
		int result = -1;
		if (!connect.roomID.empty() && room.seed_name != connect.roomID) {
			MessageWindow::Open("Room ID does not match! Disconnecting (Are you connected to the right port?)", &result);
			DisconnectFromArchipelago();
			return;
		}
		if (connect.playerID != -1 && AP_GetPlayerID() != connect.playerID) {
			MessageWindow::Open("Player ID does not match! Disconnecting (Are you connected to the right slot?)", &result);
			DisconnectFromArchipelago();
			return;
		}
		connect.roomID = room.seed_name;
		connect.playerID = AP_GetPlayerID();
		AP_SendItem(connect.locations);
		ConnectMenu::SaveConnect();

		if (initTime == 0) initTime = ImGui::GetTime();
	}
	
	auto dataPath = GetGamePath() / "SWAAP/indices.txt";
	elapsed += dt;
	if (elapsed > 1) {
		elapsed -= 1;
		UpdateSouvenirs();
		msgCount.clear();
		if (std::filesystem::exists(dataPath) && hasInit) {
			isDebug = true;
			auto curStat = std::filesystem::last_write_time(dataPath);
			if (curStat != indexStat) {
				indexStat = curStat;
				std::ifstream file(dataPath);
				excludedIndices.clear();
				for (int i = 0; i < 32768; i++) excludedIndices.insert(i);
				while (!file.eof()) {
					char buf[256] = {0};
					file.getline(buf, 256);
					if (*buf < '0' || *buf > '9') continue;
					excludedIndices.insert(std::stoi(buf));
				}
				file.close();
			}
		} else isDebug = false;
	}

	TrapManager::Update(dt, ctx, base);
	BounceManager::Update(dt);
	
	auto appdoc = SWA::CApplicationDocument::GetInstance();
	auto save = (SaveData*)appdoc->m_pMember->m_spGameParameter->m_pSaveData.get();
//	printf("AppDoc @ %p\n", appdoc);
//	printf("AppDoc Member @ %p\n", appdoc->m_pMember.get());
//	printf("GameParameter @ %p\n", appdoc->m_pMember->m_spGameParameter.get());
//	printf("Save Data @ %p\n", save);
	
//	printf("Day Sonic Instance: %p\n", CPlayerSpeedContext::GetInstance());
//	printf("Night Sonic Instance: %p\n", evilContext.get());
	
	FlagManager* flags = FlagManager::GetInstance();
	watchFlags(flags->eFlag);
	watchFlags(flags->iFlag);
	watchFlags(flags->bFlag);
	
	for (int i = 0; i < 512; i++) {
		auto lastStage = g_lastSaveData.records[i];
		auto curStage = save->records[i];
		if (lastStage.Time == 0) continue;
		if (lastStage.StageID != curStage.StageID) DebugLog(std::format<int>("New Stage: {0}", curStage.StageID));
	}

	if (isDebug) {
		for (int i = 0; i < sizeof(SaveData); i++) {
			if (excludedIndices.contains(i)) continue;
			uint8_t prev = ((uint8_t*)&g_lastSaveData)[i];
			uint8_t cur = ((uint8_t*)save)[i];
			if (prev != cur) {
				auto str = std::format("(SAVE) {0}: {1} -> {2}", i, prev, cur);
				DebugLog(str);
			}
		}
	}
	
	memcpy(&g_lastSaveData, save, sizeof(SaveData));
	if (AP_IsMessagePending()) {
		auto baseMsg = AP_GetLatestMessage();
		switch (baseMsg->type) {
			case AP_MessageType::ItemSend: {
				auto castMsg = (AP_ItemSendMessage*)baseMsg;
				char buf[1024] = {0};
				if (castMsg->recvPlayer == slot) break;
				if (castMsg->sendPlayer != slot) break;
				snprintf(buf, 1024, "%s to %s", castMsg->item.c_str(), castMsg->recvPlayer.c_str());
				DisplayMessage(SENT_ITEM, buf);
				break;
			}
			case AP_MessageType::ItemRecv: {
				if (!IsOnline() && !Config::AFKItemNotify) break;
				auto castMsg = (AP_ItemRecvMessage*)baseMsg;
				int i = 0;
				for (i = 0; i < AP_ITEM_MAX; i++) {
					if (ITEM_TO_NAME[i] && !strcmp(ITEM_TO_NAME[i], castMsg->item.c_str())) break;
				}
				uint16_t imgID = 0;
				switch (i) {
					case BLUE_CHAOS_EMERALD: imgID = 26; break;
					case RED_CHAOS_EMERALD: imgID = 25; break;
					case PURPLE_CHAOS_EMERALD: imgID = 29; break;
					case CYAN_CHAOS_EMERALD: imgID = 27; break;
					case GREEN_CHAOS_EMERALD: imgID = 24; break;
					case YELLOW_CHAOS_EMERALD: imgID = 28; break;
					case WHITE_CHAOS_EMERALD: imgID = 31; break; // slightly inaccurate but shrug
					case SUN_MEDAL: imgID = 32; break;
					case PROGRESSIVE_SUN_LEVEL: imgID = 52; break;
					case MOON_MEDAL: imgID = 34; break;
					case PROGRESSIVE_MOON_LEVEL: imgID = 53; break;
					case STOMPING_SHOES: imgID = 41; break;
					case WALL_JUMP_SHOES: imgID = 42; break;
					case AIR_BOOST_SHOES: imgID = 43; break;
					case LIGHT_DASH_SHOES: imgID = 44; break;
					case PROGRESSIVE_SOUVENIR: imgID = 75; break;
					case UNCANNY_CAMERA: imgID = 54; break;
					case PROGRESSIVE_TEA:
					case MAIDEN_STATUE:
					case PICKMEUP:
					case CRYSTAL_BALL:
						imgID = 78; break;
					case PROGRESSIVE_GIFT:
					case PRETTY_BOUQUET:
					case OLD_NECKLACE:
					case LOVELY_RING:
					case ZONSHEN_MEDICINE:
						imgID = 76; break;
					case PITCH_NUTS:
					case SUNDAE_SUPREME:
					case BROILED_IBANGA:
					case CANNED_HORROR:
						imgID = 50; break;
					default: break;
				}
				if (castMsg->item.starts_with("Act Unlock")) imgID = 79;
				if (castMsg->item.starts_with("Hub Unlock")) imgID = 51;
				if (castMsg->item.ends_with("Currency")) imgID = 81;
				if (castMsg->item.ends_with("Dictionary")) imgID = 49;
				if (castMsg->sendPlayer == slot) {
					DisplayMessage(RECV_ITEM, castMsg->item, imgID);
				} else {
					char buf[1024] = {0};
					snprintf(buf, 1024, "%s from %s", castMsg->item.c_str(), castMsg->sendPlayer.c_str());
					DisplayMessage(RECV_ITEM, buf, imgID);
				}
				break;
			}
		}
		AP_ClearLatestMessage();
	}
}

void ArchipelagoManager::DisplayMessage(APMessageType type, std::string message, uint16_t imgID) {
	std::string header = "";
	switch (type) {
		case APMessageType::SENT_ITEM:
			header = "Sent Item";
			break;
		case APMessageType::RECV_ITEM:
			header = "Received Item";
			break;
		case APMessageType::DEATH_LINK:
			header = "Death Link Received";
			break;
		case APMessageType::TRAP_LINK:
			header = "Trap Link Received";
			break;
		case APMessageType::MEMORY_DEBUG:
			header = "Memory Watch Triggered";
			break;
		default:
			header = "Unknown AP Message";
			break;
	}
	messageQueue.push(ArchipelagoMessage{.header=header, .message=message, .imgID=imgID});
	AchievementOverlay::Open(AP_MESSAGE_ACH);
}

void ArchipelagoManager::ItemClearCallback() {
	for (int i = 0; i < AP_ITEM_MAX; i++) {
		itemState[i] = 0;
	}
}

void ArchipelagoManager::AddRings(int amt, bool fromLink) {
	auto appdoc = SWA::CApplicationDocument::GetInstance();
	auto save = (SaveData*)appdoc->m_pMember->m_spGameParameter->m_pSaveData.get();
	if (!fromLink) {
		save->moneyRing = save->moneyRing + amt;
		save->totalRing = save->totalRing + amt;
	}
	auto dayInst = CPlayerSpeedContext::GetInstance();
	if (dayInst) {
		dayInst->m_Rings = dayInst->m_Rings + amt;
		if (dayInst->m_Rings < 0) dayInst->m_Rings = 0;
		if (amt > 0) dayInst->m_ChaosEnergy = dayInst->m_ChaosEnergy + 1.3 * amt;
	} else if (evilContext) {
		evilContext->m_Rings = evilContext->m_Rings + amt;
		if (evilContext->m_Rings < 0) evilContext->m_Rings = 0;
	}
}

int ArchipelagoManager::GetSunLevel() {
	int curLevel = 1;
	for (int i = 7; i > 0; i--) {
		if (itemState[SUN_MEDAL] >= medalLevels[i]) {
			curLevel = i;
			break;
		}
	}
	curLevel += itemState[PROGRESSIVE_SUN_LEVEL];
	return curLevel;
}

int ArchipelagoManager::GetMoonLevel() {
	int curLevel = 1;
	for (int i = 7; i > 0; i--) {
		if (itemState[MOON_MEDAL] >= medalLevels[i]) {
			curLevel = i;
			break;
		}
	}
	curLevel += itemState[PROGRESSIVE_MOON_LEVEL];
	return curLevel;
}


static int souvenirIndices[] = {
	0,1,2,3,4,
	11,12,13,14,15,
	21,22,23,24,25,
	31,32,33,34,35,
	41,42,43,44,45,
	51,52,53,54,55,
	61,62,63,64,65,
	71,72,73,74,75,
	81,82,83,84,85
};
static int teaIndices[] = {
	123, 124, 125, 126, 127, 128, 129
};
static int giftIndices[] = {
	151, 152, 153, 150, 136
};

struct LockedItem {
	int item;
	int inventory;
	std::string lastTown;
};

static std::vector<LockedItem> itemToInv = {
	{MAIDEN_STATUE, 117, ""},
	{PICKMEUP, 134, ""},
	{CRYSTAL_BALL, 137, ""},
	{PRETTY_BOUQUET, 132, "eFlag_TownState_Mykonos"},
	{OLD_NECKLACE, 149, ""},
	{LOVELY_RING, 130, ""},
	{ZONSHEN_MEDICINE, 135, "eFlag_TownState_China"},
	{PITCH_NUTS, 6, ""},
	{SUNDAE_SUPREME, 5, ""},
	{BROILED_IBANGA, 26, ""},
	{CANNED_HORROR, 48, ""}
};
void ArchipelagoManager::UpdateSouvenirs() {
	if (!hasInit) return;
	auto appdoc = SWA::CApplicationDocument::GetInstance();
	auto save = (SaveData*)appdoc->m_pMember->m_spGameParameter->m_pSaveData.get();
	std::string town = FlagManager::GetListFlag("eFlag_LastTown");
	if (!itemState[UNCANNY_CAMERA]) save->flashesLeft = 0;
	for (int i = 0; i < 45; i++) {
		InventoryItem souvenir = save->inventory[souvenirIndices[i]];
		souvenir.bits &= ~0x3;
		if (i < ArchipelagoManager::itemState[PROGRESSIVE_SOUVENIR]) souvenir.count = 1;
		else souvenir.count = 0;
		if (souvenir.bits & 0x30) souvenir.count = 0;
		save->inventory[souvenirIndices[i]] = souvenir;
	}
	for (int i = 0; i < 7; i++) {
		InventoryItem tea = save->inventory[teaIndices[i]];
		if (i < ArchipelagoManager::itemState[PROGRESSIVE_TEA]) tea.count = 1;
		else tea.count = 0;
		save->inventory[teaIndices[i]] = tea;
	}
	for (int i = 0; i < 5; i++) {
		InventoryItem gift = save->inventory[giftIndices[i]];
		gift.count = 0;
		if (gift.bits & 0x3) gift.count = 1;
		if (town == "eFlag_TownState_EuropeanCity") {
			if (i >= ArchipelagoManager::itemState[PROGRESSIVE_GIFT]) gift.count = 0;
		}
		
		save->inventory[giftIndices[i]] = gift;
	}
	for (auto it = itemToInv.begin(); it < itemToInv.end(); it++) {
		InventoryItem inv = save->inventory[it->inventory];

		inv.count = 0;
		if (town != it->lastTown) {
			inv.count = ArchipelagoManager::itemState[it->item];
		} else {
			if (inv.bits & 0x3) inv.count = 1;
			else inv.count = 0;
		}

		save->inventory[it->inventory] = inv;
	}
}

void ArchipelagoManager::ItemRecvCallback(int64_t item, bool notify) {
	itemState[item] += 1;
	if (notify) {
		auto appdoc = SWA::CApplicationDocument::GetInstance();
		auto save = (SaveData*)appdoc->m_pMember->m_spGameParameter->m_pSaveData.get();

		if ((Config::AFKTrapActivate || IsOnline()) && TrapManager::IsValidTrap(item)) TrapManager::TrapQueue.push(item);
		
		switch (item) {
			case EXTRA_LIFE: save->lives = save->lives + 1; break;
			case EXPERIENCE_20: save->experience = save->experience + 20; break;
			case EXPERIENCE_50: save->experience = save->experience + 50; break;
			case EXPERIENCE_100: save->experience = save->experience + 100; break;
			case RINGS_10: AddRings(10); break;
			case RINGS_20: AddRings(20); break;
			case RINGS_50: AddRings(50); break;
		}
	}
	
	switch (item) {
		case THE_WORLD_REPAIRED: AP_StoryComplete(); break;
	}
	UpdateSouvenirs();
}

void ArchipelagoManager::LocationCheckCallback(int64_t location) {
	locationState.insert(location);
}

void ArchipelagoManager::SetAPVersionCallback(int version) {
	if (version < SWA_AP_MIN_VERSION || version > SWA_AP_VERSION) {
		int result = -1;
		char buf[256] = {0};
		snprintf(buf, 256, "Incompatible APWorld Detected! Expected %i-%i, got %i! Disconnecting", SWA_AP_MIN_VERSION, SWA_AP_VERSION, version);
		MessageWindow::Open(buf, &result);
		DisconnectFromArchipelago();
	}
	
	ArchipelagoManager::version = version;
	printf("Version: %i\n", version);
}

void ArchipelagoManager::SetProgressionModeCallback(int progression) {
	progressionMode = progression;
	printf("Progression: %i\n", progression);
}

void ArchipelagoManager::SetActOrderCallback(std::map<int, int> actorder) {
	int max = 0;
	for (auto it = actorder.begin(); it != actorder.end(); it++) {
		actLevels.emplace(VANILLA_ACT_ORDER[it->first], it->second);
	}
}

void ArchipelagoManager::SetActItemsCallback(int ai) {
	actItems = ai;
}

void ArchipelagoManager::SetEggmanSunCallback(int egs) {
	eggmanSun = egs;
}

void ArchipelagoManager::SetEggmanMoonCallback(int egm) {
	eggmanSun = egm;
}

void ArchipelagoManager::SetChaosEmeraldsCallback(int em) {
	chaosEmeralds = em;
}

void ArchipelagoManager::SetMedalLevelsCallback(std::map<int, int> medal) {
	for (auto it = medal.begin(); it != medal.end(); it++) {
		if (it->first < 8 && it->first >= 0) {
			medalLevels[it->first] = it->second;
		}
	}
}

void ArchipelagoManager::SetRequiredStagesCallback(int rs) {
	requiredStages = rs;
}

bool ArchipelagoManager::IsOnline() {
	if (!hasInit) return false;
	if (initTime == 0) return false;
	if (ImGui::GetTime() - initTime < 0.25) return false;
	return true;
}

void ArchipelagoManager::DisconnectFromArchipelago() {
	if (!connectAttempt) return;
	AP_Shutdown();
	ItemClearCallback();
	locationState.clear();
	hasInit = false;
	connectAttempt = false;
	initTime = 0;
	ConnectMenu::curConnect = -1;
}

struct LocData {
	std::string s;
	int64_t i;
};


void ArchipelagoManager::ConnectToArchipelago() {
	if (connectAttempt) return;
	ItemClearCallback();
	locationState.clear();

	locations.clear();
	std::ifstream file(GetGamePath() / "SWAAP/Assets/locdata.txt");
	while (!file.eof()) {
		char line[1024] = {0};
		file.getline(line, 1024);
		std::vector<LocData> locdata{};
		bool wasSpace = true;
		for (int i = 0; line[i] != '\0'; i++) {
			if (wasSpace) {
				wasSpace = false;
				LocData loc{};
				
				const char* strEnd = strchr(&line[i], ' ');
				if (strEnd == NULL) strEnd = &line[i]+strlen(&line[i]);
				
				if (line[i] >= '0' && line[i] <= '9') loc.i = strtoll(&line[i], NULL, 10);
				else loc.s = std::string_view(&line[i], strEnd-(&line[i]));
				locdata.push_back(loc);
			}
			if (line[i] == ' ') wasSpace = true;
		}
		if (locdata.size() == 0) continue;

		if (locdata[0].s == "complete") locations.push_back(new CompletionLocation(locdata[1].i, locdata[2].i, locdata[3].i));
		if (locdata[0].s == "inventory") locations.push_back(new InventoryLocation(locdata[1].i, locdata[2].i, locdata[3].i));
		if (locdata[0].s == "medal") locations.push_back(new MedalLocation(locdata[1].i, locdata[2].i, locdata[3].i, locdata[4].i));
		if (locdata[0].s == "shoe") locations.push_back(new ShoeLocation(locdata[1].i, locdata[2].i));
		if (locdata[0].s == "bflag") locations.push_back(new BoolFlagLocation(locdata[1].i, locdata[2].s));
		if (locdata[0].s == "iflag") locations.push_back(new IntFlagLocation(locdata[1].i, locdata[2].s, locdata[3].i));
	}
	file.close();

	auto connect = ConnectMenu::connectInfos[ConnectMenu::curConnect];
	ipport = connect.ipport;
	slot = connect.slot;
	password = connect.password;

	auto appdoc = SWA::CApplicationDocument::GetInstance();
	auto save = (SaveData*)appdoc->m_pMember->m_spGameParameter->m_pSaveData.get();
	auto fm = FlagManager::GetInstance();

	if (std::filesystem::exists(connect.manifest.parent_path() / "SYS-DATA")) {
		std::ifstream sysdata(connect.manifest.parent_path() / "SYS-DATA", std::ios::binary);
		auto size = std::filesystem::file_size(connect.manifest.parent_path() / "SYS-DATA");
		sysdata.read((char*)MmGetHostAddress(CUSTOM_MESSAGE_BASE), size);
		GuestToHostFunction<void>(sub_8251EBA8, 0, CUSTOM_MESSAGE_BASE);
		sysdata.close();
	} else GuestToHostFunction<void>(sub_82585550);
	resetWatchers();

	AP_Init(ipport.c_str(), SWA_AP_GAME, slot.c_str(), password.c_str());
	AP_SetItemClearCallback(ItemClearCallback);
	AP_SetItemRecvCallback(ItemRecvCallback);
	AP_SetLocationCheckedCallback(LocationCheckCallback);
	AP_RegisterBouncedCallback(BounceManager::BounceRecvCallback);

	AP_RegisterSlotDataIntCallback("version", SetAPVersionCallback);
	AP_RegisterSlotDataIntCallback("progression_mode", SetProgressionModeCallback);
	AP_RegisterSlotDataIntCallback("act_items", SetActItemsCallback);
	AP_RegisterSlotDataMapIntIntCallback("act_levels", SetActOrderCallback);
	AP_RegisterSlotDataIntCallback("eggmanland_sun", SetEggmanSunCallback);
	AP_RegisterSlotDataIntCallback("eggmanland_moon", SetEggmanMoonCallback);
	AP_RegisterSlotDataIntCallback("chaos_emeralds", SetChaosEmeraldsCallback);
	AP_RegisterSlotDataMapIntIntCallback("medal_levels", SetMedalLevelsCallback);

	uuid = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::utc_clock::now().time_since_epoch()).count();
	srand((uint32_t)uuid);
	
	AP_Start();
	connectAttempt = true;
	lastCheckTime = ImGui::GetTime();
}

}

static void quickReverseClass(uint32_t addr, uint32_t size) {
	uint8_t* base = g_memory.base;
	for (int i = 0; i < size/4; i++) {
		uint32_t ptr = PPC_LOAD_U32(addr + (i * 4));
		printf("%08x: %08x ", addr + (i * 4), ptr);
		if (ptr < 0x10000 || ptr > 0xFFFF7000) {
			printf("\n");
			continue;
		}
		xpointer<char> str;
		str.ptr = ptr;

		if ((ptr & 0xFE000000) == 0x82000000) {
			printf("vtable ");
			auto fileBase = (const char*)MmGetHostAddress(ptr);
			while (strncmp(fileBase, ".cpp", 4) != 0) fileBase--;
			while (strncmp(fileBase, "D:\\", 3) != 0) fileBase--;
			printf("%s ", fileBase);
		}
		if ((PPC_LOAD_U32(ptr) & 0xFE000000) == 0x82000000 && (ptr & 0xFE000000) != 0x82000000) {
			printf("ptr to ");
			auto fileBase = (const char*)MmGetHostAddress(PPC_LOAD_U32(ptr));
			while (strncmp(fileBase, ".cpp", 4) != 0) fileBase--;
			while (strncmp(fileBase, "D:\\", 3) != 0) fileBase--;
			printf("%s ", fileBase);
		}

		while (true) {
			if (*str.get() == 0 || *str.get() & 0x80) break;
			printf("%c", *str.get());
			str.ptr = str.ptr + 1;
		}
		printf("\n");
	}
}

// Shoe Patch

// yes I'm really doing this lol
static bool isShoeItem = false;
PPC_FUNC_IMPL(__imp__sub_82690D00);
PPC_FUNC(sub_82690D00) {
	isShoeItem = true;
	auto appdoc = SWA::CApplicationDocument::GetInstance();
	auto save = (SWAAP::SaveData*)appdoc->m_pMember->m_spGameParameter->m_pSaveData.get();
	SWAAP::InventoryItem inventory[400];
	for (int i = 0; i < 400; i++) {
		inventory[i] = save->inventory[i];
		if (SWAAP::APSharedLocation::IsLocationChecked("inventory", 0, i+1)) {
			save->inventory[i].count = 1;
			save->inventory[i].bits = 3;
		} else {
			save->inventory[i].count = 0;
			save->inventory[i].bits = 0;
		}
	}
	__imp__sub_82690D00(ctx, base);
	for (int i = 0; i < 400; i++) save->inventory[i] = inventory[i];
	isShoeItem = false;
}

void SWA_AP_MissionRelicMidAsmHook(PPCRegister& r3, PPCRegister& r4) {
	r3.u64 = SWAAP::APSharedLocation::IsLocationChecked("inventory", 0, r4.u32+1);
}
/*
PPC_FUNC_IMPL(__imp__sub_82694A20);
PPC_FUNC(sub_82694A20) {
	ctx.r5.u32 = 380;
	__imp__sub_82694A20(ctx, base);
}
*/

PPC_FUNC_IMPL(__imp__sub_82519C08);
PPC_FUNC(sub_82519C08) {
	if (isShoeItem) {
		ctx.r3.u64 = SWAAP::APSharedLocation::IsLocationChecked("shoe", 0, ctx.r4.u64);
	} else {
		switch (ctx.r4.u64) {
			case 0: // Stomp
				ctx.r3.u64 = SWAAP::ArchipelagoManager::itemState[STOMPING_SHOES] > 0;
				break;
			case 1: // Wall Jump
				ctx.r3.u64 = SWAAP::ArchipelagoManager::itemState[WALL_JUMP_SHOES] > 0;
				break;
			case 2: // Air Boost
				ctx.r3.u64 = SWAAP::ArchipelagoManager::itemState[AIR_BOOST_SHOES] > 0;
				break;
			case 3: // Light Dash
				ctx.r3.u64 = SWAAP::ArchipelagoManager::itemState[LIGHT_DASH_SHOES] > 0;
				break;
		}
	}
	
	return;
}

// Medal Patch

static int getMedalCount(int levelItem, int medalItem) {
	int numMedal = 0;
	numMedal += SWAAP::ArchipelagoManager::itemState[medalItem];
	
	return numMedal;
}

void SWA_AP_MedalCountMidAsmHook(PPCRegister& r3, PPCRegister& r10, PPCRegister &r11) {
	uint8_t* base = g_memory.base;
	
	int levelItem = r10.u64 == 12 ? PROGRESSIVE_MOON_LEVEL : PROGRESSIVE_SUN_LEVEL;
	int medalItem = r10.u64 == 12 ? MOON_MEDAL : SUN_MEDAL;
	
	r3.u64 = getMedalCount(levelItem, medalItem);
	PPC_STORE_U32(r10.u32 + r11.u32, getMedalCount(levelItem, medalItem));
}

// Current Sun/Moon Level

PPC_FUNC(sub_8251ACB8) {
	bool isSun = ctx.r4.u32;
	sub_8251AB70(ctx, base);
	if (isSun) ctx.r3.u32 = SWAAP::ArchipelagoManager::GetSunLevel();
	else ctx.r3.u32 = SWAAP::ArchipelagoManager::GetMoonLevel();
}

PPC_FUNC_IMPL(__imp__sub_82589F38);
PPC_FUNC(sub_82589F38) {
//	printf("r3: %08x\n", ctx.r3.u32);
	__imp__sub_82589F38(ctx, base);
}

void SWA_AP_CountryDisappearMidAsmHook(PPCRegister& f28, PPCRegister& r11) {
	uint8_t* base = g_memory.base;
	int countryToItem[] = {
		HUB_UNLOCK_APOTOS,
		HUB_UNLOCK_SPAGONIA,
		HUB_UNLOCK_CHUNNAN,
		HUB_UNLOCK_MAZURI,
		HUB_UNLOCK_HOLOSKA,
		HUB_UNLOCK_SHAMAR,
		HUB_UNLOCK_ADABAT,
		HUB_UNLOCK_EMPIRE_CITY,
		HUB_UNLOCK_EGGMANLAND,
	};

	int country = PPC_LOAD_U32(r11.u32 + 0x24);
	if (!(country >= 0 && country < 9)) return;
	bool canAccess = SWAAP::ArchipelagoManager::itemState[countryToItem[country]];
	if (country == 0 && SWAAP::TrapManager::IsActive(TUTORIAL_TRAP) && SWAAP::FlagManager::GetBoolFlag("bFlag_IsVisitWorldMap")) canAccess = true;
	if (country == 8) {
		int chaosEmeralds[] = {
			BLUE_CHAOS_EMERALD,
			RED_CHAOS_EMERALD,
			PURPLE_CHAOS_EMERALD,
			CYAN_CHAOS_EMERALD,
			GREEN_CHAOS_EMERALD,
			YELLOW_CHAOS_EMERALD,
			WHITE_CHAOS_EMERALD,
		};

		bool hasEmeralds = true;
		int numCompl = 0;
		for (auto location : SWAAP::ArchipelagoManager::locations) {
			if (location->type == LOCATION_TYPE_COMPLETION) {
				auto complete = (SWAAP::CompletionLocation*)location;
				if (complete->rank == 5 && SWAAP::APSharedLocation::IsLocationChecked("complete", complete->stage, complete->rank)) numCompl += 1;
			}
		}
		for (int i = 0; i < 7; i++) if (SWAAP::ArchipelagoManager::itemState[chaosEmeralds[i]] == 0) hasEmeralds = false;
		if (!SWAAP::ArchipelagoManager::chaosEmeralds) hasEmeralds = true;
		if (!(
			hasEmeralds &&
			SWAAP::ArchipelagoManager::GetSunLevel() >= SWAAP::ArchipelagoManager::eggmanSun &&
			SWAAP::ArchipelagoManager::GetMoonLevel() >= SWAAP::ArchipelagoManager::eggmanMoon &&
			numCompl >= SWAAP::ArchipelagoManager::requiredStages
		)) {
			canAccess = false;
		}
	}
	if (!canAccess) f28.f64 = 0;
}

void SWA_AP_HubRandoMidAsmHook(PPCRegister& r29, PPCRegister& r30) {
	int countryToItem[] = {
		HUB_UNLOCK_APOTOS,
		HUB_UNLOCK_SPAGONIA,
		HUB_UNLOCK_CHUNNAN,
		HUB_UNLOCK_MAZURI,
		HUB_UNLOCK_HOLOSKA,
		HUB_UNLOCK_SHAMAR,
		HUB_UNLOCK_ADABAT,
		HUB_UNLOCK_EMPIRE_CITY,
		HUB_UNLOCK_EGGMANLAND,
	};

	/*
		<name>eFlag_Sunafkin_Country
			<item>PetraCapital</item>
			<item>Mykonos</item>
			<item>China</item>
			<item>Snow</item>
			<item>EuropeanCity</item>
			<item>SouthEastAsia</item>
			<item>NYCity</item>
			<item>Africa</item>
			<item>EggManBase</item>
		</name>
		uS_g
	*/
	if (r30.u32 != -1) {
		switch (countryToItem[r30.u32]) {
			case HUB_UNLOCK_APOTOS: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "Mykonos"); break;
			case HUB_UNLOCK_SPAGONIA: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "EuropeanCity"); break;
			case HUB_UNLOCK_CHUNNAN: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "China"); break;
			case HUB_UNLOCK_MAZURI: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "Africa"); break;
			case HUB_UNLOCK_HOLOSKA: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "Snow"); break;
			case HUB_UNLOCK_SHAMAR: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "PetraCapital"); break;
			case HUB_UNLOCK_ADABAT: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "SouthEastAsia"); break;
			case HUB_UNLOCK_EMPIRE_CITY: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "NYCity"); break;
			case HUB_UNLOCK_EGGMANLAND: SWAAP::FlagManager::SetListFlag("eFlag_Sunafkin_Country", "EggManBase"); break;
		}
	}
}

// Runs when looking at an NPC

static const std::map<std::string, int> npcToDict = {
	{"Sunafkin", 0},
	{"Kyoju", 0},
	{"Gregrus", APOTOS_DICTIONARY},
	{"Icecream", APOTOS_DICTIONARY},
	{"HotdogMyk", APOTOS_DICTIONARY},
	{"Sandra", APOTOS_DICTIONARY},
	{"Arex", APOTOS_DICTIONARY},
	{"Eric", APOTOS_DICTIONARY},
	{"Anastsia", APOTOS_DICTIONARY},
	{"Fatima", SHAMAR_DICTIONARY},
	{"Miros", 0},
	{"Quwod", MAZURI_DICTIONARY},
	{"HotdogAfr", MAZURI_DICTIONARY},
	{"Kuwmi", MAZURI_DICTIONARY},
	{"Ana", MAZURI_DICTIONARY},
	{"Guwek", MAZURI_DICTIONARY},
	{"Yawa", MAZURI_DICTIONARY},
	{"Esee", MAZURI_DICTIONARY},
	{"Yaya", MAZURI_DICTIONARY},
	{"CofyStore", 0},
	{"Assist", SPAGONIA_DICTIONARY},
	{"Dnyz", SPAGONIA_DICTIONARY},
	{"Mauro", SPAGONIA_DICTIONARY},
	{"Rouks", SPAGONIA_DICTIONARY},
	{"Nataria", SPAGONIA_DICTIONARY},
	{"Chicho", SPAGONIA_DICTIONARY},
	{"Erio", SPAGONIA_DICTIONARY},
	{"Rutia", SPAGONIA_DICTIONARY},
	{"Makantnio", SPAGONIA_DICTIONARY},
	{"Raimond", SPAGONIA_DICTIONARY},
	{"Riry", SPAGONIA_DICTIONARY},
	{"HotdogEuc", SPAGONIA_DICTIONARY},
	{"Otto", SPAGONIA_DICTIONARY},
	{"Federica", SPAGONIA_DICTIONARY},
	{"Franko", SPAGONIA_DICTIONARY},
	{"Aida", SPAGONIA_DICTIONARY},
	{"Dadid", SPAGONIA_DICTIONARY},
	{"Dora", SPAGONIA_DICTIONARY},
	{"Balbara", SPAGONIA_DICTIONARY},
	{"Jiji", SPAGONIA_DICTIONARY},
	{"Ipporita", SPAGONIA_DICTIONARY},
	{"Ilma", SPAGONIA_DICTIONARY},
	{"Boss", EMPIRE_CITY_DICTIONARY},
	{"Josef", 0},
	{"Urusure", 0},
	{"Yaripeka", HOLOSKA_DICTIONARY},
	{"Sarianna", HOLOSKA_DICTIONARY},
	{"Yarisure", HOLOSKA_DICTIONARY},
	{"Marketa", HOLOSKA_DICTIONARY},
	{"HotdogSnw", HOLOSKA_DICTIONARY},
	{"Zonshen", CHUNNAN_DICTIONARY},
	{"Chun", CHUNNAN_DICTIONARY},
	{"Erin", CHUNNAN_DICTIONARY},
	{"Warrin", CHUNNAN_DICTIONARY},
	{"Rin", CHUNNAN_DICTIONARY},
	{"Shuifon", CHUNNAN_DICTIONARY},
	{"Jinrin", CHUNNAN_DICTIONARY},
	{"Brenda", EMPIRE_CITY_DICTIONARY},
	{"HotdogChn", CHUNNAN_DICTIONARY},
	{"Wan", 0},
	{"Rania", SHAMAR_DICTIONARY},
	{"Dina", SHAMAR_DICTIONARY},
	{"Rabib", SHAMAR_DICTIONARY},
	{"Shady", SHAMAR_DICTIONARY},
	{"Erhan", SHAMAR_DICTIONARY},
	{"Fzul", SHAMAR_DICTIONARY},
	{"Utoba", SHAMAR_DICTIONARY},
	{"Ifsan", SHAMAR_DICTIONARY},
	{"Said", SHAMAR_DICTIONARY},
	{"Imarn", SHAMAR_DICTIONARY},
	{"Sdoky", SHAMAR_DICTIONARY},
	{"Ratif", SHAMAR_DICTIONARY},
	{"Safa", SHAMAR_DICTIONARY},
	{"Yasmin", SHAMAR_DICTIONARY},
	{"Zena", SHAMAR_DICTIONARY},
	{"Ufid", SHAMAR_DICTIONARY},
	{"Msaid", SHAMAR_DICTIONARY},
	{"Raira", SHAMAR_DICTIONARY},
	{"HotdogPtr", SHAMAR_DICTIONARY},
	{"Ara", 0},
	{"Amy", 0},
	{"Tails", 0},
	{"HotdogNyc", EMPIRE_CITY_DICTIONARY},
	{"Defbig", EMPIRE_CITY_DICTIONARY},
	{"Charz", EMPIRE_CITY_DICTIONARY},
	{"Luimontn", EMPIRE_CITY_DICTIONARY},
	{"Lilanne", EMPIRE_CITY_DICTIONARY},
	{"Riz", EMPIRE_CITY_DICTIONARY},
	{"Rbart", 0},
	{"Rambrs", APOTOS_DICTIONARY},
	{"Thianchai", ADABAT_DICTIONARY},
	{"Rudi", ADABAT_DICTIONARY},
	{"Jamal", ADABAT_DICTIONARY},
	{"Nagi", ADABAT_DICTIONARY},
	{"HotdogSea", ADABAT_DICTIONARY},
	{"Keeo", 0},
	{"EfighterA", EGGMANLAND_DICTIONARY},
	{"EfighterB", 0},
	{"EfighterC", EGGMANLAND_DICTIONARY},
	{"HotdogEgb", EGGMANLAND_DICTIONARY},
};

PPC_FUNC_IMPL(__imp__sub_829664B8);
PPC_FUNC(sub_829664B8) {
	bool npcLocked = !PPC_LOAD_U8(PPC_LOAD_U32(ctx.r3.u32 + 0xE4) + 437);
	xpointer<const char> xnpcName;
	xnpcName.ptr=PPC_LOAD_U32(ctx.r3.u32 + 0x21C);
	std::string npcName = xnpcName.get();

	if (npcToDict.contains(npcName)) {
		int dictItem = npcToDict.at(npcName);
		if (SWAAP::ArchipelagoManager::itemState[dictItem] || !dictItem) npcLocked = false;
	}

	if (npcLocked) {
		GuestToHostFunction<void>(sub_8296BC60, ctx.r3.u32, ctx.r3.u32); // Message contents don't appear to matter, just pass a valid pointer
	}
	__imp__sub_829664B8(ctx, base);
}

// Entrance Activation

PPC_FUNC_IMPL(__imp__sub_8273EFC0);
PPC_FUNC(sub_8273EFC0) {
	int areaType = PPC_LOAD_U32(ctx.r3.u32 + 244);
	int doorType = PPC_LOAD_U32(ctx.r3.u32 + 268);
	char* stageType = (char*)MmGetHostAddress(PPC_LOAD_U32(ctx.r3.u32 + 260));

	bool stageAllowed = true;
	std::string apStage = "";
	int isBoss = 0;
	switch (areaType) {
		case 0: // Apotos
			if (!strcmp(stageType, "day_tutorial")) apStage = "Windmill Isle Day Act 1";
			if (!strcmp(stageType, "day1")) apStage = "Windmill Isle Day Act 2";
			if (!strcmp(stageType, "ActD_SubMykonos_01")) apStage = "Windmill Isle Day Act 3";
			if (!strcmp(stageType, "night1")) apStage = "Windmill Isle Night Act 1";
			if (!strcmp(stageType, "ActN_SubMykonos_01")) apStage = "Windmill Isle Night Act 2";
			break;
		case 1: // Spagonia
			if (!strcmp(stageType, "day1")) apStage = "Rooftop Run Day Act 1";
			if (!strcmp(stageType, "ActD_SubEU_01")) apStage = "Rooftop Run Day Act 2";
			if (!strcmp(stageType, "ActD_SubEU_02")) apStage = "Rooftop Run Day Act 3";
			if (!strcmp(stageType, "night1")) apStage = "Rooftop Run Night Act 1";
			if (!strcmp(stageType, "dayBoss")) {apStage = "Egg Devil Ray"; isBoss = 2;}
			if (!strcmp(stageType, "ActD_Extra_01")) apStage = "Tornado Defense Act 1";
			break;
		case 2: // Chun-Nan
			if (!strcmp(stageType, "day1")) apStage = "Dragon Road Day Act 1";
			if (!strcmp(stageType, "ActD_SubChina_03")) apStage = "Dragon Road Day Act 2";
			if (!strcmp(stageType, "ActD_SubChina_04")) apStage = "Dragon Road Day Act 3";
			if (!strcmp(stageType, "night1")) apStage = "Dragon Road Night Act 1";
			if (!strcmp(stageType, "ActN_SubChina_01")) apStage = "Dragon Road Night Act 2";
			if (!strcmp(stageType, "nightBoss")) {apStage = "Dark Gaia Phoenix"; isBoss = 3;}
			break;
		case 3: // Mazuri
			if (!strcmp(stageType, "day1")) apStage = "Savannah Citadel Day Act 1";
			if (!strcmp(stageType, "ActD_SubAfrica_01")) apStage = "Savannah Citadel Day Act 2";
			if (!strcmp(stageType, "ActD_SubAfrica_03")) apStage = "Savannah Citadel Day Act 3";
			if (!strcmp(stageType, "night1")) apStage = "Savannah Citadel Night Act 1";
			if (!strcmp(stageType, "ActN_SubAfrica_01")) apStage = "Savannah Citadel Night Act 2";
			if (!strcmp(stageType, "dayBoss")) {apStage = "Egg Beetle"; isBoss = 2;}
			break;
		case 4: // Holoska
			if (!strcmp(stageType, "day1")) apStage = "Cool Edge Day Act 1";
			if (!strcmp(stageType, "ActD_SubSnow_01")) apStage = "Cool Edge Day Act 2";
			if (!strcmp(stageType, "night1")) apStage = "Cool Edge Night Act 1";
			if (!strcmp(stageType, "nightBoss")) {apStage = "Dark Moray"; isBoss = 3;}
			break;
		case 5: // Shamar
			if (!strcmp(stageType, "day1")) apStage = "Arid Sands Day Act 1";
			if (!strcmp(stageType, "ActD_SubPetra_03")) apStage = "Arid Sands Day Act 2";
			if (!strcmp(stageType, "night1")) apStage = "Arid Sands Night Act 1";
			if (!strcmp(stageType, "nightBoss")) {apStage = "Dark Guardian"; isBoss = 3;}
			break;
		case 6: // Adabat
			if (!strcmp(stageType, "day1")) apStage = "Jungle Joyride Day Act 1";
			if (!strcmp(stageType, "ActD_SubBeach_02")) apStage = "Jungle Joyride Day Act 2";
			if (!strcmp(stageType, "ActD_SubBeach_04")) apStage = "Jungle Joyride Day Act 3";
			if (!strcmp(stageType, "night1")) apStage = "Jungle Joyride Night Act 1";
			if (!strcmp(stageType, "ActN_SubBeach_01")) apStage = "Jungle Joyride Night Act 2";
			if (!strcmp(stageType, "dayBoss")) {apStage = "Egg Lancer"; isBoss = 2;}
			break;
		case 7: // Empire City
			if (!strcmp(stageType, "day1")) apStage = "Skyscraper Scamper Day Act 1";
			if (!strcmp(stageType, "ActD_SubNY_01")) apStage = "Skyscraper Scamper Day Act 2";
			if (!strcmp(stageType, "night1")) apStage = "Skyscraper Scamper Night Act 1";
			break;
		case 8: // Eggmanland
			if (!strcmp(stageType, "ActD_Extra_02")) apStage = "Tornado Defense Act 2";
			if (!strcmp(stageType, "boss_darkgaia")) {apStage = "Dark Gaia"; isBoss = 2;}
			if (!strcmp(stageType, "boss_eggmanland")) {apStage = "Egg Dragoon"; isBoss = 2;}
			if (!strcmp(stageType, "Act_EggManLand")) apStage = "Eggmanland";
			break;
	}
	if (*apStage.c_str() == '\0') {
		__imp__sub_8273EFC0(ctx, base);
		return;
	}

	if (SWAAP::ArchipelagoManager::actItems) {
		for (int i = 0; i < AP_ITEM_MAX; i++) {
			if (SWAAP::ITEM_TO_NAME[i] && !strcmp(SWAAP::ITEM_TO_NAME[i]+12, apStage.c_str())) {
				if (SWAAP::ArchipelagoManager::itemState[i] == 0) stageAllowed = false;
				break;
			}
		}
	}
	
	if (SWAAP::ArchipelagoManager::actLevels.contains(apStage)) {
		int newLevel = SWAAP::ArchipelagoManager::actLevels[apStage];
		if (newLevel != -1) PPC_STORE_U32(ctx.r3.u32 + 276, newLevel);
		else if (isBoss) PPC_STORE_U32(ctx.r3.u32 + 276, 1);
	}

	int needMedalNum = PPC_LOAD_U32(ctx.r3.u32 + 276);
//	printf("Entrance @ %08x\n", ctx.r3.u32);
//	printf("\tAreaType: %i\n", areaType);
//	printf("\tDoorType: %i\n", doorType);
//	printf("\tNeedMedalNum: %i\n", needMedalNum);
//	printf("\tStageType: %s\n", stageType);

	if (isBoss == 2) PPC_STORE_U32(ctx.r3.u32 + 268, 0);
	if (isBoss == 3) PPC_STORE_U32(ctx.r3.u32 + 268, 1);
	if (!stageAllowed) {
		PPC_STORE_U32(ctx.r3.u32 + 268, 2);
		return;
	}
	
	__imp__sub_8273EFC0(ctx, base);
}

// Saving flags I think, don't remember

PPC_FUNC_IMPL(__imp__sub_825042B0);
PPC_FUNC(sub_825042B0) {
	SWAAP::ArchipelagoManager::UpdateSouvenirs();
	if (SWAAP::ConnectMenu::curConnect != -1) SWAAP::ConnectMenu::SaveConnect();
	SWAAP::setupFlags();
	__imp__sub_825042B0(ctx, base);
}

// On new game

PPC_FUNC_IMPL(__imp__sub_82585550);
PPC_FUNC(sub_82585550) {
	__imp__sub_82585550(ctx, base);
	SWAAP::setupFlags();
	SWAAP::resetWatchers();
}

// Get Money Ring

PPC_FUNC_IMPL(__imp__sub_82519FD0);
PPC_FUNC(sub_82519FD0) {
	const char* curHubChar = SWAAP::FlagManager::GetListFlag("eFlag_LastTown");
	if (!curHubChar) return;
	std::string curHub = curHubChar;
	int currency = 0;
	if (curHub == "eFlag_TownState_PetraCapital") currency = SHAMAR_CURRENCY;
	if (curHub == "eFlag_TownState_Mykonos") currency = APOTOS_CURRENCY;
	if (curHub == "eFlag_TownState_China") currency = CHUNNAN_CURRENCY;
	if (curHub == "eFlag_TownState_Snow") currency = HOLOSKA_CURRENCY;
	if (curHub == "eFlag_TownState_EuropeanCity") currency = SPAGONIA_CURRENCY;
	if (curHub == "eFlag_TownState_SouthEastAsia") currency = ADABAT_CURRENCY;
	if (curHub == "eFlag_TownState_NYCity") currency = EMPIRE_CITY_CURRENCY;
	if (curHub == "eFlag_TownState_Africa") currency = MAZURI_CURRENCY;
	if (curHub == "eFlag_TownState_EggManBase") currency = EGGMANLAND_CURRENCY;

	if (SWAAP::ArchipelagoManager::itemState[currency]) __imp__sub_82519FD0(ctx, base);
	else ctx.r3.u64 = 0;
}

static void printMsg(PPCContext& ctx, uint8_t* base, uint32_t msg) {
	uint32_t msgTypeGuest = GuestToHostFunction<uint32_t>(sub_831B2438, ctx.r4.u32);
	auto msgTypeHost = (const char*)MmGetHostAddress(msgTypeGuest);
	while (strncmp(msgTypeHost, "Msg", 3) != 0) msgTypeHost += 1;
	std::string msgType = msgTypeHost;
	if (!SWAAP::ignoredMsg.contains(msgType)) {
		printf("r4 (%08x, %s):\n", msgTypeGuest, msgType.c_str());
		for (int y = 0; y < 16; y++) {
			printf("\t");
			for (int x = 0; x < 16; x++) {
				printf("%02x ", PPC_LOAD_U8(ctx.r4.u32 + x + (y * 16)));
			}
			printf("\n");
		}
		if (SWAAP::msgCount.contains(msgType)) SWAAP::msgCount[msgType] += 1;
		else SWAAP::msgCount.emplace(msgType, 1);
		if (SWAAP::msgCount[msgType] >= 30) {
			printf("30 messages in 1 second, ignoring!\n");
			SWAAP::ignoredMsg.emplace(msgType);
		}
	}
}

// Stage Return Data (size: 80)
// offset 0: vtable (820C5BDC)
// offset 28: AreaType

//PPC_FUNC_IMPL(__imp__sub_82B5B520);
//PPC_FUNC(sub_82B5B520) {
//	__imp__sub_82B5B520(ctx, base);
//	printf("Stage Return Location: %08x\n", ctx.r3.u32);
//}

// Flag Reference: sub_825042B0
