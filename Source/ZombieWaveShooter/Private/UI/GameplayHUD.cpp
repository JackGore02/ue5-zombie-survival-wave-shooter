// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/GameplayHUD.h"
#include "Blueprint/UserWidget.h"

AGameplayHUD::AGameplayHUD()
{
	
}

void AGameplayHUD::BeginPlay()
{
	Super::BeginPlay();

	CreateAndAddWidgets();
}

void AGameplayHUD::CreateAndAddWidgets()
{
    // Create main HUD widget
    if (HUDWidgetClass)
    {
        HUDWidget = CreateWidget<UUserWidget>(GetWorld(), HUDWidgetClass);
        if (HUDWidget)
        {
            HUDWidget->AddToViewport();
        }
    }

    // Create crosshair if enabled
    if (bShowCrosshair && CrosshairWidgetClass)
    {
        CrosshairWidget = CreateWidget<UUserWidget>(GetWorld(), CrosshairWidgetClass);
        if (CrosshairWidget)
        {
            CrosshairWidget->AddToViewport();
        }
    }
}