#include "qte_trap.h"
#include "SWA/System/PadState.h"
#include "apshared.h"
#include "archipelago/SWAAP.h"

#include <ui/imgui_utils.h>
#include <patches/aspect_ratio_patches.h>
#include <exports.h>

extern std::unordered_map<EButtonIcon, float> g_iconWidths;
extern std::unordered_map<EButtonIcon, float> g_iconHeights;
std::tuple<std::tuple<ImVec2, ImVec2>, GuestTexture*> GetButtonIcon(EButtonIcon icon);


namespace SWAAP {
	static void DrawGuide(EButtonIcon icon, ImVec2 iconMin, ImVec2 iconMax, double transp) {
		auto drawList = ImGui::GetBackgroundDrawList();
		auto iconWidth = Scale(g_iconWidths[icon]);
	
		auto btnIcon = GetButtonIcon(icon);

		int alpha = transp * 255;
		if (alpha > 255) alpha = 255;
		if (alpha < 0) alpha = 0;
		uint32_t color = 0x00FFFFFF | (alpha << 24);

		drawList->AddImage(std::get<1>(btnIcon), iconMin, iconMax, GET_UV_COORDS(std::get<0>(btnIcon)), color);
	}

	static EButtonIcon allowedBtn[] = {
		EButtonIcon::A,
		EButtonIcon::B,
		EButtonIcon::X,
		EButtonIcon::Y,
		EButtonIcon::LB,
		EButtonIcon::RB,
		EButtonIcon::LT,
		EButtonIcon::RT,
	};
	bool QTETrap::OnReceive(PPCContext& ctx, uint8_t* base, int trapID) {
		for (TrapBase* trap : TrapManager::ActiveTraps) {
			if (trap->trapID == QTE_TRAP) return false;
		}
		if (!ArchipelagoManager::evilContext && !CPlayerSpeedContext::GetInstance()) return false;

		auto newTrap = new QTETrap{};
		newTrap->trapID = trapID;
		newTrap->timer = newTrap->timeMax = 5;
		for (int i = 0; i < 10; i++) {
			auto newBtn = allowedBtn[rand()%(sizeof(allowedBtn)/sizeof(*allowedBtn))];
			newTrap->buttons.push_back(std::pair<EButtonIcon, double>(newBtn, 1.1));
		}
		TrapManager::ActiveTraps.push_back(newTrap);

		return true;
	}
	
	bool QTETrap::Update(double dt, PPCContext& ctx, uint8_t* base) {
		timer -= dt;
		auto inputState = SWA::CInputState::GetInstance();
		auto pad = inputState->GetPadState();
		int i = -1;
		bool fail = false;
		for (int j = 0; j < buttons.size(); j++) {
			if (buttons[j].second > 1) {
				i = j;
				break;
			}
		}
		if (i == -1) {
			Game_PlaySound("sys_worldmap_finaldecide");
			return false;
		}

		uint32_t btnTest = SWA::eKeyState_A
			| SWA::eKeyState_B
			| SWA::eKeyState_X
			| SWA::eKeyState_Y
			| SWA::eKeyState_LeftBumper
			| SWA::eKeyState_RightBumper
			| SWA::eKeyState_LeftTrigger
			| SWA::eKeyState_RightTrigger;

		if (pad.TappedState & btnTest) {
			switch (buttons[i].first) {
				case EButtonIcon::A: if (!(pad.TappedState & SWA::eKeyState_A)) fail = true; break;
				case EButtonIcon::B: if (!(pad.TappedState & SWA::eKeyState_B)) fail = true; break;
				case EButtonIcon::X: if (!(pad.TappedState & SWA::eKeyState_X)) fail = true; break;
				case EButtonIcon::Y: if (!(pad.TappedState & SWA::eKeyState_Y)) fail = true; break;
				case EButtonIcon::LB: if (!(pad.TappedState & SWA::eKeyState_LeftBumper)) fail = true; break;
				case EButtonIcon::RB: if (!(pad.TappedState & SWA::eKeyState_RightBumper)) fail = true; break;
				case EButtonIcon::LT: if (!(pad.TappedState & SWA::eKeyState_LeftTrigger)) fail = true; break;
				case EButtonIcon::RT: if (!(pad.TappedState & SWA::eKeyState_RightTrigger)) fail = true; break;
			}
			buttons[i].second = 0.99;
			Game_PlaySound("sys_actstg_twn_speechbutton");
		}
		if (timer < 0 || fail) {
			TrapManager::PrioTrapQueue.push(DEATH_TRAP);
			return false;
		}
		for (auto& button : buttons) {
			if (button.second < 1) button.second -= dt*10;
		}
		
		return true;
	}

	#define BUTTON_SCALE 1.5f
	
	void QTETrap::Draw() {
		auto drawList = ImGui::GetBackgroundDrawList();

		for (TrapBase* trap : TrapManager::ActiveTraps) {
			if (trap->trapID != QTE_TRAP) continue;
			QTETrap* qte = (QTETrap*)trap;
			std::vector<int> rowWidths = {0};
			int curRow = 0;
			for (auto btn : qte->buttons) {
				rowWidths[curRow] += g_iconWidths[btn.first]*BUTTON_SCALE+4;
				if (rowWidths[curRow] > 640) {
					rowWidths[curRow] -= g_iconWidths[btn.first]*BUTTON_SCALE+4;
					curRow += 1;
					rowWidths.push_back(0);
				}
			}
			
			auto iconMarginX = Scale(4);

			curRow = 0;
			int curWidth = 10000;
			ImVec2 curMin{-1, g_aspectRatioOffsetY + Scale(360 - rowWidths.size()*24*BUTTON_SCALE) - Scale(48*BUTTON_SCALE)};
			
			for (int i = 0; i < qte->buttons.size(); i++) {
				auto& btn = qte->buttons[i];
				auto iconWidth = Scale(g_iconWidths[btn.first])*BUTTON_SCALE;
				auto iconHeight = Scale(g_iconHeights[btn.first])*BUTTON_SCALE;
				if (curWidth > 640) {
					curMin.x = g_aspectRatioOffsetX + Scale(640-rowWidths[curRow]/2.0f);
					curMin.y += Scale(48*BUTTON_SCALE);
					curRow += 1;
					curWidth = 0;
				}
				
				ImVec2 iconMin = curMin;
				ImVec2 iconMax = { curMin.x + iconWidth, curMin.y + iconHeight };
		
				DrawGuide(btn.first, iconMin, iconMax, btn.second);
				
				curWidth += g_iconWidths[btn.first]*BUTTON_SCALE + 4;
				curMin.x += iconWidth + iconMarginX;
			}

			double timerProgress = 1-(qte->timer/qte->timeMax);
			ImVec2 rectMin{g_aspectRatioOffsetX + Scale(320), curMin.y+Scale(48*BUTTON_SCALE)};
			ImVec2 rectMax{rectMin.x + Scale(640), rectMin.y+32};
			drawList->AddRectFilled(rectMin, rectMax, 0x7F7F7F7F, Scale(4));

			int green = 255 * (1-timerProgress);
			uint32_t color = 0xFF0000FF | (green << 8);
			
			rectMin.x += Scale(4);
			rectMin.x += Scale(632*timerProgress);
			rectMin.y += Scale(2);
			rectMax.y -= Scale(2);
			rectMax.x -= Scale(4);
			drawList->AddRectFilledMultiColor(rectMin, rectMax, color, 0xFF0000FF, 0xFF0000FF, color);
		}
	}
	
};
