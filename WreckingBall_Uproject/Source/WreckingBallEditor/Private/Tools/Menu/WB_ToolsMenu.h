// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

/**
 * WB Tools menu of the editor main menu bar, next to Help (devis wb-tools), and the tabs of its built-in tools, both read from FWB_ToolRegistry.
 * Extra entries come from DA_WBToolsMenu (Project Settings > Editor > WB Tools).
 */
class FWB_ToolsMenu
{
public:
	static void Register();
	static void Unregister();
};
