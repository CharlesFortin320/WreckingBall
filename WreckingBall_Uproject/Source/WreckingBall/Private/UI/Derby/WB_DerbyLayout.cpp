#include "UI/Derby/WB_DerbyLayout.h"

#include "Engine/Texture2D.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_DerbyLayout)

FVector2D UWB_DerbyLayout::GetMirroredPosition(FVector2D Position, FVector2D Size) const
{
	return FVector2D(FrameSize.X - Position.X - Size.X, Position.Y);
}

FVector2D UWB_DerbyLayout::GetBustPosition(int32 Index, bool bRightSide) const
{
	const FVector2D Left = BustPosition + FVector2D(BustSpacing * Index, 0.0);
	return bRightSide ? GetMirroredPosition(Left, BustSize) : Left;
}

void UWB_DerbyLayout::GetShapeLayout(const FWB_DerbyShape& Shape, bool bRightSide, FVector2D& OutPosition, FVector2D& OutSize, FLinearColor& OutTrapEdges, FLinearColor& OutTrapSlopes) const
{
	OutPosition = bRightSide ? GetMirroredPosition(Shape.BoxPosition, Shape.BoxSize) : Shape.BoxPosition;
	OutSize = Shape.BoxSize;

	const FVector2D TopLeft = Shape.TopLeft - Shape.BoxPosition;
	const double RightX = Shape.TopRight.X - Shape.BoxPosition.X;
	const double BottomY = Shape.BottomLeft.Y - Shape.BoxPosition.Y;
	OutTrapEdges = FLinearColor(TopLeft.X, RightX, TopLeft.Y, BottomY);

	const double Height = FMath::Max(BottomY - TopLeft.Y, 1.0);
	OutTrapSlopes = FLinearColor((Shape.BottomLeft.X - Shape.TopLeft.X) / Height, (Shape.BottomRight.X - Shape.TopRight.X) / Height, 0.f, 0.f);
}
