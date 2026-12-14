// Copyright Epic Games, Inc. All Rights Reserved.

#include "MageVsZombiesGameMode.h"
#include "Combat/MageHUD.h"

AMageVsZombiesGameMode::AMageVsZombiesGameMode()
{
	HUDClass = AMageHUD::StaticClass();
}
