#include "AltSave.h"
#include "Kismet/GameplayStatics.h"
const TArray<FAltPart>& AltParts()
{
	static const TArray<FAltPart> P = { { "Cells", TEXT("High-density cells"), TEXT("+35% battery"), 1500 }, { "Motor", TEXT("Uprated motor"), TEXT("+25% thrust"), 2500 }, { "Antenna", TEXT("Long-range antenna"), TEXT("+40% radio range"), 2000 }, { "Spar", TEXT("Reinforced wing spar"), TEXT("Half the scrape damage"), 3000 }, { "Heater", TEXT("Battery heater"), TEXT("Cold costs half as much"), 1200 } };
	return P;
}
UAltSave* UAltSave::Load(const FString& Slot) { UAltSave* S = Cast<UAltSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0)); return S ? S : NewObject<UAltSave>(); }
void UAltSave::Store(const FString& Slot) { UGameplayStatics::SaveGameToSlot(this, Slot, 0); }
bool UAltSave::Record(FName M, float T, int32 Sc)
{
	Points += Sc; int32& B = BestScore.FindOrAdd(M); B = FMath::Max(B, Sc);
	float* Old = BestTime.Find(M); if (Old && *Old <= T) return false; BestTime.Add(M, T); return true;
}
bool UAltSave::Buy(FName Id) { for (const FAltPart& P : AltParts()) if (P.Id == Id && !Has(Id) && Points >= P.Cost) { Points -= P.Cost; Parts.Add(Id); return true; } return false; }
