// Large portions copied from ui/options_menu.cpp

#include "SWAAP.h"
#include <ctime>
#include <filesystem>
#include <ui/imgui_utils.h>
#include <gpu/imgui/imgui_snapshot.h>
#include <patches/aspect_ratio_patches.h>
#include <user/paths.h>
#include <mod/ini_file.h>
#include <exports.h>
#include <sdl_listener.h>

namespace SWAAP {
	static constexpr double CONTAINER_LINE_ANIMATION_DURATION = 8.0;
	static constexpr double CONTAINER_OUTER_TIME = CONTAINER_LINE_ANIMATION_DURATION + 8.0; // 8 frame delay
	static constexpr double CONTAINER_OUTER_DURATION = 8.0;
	static constexpr double CONTAINER_INNER_TIME = CONTAINER_OUTER_TIME + CONTAINER_OUTER_DURATION + 8.0; // 8 frame delay
	static constexpr double CONTAINER_INNER_DURATION = 8.0;
	static constexpr double CONTAINER_BACKGROUND_TIME = CONTAINER_INNER_TIME + CONTAINER_INNER_DURATION + 8.0; // 8 frame delay
	static constexpr double CONTAINER_BACKGROUND_DURATION = 12.0;
	static constexpr float CONTAINER_POS_Y = 117.0f;
	static constexpr float SETTINGS_WIDE_GRID_COUNT = 90.0f;
	static constexpr float INFO_WIDE_GRID_COUNT = 42.0f;
	static constexpr float PADDING_WIDE_GRID_COUNT = 3.0f;
	static constexpr float SETTINGS_NARROW_GRID_COUNT = 70.0f;
	static constexpr float INFO_NARROW_GRID_COUNT = 34.0f;
	static constexpr float PADDING_NARROW_GRID_COUNT = 1.0f;
	static constexpr size_t GRID_SIZE = 9;
	static double g_appearTime = 0.0;

	static ImFont* g_seuratFont;
	static ImFont* g_dfsogeistdFont;
	static ImFont* g_newRodinFont;

	static bool g_titleAnimBegin{};
	static int32_t g_firstVisibleRowIndex;

	static bool g_lockedOnOption;
	static double g_lockedOnTime;
	static bool g_leftWasHeld;
	static bool g_upWasHeld;
	static bool g_rightWasHeld;
	static bool g_downWasHeld;
	static float g_prevOffsetRatio;
	static double g_lastTappedTime;
	static double g_lastIncrementTime;
	static int g_prevSelectedRowIndex;
	static double g_rowSelectionTime;
	
	int ConnectMenu::visible{};
	std::vector<ConnectInfo> ConnectMenu::connectInfos{};
	int ConnectMenu::curConnect = -1;
	static int selectedButton = 0;
	static int selectedRow = 0;
	static int selectedSub = 0;
	static bool subLockedOn = false;
	static bool takenAction = false;
	static int visibleRowCount = 10;

	static char inputText[SDL_TEXTINPUTEVENT_TEXT_SIZE]{};

	static void DrawTitle() {
		static constexpr double fadeOffset = 3.0;
		static constexpr double fadeDuration = 28.0;
		static constexpr double fadeAdditiveDuration = 20.0;
		static constexpr double squareMoveDuration = 5.0;
		static constexpr double squareMoveEndDuration = 40.0;
		static constexpr double squareBlinkDuration = 10.0;
		static constexpr double squareFadeDuration = 45.0;
	
		static bool isRectVisible;
		static bool isRectFinalAdjustment;
		static float rectX;
		static double rectMoveMotionOffset;
		static double rectBlinkMotionOffset;
	
		if (g_titleAnimBegin) {
			isRectVisible = true;
			isRectFinalAdjustment = false;
			rectX = 0;
			rectMoveMotionOffset = 0;
			rectBlinkMotionOffset = 0;
			g_titleAnimBegin = false;
		}
	
		auto drawList = ImGui::GetBackgroundDrawList();
		auto x = Scale(122);
		auto y = Scale(56);
	
		if (g_aspectRatio >= WIDE_ASPECT_RATIO) x += g_aspectRatioOffsetX;
		else x += (1.0f - g_aspectRatioNarrowScale) * g_aspectRatioScale * -20.0f;
	
		ImVec2 optionsMin = { x, y };
	
		auto drawText = [&](float alpha) {
			DrawTextWithOutline (
				g_dfsogeistdFont,
				Scale(48),
				optionsMin,
				IM_COL32(255, 190, 33, 255 * alpha),
				"CONNECTIONS",
				4,
				IM_COL32(0, 0, 0, 255 * alpha),
				IMGUI_SHADER_MODIFIER_TITLE_BEVEL
			);
		};
	
		drawText(Hermite(0.0f, 1.0f, ComputeMotion(g_appearTime, fadeOffset, fadeDuration)));
	
		auto rectMoveMotion = ComputeMotion(g_appearTime, rectMoveMotionOffset, squareMoveDuration);
		auto rectEndMotion = ComputeMotion(g_appearTime, 0.0, squareMoveEndDuration);
		auto rectBlinkMotion = sin(ComputeMotion(g_appearTime, squareMoveEndDuration + rectBlinkMotionOffset, squareBlinkDuration) * M_PI);
		auto rectAlphaMotion = 1.0f;
		auto rectY = Scale(10);
		auto rectSize = Scale(32);
	
		if (rectBlinkMotion > 0.0) {
			if (!isRectFinalAdjustment) {
				/* Ensure the blinking animation starts
					past the German localisation. */
				rectX += rectSize + (rectSize * 0.25f);
				isRectFinalAdjustment = true;
			}
			
			isRectVisible = !isRectVisible;
			rectBlinkMotionOffset += squareBlinkDuration;
		}
	
		if (rectEndMotion >= 1.0) {
			// Fade out the square.
			rectAlphaMotion = 1.0f - ComputeMotion(g_appearTime, squareMoveEndDuration + squareBlinkDuration, squareFadeDuration);
		} else if (rectMoveMotion >= 1.0) {
			// Move the square along in steps by its own width and offset the animation to repeat.
			rectX += rectSize;
			rectMoveMotionOffset += squareMoveDuration;
		}
	
		if (isRectVisible) {
			float rectScale = 1.0f;
			if (rectBlinkMotion == 0.0) {
				constexpr float RECT_SCALES[] = { 1.2f, 1.1f, 1.1f, 1.0f, 1.15f, 0.4f, 1.2f, 1.1f, 1.05f, 1.0f, 1.5f, 1.2f, 1.0f };
				rectScale = RECT_SCALES[uint32_t(round(rectX / rectSize)) % std::size(RECT_SCALES)];
			}
	
			ImVec2 rectMin = { optionsMin.x + rectX, optionsMin.y + rectY };
			ImVec2 rectMax = { optionsMin.x + rectX + rectSize * rectScale, optionsMin.y + rectY + rectSize };
	
			auto rectOutlineMargin = Scale(2.5f);
	
			ImVec2 rectOutlineMin = { rectMin.x - rectOutlineMargin, rectMin.y - rectOutlineMargin };
			ImVec2 rectOutlineMax = { rectMax.x + rectOutlineMargin, rectMax.y + rectOutlineMargin };
	
			drawList->AddRectFilled(rectOutlineMin, rectOutlineMax, IM_COL32(0, 0, 0, 255 * rectAlphaMotion), Scale(5));
	
			SetShaderModifier(IMGUI_SHADER_MODIFIER_RECTANGLE_BEVEL);
			SetGradient(rectMin, rectMax, IM_COL32_WHITE, IM_COL32_WHITE);
	
			drawList->AddRectFilled(rectMin, rectMax, IM_COL32(255, 188, 0, 255 * rectAlphaMotion));
	
			ResetGradient();
			SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
		}
	
		// The flash gets rendered after the rectangle in the original game.
		SetAdditive(true);
		drawText(1.0 - 2.0 * abs(ComputeLinearMotion(g_appearTime, fadeDuration, fadeAdditiveDuration) - 0.5));
		SetAdditive(false);
	}
	
	static void DrawScanlineBars() {
		constexpr uint32_t COLOR0 = IM_COL32(203, 255, 0, 0);
		constexpr uint32_t COLOR1 = IM_COL32(203, 255, 0, 55);
		constexpr uint32_t FADE_COLOR0 = IM_COL32(0, 0, 0, 255);
		constexpr uint32_t FADE_COLOR1 = IM_COL32(0, 0, 0, 0);
	
		float height = Scale(105.0f);
	
		auto& res = ImGui::GetIO().DisplaySize;
		auto drawList = ImGui::GetBackgroundDrawList();
	
		SetShaderModifier(IMGUI_SHADER_MODIFIER_SCANLINE);
	
		// Top bar
		drawList->AddRectFilledMultiColor(
			{ 0.0f, 0.0f },
			{ res.x, height },
			COLOR0,
			COLOR0,
			COLOR1,
			COLOR1
		);
	
		// Bottom bar
		ImVec2 max{ 0.0f, res.y - height };
		SetProceduralOrigin(max);
	
		drawList->AddRectFilledMultiColor(
			{ res.x, res.y },
			max,
			COLOR0,
			COLOR0,
			COLOR1,
			COLOR1
		);
	
		ResetProceduralOrigin();
	
		SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
	
		DrawTitle();
	
		auto drawLine = [&](bool top){
			float y = top ? height : (res.y - height);

			constexpr uint32_t TOP_COLOR0 = IM_COL32(222, 255, 189, 7);
			constexpr uint32_t TOP_COLOR1 = IM_COL32(222, 255, 189, 65);
			constexpr uint32_t BOTTOM_COLOR0 = IM_COL32(173, 255, 156, 65);
			constexpr uint32_t BOTTOM_COLOR1 = IM_COL32(173, 255, 156, 7);

			drawList->AddRectFilledMultiColor(
				{ 0.0f, y - Scale(2.0f) },
				{ res.x, y }, 
				top ? TOP_COLOR0 : BOTTOM_COLOR1,
				top ? TOP_COLOR0 : BOTTOM_COLOR1, 
				top ? TOP_COLOR1 : BOTTOM_COLOR0,
				top ? TOP_COLOR1 : BOTTOM_COLOR0);

			drawList->AddRectFilledMultiColor(
				{ 0.0f, y + Scale(1.0f) }, 
				{ res.x, y + Scale(3.0f) }, 
				top ? BOTTOM_COLOR0 : TOP_COLOR1, 
				top ? BOTTOM_COLOR0 : TOP_COLOR1,
				top ? BOTTOM_COLOR1 : TOP_COLOR0, 
				top ? BOTTOM_COLOR1 : TOP_COLOR0);

			constexpr uint32_t CENTER_COLOR = IM_COL32(115, 178, 104, 255);
			drawList->AddRectFilled({ 0.0f, y }, { res.x, y + Scale(1.0f) }, CENTER_COLOR);
		};
	
		// Top bar line
		drawLine(true);
	
		// Bottom bar line
		drawLine(false);
	
		DrawVersionString(g_newRodinFont);
	}
	
	static void DrawContainer(ImVec2 min, ImVec2 max, float appearTime, bool drawRightOutline)
	{
		double containerHeight = ComputeMotion(appearTime, 0.0, CONTAINER_LINE_ANIMATION_DURATION);
	
		float center = (min.y + max.y) / 2.0f;
		min.y = Lerp(center, min.y, containerHeight);
		max.y = Lerp(center, max.y, containerHeight);
	
		auto& res = ImGui::GetIO().DisplaySize;
		auto drawList = ImGui::GetBackgroundDrawList();
	
		double outerAlpha = ComputeMotion(appearTime, CONTAINER_OUTER_TIME, CONTAINER_OUTER_DURATION);
		double innerAlpha = ComputeMotion(appearTime, CONTAINER_INNER_TIME, CONTAINER_INNER_DURATION);
		double backgroundAlpha = ComputeMotion(appearTime, CONTAINER_BACKGROUND_TIME, CONTAINER_BACKGROUND_DURATION);
	
		const uint32_t lineColor = IM_COL32(0, 89, 0, 255 * containerHeight);
		const uint32_t outerColor = IM_COL32(0, 49, 0, 255 * outerAlpha);
		const uint32_t innerColor = IM_COL32(0, 33, 0, 255 * innerAlpha);
		const uint32_t backgroundColor = IM_COL32(0, 0, 0, 223 * backgroundAlpha);
	
		float gridSize = Scale(GRID_SIZE);
	
		drawList->AddRectFilled(min, max, backgroundColor); // Background
	
		SetShaderModifier(IMGUI_SHADER_MODIFIER_CHECKERBOARD);
	
		drawList->AddRectFilled({ min.x, min.y + gridSize }, { min.x + gridSize, max.y - gridSize }, outerColor); // Container outline left
		drawList->AddRectFilled({ max.x - gridSize, min.y + gridSize }, { max.x, max.y - gridSize }, drawRightOutline ? outerColor : innerColor); // Container outline right
		drawList->AddRectFilled(min, { max.x, min.y + gridSize }, outerColor); // Container outline top
		drawList->AddRectFilled({ min.x, max.y - gridSize }, max, outerColor); // Container outline bottom
	
		drawList->AddRectFilled({ min.x + gridSize, min.y + gridSize }, { max.x - gridSize, max.y - gridSize }, innerColor); // Inner container
	
		SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
	
		float lineSize = Scale(2);
	
		// Top line
		drawList->AddLine({ min.x + gridSize, min.y + gridSize }, { min.x + gridSize, min.y + gridSize * 2.0f }, lineColor, lineSize); // Vertical left
		drawList->AddLine({ min.x + gridSize, min.y + gridSize }, { max.x - gridSize, min.y + gridSize }, lineColor, lineSize); // Horizontal
		drawList->AddLine({ max.x - gridSize, min.y + gridSize }, { max.x - gridSize, min.y + gridSize * 2.0f }, lineColor, lineSize); // Vertical right
	
		// Bottom line
		drawList->AddLine({ min.x + gridSize, max.y - gridSize }, { min.x + gridSize, max.y - gridSize * 2.0f }, lineColor, lineSize); // Vertical left
		drawList->AddLine({ min.x + gridSize, max.y - gridSize }, { max.x - gridSize, max.y - gridSize }, lineColor, lineSize); // Horizontal
		drawList->AddLine({ max.x - gridSize, max.y - gridSize }, { max.x - gridSize, max.y - gridSize * 2.0f }, lineColor, lineSize); // Vertical right
	
		// The draw area
		drawList->PushClipRect({ min.x + gridSize * 2.0f, min.y + gridSize * 2.0f }, { max.x - gridSize * 2.0f + 1.0f, max.y - gridSize * 2.0f + 1.0f });
	}

	static void DrawInfoPanel(ImVec2 infoMin, ImVec2 infoMax) {
		auto drawList = ImGui::GetBackgroundDrawList();
		
		SetProceduralOrigin(infoMin);
		DrawContainer(infoMin, infoMax, g_lockedOnTime, false);
		
		auto clipRectMin = drawList->GetClipRectMin();
		auto clipRectMax = drawList->GetClipRectMax();
		
		std::string desc;
		bool infoMode;
		if (selectedButton == 2 && selectedRow != ConnectMenu::connectInfos.size()) {
			desc = "Are you sure you want to delete this slot? (this cannot be undone!)";
			infoMode = false;
		} else {
			desc = "Edit your slot information here";
			infoMode = true;
		}
	
		clipRectMin = { clipRectMin.x, clipRectMin.y + Scale(GRID_SIZE / 2.0f) };
	
		auto fontSize = Scale(28.0f);
	
		/* Extra padding between the start
		   of the description text and the
		   bottom of the thumbnail. */
		auto offsetY = Scale(24.0f);
	
		auto textX = clipRectMin.x - Scale(0.5f);
		auto textY = clipRectMin.y + offsetY;
		float lineWidth = clipRectMax.x - clipRectMin.x;
	
		auto textSize = MeasureCentredParagraph(g_seuratFont, fontSize, lineWidth, 5.0f, desc.c_str());
	
		drawList->PushClipRect(clipRectMin, clipRectMax, false);
	
		SetVerticalMarqueeFade({ clipRectMin.x, clipRectMin.y + Scale(5.5f) }, clipRectMax, Scale(10), Scale(10));
	
		DrawRubyAnnotatedText(
			g_seuratFont,
			fontSize,
			lineWidth,
			{ textX, textY },
			5.0f,
			desc.c_str(),
			[=](const char* str, ImVec2 pos) {
				DrawTextBasic(g_seuratFont, fontSize, pos, IM_COL32_WHITE, str);
			},
			[=](const char* str, float size, ImVec2 pos) {
				DrawTextBasic(g_seuratFont, size, pos, IM_COL32_WHITE, str);
			}
		);
	
		ResetMarqueeFade();

		std::vector<std::string> btnNames;
		ConnectInfo& connect = ConnectMenu::connectInfos[ConnectMenu::curConnect];
		if (infoMode) {
			btnNames = {connect.info, connect.ipport, connect.slot, connect.password};
			auto btnText = btnNames[selectedSub];
		} else {
			btnNames = {"NO", "YES"};
		}

		float sidePad = Scale(GRID_SIZE)*0.5;
		ImVec2 min = {clipRectMin.x+sidePad, textY};
		ImVec2 max = {clipRectMax.x-sidePad, textY+textSize.y};
		auto alpha = 1.0f;
		for (int i = 0; i < btnNames.size(); i++) {
			
			// Right side
			min.y = max.y + Scale(GRID_SIZE);
			max.y = min.y + Scale(GRID_SIZE * 3);

			if (selectedSub == i && subLockedOn) {
				double time = ImGui::GetTime()-g_lockedOnTime;
				double a = 1 - (2*time - floor(2*time));
				drawList->AddRectFilled({min.x-sidePad, min.y}, {max.x+sidePad, max.y}, IM_COL32(0, 130, 0, 127*a));
			}
			
			SetShaderModifier(IMGUI_SHADER_MODIFIER_SCANLINE_BUTTON);

			int rb = (selectedSub == i) ? 130 : 0;
		
			drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 130, rb, 223 * alpha), IM_COL32(rb, 130, rb, 178 * alpha), IM_COL32(rb, 130, rb, 223 * alpha), IM_COL32(rb, 130, rb, 178 * alpha));
			drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 0, rb, 13 * alpha), IM_COL32(rb, 0, rb, 0), IM_COL32(rb, 0, rb, 55 * alpha), IM_COL32(rb, 0, rb, 6 * alpha));
			drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 130, rb, 13 * alpha), IM_COL32(rb, 130, rb, 111 * alpha), IM_COL32(rb, 130, rb, 0), IM_COL32(rb, 130, rb, 55 * alpha));
		
			SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);

			std::string valueText = btnNames[i];
		
			float size = Scale(16.0f);
			auto textSize = g_newRodinFont->CalcTextSizeA(size, FLT_MAX, 0.0f, valueText.data());
		
			auto textSquashRatio = 1.0f;
		
			if (textSize.x > max.x - min.x)
				textSquashRatio = (max.x - min.x) / textSize.x - 0.1f;
		
			auto textX = min.x + ((max.x - min.x) - (textSize.x * textSquashRatio)) / 2.0f;
			auto textY = min.y + ((max.y - min.y) - textSize.y) / 2.0f;
		
			SetGradient(
				{ textX, textY },
				{ textX + textSize.x, textY + textSize.y },
				IM_COL32(192, 255, 0, 255),
				IM_COL32(128, 170, 0, 255)
			);
		
			SetScale({ textSquashRatio, 1.0f });
			SetOrigin({ textX, textY });

			DrawTextWithOutline(
				g_newRodinFont,
				size,
				{ textX, textY },
				IM_COL32(255, 255, 255, 255 * alpha),
				valueText.data(),
				4,
				IM_COL32(0, 0, 0, 255 * alpha)
			);
		
			SetScale({ 1.0f, 1.0f });
			SetOrigin({ 0.0f, 0.0f });
		
			ResetGradient();
		}
	
		drawList->PopClipRect();
		
		ResetProceduralOrigin();
		
		// Pop clip rect from DrawContainer
		drawList->PopClipRect();
	}

	static void DrawConfigOption(int32_t rowIndex, float yOffset, ConnectInfo connect) {
		auto drawList = ImGui::GetBackgroundDrawList();
		auto clipRectMin = drawList->GetClipRectMin();
		auto clipRectMax = drawList->GetClipRectMax();
		auto& padState = SWA::CInputState::GetInstance()->GetPadState();
	
		constexpr float OPTION_NARROW_GRID_COUNT = 30.0f;
		constexpr float OPTION_WIDE_GRID_COUNT = 38.57f;
	
		auto gridSize = Scale(GRID_SIZE);
		auto optionWidth = gridSize * floor(Lerp(OPTION_NARROW_GRID_COUNT, OPTION_WIDE_GRID_COUNT, g_aspectRatioNarrowScale));
		auto optionHeight = gridSize * 5.5f;
		auto optionPadding = gridSize * 0.5f;
		auto valueWidth = gridSize * Scale(192.0f);
		auto valueHeight = gridSize * 3.0f;

		auto btnPadding = gridSize * 1.0f;

		auto settingWidth = gridSize * floor(Lerp(SETTINGS_NARROW_GRID_COUNT, SETTINGS_WIDE_GRID_COUNT, g_aspectRatioNarrowScale));
	
		// Left side
		ImVec2 min = { clipRectMin.x, clipRectMin.y + (optionHeight + optionPadding) * rowIndex + yOffset };
		ImVec2 max = { min.x + optionWidth, min.y + optionHeight };

		auto btnWidth = ((clipRectMax.x - (clipRectMin.x + optionWidth + btnPadding)) - (2 * btnPadding)) / 3;
	
		auto configName = connect.info;
		auto size = Scale(26.0f);
		auto textSize = g_seuratFont->CalcTextSizeA(size, FLT_MAX, 0.0f, configName.c_str());
	
		ImVec2 textPos = { min.x + gridSize, min.y + (optionHeight - textSize.y) / 2.0f };
		ImVec4 textClipRect = { min.x, min.y, max.x, max.y };
		
		auto fadedOut = g_lockedOnOption && selectedRow != rowIndex;
		auto alpha = fadedOut ? 0.5f : 1.0f;
		auto textColour = IM_COL32(255, 255, 255, 255 * alpha);
	
		if (selectedRow == rowIndex) {
			float prevItemOffset = (g_prevSelectedRowIndex - selectedRow) * (optionHeight + optionPadding);
			double animRatio = std::clamp((ImGui::GetTime() - g_rowSelectionTime) * 60.0 / 8.0, 0.0, 1.0);
			prevItemOffset *= pow(1.0 - animRatio, 3.0);
	
			auto c0 = IM_COL32(0xE2, 0x71, 0x22, 0x80);
			auto c1 = IM_COL32(0x92, 0xFF, 0x31, 0x80);
	
			drawList->AddRectFilledMultiColor({ min.x, min.y + prevItemOffset }, { max.x, max.y + prevItemOffset }, c0, c0, c1, c1);
	
			DrawTextWithMarquee(g_seuratFont, size, textPos, min, max, textColour, configName.c_str(), g_rowSelectionTime, 0.9, Scale(250.0));
		} else {
			drawList->PushClipRect(min, max, true);
	
			DrawRubyAnnotatedText (
				g_seuratFont,
				size,
				FLT_MAX,
				textPos,
				0.0f,
				configName.c_str(),
				[=](const char* str, ImVec2 pos) {
					DrawTextBasic(g_seuratFont, size, pos, textColour, str);
				},
				[=](const char* str, float annotationSize, ImVec2 pos) {
					DrawTextBasic(g_seuratFont, annotationSize, pos, textColour, str);
				}
			);
	
			drawList->PopClipRect();
		}

		auto optionMin = min;
		for (int i = 0; i < 3; i++) {
			// Right side
			min = { max.x + btnPadding, optionMin.y + (optionHeight - valueHeight) / 2.0f };
			max = { min.x + btnWidth, min.y + valueHeight };
		
			SetShaderModifier(IMGUI_SHADER_MODIFIER_SCANLINE_BUTTON);

			int rb = (i == selectedButton && selectedRow == rowIndex) ? 130 : 0;
		
			drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 130, rb, 223 * alpha), IM_COL32(rb, 130, rb, 178 * alpha), IM_COL32(rb, 130, rb, 223 * alpha), IM_COL32(rb, 130, rb, 178 * alpha));
			drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 0, rb, 13 * alpha), IM_COL32(rb, 0, rb, 0), IM_COL32(rb, 0, rb, 55 * alpha), IM_COL32(rb, 0, rb, 6 * alpha));
			drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 130, rb, 13 * alpha), IM_COL32(rb, 130, rb, 111 * alpha), IM_COL32(rb, 130, rb, 0), IM_COL32(rb, 130, rb, 55 * alpha));
		
			SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);

			static const std::string btnNames[] = {"CONNECT", "CHANGE INFO", "DELETE"};
			std::string valueText = btnNames[i];
		
			size = Scale(12.0f);
			textSize = g_newRodinFont->CalcTextSizeA(size, FLT_MAX, 0.0f, valueText.data());
		
			auto textSquashRatio = 1.0f;
		
			if (textSize.x > max.x - min.x)
				textSquashRatio = (max.x - min.x) / textSize.x - 0.1f;
		
			auto textX = min.x + ((max.x - min.x) - (textSize.x * textSquashRatio)) / 2.0f;
			auto textY = min.y + ((max.y - min.y) - textSize.y) / 2.0f;
		
			SetGradient(
				{ textX, textY },
				{ textX + textSize.x, textY + textSize.y },
				IM_COL32(192, 255, 0, 255),
				IM_COL32(128, 170, 0, 255)
			);
		
			SetScale({ textSquashRatio, 1.0f });
			SetOrigin({ textX, textY });
		
			DrawTextWithOutline(
				g_newRodinFont,
				size,
				{ textX, textY },
				IM_COL32(255, 255, 255, 255 * alpha),
				valueText.data(),
				4,
				IM_COL32(0, 0, 0, 255 * alpha)
			);
		
			SetScale({ 1.0f, 1.0f });
			SetOrigin({ 0.0f, 0.0f });
		
			ResetGradient();
		}
	}

	void DrawAppendButton(int32_t rowIndex, float yOffset) {
		auto drawList = ImGui::GetBackgroundDrawList();
		auto clipRectMin = drawList->GetClipRectMin();
		auto clipRectMax = drawList->GetClipRectMax();
		auto fadedOut = false;
		auto alpha = fadedOut ? 0.5f : 1.0f;
		auto textColour = IM_COL32(255, 255, 255, 255 * alpha);
		
		// Right side
		auto gridSize = Scale(GRID_SIZE);
		auto optionHeight = gridSize * 5.5f;
		auto optionPadding = gridSize * 0.5f;
		ImVec2 min = { clipRectMin.x, clipRectMin.y + (optionHeight + optionPadding) * rowIndex + yOffset };
		ImVec2 max = { clipRectMax.x, min.y + optionHeight };
	
		SetShaderModifier(IMGUI_SHADER_MODIFIER_SCANLINE_BUTTON);

		int rb = (selectedRow == rowIndex) ? 130 : 0;
	
		drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 130, rb, 223 * alpha), IM_COL32(rb, 130, rb, 178 * alpha), IM_COL32(rb, 130, rb, 223 * alpha), IM_COL32(rb, 130, rb, 178 * alpha));
		drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 0, rb, 13 * alpha), IM_COL32(rb, 0, rb, 0), IM_COL32(rb, 0, rb, 55 * alpha), IM_COL32(rb, 0, rb, 6 * alpha));
		drawList->AddRectFilledMultiColor(min, max, IM_COL32(rb, 130, rb, 13 * alpha), IM_COL32(rb, 130, rb, 111 * alpha), IM_COL32(rb, 130, rb, 0), IM_COL32(rb, 130, rb, 55 * alpha));
	
		SetShaderModifier(IMGUI_SHADER_MODIFIER_NONE);
		
		std::string valueText = "NEW CONNECTION";
	
		auto size = Scale(24.0f);
		auto textSize = g_newRodinFont->CalcTextSizeA(size, FLT_MAX, 0.0f, valueText.data());
	
		auto textSquashRatio = 1.0f;
	
		if (textSize.x > max.x - min.x)
			textSquashRatio = (max.x - min.x) / textSize.x - 0.1f;
	
		auto textX = min.x + ((max.x - min.x) - (textSize.x * textSquashRatio)) / 2.0f;
		auto textY = min.y + ((max.y - min.y) - textSize.y) / 2.0f;
	
		SetGradient(
			{ textX, textY },
			{ textX + textSize.x, textY + textSize.y },
			IM_COL32(192, 255, 0, 255),
			IM_COL32(128, 170, 0, 255)
		);
	
		SetScale({ textSquashRatio, 1.0f });
		SetOrigin({ textX, textY });
	
		DrawTextWithOutline(
			g_newRodinFont,
			size,
			{ textX, textY },
			IM_COL32(255, 255, 255, 255 * alpha),
			valueText.data(),
			4,
			IM_COL32(0, 0, 0, 255 * alpha)
		);
	
		SetScale({ 1.0f, 1.0f });
		SetOrigin({ 0.0f, 0.0f });
		
		ResetGradient();
	}

	static void DrawConfigOptions() {
		auto drawList = ImGui::GetBackgroundDrawList();
		auto clipRectMin = drawList->GetClipRectMin();
		auto clipRectMax = drawList->GetClipRectMax();
	
		drawList->PushClipRect({ clipRectMin.x, clipRectMin.y }, { clipRectMax.x, clipRectMax.y - Scale(5.0f) });
	
		float gridSize = Scale(GRID_SIZE);
		float optionHeightWithPadding = gridSize * 6.0f;
		float yOffset = -g_firstVisibleRowIndex * optionHeightWithPadding;
	
		int32_t rowCount = 0;

		ConnectMenu::curConnect = selectedRow-rowCount;
		for (auto connect : ConnectMenu::connectInfos) {
	  		DrawConfigOption(rowCount++, yOffset, connect);
		}
		DrawAppendButton(rowCount++, yOffset);
		
		visibleRowCount = int32_t(floor((clipRectMax.y - clipRectMin.y) / optionHeightWithPadding));
	
		drawList->PopClipRect();
	
		// Draw scroll bar
		if (rowCount > visibleRowCount) {
			float totalHeight = (clipRectMax.y - clipRectMin.y) - Scale(2.0f);
			float heightRatio = float(visibleRowCount) / float(rowCount);
	
			float offsetRatio = float(g_firstVisibleRowIndex) / float(rowCount);
			offsetRatio = Lerp(g_prevOffsetRatio, offsetRatio, 1.0f - exp(-16.0f * ImGui::GetIO().DeltaTime));
			g_prevOffsetRatio = offsetRatio;
	
			float minY = offsetRatio * totalHeight + clipRectMin.y;
	
			drawList->AddRectFilled(
				{ clipRectMax.x, minY },
				{ clipRectMax.x + gridSize - Scale(1.0f), minY + totalHeight * heightRatio},
				IM_COL32(0, 128, 0, 255)
			);
		}
	}

	void ConnectMenu::Init() {
		g_seuratFont = ImFontAtlasSnapshot::GetFont("FOT-SeuratPro-M.otf");
		g_dfsogeistdFont = ImFontAtlasSnapshot::GetFont("DFSoGeiStd-W7.otf");
		g_newRodinFont = ImFontAtlasSnapshot::GetFont("FOT-NewRodinPro-DB.otf");
	}
	
	void ConnectMenu::Draw() {
		if (!visible) return;
		
		auto drawList = ImGui::GetBackgroundDrawList();
		auto& res = ImGui::GetIO().DisplaySize;

		float settingsGridCount = floor(Lerp(SETTINGS_NARROW_GRID_COUNT, SETTINGS_WIDE_GRID_COUNT, g_aspectRatioNarrowScale));
		float paddingGridCount = Lerp(PADDING_NARROW_GRID_COUNT, PADDING_WIDE_GRID_COUNT, g_aspectRatioNarrowScale);
		float infoGridCount = floor(Lerp(INFO_NARROW_GRID_COUNT, INFO_WIDE_GRID_COUNT, g_aspectRatioNarrowScale));
		float totalGridCount = settingsGridCount + paddingGridCount + infoGridCount;
		float minX = round(g_aspectRatioOffsetX + Scale((1280.0f - (GRID_SIZE * totalGridCount)) / 2.0f));
		float maxX = res.x - minX;
		float minY = round(g_aspectRatioOffsetY + Scale(CONTAINER_POS_Y));
		float maxY = round(g_aspectRatioOffsetY + Scale((720.0f - CONTAINER_POS_Y + 1.0f)));

		DrawTitle();
		DrawScanlineBars();
		SetProceduralOrigin({minX, minY});
		if (g_lockedOnOption) DrawInfoPanel({ maxX - Scale(infoGridCount * GRID_SIZE) - 1.0f, minY }, { maxX - 1.0f, maxY });
		DrawContainer({ minX, minY }, { minX + Scale(settingsGridCount * GRID_SIZE), maxY }, g_appearTime, true);
		DrawConfigOptions();
		ResetProceduralOrigin();
		drawList->PopClipRect();
	}

	void ConnectMenu::HandleInput() {
		if (ConnectMenu::curConnect == -1) return;
		if (!visible) return;
		if (g_lockedOnOption) {
			bool infoMode;
			if (selectedButton == 2 && selectedRow != ConnectMenu::connectInfos.size()) infoMode = false;
			else infoMode = true;
			auto inputState = SWA::CInputState::GetInstance();
			std::vector<std::string> btnNames;
			ConnectInfo& connect = ConnectMenu::connectInfos[ConnectMenu::curConnect];
			if (infoMode) {
				btnNames = {connect.info, connect.ipport, connect.slot, connect.password};
				auto btnText = btnNames[selectedSub];
				if (!subLockedOn && (inputState->GetPadState().IsTapped(SWA::eKeyState_A) || (*inputText == '\n')) && !takenAction) {
					takenAction = true;
					subLockedOn = true;
					Game_PlaySound("sys_worldmap_decide");
					SDL_StartTextInput();
					memset(inputText, 0, sizeof(inputText));
				}
				if (subLockedOn) {
					if ((inputState->GetPadState().IsTapped(SWA::eKeyState_B) && !(*inputText) && !takenAction) || *inputText == '\n') {
						takenAction = true;
						subLockedOn = false;
						Game_PlaySound("sys_worldmap_cansel");
						SDL_StopTextInput();
						ConnectMenu::SaveConnect();
					}
					if (*inputText >= ' ') btnText += inputText;
					if (*inputText == '\r' && btnText.size()) btnText.pop_back();
					switch (selectedSub) {
						case 0: connect.info = btnText; break;
						case 1: connect.ipport = btnText; break;
						case 2: connect.slot = btnText; break;
						case 3: connect.password = btnText; break;
						default: break;
					}
					memset(inputText, 0, sizeof(inputText));
				}
			} else {
				btnNames = {"NO", "YES"};
				if (inputState->GetPadState().IsTapped(SWA::eKeyState_A) && !takenAction) {
					takenAction = true;
					g_lockedOnOption = false;
					if (selectedSub) {
						Game_PlaySound("sys_worldmap_finaldecide");
						std::filesystem::remove_all(connect.manifest.parent_path());
						ConnectMenu::connectInfos.erase(ConnectMenu::connectInfos.begin()+ConnectMenu::curConnect);
					} else {
						Game_PlaySound("sys_worldmap_cansel");
					}
				}
			}
			
			bool upIsHeld = (inputState->GetPadState().IsDown(SWA::eKeyState_DpadUp) || inputState->GetPadState().LeftStickVertical > 0.5f);
			bool downIsHeld = (inputState->GetPadState().IsDown(SWA::eKeyState_DpadDown) || inputState->GetPadState().LeftStickVertical < -0.5f);
			if (upIsHeld && !g_upWasHeld && !subLockedOn) {
				selectedSub -= 1;
				Game_PlaySound("sys_worldmap_cursor");
			}
			if (downIsHeld && !g_downWasHeld && !subLockedOn) {
				selectedSub += 1;
				Game_PlaySound("sys_worldmap_cursor");
			}
			if (selectedSub < 0) selectedSub = btnNames.size()-1;
			if (selectedSub >= btnNames.size()) selectedSub = 0;
		}
		int rowCount = 0;
		for (int i = 0; i < connectInfos.size(); i++) {
			if (SWAAP::ConnectMenu::curConnect == rowCount) {
				auto inputState = SWA::CInputState::GetInstance();
				if (!g_lockedOnOption) {
					if (inputState->GetPadState().IsDown(SWA::eKeyState_DpadLeft) || inputState->GetPadState().LeftStickHorizontal < -0.5) {
						if (!g_leftWasHeld) {
							selectedButton -= 1;
							Game_PlaySound("sys_worldmap_cursor");
						}
						g_leftWasHeld = true;
					} else g_leftWasHeld = false;
					if (inputState->GetPadState().IsDown(SWA::eKeyState_DpadRight) || inputState->GetPadState().LeftStickHorizontal > 0.5) {
						if (!g_rightWasHeld) {
							selectedButton += 1;
							Game_PlaySound("sys_worldmap_cursor");
						}
						g_rightWasHeld = true;
					} else g_rightWasHeld = false;
					
					if (selectedButton < 0) selectedButton = 2;
					if (selectedButton >= 3) selectedButton = 0;
					if (inputState->GetPadState().IsTapped(SWA::eKeyState_A) && !takenAction && (ImGui::GetTime()-g_appearTime) > 0.5) {
						takenAction = true;
						if (selectedButton == 0) {
							ArchipelagoManager::ConnectToArchipelago();
							ConnectMenu::Close();
						} else {
							g_lockedOnOption = true;
							selectedSub = 0;
							g_lockedOnTime = ImGui::GetTime();
						}
						Game_PlaySound("sys_worldmap_decide");
					}
				} else {
					if (inputState->GetPadState().IsTapped(SWA::eKeyState_B) && !subLockedOn && !takenAction) {
						takenAction = true;
						g_lockedOnOption = false;
						g_lockedOnTime = ImGui::GetTime();
						Game_PlaySound("sys_worldmap_cansel");
					}
				}
			}
			rowCount += 1;
		}
		auto& padState = SWA::CInputState::GetInstance()->GetPadState();
		if (padState.IsTapped(SWA::eKeyState_A) && selectedRow == rowCount && !takenAction) {
			takenAction = true;
			Game_PlaySound("sys_worldmap_decide");
			ConnectInfo connect{};
			connect.ipport = "localhost:38281";
			connect.slot = "Player1";
			connect.info = "New AP Slot";
			connect.manifest = GetGamePath() / "SWAAP/Rooms" / std::format<time_t>("{0}", time(NULL)) / "room.ini";
			connect.playerID = -1;
			connect.roomID = "";
			connect.locations = {};
			ConnectMenu::connectInfos.push_back(connect);

			selectedButton = 1;
			g_lockedOnOption = true;
			std::filesystem::create_directories(connect.manifest.parent_path());
			ConnectMenu::SaveConnect();
		}
		rowCount += 1;
		
		auto inputState = SWA::CInputState::GetInstance();
	
		bool upIsHeld = (inputState->GetPadState().IsDown(SWA::eKeyState_DpadUp) || inputState->GetPadState().LeftStickVertical > 0.5f);
		bool downIsHeld = (inputState->GetPadState().IsDown(SWA::eKeyState_DpadDown) || inputState->GetPadState().LeftStickVertical < -0.5f);
	
		bool scrollUp = !g_upWasHeld && upIsHeld && !g_lockedOnOption;
		bool scrollDown = !g_downWasHeld && downIsHeld && !g_lockedOnOption;

		g_upWasHeld = upIsHeld;
		g_downWasHeld = downIsHeld;

		upIsHeld = upIsHeld && !g_lockedOnOption;
		downIsHeld = downIsHeld && !g_lockedOnOption;
	
		int32_t prevSelectedRowIndex = selectedRow;
	
		auto time = ImGui::GetTime();
		auto fastScroll = (time - g_lastTappedTime) > 0.6;
		auto fastScrollSpeed = 1.0 / 3.5;
		auto fastScrollEncounteredEdge = false;
		static auto fastScrollSpeedUp = false;
	
		if (scrollUp || scrollDown) g_lastTappedTime = time;
		if (!upIsHeld && !downIsHeld) fastScrollSpeedUp = false;
		if (fastScrollSpeedUp) fastScrollSpeed /= 2;
		
		if (fastScroll) {
			if ((time - g_lastIncrementTime) < fastScrollSpeed) {
				fastScroll = false;
			} else {
				g_lastIncrementTime = time;
	
				scrollUp = upIsHeld;
				scrollDown = downIsHeld;
			}
		}
	
		if (scrollUp) {
			--selectedRow;
	
			if (selectedRow < 0) {
				selectedRow = fastScroll ? 0 : rowCount - 1;
				fastScrollEncounteredEdge = fastScroll;
				fastScrollSpeedUp = false;
			}
		} else if (scrollDown) {
			++selectedRow;

			if (selectedRow >= rowCount) {
				selectedRow = fastScroll ? rowCount - 1 : 0;
				fastScrollEncounteredEdge = fastScroll;
				fastScrollSpeedUp = false;
			}
		}
	
		if ((scrollUp || scrollDown) && !fastScrollEncounteredEdge) {
			g_rowSelectionTime = time;
			g_prevSelectedRowIndex = prevSelectedRowIndex;
			Game_PlaySound("sys_worldmap_cursor");
		}
	
		bool disableMoveAnimation = false;
	
		if (g_firstVisibleRowIndex > selectedRow) {
			g_firstVisibleRowIndex = selectedRow;
			disableMoveAnimation = true;
	
			if (selectedRow > 0)
				fastScrollSpeedUp = true;
		}
	
		if (g_firstVisibleRowIndex + visibleRowCount - 1 < selectedRow) {
			g_firstVisibleRowIndex = std::max(0, selectedRow - visibleRowCount + 1);
			disableMoveAnimation = true;
	
			if (selectedRow < rowCount - 1) fastScrollSpeedUp = true;
		}
	
		if (disableMoveAnimation) g_prevSelectedRowIndex = selectedRow;
		takenAction = false;
	}
	
	void ConnectMenu::Open() {
		visible = true;
		takenAction = true;
		g_titleAnimBegin = true;
		selectedButton = 0;
		selectedRow = 0;
		g_appearTime = ImGui::GetTime();

		auto roomsRoot = GetGamePath() / "SWAAP/Rooms";
		connectInfos.clear();
		for (auto dir : std::filesystem::directory_iterator{roomsRoot}) {
			if (!dir.is_directory()) continue;
			auto ini = IniFile();
			auto path = dir.path() / "room.ini";

			ConnectInfo connect{};
			connect.manifest = path;
			
			if (!ini.read(path)) continue;
		
			connect.roomID = ini.getString("Room", "room", "");
			connect.playerID = ini.get<int>("Room", "player", 0);
			connect.info = ini.getString("Room", "info", "");
			connect.ipport = ini.getString("Connect", "ipport", "");
			connect.slot = ini.getString("Connect", "slot", "");
			connect.password = ini.getString("Connect", "password", "");

			int locCount = ini.get<int>("Locations", "count", 0);
			for (int i = 0; i < locCount; i++) {
				char buf[256] = {0};
				snprintf(buf, 256, "loc%i", i);
				connect.locations.insert(ini.get<int64_t>("Locations", buf, 0));
			}

			connectInfos.push_back(connect);
		}

		if (curConnect < 0) curConnect = 0;
		if (curConnect >= connectInfos.size()) curConnect = connectInfos.size()-1;
	}
	
	void ConnectMenu::Close() {
		visible = false;
		g_appearTime = ImGui::GetTime();
	}
	bool ConnectMenu::CanClose() {
		return !g_lockedOnOption && !takenAction;
	}

	void ConnectMenu::SaveConnect() {
		if (connectInfos.size() == 0 || curConnect == -1) return;
		auto connect = connectInfos[curConnect];
		std::ofstream manifest(connect.manifest);
		std::string newIni = "";
		newIni += "[Room]\n";
		newIni += std::format<std::string>("room=\"{0}\"\n", connect.roomID.c_str());
		newIni += std::format<int64_t>("player={0}\n", connect.playerID);
		newIni += std::format<std::string>("info=\"{0}\"\n", connect.info.c_str());
		newIni += "\n[Connect]\n";
		newIni += std::format<std::string>("ipport=\"{0}\"\n", connect.ipport.c_str());
		newIni += std::format<std::string>("slot=\"{0}\"\n", connect.slot.c_str());
		newIni += std::format<std::string>("password=\"{0}\"\n", connect.password.c_str());
		newIni += "\n[Locations]\n";
		newIni += std::format<int>("count={0}\n", connect.locations.size());
		int i = 0;
		for (auto loc : connect.locations) {
			newIni += std::format<int64_t, int>("loc{0}={1}\n", i, loc);
			i++;
		}
		manifest.write(newIni.c_str(), newIni.size());
		manifest.close();
	}

	class ConnectMenuListener : public ISDLEventListener {
		public:
		ConnectMenuListener() {
			GetEventListeners().emplace_back(this);
		}
	
		bool OnSDLEvent(SDL_Event* event) override {
			switch (event->type) {
				case SDL_TEXTINPUT:
					memcpy(inputText, event->text.text, sizeof(inputText));
					return true;
				case SDL_KEYDOWN:
					if (event->key.keysym.sym == SDLK_BACKSPACE) {inputText[0] = '\r'; return true;}
					if (event->key.keysym.sym == SDLK_RETURN) {inputText[0] = '\n'; return true;}
			}
			return false;
		}
	};
	static auto listener = new ConnectMenuListener();
}
