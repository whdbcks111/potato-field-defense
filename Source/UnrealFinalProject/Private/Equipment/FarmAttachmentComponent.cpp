#include "Equipment/FarmAttachmentComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

UStaticMeshComponent* UFarmAttachmentComponent::AttachMesh(FName Slot, USkeletalMeshComponent* Parent,
	FName Socket, UStaticMesh* Mesh, const FTransform& Offset)
{
	if (Slot.IsNone() || !IsValid(Mesh) || !IsValid(Parent) || !Parent->IsRegistered()
		|| Parent->GetWorld() != GetWorld() || !Parent->DoesSocketExist(Socket) || !Offset.IsValid())
	{
		return nullptr;
	}

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Parent->GetOwner(), NAME_None, RF_Transient);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCanEverAffectNavigation(false);
	Part->SetStaticMesh(Mesh);
	Part->SetupAttachment(Parent, Socket);
	Part->SetAbsolute(false, false, true);
	Part->SetRelativeTransform(Offset);
	Part->RegisterComponent();
	if (!Part->IsRegistered())
	{
		Part->DestroyComponent();
		return nullptr;
	}

	DetachMesh(Slot);
	Slots.Add(Slot, Part);
	return Part;
}

UStaticMeshComponent* UFarmAttachmentComponent::GetAttachedMesh(FName Slot) const
{
	UStaticMeshComponent* Part = Slots.FindRef(Slot);
	return IsValid(Part) ? Part : nullptr;
}

void UFarmAttachmentComponent::SetSlotVisible(FName Slot, bool bVisible)
{
	if (UStaticMeshComponent* Part = GetAttachedMesh(Slot))
	{
		Part->SetVisibility(bVisible);
	}
}

void UFarmAttachmentComponent::DetachMesh(FName Slot)
{
	if (UStaticMeshComponent* Part = GetAttachedMesh(Slot))
	{
		Part->DestroyComponent();
	}
	Slots.Remove(Slot);
}

void UFarmAttachmentComponent::ClearAttachments()
{
	for (const auto& Pair : Slots)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->DestroyComponent();
		}
	}
	Slots.Reset();
}

void UFarmAttachmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearAttachments();
	Super::EndPlay(EndPlayReason);
}
