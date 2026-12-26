#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "InputCoreTypes.h"
#include "AltSave.generated.h"

// Best results, points and unlocked parts, kept on this computer only.
UCLASS()
class ALTITUDE_API UAltSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() TMap<FName, float> BestTime;
	UPROPERTY() TMap<FName, int32> BestScore;
	UPROPERTY() TArray<FName> Parts;
	UPROPERTY() int32 Points = 0;
	UPROPERTY() int32 Quality = 1; // Medium holds 60 fps at 1080p on the owner's Mac; High dips under it
	UPROPERTY() bool bAssisted = true;
	UPROPERTY() int32 Craft = 0; // for free flight: 0 delta wing, 1 gun drone
	UPROPERTY() TMap<FName, FKey> Keys; // only what the player changed, by control
	UPROPERTY() TMap<FName, FKey> Pads;
	UPROPERTY() float MouseSense = 1; // 0.2 to 2
	UPROPERTY() float PadSense = 1;
	UPROPERTY() bool bInvertPitch = false;
	UPROPERTY() bool bHints = true; // the keys at the bottom of the screen in flight
	UPROPERTY() bool bMotion = true; // the film behind the menu
	UPROPERTY() bool bVSync = true;
	UPROPERTY() int32 FpsLimit = 0; // 0 is no limit
	UPROPERTY() int32 PictureRows = 0; // how finely the 3D picture is drawn in full screen, in rows; 0 is all of them
	UPROPERTY() float VolMaster = 1;
	UPROPERTY() float VolMusic = 0.7f;
	UPROPERTY() float VolFx = 1;
	UPROPERTY() float VolVoice = 1;
	static UAltSave* Load(const FString& Slot = TEXT("Altitude"));
	void Store(const FString& Slot = TEXT("Altitude"));
	bool Record(FName Mission, float Seconds, int32 Score); // true when it beats the old time
	bool Has(FName Part) const { return Parts.Contains(Part); }
	bool Buy(FName Part);
};
struct FAltPart { FName Id; const TCHAR* Name; const TCHAR* What; int32 Cost; };
ALTITUDE_API const TArray<FAltPart>& AltParts();
