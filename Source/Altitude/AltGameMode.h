#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AltMission.h"
#include "AltPlanet.h"
#include "AltUi.h"
#include "AltWeather.h"
#include "AltGameMode.generated.h"
class AAltDrone; class AAltArms; class AAltAudio; class UAltSave; class SAltMenu; class ACameraActor;
enum class EAltPage : uint8;
enum class EAltState : uint8 { Menu, Flying, Paused, Lost, Result };

UCLASS()
class ALTITUDE_API AAltGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AAltGameMode();
	virtual void StartPlay() override; virtual void Tick(float Dt) override; virtual void EndPlay(const EEndPlayReason::Type R) override;
	bool Key(const FKey& K, bool bRepeat); void GoBack(); bool bPadLast = false; // keys the game takes before any menu or window can; and whether the last input was a gamepad
	void ShowMenu(); void StartMission(EAltMission M); void Restart(); void Pause(bool bOn); void SetWeather(EAltWeather W); void SetQuality(int32 Q); void OpenPage(EAltPage P); bool Listening(const FKey& K);
	// settings: Keep writes them to disk, except in tests, which never touch the player's own file
	void Keep(); void ApplyScreen(); void ApplySound(); void ResetSettings(); FString SizeName() const; void NextSize(int32 By); bool FullScreen() const; void SetFullScreen(bool bOn); FAltFilm Film; float SinceStart = 0;
	UPROPERTY() TObjectPtr<AAltDrone> Drone; UPROPERTY() TObjectPtr<AAltDirector> Director; UPROPERTY() TObjectPtr<AAltMission> Mission; UPROPERTY() TObjectPtr<AAltWeather> Sky; UPROPERTY() TObjectPtr<AAltAudio> Audio; UPROPERTY() TObjectPtr<UAltSave> Save; UPROPERTY() TObjectPtr<AAltArms> Arms;
	EAltState State = EAltState::Menu, PausedFrom = EAltState::Flying; EAltMission Mission_ = EAltMission::FreeFlight; EAltWeather Weather_ = EAltWeather::Clear;
	bool bWon = false, bRecord = false; float LastTime = 0; int32 LastPoints = 0;
private:
	UFUNCTION() void Crashed(float Speed);
	void Wreck(); void ClearWreck(); UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> WreckBits; UPROPERTY() TObjectPtr<class UNiagaraComponent> Smoke;
	void Swap(bool bGun, bool bByHand); void RunGuns(float Dt); void RunZone(float Dt); void RunRuins(float Dt); FVector InRuins(double X, double Y, double Z) const; bool Follow(const TArray<FVector>& Way, int32& At, double Near = 3); void Raid(float Dt); FTransform FortStart(double Away, double Up, bool bRaid = false) const; const class AAltFort* NearFort() const; int32 Smashed() const; bool bInside = false;
	void Finish(bool bWin); void Menu(int32 Page); void CloseMenu(); void Fit();
	void RunTest(float Dt); void RunViews(float Dt); void RunFlow(float Dt); void RunKeys(float Dt); void RunSink(float Dt); void RunFilm(float Dt); void RunPics(float Dt); struct FAltTry; TArray<FAltTry> Tries() const; bool Worked(const FAltTry& T, FString& Saw) const; void Autopilot(const FVector& ToM, double Throttle); void Shot(const FString& Name); void Say(const FString& What);
	TArray<TArray<double>> Views; UPROPERTY() TObjectPtr<ACameraActor> Eye; TSharedPtr<SAltMenu> Shown; TSharedPtr<class IInputProcessor> Front;
	void KeepPace(float Dt); float Finest() const; void Fade(float Seconds); void TendMenu(); void RunUi(float Dt); void RunMenus(float Dt); void RunLoop(float Dt); void RunWindow(float Dt); void RunSound(float Dt); void RunClip(float Dt); float Drawn = 72, GpuMs = 0, PaceClock = 0; double DrawnSum = 0; int32 DrawnN = 0;
	FTransform Start; FString Test; float Clock = 0, SinceCrash = -1; int32 Stage = 0; TArray<float> Frames;
};
