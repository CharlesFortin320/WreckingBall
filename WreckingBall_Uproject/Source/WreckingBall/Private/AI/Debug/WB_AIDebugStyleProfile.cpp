#include "AI/Debug/WB_AIDebugStyleProfile.h"

TMap<EWB_AIDebugLayer, FWB_AIDebugLayerStyle> UWB_AIDebugStyleProfile::MakeDefaultLayerStyles()
{
	auto Make = [](FColor Clear, FColor Blocked, float HeightOffset, float Thickness, float MarkSize)
	{
		FWB_AIDebugLayerStyle Style;
		Style.Clear = FLinearColor(Clear);
		Style.Blocked = FLinearColor(Blocked);
		Style.HeightOffset = HeightOffset;
		Style.Thickness = Thickness;
		Style.MarkSize = MarkSize;
		return Style;
	};
	// Each layer has its own colors and height: the measures often start from the same point (the bot, the ball).
	TMap<EWB_AIDebugLayer, FWB_AIDebugLayerStyle> Styles;
	Styles.Add(EWB_AIDebugLayer::GoalGrid, Make(FColor(0x7E, 0xE2, 0xA8), FColor(0xF8, 0x71, 0x71), 0.f, 1.f, 20.f));
	Styles.Add(EWB_AIDebugLayer::ShotLines, Make(FColor(0x34, 0xD3, 0x99), FColor(0xEF, 0x44, 0x44), 10.f, 2.f, 20.f));
	Styles.Add(EWB_AIDebugLayer::WallFan, Make(FColor(0x60, 0xA5, 0xFA), FColor(0xF9, 0x73, 0x16), 60.f, 2.f, 20.f));
	Styles.Add(EWB_AIDebugLayer::PathVsWall, Make(FColor(0x7F, 0xB2, 0xFF), FColor(0xF5, 0xC5, 0x24), 20.f, 2.f, 20.f));
	Styles.Add(EWB_AIDebugLayer::PassLine, Make(FColor(0x22, 0xD3, 0xEE), FColor(0xF8, 0x71, 0x71), 30.f, 3.f, 30.f));
	Styles.Add(EWB_AIDebugLayer::MarkTarget, Make(FColor(0xA7, 0x8B, 0xFA), FColor(0xA7, 0x8B, 0xFA), 90.f, 3.f, 70.f));
	Styles.Add(EWB_AIDebugLayer::UnbreakableWalls, Make(FColor(0xF8, 0x71, 0x71), FColor(0xF8, 0x71, 0x71), 0.f, 3.f, 20.f));
	Styles.Add(EWB_AIDebugLayer::Tokens, Make(FColor(0xF5, 0xC5, 0x24), FColor(0xF5, 0xC5, 0x24), 0.f, 4.f, 190.f));
	Styles.Add(EWB_AIDebugLayer::Destination, Make(FColor(0xE5, 0xE7, 0xEB), FColor(0xFF, 0xFF, 0xFF), 5.f, 2.f, 35.f));
	Styles.Add(EWB_AIDebugLayer::Perception, Make(FColor(0xFB, 0xBF, 0x24), FColor(0xF4, 0x72, 0xB6), 70.f, 1.f, 120.f));
	return Styles;
}
