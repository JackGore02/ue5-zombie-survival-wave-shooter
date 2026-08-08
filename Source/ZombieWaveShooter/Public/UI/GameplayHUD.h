// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameplayHUD.generated.h"

UCLASS()
class ZOMBIEWAVESHOOTER_API AGameplayHUD : public AHUD
{
	GENERATED_BODY()

public:
	AGameplayHUD();

protected:
	virtual void BeginPlay() override;

	// Widget Classes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|UI|Widgets", meta = (ToolTip = "Main HUD widget blueprint class"))
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|UI|Widgets", meta = (ToolTip = "Crosshair widget blueprint class"))
	TSubclassOf<UUserWidget> CrosshairWidgetClass;

	// Widget Instances
	UPROPERTY()
	UUserWidget* HUDWidget = nullptr;

	UPROPERTY()
	UUserWidget* CrosshairWidget = nullptr;

	// State Flags
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|UI|State")
	bool bShowCrosshair = true;

	// Helper Functions
	void CreateAndAddWidgets();
};
