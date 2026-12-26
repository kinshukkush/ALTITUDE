#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltAudio.generated.h"
class AAltDrone; class AAltDirector; class UAudioComponent; class USoundBase;
// Engine pitch follows the throttle, wind follows airspeed, a falling moon rumbles from where it is, and distant impacts arrive late.
UCLASS()
class ALTITUDE_API AAltAudio : public AActor
{
	GENERATED_BODY()
public:
	AAltAudio(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	void Bind(AAltDrone* D, AAltDirector* R) { Drone = D; Director = R; }
	void Play(const TCHAR* Name, float Volume = 1, float Pitch = 1);
	void Voice(const TCHAR* Name, float Every = 6);
	USoundBase* Find(const TCHAR* N);
	bool bQuiet = true;
	void Ui(const TCHAR* Name, float Volume = 1);                        // menu sounds, heard while the game is paused too
	void Menu(bool bOn, bool bFilm);                                     // the music, and the far-off sound of the film
	static void Levels(const UObject* W, const class UAltSave& S); static float Fx, Speech, Song; // the player's volumes
	static bool bNotes; static double NotesFrom; static void Note(const UObject* W, const TCHAR* N, double V, double Late = 0); // while filming, write down what was heard and when
private:
	bool bRotor = false, bTube = false;
	UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Sounds; UPROPERTY() TObjectPtr<UAudioComponent> Engine; UPROPERTY() TObjectPtr<UAudioComponent> Wind; UPROPERTY() TObjectPtr<UAudioComponent> Rumble; UPROPERTY() TObjectPtr<UAudioComponent> Hiss; UPROPERTY() TObjectPtr<UAudioComponent> Music; UPROPERTY() TObjectPtr<UAudioComponent> Distant; bool bMusic = false, bDistant = false; UPROPERTY() TObjectPtr<class USoundAttenuation> Far;
	UPROPERTY() TObjectPtr<AAltDrone> Drone; UPROPERTY() TObjectPtr<AAltDirector> Director;
	TMap<FString, double> Said; float HeardImpact = -100; double TalkUntil = 0; double HurtBefore = 0; bool bWasCrashed = false;
};
