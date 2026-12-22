// Lager modellene mens spillet kjører: avrundede bokser og dreide former, med myke kanter.
#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

namespace former
{
/** Boks med avrundede kanter. Bunnen står på null. */
UStaticMesh* Boks(UObject* Eier, const FVector3f& Storrelse, float Radius);

/** Dreier en profil rundt høydeaksen. X er radius og Y er høyde, nedenfra og opp. */
UStaticMesh* Dreid(UObject* Eier, const TArray<FVector2f>& Profil, int32 Sider = 32, bool bInnvendig = false);

UStaticMesh* Kule(UObject* Eier, float Radius, int32 Sider = 28, bool bInnvendig = false);

/** Stående sylinder med lett avrundede kanter. */
UStaticMesh* Sylinder(UObject* Eier, float Radius, float Hoyde, float Kant = 1.0f);
}
