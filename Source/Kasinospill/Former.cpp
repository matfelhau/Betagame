#include "Former.h"

#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
struct FNett
{
	TArray<FVector3f> Punkter, Normaler;
	TArray<int32> Hjorner; // tre per trekant

	int32 Punkt(const FVector3f& P, const FVector3f& N)
	{
		Normaler.Add(N);
		return Punkter.Add(P);
	}

	void Trekant(int32 A, int32 B, int32 C)
	{
		const FVector3f Flate = FVector3f::CrossProduct(Punkter[C] - Punkter[A], Punkter[B] - Punkter[A]);
		if (Flate.SizeSquared() < 1e-8f) return;
		// Snur trekanten hvis den peker feil vei i forhold til normalene
		if (FVector3f::DotProduct(Flate, Normaler[A] + Normaler[B] + Normaler[C]) < 0.0f) Swap(B, C);
		Hjorner.Append({A, B, C});
	}

	void Firkant(int32 A, int32 B, int32 C, int32 D)
	{
		Trekant(A, B, C);
		Trekant(A, C, D);
	}

	UStaticMesh* Lag(UObject* Eier) const
	{
		FMeshDescription Form;
		FStaticMeshAttributes Felt(Form);
		Felt.Register();
		TVertexAttributesRef<FVector3f> Steder = Felt.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Retninger = Felt.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector3f> Tangenter = Felt.GetVertexInstanceTangents();
		TVertexInstanceAttributesRef<float> Fortegn = Felt.GetVertexInstanceBinormalSigns();
		TVertexInstanceAttributesRef<FVector4f> Farger = Felt.GetVertexInstanceColors();

		const FPolygonGroupID Gruppe = Form.CreatePolygonGroup();
		Felt.GetPolygonGroupMaterialSlotNames()[Gruppe] = TEXT("Flate");
		TArray<FVertexInstanceID> Id;
		for (int32 I = 0; I < Punkter.Num(); ++I)
		{
			const FVertexID V = Form.CreateVertex();
			Steder[V] = Punkter[I];
			const FVertexInstanceID H = Form.CreateVertexInstance(V);
			FVector3f T, B;
			Normaler[I].FindBestAxisVectors(T, B);
			Retninger[H] = Normaler[I];
			Tangenter[H] = T;
			Fortegn[H] = 1.0f;
			Farger[H] = FVector4f(1.0f, 1.0f, 1.0f, 1.0f);
			Id.Add(H);
		}
		for (int32 I = 0; I < Hjorner.Num(); I += 3)
		{
			const FVertexInstanceID T[] = {Id[Hjorner[I]], Id[Hjorner[I + 1]], Id[Hjorner[I + 2]]};
			Form.CreateTriangle(Gruppe, MakeArrayView(T, 3));
		}

		UStaticMesh* M = NewObject<UStaticMesh>(Eier, NAME_None, RF_Transient);
		M->GetStaticMaterials().Add(FStaticMaterial(UMaterial::GetDefaultMaterial(MD_Surface), TEXT("Flate")));
		UStaticMesh::FBuildMeshDescriptionsParams Valg;
		Valg.bBuildSimpleCollision = false;
		Valg.bFastBuild = true; // det eneste som virker i ferdig pakket spill
		Valg.bMarkPackageDirty = false;
		Valg.bCommitMeshDescription = false;
		const TArray<const FMeshDescription*> Alle{&Form};
		M->BuildFromMeshDescriptions(Alle, Valg);
		return M;
	}
};
}

UStaticMesh* former::Boks(UObject* Eier, const FVector3f& Storrelse, float Radius)
{
	constexpr int32 Trinn = 4;
	const FVector3f H = Storrelse * 0.5f;
	const float R = FMath::Clamp(Radius, 0.01f, H.GetMin() * 0.999f);
	FNett N;
	// Punktene på hver side ligger tett i hjørnene, der boksen er rund
	const auto Langs = [R](float Halv, int32 I)
	{
		const bool bNed = I <= Trinn;
		const float Ut = R * FMath::Tan(UE_PI * 0.25f * static_cast<float>(bNed ? Trinn - I : I - Trinn - 1) / Trinn);
		return bNed ? -(Halv - R) - Ut : Halv - R + Ut;
	};
	constexpr int32 Antall = 2 * (Trinn + 1);
	for (int32 Akse = 0; Akse < 3; ++Akse) for (const float Side : {-1.0f, 1.0f})
	{
		const int32 A = (Akse + 1) % 3, B = (Akse + 2) % 3;
		const int32 Start = N.Punkter.Num();
		for (int32 I = 0; I < Antall; ++I) for (int32 J = 0; J < Antall; ++J)
		{
			FVector3f P;
			P[Akse] = Side * H[Akse];
			P[A] = Langs(H[A], I);
			P[B] = Langs(H[B], J);
			FVector3f Kjerne;
			for (int32 K = 0; K < 3; ++K) Kjerne[K] = FMath::Clamp(P[K], -(H[K] - R), H[K] - R);
			const FVector3f Ut = (P - Kjerne).GetSafeNormal();
			N.Punkt(Kjerne + Ut * R + FVector3f(0.0f, 0.0f, H.Z), Ut);
		}
		for (int32 I = 0; I + 1 < Antall; ++I) for (int32 J = 0; J + 1 < Antall; ++J)
		{
			const int32 K = Start + I * Antall + J;
			N.Firkant(K, K + 1, K + Antall + 1, K + Antall);
		}
	}
	return N.Lag(Eier);
}

UStaticMesh* former::Dreid(UObject* Eier, const TArray<FVector2f>& Profil, int32 Sider, bool bInnvendig)
{
	TArray<FVector2f> Normal;
	for (int32 I = 0; I + 1 < Profil.Num(); ++I)
	{
		const FVector2f D = (Profil[I + 1] - Profil[I]).GetSafeNormal();
		Normal.Add(FVector2f(D.Y, -D.X));
	}
	// Myk overgang mellom deler som nesten peker samme vei, ellers en skarp kant
	const auto Blandet = [&Normal](int32 A, int32 B)
	{
		if (!Normal.IsValidIndex(B) || FVector2f::DotProduct(Normal[A], Normal[B]) < 0.7f) return Normal[A];
		return (Normal[A] + Normal[B]).GetSafeNormal();
	};
	FNett N;
	const float Vei = bInnvendig ? -1.0f : 1.0f;
	for (int32 I = 0; I < Normal.Num(); ++I)
	{
		const FVector2f Nede = Blandet(I, I - 1), Oppe = Blandet(I, I + 1);
		const int32 Start = N.Punkter.Num();
		for (int32 S = 0; S <= Sider; ++S)
		{
			float Sn, Cs;
			FMath::SinCos(&Sn, &Cs, UE_TWO_PI * static_cast<float>(S) / static_cast<float>(Sider));
			N.Punkt(FVector3f(Profil[I].X * Cs, Profil[I].X * Sn, Profil[I].Y), FVector3f(Nede.X * Cs, Nede.X * Sn, Nede.Y) * Vei);
			N.Punkt(FVector3f(Profil[I + 1].X * Cs, Profil[I + 1].X * Sn, Profil[I + 1].Y), FVector3f(Oppe.X * Cs, Oppe.X * Sn, Oppe.Y) * Vei);
		}
		for (int32 S = 0; S < Sider; ++S)
		{
			const int32 K = Start + S * 2;
			N.Firkant(K, K + 1, K + 3, K + 2);
		}
	}
	return N.Lag(Eier);
}

UStaticMesh* former::Kule(UObject* Eier, float Radius, int32 Sider, bool bInnvendig)
{
	TArray<FVector2f> P;
	const int32 Rader = Sider / 2;
	for (int32 I = 0; I <= Rader; ++I)
	{
		const float V = UE_PI * static_cast<float>(I) / static_cast<float>(Rader);
		P.Add(FVector2f(I == 0 || I == Rader ? 0.0f : Radius * FMath::Sin(V), -Radius * FMath::Cos(V)));
	}
	return Dreid(Eier, P, Sider, bInnvendig);
}

UStaticMesh* former::Sylinder(UObject* Eier, float Radius, float Hoyde, float Kant)
{
	const float K = FMath::Min3(Kant, Radius * 0.5f, Hoyde * 0.45f);
	return Dreid(Eier, {{0.0f, 0.0f}, {Radius - K, 0.0f}, {Radius - K * 0.3f, K * 0.3f}, {Radius, K}, {Radius, Hoyde - K}, {Radius - K * 0.3f, Hoyde - K * 0.3f}, {Radius - K, Hoyde}, {0.0f, Hoyde}});
}
