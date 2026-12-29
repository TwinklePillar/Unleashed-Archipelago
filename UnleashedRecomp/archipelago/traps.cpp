#include "SWAAP.h"
#include "apshared.h"

#include "kernel/function.h"
#include "kernel/memory.h"
#include "user/config.h"
#include <ui/message_window.h>
#include <exports.h>

#include "qte_trap.h"

namespace SWAAP {

bool TrapBase::OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {return true;}
bool TrapBase::Update(double dt, PPCContext& ctx, uint8_t* base) {return false;}

struct TimedTrap : TrapBase {
	double timer;

	bool TickTimer(double dt) {
		timer -= dt;
		return timer > 0;
	}

	bool OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {
		auto newTrap = new TimedTrap;
		newTrap->trapID = trapID;
		newTrap->timer = 20;
		TrapManager::ActiveTraps.push_back(newTrap);
		return true;
	}
	
	bool Update(double dt, PPCContext& ctx, uint8_t* base) {
		return TickTimer(dt);
	}
};

struct IceTrap : TimedTrap {
	bool OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {
		if (TrapManager::IsActive(ELECTROCUTION_TRAP)) return false;
		if (TrapManager::IsActive(ICE_TRAP)) return false;
		
		if (CPlayerSpeedContext::GetInstance()) {
			uint32_t guestPSC = PPC_LOAD_U32(0x83364724);
			GuestToHostFunction<void>(sub_8237A160, guestPSC, 4, 3, guestPSC, 2);
		} else if (ArchipelagoManager::evilContext) {
			memset(MmGetHostAddress(CUSTOM_MESSAGE_BASE), 0, 256);
			PPCRegister temp{};
			temp.f32 = 5;
			PPC_STORE_U32(CUSTOM_MESSAGE_BASE + 0x18, temp.u32);
			temp.f32 = 25;
			PPC_STORE_U32(CUSTOM_MESSAGE_BASE + 0x1C, temp.u32);
			GuestToHostFunction<void>(sub_823BF4C8, PPC_LOAD_U32(ArchipelagoManager::evilContext.ptr+0x100), CUSTOM_MESSAGE_BASE);
		} else return false;

		auto newTrap = new IceTrap();
		newTrap->trapID = trapID;
		newTrap->timer = 6;
		TrapManager::ActiveTraps.push_back(newTrap);
		
		return true;
	}
};

struct ElectrocutionTrap : TimedTrap {
	bool OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {
		if (TrapManager::IsActive(ELECTROCUTION_TRAP)) return false;
		if (TrapManager::IsActive(ICE_TRAP)) return false;
		
		if (CPlayerSpeedContext::GetInstance()) {
			uint32_t guestPSC = PPC_LOAD_U32(0x83364724);
			GuestToHostFunction<void>(sub_8237A160, guestPSC, 4, 1, guestPSC, 4);
		} else if (ArchipelagoManager::evilContext) {
			memset(MmGetHostAddress(CUSTOM_MESSAGE_BASE), 0, 256);
			PPCRegister temp{};
			temp.f32 = 2;
			PPC_STORE_U32(CUSTOM_MESSAGE_BASE + 0x18, temp.u32);
			temp.f32 = 50;
			PPC_STORE_U32(CUSTOM_MESSAGE_BASE + 0x1C, temp.u32);
			GuestToHostFunction<void>(sub_823B8500, PPC_LOAD_U32(ArchipelagoManager::evilContext.ptr+0x100), CUSTOM_MESSAGE_BASE);
		} else return false;

		auto newTrap = new IceTrap();
		newTrap->trapID = trapID;
		newTrap->timer = 6;
		TrapManager::ActiveTraps.push_back(newTrap);
		
		return true;
	}
};

struct DeathTrap : TrapBase {
	bool OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {
//		auto newTrap = new DeathTrap;
//		newTrap->trapID = DEATH_TRAP;
//		TrapManager::ActiveTraps.push_back(newTrap);

		BounceManager::fromDeath = true;
		if (CPlayerSpeedContext::GetInstance()) {
			uint32_t guestPSC = PPC_LOAD_U32(0x83364724);
			GuestToHostFunction<void>(sub_8237A160, guestPSC, 4, 3, guestPSC, 0);
			Game_PlaySound("V_SNC_012");
		}
		if (ArchipelagoManager::evilContext) {
			ArchipelagoManager::evilContext->m_Health = 0;
			Game_PlaySound("V_WHG_027");
		}
		
		return true;
	}
	bool Update(double dt, PPCContext& ctx, uint8_t* base) {
		return false;
	}
};

static std::string fakeTutorials[] = {
	"Press the A button to Jump",
	"Use the left analog stick to run",
	"You can give souvenirs to Professor Pickle for gifts",
	"Talk to people in the hubs, you may receive a mission",
	"Press ALT+F4 to close the game",
	"You can toggle multi-game features in the options menu",
	"Don't fall off the stage, or else you will die",
	"Look for the goal ring in stages to complete them",
	"Gain speed by quickstepping while sliding",
	"Unlock Eggmanland to beat the game"
};

struct TutorialTrap : TrapBase {
	bool OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {
		if (ArchipelagoManager::itemState[HUB_UNLOCK_MAZURI]) {
			auto newTrap = new TutorialTrap;
			newTrap->trapID = TUTORIAL_TRAP;
			TrapManager::ActiveTraps.push_back(newTrap);
			FlagManager::SetBoolFlag("bFlag_IsVisitWorldMap", false);
		} else {
			int result = -1;
			auto tut = fakeTutorials[rand() % (sizeof(fakeTutorials)/sizeof(*fakeTutorials))];
			MessageWindow::Open(tut, &result);
		}
		return true;
	}
	bool Update(double dt, PPCContext& ctx, uint8_t* base) {
		if (CPlayerSpeedContext::GetInstance() && FlagManager::GetBoolFlag("bFlag_IsVisitWorldMap")) return false;
		return true;
	}
};

static std::string sfxChip[] = {
	"V_CHP_007", // Sonic!
};

static std::string sfxTown[] = {
	"V_TLS_007", // Sonic!
	"V_AMY_007", // Sonic!
};

static std::string sfxDay[] = {
	"V_SNC_028", // GO!
	"V_SNC_012", // hedgehog death
	"V_SNC_019", // WHOO!
	"V_SNC_004", // Let's go!
	"V_SNC_018", // Woo, feelin good!
};

static std::string sfxEvil[] = {
	"V_WHG_019", // Bwaah-aaah
	"V_WHG_027", // werehog death
	"V_WHG_012", // HAH!
	"V_WHG_033", // AWOOOOH!
	"V_WHG_028", // Let's Do This!
};

struct SFXTrap : TrapBase {
	bool OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {
		std::vector<std::string> sfx{};
		for (auto i : sfxChip) sfx.push_back(i);
		for (auto i : sfxTown) sfx.push_back(i);
		if (CPlayerSpeedContext::GetInstance()) for (auto i : sfxDay) sfx.push_back(i);
		if (ArchipelagoManager::evilContext) for (auto i : sfxEvil) sfx.push_back(i);

		for (int i = 0; i < Config::SFXTrapAmount; i++) {
			auto sound = sfx[rand()%sfx.size()].c_str();
			for (int i = 0; i < 10; i++) {
				Game_PlaySound(sound);
			}
		}
		return true;
	}
};

std::map<int, TrapBase*> TrapManager::StaticTrap = {
	{REVERSE_TRAP, new TimedTrap{}},
	{SLOW_TRAP, new TimedTrap{}},
	{FAST_TRAP, new TimedTrap{}},
	{DEATH_TRAP, new DeathTrap{}},
	{ICE_TRAP, new IceTrap{}},
	{ELECTROCUTION_TRAP, new ElectrocutionTrap{}},
	{TUTORIAL_TRAP, new TutorialTrap{}},
	{SFX_TRAP, new SFXTrap{}},
	{QTE_TRAP, new QTETrap{}}
};

std::map<std::string, int> TrapManager::TrapNameToID = {
	{"Reverse Trap", REVERSE_TRAP},
	{"Reversal Trap", REVERSE_TRAP},
	{"Reverse Controls Trap", REVERSE_TRAP},
	{"Flip Trap", REVERSE_TRAP},
	{"Slow Trap", SLOW_TRAP},
	{"Chaos Control Trap", SLOW_TRAP},
	{"Slowness Trap", SLOW_TRAP},
	{"Fast Trap", FAST_TRAP},
	{"Speed Up Trap", FAST_TRAP},
	{"Ice Trap", ICE_TRAP},
	{"Slip Trap", ICE_TRAP},
	{"Ice Floor Trap", ICE_TRAP},
	{"Frozen Trap", ICE_TRAP},
	{"Freeze Trap", ICE_TRAP},
	{"Frost Trap", ICE_TRAP},
	{"Electrocution Trap", ELECTROCUTION_TRAP},
	{"Stun Trap", ELECTROCUTION_TRAP},
	{"Paralyze Trap", ELECTROCUTION_TRAP},
	{"Paralysis Trap", ELECTROCUTION_TRAP},
	{"Tutorial Trap", TUTORIAL_TRAP},
	{"Text Trap", TUTORIAL_TRAP},
	{"Help Trap", TUTORIAL_TRAP},
	{"Hey! Trap", TUTORIAL_TRAP},
	{"SFX Trap", SFX_TRAP},
	{"Aaa Trap", SFX_TRAP},
//	{"QTE Trap", QTE_TRAP}
};

double TrapManager::TrapTimer{};

std::vector<TrapBase*> TrapManager::ActiveTraps{};
std::queue<int> TrapManager::TrapQueue{};
std::queue<int> TrapManager::PrioTrapQueue{};

bool TrapManager::IsValidTrap(int trapID) {
	return StaticTrap.contains(trapID);
}

bool TrapManager::IsActive(int trapID) {
	for (auto trap : ActiveTraps) {
		if (trap->trapID == trapID) return true;
	}
	return false;
}

void TrapManager::Update(double dt, PPCContext& ctx, uint8_t* base) {
	for (int i = ActiveTraps.size()-1; i >= 0; i--) {
		if (!ActiveTraps[i]->Update(dt, ctx, base)) {
			delete ActiveTraps[i];
			ActiveTraps.erase(ActiveTraps.begin()+i);
		}
	}
	
	TrapTimer -= dt;
	if (!ArchipelagoManager::evilContext && !CPlayerSpeedContext::GetInstance()) TrapTimer = Config::TrapTimer;
	if (TrapTimer < 0) {
		int nextTrap = 0;
		bool isPrio = false;
		if (!PrioTrapQueue.empty()) {
			isPrio = true;
			nextTrap = PrioTrapQueue.front();
			PrioTrapQueue.pop();
		}
		if (!nextTrap && !TrapQueue.empty()) {
			nextTrap = TrapQueue.front();
			TrapQueue.pop();
		}
		if (StaticTrap.contains(nextTrap)) {
			if (StaticTrap[nextTrap]->OnReceive(ctx, base, nextTrap)) {
				TrapTimer = Config::TrapTimer;
				if (!isPrio && nextTrap < AP_ITEM_MAX) BounceManager::SendTrapLink(ITEM_TO_NAME[nextTrap]);
			} else if (!isPrio) {
				TrapQueue.push(nextTrap);
			}
		}
	}
}

int TrapManager::GetTrapFromName(std::string name) {
	if (TrapNameToID.contains(name)) return TrapNameToID[name];
	return 0;
}

}
