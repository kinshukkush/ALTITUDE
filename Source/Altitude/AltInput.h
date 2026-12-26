#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
class APlayerController; class UAltSave;

// Every control in the game, in one table. The drones, the menus and the key test all read it, so what the Controls page says is what the game does.
enum class EAltAct : uint8
{
	RollLeft, RollRight, NoseDown, NoseUp, RudderLeft, RudderRight, Faster, Slower, DropPod,
	Forward, Back, SlideLeft, SlideRight, Up, Down, AimLeft, AimRight, AimUp, AimDown, Fire, Rocket, Zoom,
	Camera, Assist, NightVision, Lamp, ChangeDrone, Hints, Restart, Pause, Skip, Count
};
enum class EAltFor : uint8 { Wing, Gun, Both };
struct FAltBind { FName Id; const TCHAR* Name; EAltFor For; FKey Key, Alt, Pad; }; // Key and Pad can be changed by the player; Alt is a fixed second key
struct FAltTuning { float Mouse = 1, Pad = 1; bool bInvertPitch = false; };

namespace AltInput
{
	ALTITUDE_API const TArray<FAltBind>& Defaults();
	ALTITUDE_API const FAltBind& Of(EAltAct A);
	ALTITUDE_API FAltTuning& Tuning();
	ALTITUDE_API void Load(const UAltSave* S); // the player's own keys over the usual ones
	ALTITUDE_API bool Rebind(EAltAct A, const FKey& K, UAltSave* S, FString& TakenFrom); // the control that had this key before takes the old one
	ALTITUDE_API void Reset(UAltSave* S);
	ALTITUDE_API bool Is(EAltAct A, const FKey& K);
	ALTITUDE_API bool Down(const APlayerController* PC, EAltAct A);
	ALTITUDE_API bool Hit(const APlayerController* PC, EAltAct A);
	inline double Pair(const APlayerController* PC, EAltAct Plus, EAltAct Minus) { return (Down(PC, Plus) ? 1.0 : 0.0) - (Down(PC, Minus) ? 1.0 : 0.0); }
	ALTITUDE_API double Stick(const APlayerController* PC, const FKey& Axis, double Fine); // dead zone and a softer middle
	ALTITUDE_API FString Label(const FKey& K);
	ALTITUDE_API void PlainClicks(bool bOn);
}
