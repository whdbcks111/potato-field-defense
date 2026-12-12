#pragma once

#include "Components/ActorComponent.h"
#include "FarmAttachmentComponent.generated.h"

class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** 슬롯마다 한 개의 표시용 메시를 관리한다. 위치와 회전은 소켓 기준, 크기는 월드 기준이다. */
UCLASS(ClassGroup = (Farm), meta = (BlueprintSpawnableComponent))
class UNREALFINALPROJECT_API UFarmAttachmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** 잘못된 요청은 기존 부착물을 유지하고 nullptr을 반환한다. */
	UFUNCTION(BlueprintCallable, Category = "Farm|Attachments")
	UStaticMeshComponent* AttachMesh(FName Slot, USkeletalMeshComponent* Parent, FName Socket,
		UStaticMesh* Mesh, const FTransform& Offset);

	UFUNCTION(BlueprintPure, Category = "Farm|Attachments")
	UStaticMeshComponent* GetAttachedMesh(FName Slot) const;

	UFUNCTION(BlueprintCallable, Category = "Farm|Attachments")
	void SetSlotVisible(FName Slot, bool bVisible);

	UFUNCTION(BlueprintCallable, Category = "Farm|Attachments")
	void DetachMesh(FName Slot);

	UFUNCTION(BlueprintCallable, Category = "Farm|Attachments")
	void ClearAttachments();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UStaticMeshComponent>> Slots;
};
