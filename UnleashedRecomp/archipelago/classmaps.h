#include "Hedgehog/Math/Vector.h"
#include "kernel/memory.h"
#include <SWA.h>

namespace SWAAP {
	struct StageRecord {
		be<uint32_t> StageID;
		be<uint32_t> MoonBits;
		be<uint32_t> SunBits;
		be<int32_t> Score;
		be<float> Time;
		be<uint32_t> Rank;
		SWA_INSERT_PADDING(40);
	};

	struct InventoryItem {
		uint8_t count;
		uint8_t bits;
	};
	
	struct SaveData {
		StageRecord records[512];
		be<uint32_t> lives;
		bool stomp;
		bool walljump;
		bool airboost;
		bool lightdash;
		InventoryItem inventory[400];
		SWA_INSERT_PADDING(0x280);
		be<uint32_t> moneyRing;
		be<uint32_t> flashesMax;
		be<uint32_t> flashesLeft;
		SWA_INSERT_PADDING(0x28);
		be<uint32_t> experience;
		SWA_INSERT_PADDING(4);
		be<uint32_t> totalRing;
		SWA_INSERT_PADDING(0x19C);
	};
	
	class FlagManager {
		public:
		union Flag {
			xpointer<const char> name;
			struct {
				xpointer<const char> name;
				bool value;
			} bFlag;
			struct {
				xpointer<const char> name;
				be<uint32_t> value;
			} iFlag;
			struct {
				xpointer<const char> name;
				hh::vector<xpointer<char>> named;
				be<uint32_t> value;
			} eFlag;
		};
	
		struct RegisteredFlag {
			xpointer<Flag> flag;
			SWA_INSERT_PADDING(4);
		};
		
		be<float> version;
		hh::vector<RegisteredFlag> eFlag;
		hh::vector<RegisteredFlag> iFlag;
		hh::vector<RegisteredFlag> bFlag;
	
		static FlagManager* GetInstance() {
			return *(xpointer<FlagManager>*)MmGetHostAddress(0x833678F0);
		}

		static void SetBoolFlag(const char* name, bool value);
		static void SetIntFlag(const char* name, int value);
		static void SetListFlag(const char* name, std::string value);
		static bool GetBoolFlag(const char* name);
		static int GetIntFlag(const char* name);
		static const char* GetListFlag(const char* name);
	};

	class ShopObject {
		public:
		struct ShopData {
			xpointer<char> id;
			SWA_INSERT_PADDING(4);
			be<int32_t> price;
		};
		struct ShopItem {
			xpointer<ShopData> shopData;
			be<uint32_t> shopObj; // some sort of object
		};
		SWA_INSERT_PADDING(540);
		xpointer<hh::vector<ShopItem>> items;
		SWA_INSERT_PADDING(4);
		be<int32_t> index;
	};
	
	class CPlayerSpeedContext {
		public:
		enum EStateFlag {
//			eStateFlag_;
		};
		class CStateFlag {
			hh::vector<uint8_t> m_Flags;
		};
		
		SWA_INSERT_PADDING(0x210);
		Hedgehog::Math::CVector m_Velocity;
		Hedgehog::Math::CVector m_HorizontalVelocity;
		Hedgehog::Math::CVector m_VerticalVelocity;
		Hedgehog::Math::CVector m_PreviousVelocity;
		SWA_INSERT_PADDING(0x268);
		be<float> m_MaxVelocity;
		be<float> m_DeadHeight;
		SWA_INSERT_PADDING(0x78);
		be<int32_t> m_Rings;
		be<float> m_ChaosEnergy;
		SWA_INSERT_PADDING(0xb8);
		Hedgehog::Math::CVector m_Gravity;

		static CPlayerSpeedContext* GetInstance() {
			return *(xpointer<CPlayerSpeedContext>*)MmGetHostAddress(0x83364724);
		}
	};
	
	class CEvilSonicContext {
		public:
		SWA_INSERT_PADDING(0x660);
		be<int32_t> m_Rings;
		SWA_INSERT_PADDING(0x18);
		be<int32_t> m_Health;
		SWA_INSERT_PADDING(0x8);
        be<float> m_DarkGaiaEnergy;
        SWA_INSERT_PADDING(0x138);
        be<uint32_t> m_AnimationID;
        SWA_INSERT_PADDING(0x38);
        be<float> m_UnkHudGuideF32;
        be<uint32_t> m_UnkHudGuideU32;
        SWA_INSERT_PADDING(0x18);
        be<SWA::Player::EGuideType> m_GuideType;
        SWA_INSERT_PADDING(0xA8);
        be<uint32_t> m_OutOfControlCount;
	};
}
