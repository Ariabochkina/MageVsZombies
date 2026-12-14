#pragma once

#include "GameFramework/HUD.h"
#include "MageHUD.generated.h"

UCLASS()
class AMageHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
